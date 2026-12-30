# Parallax: Vision (parking lot)

Everything here is deliberately NOT being built yet. Writing an idea here counts as dealing with it. I do not read this file while working on the current stage. I revisit it only when a stage has shipped.

## The long-term idea

A tense, story-driven space game in a realistic, procedurally generated universe. The player explores to uncover what happened to them and who caused it (see docs/story/).

## Stage 4 plan: Fly through a generated system

Finish line:

> I can fly from the star to a planet and back, every planet looks convincingly real up close, and the same seed always gives the same system.

### What gets generated from the seed

- A star with physically plausible color and intensity
- 3-8 planets of different types (rocky, gas giant, ice, ocean) with noise-driven surfaces, atmosphere rims and optional rings
- 0-3 moons per planet
- One asteroid belt
- A starfield backdrop

### Flight

Six-degree-of-freedom Newtonian-style flight with a flight-assist toggle (damps velocity), plus a boost mode so interplanetary distances are practical.

### Camera

First person, from the cockpit.

### Visual direction

Realistic, shader-driven lighting from the star. Planet surfaces come from generated noise in the shader, with atmospheric scattering at the planet's edge.

### Assets

- Planets, star, rings, atmosphere: generated in shaders, no art files.
- Starfield and backdrop: procedural.
- Asteroids: noise-displaced spheres, instanced.
- Ship: cockpit frame and HUD only.
- HUD: flat shapes and a font.

### Build order

1. A lit sphere and a camera I can move around
2. Flight controls
3. One noise-shaded planet
4. The star, and lighting from it
5. The full seeded system: planets, moons, rings, belt
6. Atmospheres
7. Cockpit and HUD
8. Polish

### Learning goals

GLSL shader work: atmospheric scattering, normal-mapped lighting, a glow or bloom effect for the star.

## Parked ideas

### Leaving the ship

- Exterior ship model (replaces the cockpit-only view)
- Spacewalk: a free-floating player body with a jetpack, no gravity
- Reference frame handling (the player moves relative to the drifting ship)
- Re-entering the ship
- Later: walking anywhere beyond the flat crash site (needs landing terrain and gravity)
- Gravity per planet, from the seed (mass and radius); Stage 1 only has a tunable value

### Worlds

- Landing on planets with chunked cube-sphere terrain
- Level of detail from orbit down to ground
- Flat terrain near the ground, switching to a low-poly planet above about 1000 m altitude
- Biomes, water, weather, day/night from the surface
- Cloud layers and better atmospheres
- Multiple star systems, then a galaxy map
- Procedural planet names and a discovery log

### Ship and flight

- Repairing the crashed ship and taking off
- Third-person camera and ship customization
- Docking, stations, landing gear
- A warp or jump drive

### Gameplay systems (each is its own stage)

- Building: placing structures on planets or in orbit
- Survival: resources, energy, oxygen, hazards
- Crafting and upgrades
- Mining asteroids and surface deposits
- Examining objects: looking closely at things in the world (such as the parachute after the crash cutscene)
- Exploration goals: scanning, cataloguing
- Picking up objects: each object's spec says which item it becomes (`std::optional<ItemType>`, not a bool), plus aiming or a distance check, an interact key, removing it from the world and a full-inventory rule. Not for the tracker: the story puts it on the belt

### Life and content

- Creatures
- Ruins, anomalies, points of interest
- Trading or NPCs
- Combat, if it ever feels right

### Cutscenes

- A wake cutscene after the crash: the camera flies toward the sun, then glides back into the player's eyes
- Letterbox bars during a cutscene (decoration only)
- A line of on-screen text. First use: "I must've been here longer than I thought." when the player finds the buried ship (DECIDED in docs/story/opening.md), so it is triggered in play, not by the crash cutscene

### Technology

- Point lights (torches, lamps): extend the light array with a position and attenuation, once there is gameplay for them
- WebGL 2 for the web build (GLSL 300 es instead of 100): one shader source for both builds (swap the `#version` line at load), 224 fragment uniform vectors instead of 16, hardware shadow comparison (`sampler2DShadow`), built-in depth textures and instancing. Needs raylib built for `GRAPHICS_API_OPENGL_ES3` and WebGL 2 in Emscripten, plus sandboxNetwork's `Client/cmake/patchRaylibDepth.cmake` (raylib 5.5's ES 3 depth texture is unsized, which WebGL 2 rejects). Quality tiers would move to a `#define` added on the web. Check `chrome://gpu` on the Chromebook first. Candidate for after the `story` branch
- Cascaded shadow maps: a small sharp shadow map near the player plus one covering a wider area, for when shadows need to reach past 20 m or look too soft up close. Two 2048 maps (10 m and 40 m wide) give 4.9 mm shadow pixels nearby with half the pixels of one 4096 map. Costs a second shadow pass, changes to `ground.fs` and `shader.fs` in both GLSL versions, and blending where the maps meet
- Saving and loading
- Sound and music
- Seed sharing UI
- Web build polish
- Multiplayer (the sandboxNetwork code could help)

## Rule

Nothing moves out of this file until the stage in GOAL.md that precedes it has shipped.
