# Parallax

Parallax is a singleplayer, narrative space game set in a procedurally generated world. The player crashes on an empty planet, wakes with no memories, and uncovers who sabotaged their mission. Later stages open that up into a single star system built from a seed: a star, planets, moons, rings and an asteroid belt, rendered realistically. The same seed always produces the same system.

This is also a learning project. Learning is a goal, not a side effect.

## Design principle

Parallax is a narrative game: the story leads. Exploring the planet turns up clues about the protagonist's past, and that is the main way the story is told. The first playthrough should be the best one, so surprises and reveals come first. The story is in docs/story/; only items marked DECIDED are canon. Stage 1 delivers only the foundation under that: standing in a believable world.

## Rules for finishing this project

- Every stage has a one-sentence finish line. There are no time boxes or deadlines: a slower, better game beats a fast, rushed one.
- This file sets direction and limits, not details. Tuning values, small features and how something is built are decided in the moment, as long as they serve the finish line and fit the performance budget.
- Anything that doesn't serve the current finish line goes into VISION.md.
- Placeholder assets are fine until the finish line is met. Art polish is its own stage.
- Asset budget: one ship, a few materials, no more than a day per asset.

## Stage 1: The crash site

Finish line:

> I can walk around a crashed ship on a lit alien surface under a believable sky.

The crash site is its own scene. There is no way to leave it yet.

### What's in the scene

- Ground: chunked noise heightfield (rolling hills on a flat world), coloured by noise
- One crashed ship
- A sun that lights the scene
- A sky: seeded day length (10-30 min, mean 20), seeded mid-day colour, black at night, with a moving sun
- Something that hides the edge of the ground (fog, low hills or similar)

### Player

First person, on foot: walking, looking around and jumping. Gravity is a value, not a hardcoded Earth constant, so the alien world can feel different. Feel (speed, eye height, jump height, gravity strength) is tuned in play. No flying.

The player's viewpoint is kept separate from the movement code, so it can sit in a cockpit later without a rewrite.

### Visual direction

Realistic, shader-driven lighting from the sun.

### Assets

- Ground and sky: generated, no art files.
- Ship: a placeholder (e.g. a few stretched, tilted cubes). A real model is art polish.
- HUD: debug information only (FPS and frame time at minimum).
- Free CC0 sources (Kenney, Quaternius, Poly Haven, ambientCG) are fine; I check each license.

### Build order

Something walkable exists at every point. The order is a guide: a small piece can go in early when it fits the work at hand.

1. Ground, a first-person camera and the frame-time counter
2. The placeholder ship
3. Lighting from the sun (this is also my 3D warm-up: matrices, depth testing, lighting)
4. Noise on the ground colour
5. The sky
6. Hiding the ground's edge (chunked terrain plus fog; plan in docs/TERRAIN.md)
7. Not walking through the ship
8. Jumping and gravity
9. Polish

### Learning goals

- 3D fundamentals: model/view/projection matrices, depth testing, diffuse and specular lighting (learned during build steps 1-3)
- GLSL shader work: noise-based surfaces and a sky
- Simple physics: velocity, acceleration and a fixed timestep

## Tech

- C++20, raylib 5.5, CMake
- Custom shaders; rlgl only where raylib doesn't expose what's needed
- One star system per seed. No switching systems.

### Performance budget

- Target: 30 fps at 720p on a mid-range Chromebook (integrated GPU), running the web build.
- The web build is a core deliverable.
- Test on a real low-end device (or the lowest-spec machine I can get) at the end of every build-order step, not just at the end.
- Measure before optimising: keep an FPS and frame-time counter in the HUD from step 1. Only trust numbers from Release builds.
- Expensive effects (surface noise, atmosphere) are baked or approximated; no per-pixel noise evaluation in the main render path if avoidable.
- If a step breaks the budget, I simplify that step before moving on.

## Out of scope for Stage 1

