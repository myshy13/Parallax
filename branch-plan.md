# Plan: finishing Stage 2

What is left of Stage 2 (`docs/GOAL.md`), in order. The inventory, the tracker, the buried ship and the cutscene events
(fade and camera shake) are built; their steps are in this file's git history.

1. **Step 10, polish**, including the open fixes in `context.md`. The ones you can do alone:
    - `engine.cpp`: include `<cmath>`; name the `0.95f` view-radius smoothing constant.
    - `auto` in `world.cpp`, `terrain.cpp`, `Lighting.cpp`, `collision.hpp`; missing final newlines in `objects.hpp` and
      `engine.hpp`.
    - `placeShipOnTerrain` repeats the ship's scale that `SPECS` in `objects.cpp` already holds.
    - `CutsceneRunner::start` should assert every track has keys.
2. **Recheck `bugs.md` (the player's body showing in cutscenes).** Until 2026-12-20 CLion's run configuration
   launched an old Release build (`build/parallax`) instead of the one it had just built, which may explain a fix that
   "didn't work". Run the Debug build now and see if it still happens.
3. **Web build and Chromebook check** (GOAL.md budget: 30 fps at 720p), with the ship, the tracker held, a low sun and
   night. Use Release numbers only.
4. **Test the gamepad bumpers** (`24fe275`, never tested). Needs a controller and a CLion CMake profile with
   `-DUSE_GAMEPAD_INPUT=ON`, because `CMakeLists.txt` compiles either `input_kbm.cpp` or `input_gamepad.cpp`:
    - Open the debug overlay with D-pad down. Expect: RB 1 → 2 → 3 → 1; LB 1 → 3 → 2 → 1; holding a bumper moves one
      slot only; nothing changes in freecam or during the cutscene.
    - If nothing happens at all, check the controller is seen: raylib prints `GAMEPAD` lines in the console at start.
5. Stage 2's finish line, played from the start. Then Stage 3 is next in GOAL.md (flying the ship, not planned yet).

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
