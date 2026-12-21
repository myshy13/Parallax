# Rendering

Decisions for how rendering is organized in Stage 1, and what I do when it gets slow.

## Units

1 raylib unit = 1 metre. Everything in the game uses this scale.

Two things follow from it:

- raylib's default clip planes are 0.01 to 1000 units, so anything over 1 km away is cut off. Set them with `rlSetClipPlanes` before the first 3D draw.
- raylib positions are 32-bit floats, and they lose precision with distance from the origin:

| Distance from origin | Gap between representable positions |
| --- | --- |
| 1 km | 0.06 mm |
| 100 km | 8 mm |
| Earth radius (6,400 km) | 0.5 m |
| Moon distance (380,000 km) | 32 m |
| 1 AU (150 million km) | 16 km |

Real distances will jitter visibly and won't fit a usable depth range. Not solved yet. Decide before Stage 4's seeded system how big the system really is, and whether world positions need doubles with rendering done relative to the camera.

## Web and native differences

No `#ifdef`s in rendering code. raylib already hides the platform, so the renderer makes the same calls on both.

- Shader folder: `TextFormat("assets/shaders/glsl%i/lit.fs", GLSL_VERSION)`.
- Feature limits on GLSL 100: `if constexpr (GLSL_VERSION == 100)`, when both branches compile on both platforms.
- Platform-only code, such as the main loop: `src/Platform/platform.hpp`, with `native.cpp` and `web.cpp` beside it. CMake compiles one of them per build. The web loop is `emscripten_set_main_loop_arg`, so the browser calls `Engine::frame()` once per screen refresh. The build has no `-sASYNCIFY`, so nothing on the web may block or sleep (raylib's `WindowShouldClose` does).

No virtual backend classes (`RendererSource` and subclasses). Each build only ever has one implementation, so there is nothing to choose at runtime. Revisit only if the platforms stop sharing raylib.

## Renderer class

One plain, non-virtual `Renderer`, added once `main.cpp` gets crowded. It is for organizing code, not for performance.

- It may own the window, because GPU resources must be freed before `CloseWindow()`.
- Input and the game loop stay out of it.
- Build step 1 starts as plain functions, so the class is based on what the code turned out to need.

## Batching

Batching is not a mode the renderer switches on when frames drop. It is a code change I make when measurements show draw calls are the problem.

What raylib does:

- Shapes, text and `DrawCube`-style calls are already batched.
- `DrawMesh` and `DrawModel` are one draw call each.
- `DrawMeshInstanced` draws one mesh many times in a single call.

`Renderer::flush()` draws a batch with `DrawMeshInstanced` only if its shader was loaded with `loadInstancedShader()`; every other batch is drawn with `DrawMesh`, once per transform. raylib's `DrawMeshInstanced` creates, uploads and deletes a buffer on every call, so it only pays off for one mesh drawn many times, not for many unique meshes (the terrain chunks).

- An instanced shader reads the per-instance transform as a vertex attribute (`instanceTransform`, set on `locs[SHADER_LOC_MATRIX_MODEL]`). The web build relies on `GL_ANGLE_instanced_arrays` for it. Not yet tested on the web: check it on the low-end device.
- Any other shader (loaded with `loadShader()`) reads `uniform mat4 matModel` for world-space values and uses `mvp * vec4(vertexPosition, 1.0)` for the position, since raylib already folds the model matrix into `mvp`.
- Using the wrong loader for a shader fails silently with wrong geometry.

## Lighting

`Renderer` owns a `Lighting` (`src/Lighting/`). The scene is lit by directional lights, with the sun as light 0, plus a sky-to-ground ambient.

- `Lighting` holds the lights (each has an id, a unit `dir` pointing TO the light, and a colour) and two ambient colours: `skyAmbient` (light from the sky above) and `groundAmbient` (sunlight bounced off the ground below).
- Every shader that is lit is registered once with `Lighting::addShader()`, which looks up that shader's uniform locations. Locations belong to a shader program, so each shader has its own.
- `Renderer::flush()` calls `Lighting::upload()` once per frame, inside `BeginMode3D`, which sets the uniforms on every registered shader.
- The uniforms are `lightDir[]`, `lightColour[]`, `lightCount`, `skyAmbient` and `groundAmbient`, and the loop is the same in `shader.fs` and `ground.fs`: ambient plus `max(dot(N, lightDir[i]), 0.0) * lightColour[i]`, with light 0 (the sun) also multiplied by `shadowLit` (see Shadows).
- Ambient is a hemisphere: `mix(groundAmbient, skyAmbient, N.y * 0.5 + 0.5)`, so up-facing surfaces see the sky and down-facing ones the ground. `World::update` sets the sky part from the seeded sky colour (dimmed from `AMBIENT_NIGHT_FLOOR` to `AMBIENT_DAY_CEIL`) and the ground part from `dustColour` tinted by the sun, times `dayFactor * GROUND_BOUNCE`, so it fades out at night. `hashGroundColours` picks `dustColour` and the ground shader's dust and rock colours from one seeded hue, so they always match.
- The ground shader uses the chunk meshes' per-vertex normals (`vertexNormal`), passed through unchanged because chunk vertices are already in world space. It mixes toward a rock colour on slopes from about 32 to 46 degrees.
- `MAX_LIGHTS` (4, so the GLSL 100 shaders stay within the 16 fragment uniform vectors WebGL 1 guarantees) lives in `Lighting.hpp` and in every lit shader (both versions). Change them together.
- Normals are `mat3(instanceTransform) * vertexNormal`, which is only right for uniform scale. The player's box is scaled non-uniformly but still lights correctly, because its normals are axis-aligned and the scale is applied before the rotation. Any other mesh scaled non-uniformly needs the inverse transpose.
- Lighting is done in linear light. `Lighting` converts light and ambient colours with `colourToLinear` (`pow 2.2`); the shaders convert their albedo and dust colours with `pow(c, 2.2)` and convert the result back with `pow(c, 1/2.2)` once, at the end. The sky does no lighting and stays in sRGB (`colourToVector`). Fog blends in linear before that final conversion (see Fog).
- The lit ship shader also adds a Blinn-Phong specular highlight: `H = normalize(L + V)`, then `pow(max(dot(N, H), 0.0), shininess)`, only on the lit side, added after the albedo multiply so it takes the light's colour. `shininess` and `specStrength` are constants in `shader.fs`. The vertex shader computes `fragView = viewPos - worldPos.xyz` (the surface-to-camera vector), where `viewPos` is `camera.position`, set each frame by `Lighting::upload(viewPos)`. It is done there because vertex shaders are `highp` by default, so the specular maths in the GLSL 100 fragment shader needs no `highp` (the shadow lookup does use it).
- The ground has no specular yet; revisit it with the noise in build step 4. Its vertex shader declares `viewPos` only for the fog distance (`fragView`).
- Not done yet: point lights (a later idea).
- The creator writes the `glsl330` shaders and Claude ports them to `glsl100`. The versions may differ in quality (fewer octaves or layers in `glsl100`), and default settings may differ between native and Chromebook, but the uniform names and the job each shader does stay the same.

## Fog

Distant ground and the ship fade into the sky's horizon colour, so chunks load in and out inside the fog.

- **Settings:** `Lighting::setFog(horizonColour, start, end)` converts the colour with `colourToLinear` and sets `fogColour`, `fogStart` and `fogEnd` on every registered shader straight away. Like `setShadow`, it sends its uniforms straight away, not in `upload()`. `World::update` calls it each frame with the same `horizonColour` it gives the sky, so the two always match.
- **Distances:** `fogEnd` is the view radius minus `FOG_END_MARGIN` (the radius is `VIEW_RADIUS_M`, or `CUTSCENE_VIEW_RADIUS_M` during a cutscene) and `fogStart` is `fogEnd - FOG_START_MARGIN` (`world.hpp`). Full fog comes before the mesh radius, so the edge of the loaded chunks is never seen.
- **Distance is X and Z only:** `length(fragView.xz)`, like the chunk circle, so a camera high in the air still hides the edge. `ground.vs` declares `viewPos` and computes `fragView` for this, as `shader.vs` does.
- **Mix:** `mix(lit, fogColour, smoothstep(fogStart, fogEnd, dist))` on the lit colour (specular included), in linear light before the final `pow(1/2.2)`, so shadow doesn't darken the fog. The sky is not fogged.
- **GLSL 100:** divides by `fogEnd` before `length()`, so squaring about 200 can't pass mediump's guaranteed range (16384). The three fog uniforms bring `ground.fs` to 13 of the 16 fragment uniform vectors, counted with the ES 1.00 packing rules; keep that in mind before adding more.

## Baked noise

`Renderer::bakeNoise()` draws the `noise` shader once at startup into a 1024 x 1024 texture that tiles, and the sky and ground shaders read it instead of calculating noise per pixel.

- **Channels:** red is 4 octaves of noise, green is 2 (less detail, for cloud shadows).
- **Period:** `noisePeriod` (64 noise cells across the texture) is copied into `noise.fs`, `sky.fs` and `ground.fs` in both GLSL versions. Change all six together, or the patterns scale wrongly.
- **Slot:** the ground reads it from `NOISE_TEXTURE_SLOT` (6). Keep that slot free: raylib binds material map 6 (the height map) there, so a material that uses it would replace the noise. The sky gets it as `texture0`.
- **Mip levels on the web:** the `glsl100` sky reads the texture inside a branch, where GLSL ES 1.00 leaves the automatic mip level undefined. No problem seen so far; if specks show at cloud edges, move the reads before the branch.

## Shadows

The sun (light 0) casts shadows through one shadow map that follows the player. Only the sun is shadowed; ambient and any other light are not. A `DrawCommand` with `castsShadow` false is left out of the map (the player's body and held item).

- **Depth pass:** `Renderer::shadowMap()` runs in `flush()` after the batches are built and before `BeginTextureMode(target)` (texture modes don't nest: `EndTextureMode` always returns to the screen). It draws every mesh that `inView(lightVP, ...)` finds inside the map (and any without a cached box) with `DrawMesh` and `depthShader` (`assets/shaders/glsl*/depth/`, position only), from an orthographic camera at `centre + sun->dir * 2R` looking at `centre`. It is skipped while the sun is below the horizon.
- **Size:** `SHADOW_RADIUS_M` (20 m, in `shadowMap()`) is the map's half-width; `SHADOW_MAP_SIZE` (`renderer.hpp`) is 4096 native and 2048 web. Texels are about 1 cm native and 2 cm web. The near and far planes sit just around the radius (`distance ± R`), so the depth range equals the map's width: one texel of depth is `1 / SHADOW_MAP_SIZE`.
- **Target:** `LoadShadowmapRenderTexture` (`src/Raylib/shadowMap.hpp`, from sandboxNetwork) makes a framebuffer with only a depth texture. The web build is WebGL 1 and needs `WEBGL_depth_texture`, which raylib detects. Without it the framebuffer is incomplete: the loader returns an empty target (`id == 0`), `shadowMap()` skips, `lightVP` stays zero and everything renders lit.
- **Snap:** the centre moves in whole texels along the sun camera's axes (`cross(+Z, sun->dir)` and `cross(sun->dir, right)`, as raylib's `LookAt` builds them), or shadow edges shimmer while walking. The texel grid is measured from an anchor on a 16 m world grid, not from the origin: the axes turn with the sun, and measured from far away that turn swings the grid by whole texels every frame (sandboxNetwork's "shadow hopping").
- **Uniforms:** `Lighting::setShadow(lightVP, depth)` runs after the depth pass. It binds the depth texture to `SHADOW_SLOT` (7; WebGL 1 guarantees only slots 0 to 7, and materials use the low ones), then returns to slot 0 so raylib's next bind doesn't land on it, and sets `lightVP`, `shadowMap` and `shadowMapResolution` on every lit shader. `Lighting::unbindShadow()` at the end of `flush()` unbinds it, so the next depth pass never draws into a bound texture.
- **Vertex shaders:** `fragLightPos = lightVP * worldPos`. Done per vertex, not per pixel, because a `mat4` in the fragment shader would push `ground.fs` past WebGL 1's 16 fragment uniform vectors.
- **Fragment shaders:** `shadowLit(n)` returns 1 (lit) to 0 (shadowed) and multiplies light 0's diffuse (and the ship's specular). The copy in `ground.fs` and `shader.fs` must match, per GLSL version. It treats points outside the map as lit and fades shadows out over the map's outer tenth, in depth as well as across, and treats everything as lit while `lightVP` is still zero (the first night, before any shadow pass).
- **Bias:** in texels and slope-scaled: `texelSize.x * min(1.5 * tan(angle) + 0.5, 5.0)`. 1.5 covers the neighbouring texels the filter reads; the cap stops shadows detaching at grazing angles. A fixed bias (sandboxNetwork's `0.0005`) leaves acne stripes, worst at a low sun.
- **Filter:** a 4x4 block of depth comparisons weighted by a cubic B-spline (`bsplineWeights`), a smooth Gaussian-like bell as in The Witness's shadows, so edges slide instead of stepping a texel at a time. Both GLSL versions use it; the `glsl100` copy does its depth maths in `highp`.
- **Debug:** the HUD draws the depth map in the top-right corner (red on native: depth lands in the red channel) and a "Shadows (MS)" row. That row is CPU time only; the GPU cost shows in EndDrawing.
- **Known limits:** at a low sun each texel stretches along the ground by `1 / sin(sun height)`, so shadows soften and block near sunrise and sunset; cascaded shadow maps are the fix if it matters. Casters more than 20 m from the player toward the sun are clipped out of the map. Hills don't shadow other hills at useful range; that is part 4 of the lighting redo (`TERRAIN.md`).

## When it gets slow

Past measurements, what is already done and what to try next are in `PERFORMANCE.md`.

1. Read the frame-time counter in a Release build on the low-end device.
2. Find the cost. Shrink the window: if frame time improves a lot, the cost is in pixels.
3. Fix only that:

| Cost | Fix |
| --- | --- |
| Heavy fragment shaders (noise, atmosphere) | Bake noise into textures, simplify the shader, or render at a lower resolution |
| Too many triangles on distant spheres | Lower-detail meshes for far objects |
| Thousands of separate asteroid draw calls | `DrawMeshInstanced` |