Flying, leaving the planet, the seeded star system, curved (planet-scale) terrain, repairing the ship, building, survival, crafting, combat, resources, creatures, saving, multiple systems, multiplayer. All parked in VISION.md.

## Stage 2: The crash (cutscenes)

Finish line:

> When I start the game, I watch my ship go down while I eject on a parachute that fails, I black out on a hard landing and wake up alone, and a tracker on my belt leads me to my ship, buried in dust.

This stage builds a small cutscene system and uses it for one cutscene: the crash and the parachute landing (docs/story/opening.md). It is the first time the game shows something rather than the player doing it, so the system is kept small: timed tracks played by a clock, not an editor or a scripting language.

### What's in the stage

- **Fog first:** Stage 1's last step (hiding the ground's edge). A camera in the air sees the edge of the loaded terrain, so the cutscene needs it.
- **A game state:** the game is either playing or in a cutscene. In a cutscene, player input is ignored except a skip key, and the camera follows the cutscene instead of the player.
- **Tracks on a timeline:** a cutscene is a length in seconds plus tracks, each a list of keyframes (a time and a value). Playing it means reading every track at the current time.
  - **Camera:** position along a smooth curve through its keyframes, rotation blended between keyframes, with easing so moves start and stop gently.
  - **Ship:** its transform along a path, ending exactly where `World` places the wreck.
  - **Parachute:** the protagonist ejecting and coming down under a failing parachute, a transform along a path like the ship's, ending where the player wakes up.
  - **Events:** things that happen at a moment or over a span: fade to and from black (the blackout), letterbox bars, camera shake, a line of on-screen text.
- **Handover:** at the end (or on skip), the camera hands over to the player's viewpoint, where they landed, away from the ship. The viewpoint is already separate from movement (Stage 1), so this is a swap, not a rewrite.
- **The crash cutscene:** written in C++ as data (lists of keyframes), using the existing ship, terrain, sky and lighting.
- **The tracker:** after the handover, the player can find the ship by following a tracker on their belt. How it shows the way is decided in play.
- **The buried ship:** the wreck sits buried in dust, because 3-4 days have passed.

### Build order

Something watchable exists at every point; the order is a guide.

1. Fog (Stage 1 step 6, plan in docs/TERRAIN.md step 4)
2. The game state and a skip key: a "cutscene" that is only a timer, then hands over
3. A camera track with straight-line movement between keyframes
4. Easing, and a smooth curve through the keyframes
5. Camera rotation between keyframes
6. A ship track, then a parachute track
7. Events: fade, letterbox, shake, text
8. The crash cutscene itself, tuned in play
9. The tracker and the buried ship
10. Polish

### Learning goals

- Interpolation: lerp, easing curves, splines (Catmull-Rom) through keyframes
- Rotations: quaternion slerp, and why blending Euler angles goes wrong
- Game states: switching who owns the camera and the input
- Data-driven code: a cutscene is data that one player runs, not code per scene

### Assets

A placeholder parachute (a few shapes). The ship, terrain, sky and lighting already exist; the text uses the existing font.

### Out of scope for Stage 2

Dialogue, branching or choices, a cutscene editor, cutscenes loaded from files, sound and music, character animation, particles (fire, smoke, dust), more than one cutscene. Parked in VISION.md.

## Later stages (not committed)

- Stage 3: flying the ship, which has to be repaired first (not planned yet)
- Stage 4: fly through a generated system (plan in VISION.md). Its own scene, not yet connected to the crash site.
- Stage 5: richer planets, better atmospheres, cloud layers
- Stage 6: leaving the ship in space (exterior model, spacewalk with no gravity)
- Stage 7: connect the ground to space: land on one planet using chunked cube-sphere terrain (reuse code from sandboxNetwork). Learning goals: LOD, large-world precision (basic chunking is learned in Stage 1).
- Stage 8+: more gameplay systems, one at a time, each as its own finishable stage

## Definition of done for the whole project

A tagged release, a README with a short demo clip, and a line at the top saying "Complete: learning goals met." Then I archive the repo.
