# Inventory and tracker plan (`feature/inventory`)

Written 2026-12-20 for working alone while travelling, so the steps are more explicit than usual. Each step says what
to write, where, the tricky part, and how to check it. Commit after every step that passes its check.

Crash-site work (spawn on the ground, waking inside the crash cutscene, the ship 200-300 m away, the ground parachute)
is done and merged (PR #23).

## The inventory

There is always a selected slot, and it holds whatever is in it (an empty slot = empty hands).

**Slot numbering:** in code a slot is the inventory index, 0 to 2 (`selectedSlot`, `inventory[i]`). The player sees
1 to 3. Anything shown on screen, debug overlay included, uses 1 to 3: add 1 only where the number is drawn.

### 1. Add a player inventory

All done except one test (g).

a. Done: `src/Items/items.hpp` with `ItemType`, `Item` and `ITEM_NAMES` (now `ITEM_SPECS`, step 2b).

b. Done: `Inventory` (`std::array<std::optional<Item>, INVENTORY_SLOTS>`) on `Player`, `INVENTORY_SLOTS` = 3.

c. Done: `int selectedSlot{0}`, so slot 1 is selected on waking.

d. Done: the crash cutscene hands the tracker over at `BLACKOUT_TIME` (`ItemHandout`, `Player::giveItem`), not the
constructor.

e. `input_kbm.cpp` already matches: keys 1 to 9 give 0 to 8 (`key - KEY_ONE`). Key 0 means nothing.

f. Done (`9d6a051`): number keys 1 to 3 select a slot, only when `handleInput` is true.

g. Done but **not tested** (`24fe275`): `NextHotbarSlot` (RB) and `PreviousHotbarSlot` (LB), wrapping. To test, you
need a controller and a build with the gamepad backend, because `CMakeLists.txt` compiles either `input_kbm.cpp` or
`input_gamepad.cpp`, never both:

- CLion: Settings › Build, Execution, Deployment › CMake › `+`. Name it `Debug-Gamepad`, build type Debug,
  CMake options `-DUSE_GAMEPAD_INPUT=ON`. Pick it in the toolbar's profile dropdown and run.
- Open the debug overlay with D-pad down. Expect: RB 1 → 2 → 3 → 1; LB 1 → 3 → 2 → 1; holding a bumper moves one
  slot only; nothing changes in freecam or during the cutscene.
- If nothing happens at all, check the controller is seen: raylib prints `GAMEPAD` lines in the console at start.

h. Done: `getHeldItem()` returns `inventory[selectedSlot]` (empty if the slot is).

i. Done (`9b0c24a`): debug overlay rows for the selected slot and each slot's item, numbered 1 to 3.

### 2. Draw the held item

Built (2a to 2e, `55432f8` and the fixes after it). Now `ITEM_SPECS` has scale 1.5 and offset `{0.2, -0.3, -0.45}`; the
numbers below are the starting points. The files are `Models.hpp` and `Models.cpp`. The body
and the held item cast no shadow (`DrawCommand::castsShadow`), so 2f's 0.45 m rule no longer applies. The cost: the
player has no shadow on the ground.

Goal: when the selected slot holds the tracker, a small tracker model floats in the lower right of the view and moves
with the camera. Empty slot: nothing. Cutscene: nothing (Engine already skips `player.draw()` during one).

#### 2a. Make the placeholder model `assets/models/tracker.glb` (Blender)

1. New file, delete the default cube, camera and light.
2. Add a cube. In the N panel set its **Dimensions** to about X 0.07, Y 0.12, Z 0.025 (metres: a phone-sized box).
3. Add a second, thinner box on top for the screen (e.g. 0.055 × 0.08 × 0.004), and give the two boxes different
   materials: just set **Base Color** on each Principled BSDF. No image textures needed.
4. **Forward is Blender +Y.** The glTF exporter turns Blender's Z-up into Y-up, which sends Blender +Y to the game's
   -Z, and -Z is forward in this game (`FORWARD` in `viewpoint.hpp`). So the end that points away from the player goes
   toward +Y. Anything that should point "ahead" later (the needle in step 3) also points along +Y.
5. **Grip at the world origin:** select every part and move them together (G) so the near bottom edge (the end toward
   -Y) sits at the scene's 0, 0, 0. Don't use Set Origin: raylib bakes each object's transform into its vertices when it
   loads a `.glb`, so only the scene's origin counts. The hand offset in 2b places this point.
6. Select every part, **Ctrl+A › All Transforms**, so the file has no hidden scale.
7. File › Export › glTF 2.0: Format **glTF Binary (.glb)**, Include › Limit to Selected Objects, Transform › **+Y Up**
   ticked. Save as `assets/models/tracker.glb`.

Check: nothing in the game yet. Open the `.glb` again in Blender (File › Import) to see it comes back the right size.
If it renders white in the game later, compare your material with `parachute.glb`'s, which renders with colour.

#### 2b. One table of item data: `ITEM_SPECS` (`src/Items/items.hpp`)

Replace `ITEM_NAMES` with a table that has everything about an item type, one row per `ItemType`:

- `struct ItemSpec { const char *name; const char *modelPath; float scale; Vector3 handOffset; };`
- `constexpr ItemSpec ITEM_SPECS[] = { {"Tracker", "assets/models/tracker.glb", 1.0f, {0.25f, -0.2f, -0.6f}} };`
- Keep the `static_assert`, now on `std::size(ITEM_SPECS)`.
- Add `inline const ItemSpec &itemSpec(ItemType type)` that indexes the table with `static_cast<std::size_t>(type)`,
  and make `itemName` return `itemSpec(type).name`, so `debug.cpp` needs no change.
- `items.hpp` now uses `Vector3`, so include `<raylib.h>` there.

Why one float for scale: the lit shader (`shader.vs`) gets normals wrong when the three axes scale differently, so an
item can't be stretched. `handOffset` is in view space: +X right, +Y up, -Z forward, in metres from the eyes.

Check: it builds, and the debug overlay still says `Slot 1: Tracker`.

#### 2c. Shared model loading (new `src/Assets/models.hpp` and `models.cpp`)

`Objects`' constructor and destructor already load and free `.glb` models correctly. Move that into two free functions
so `Player` can use the same code:

- `Model loadModelWithShader(const char *path, Shader shader);`: `LoadModel(path)`, then set `shader` on every
  material (the loop in `Objects::Objects`).
- `void unloadModelAndTextures(Model &model);`: the loop in `Objects::~Objects`, then `UnloadModel`.
- Change `Objects::Objects` and `Objects::~Objects` to call them. `models.cpp` needs `<rlgl.h>` for
  `rlGetTextureIdDefault`.
- New `.cpp` files are found by the `GLOB` in `CMakeLists.txt`, but CLion may need Tools › CMake › Reload CMake Project.

Tricky: `UnloadModel` frees the meshes and the material array but **not** the textures, so the textures are unloaded
by hand first. raylib's default texture (id `rlGetTextureIdDefault()`) is shared by everything with no texture of its
own; unloading it breaks every other untextured model, which is why the loop skips it. Keep both rules.

Also convert each material's base colour here. A `.glb` stores Base Color as linear, raylib copies it unchanged into the
albedo map's `color`, and `shader.fs` treats that as sRGB and darkens it a second time (`pow(colDiffuse, GAMMA)`). So in
the loader, raise r, g and b (as 0 to 1, not alpha) to `1 / GAMMA` before storing them back. Tricky: only Base Color,
not
the texture, which is already sRGB. White stays white, so the ship and parachutes don't change.

Check: the ship and both parachutes look exactly as before. Commit this on its own ("Share model loading between
objects and items") before adding anything new, so a mistake here is easy to find.

#### 2d. Item models on `Player`

- In `player.hpp`: `std::array<Model, static_cast<std::size_t>(ItemType::Count)> itemModels{};`
- Constructor: loop over every `ItemType` index and call
  `loadModelWithShader(ITEM_SPECS[i].modelPath, renderer.getShader())`.
- Destructor: loop and call `unloadModelAndTextures` on each.
- Also add `Player(const Player &) = delete;` and `Player &operator=(const Player &) = delete;` (like `Terrain` and
  `Objects`). A copy would hold the same models, and both destructors would free them: a double free.

This doesn't break "no starting game state in constructors": loading assets isn't game state. The tracker still only
reaches the inventory through the cutscene.

Check: it builds and runs; nothing visible yet.

#### 2e. Draw it in `Player::draw`

After the body is submitted:

1. `std::optional<Item> held = getHeldItem();` and return if it has no value.
2. Look up `const ItemSpec &spec` with `itemSpec(held->type)` and the `Model` in `itemModels` at the same index.
3. `Viewpoint eyes = getViewpoint();`
4. Turn the offset into world space: `Vector3RotateByQuaternion(spec.handOffset, eyes.rotation)`.
5. Item position = `eyes.position` + that rotated offset. Item rotation = `eyes.rotation`.
6. `Matrix m = poseMatrix({spec.scale, spec.scale, spec.scale}, Viewpoint{position, rotation});`. `poseMatrix` is in
   `Objects/objects.hpp`, so include it in `player.cpp`.
7. Submit every mesh with its own material, exactly like the loop in `Objects::draw`:
   `renderer.submit(DrawCommand{&model.meshes[i], &model.materials[model.meshMaterial[i]], m});`

Tricky: rotate the offset **before** adding the eye position (step 4 then 5). Add first, or rotate the finished
position, and the item swings around the world origin instead of staying by your hand.

Check: the tracker sits still on screen while you look up, down and around and while you walk; it vanishes when you
select slot 2 or 3 and during the cutscene; it goes dark at night and catches shadows. Holding it through a wall is
fine for now. Commit.

#### 2f. Tune the offset

Change `handOffset` in `ITEM_SPECS` and rebuild until it looks right. Start from `{0.25, -0.2, -0.6}`. Don't bring it
closer than about 0.45 m forward: the body box is 0.8 m wide, so it reaches 0.4 m from the eyes and casts a shadow;
anything inside it is always in shade. If it clips through the near view, move it forward, not up.

## The tracker and the buried ship (GOAL.md Stage 2, step 9)

### 3. The tracker leads to the ship (its own branch: `feature/tracker`, from `main`, after the inventory PR is merged)

GOAL.md says how it shows the way is decided in play. First version: a needle on the tracker that turns to point at the
ship. It needs no HUD or text.

Done (3a to 3c, `1368070`, `49cd1ef` and `9c56b1e`), play-checked 2026-12-22. What's left is its PR.

#### 3a. The ship's position

`World` places the ship in its constructor (`placeShipOnTerrain()` in `world.cpp`) but doesn't keep the result. Keep
it: store the pose in a member, and add `Vector3 getShipPosition() const`. `Player` already holds `const World &world`.

#### 3b. The angle to the ship, flat (X/Z only)

In `Player`, once per draw (or update):

- `toShip` = ship position − player position, then set `toShip.y = 0`.
- `forward` = `Vector3RotateByQuaternion(FORWARD, transform.rotation)`. `transform.rotation` is the body's yaw only,
  so it is already flat. `FORWARD` is `{0, 0, -1}` from `viewpoint.hpp`.
- Signed angle from `forward` to `toShip` around +Y:
  `atan2f(forward.z * toShip.x - forward.x * toShip.z, forward.x * toShip.x + forward.z * toShip.z)`.
  The second argument is the dot product (cosine part), the first is the Y part of the cross product (sine part).

Tricky: the sign. raylib rotates counter-clockwise seen from above, so a positive angle should mean "to the left".
Test it rather than trust it: stand so the ship is to your right, print or break on the angle, and check its sign
matches the direction the needle turns in 3c. If the needle points the mirror way, negate the angle; don't add 180°.

#### 3c. The needle

- Model a thin needle in Blender, pointing along +Y, origin at its pivot. Export as `assets/models/needle.glb`
  (same settings as 2a).
- Load it on `Player` with `loadModelWithShader` (like 2d), free it in the destructor.
- When the held item is the tracker, draw the needle with the tracker's pose turned by the angle **in the tracker's own
  space**: rotation = `QuaternionMultiply(trackerRotation, QuaternionFromAxisAngle({0, 1, 0}, angle))`. That's the same
  order `getViewpoint()` uses for pitch, and its comment says why the order matters.
- Position: tracker position plus the needle's pivot offset rotated by the tracker rotation (the 2e rule again). Put
  that offset in a `constexpr` next to `ITEM_SPECS`.

Shortcut, said plainly: the needle is tracker-only code in `Player::draw`. If a second item ever needs a moving part,
that's when it gets its own row of data instead.

Check: the seed changes every run (`srand(time(NULL))` in `main.cpp`). Over several runs, walk following only the
needle and reach the ship each time. Then commit, and open its PR.

### 4. The buried ship (its own branch: `feature/buried-ship`, from `main`, after the tracker PR is merged)

a. Sink the wreck deeper: `SHIP_SINK_DEPTH` in `world.cpp` (was 0.3 m, now 0.8 m). The colliders use the same matrix, so they
follow.

b. Keep enough showing above the dust to recognise it from close by, on slopes too.

**Check:** with several seeds, it looks buried, not floating or gone, and the player can't walk through what shows.

### 5. Finishing the inventory branch

a. Remove or keep the "(temp)" debug rows: your call, but decide before the PR.

b. Play from the start: crash, wake, the tracker in slot 1, held and lit.

c. The PR is open (#25). **Never `git merge` into `main` by hand**: that's how the
inventory ended up on `main` by mistake on 2026-12-20. Every branch reaches `main` through a PR, merged with
`gh pr merge --merge`.

## After `feature/inventory`

In this order:

1. **`feature/tracker`** (step 3 above), then **`feature/buried-ship`** (step 4 above).
2. **The rest of GOAL.md Stage 2, step 7 (events):** only the fade exists. Letterbox bars, camera shake and a line of
   on-screen text were never built. Decide which the crash cutscene really needs; GOAL lists them, so either build
   them or take them out of GOAL.md on purpose.
3. **Stage 2, step 10, polish**, including the open fixes in `context.md`. The ones you can do alone:
    - `engine.cpp`: include `<cmath>`; name the `0.95f` view-radius smoothing constant.
    - `auto` in `world.cpp`, `terrain.cpp`, `Lighting.cpp`, `collision.hpp`; missing final newlines in `objects.hpp` and
      `engine.hpp`.
    - `placeShipOnTerrain` repeats the ship's scale that `SPECS` in `objects.cpp` already holds.
    - `CutsceneRunner::start` should assert every track has keys.
4. **Recheck `bugs.md` (the player's body showing in cutscenes).** Until 2026-12-20 CLion's run configuration
   launched an old Release build (`build/parallax`) instead of the one it had just built, which may explain a fix that
   "didn't work". Run the Debug build now and see if it still happens.
5. **Web build and Chromebook check** (GOAL.md budget: 30 fps at 720p), with the ship, the tracker held, a low sun and
   night. Use Release numbers only.
6. Stage 2's finish line, played from the start. Then Stage 3 is next in GOAL.md (flying the ship, not planned yet).

## Working without Claude

- Debugging: breakpoints (gutter click), the bug icon to run, F8 to step over, Threads & Variables to read values.
  Conditional breakpoints for things that run every frame. Debug builds only: Release has no debug info.
- If a breakpoint shows ⊘, it's on a line with no code, or the Debug build is stale: rebuild.
- If an edit seems to do nothing: `cmake --build build --clean-first` (or CLion's Rebuild).
- `TextFormat` and `TraceLog` don't check their arguments: `%s` needs a `const char *`, `%i` an `int`, and passing the
  wrong one builds fine and then prints garbage or crashes.
- Write down anything you want reviewed or decided in `context.md` under "Questions for Claude", and commit as you go
  so each step can be reviewed on its own when you're back.

## Not in this plan

Picking up and dropping items, stacking, a hotbar on screen, swapping animations, the tracker model on the belt.
