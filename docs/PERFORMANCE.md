# Performance measurements

Read this when the fps drops, before picking an optimisation. It records what was measured, what is already done and what is left to try. The budget is in `GOAL.md`.

> **Note:** These numbers describe the game as it was on 2026-12-12 and 13. Measure again before acting on them: new features move the bottleneck.

## Where things stood (2026-12-13)

| Build | Result | How it was measured |
| --- | --- | --- |
| Native, M4 Mac | More than double the starting 60 fps, but VSync was on at the start and is off now, so part of that may be the cap going away | Creator, in the game |
| Web, M4 Mac, Firefox | 60 fps, the browser's cap; 100 uncapped | Creator, `layout.frame_rate` at 0 |
| Web, M4 Mac, headless Chromium at 800 x 600 | 60 fps (54 with the old loop); about 355 uncapped | Script timing each frame, Release, 2 runs |
| Web, Chromebook | Never below 30 fps, before and after the main loop change (`d594b01`) | Creator |

The frame was limited by the GPU, mostly by pixels. The CPU took 0.4 to 1.8 ms.

## Done

| Optimisation | Commit |
| --- | --- |
| Skip hidden cloud work in the sky shaders | `6a41e4c` |
| Frustum culling | `9e8174e` |
| Cloud noise baked into a texture | `92697c7` |
| Ground noise read from the same texture | `4fae245` |
| Shadow pass skips meshes outside the map (1 to 7 drawn of about 180 to 490) | `4282e6e` |
| Native shadow map 6144 to 4096 | `98afd82` |
| Web `RENDER_SCALE` 2.0 to 1.3 (58% fewer pixels) | `ea68c81` |
| Browser drives the web loop, no Asyncify (Release `.wasm` 0.78 MB to 0.56 MB) | `d594b01` |

## Left to try, best first

1. **Lower `RENDER_SCALE`.** One number in `renderer.hpp`. Going from 1.3 to 1.0 took 1.5 ms off looking level and 2.2 ms looking up before the noise was baked. With everything baked there was no clear gain on the M4, except maybe looking down (last two rows of the table). It is first because a weak GPU like the Chromebook's is the likeliest to gain, so measure there. Native is at 1.5 and has more to give than the 1.3 tested. Costs jagged edges.
2. **Smaller shadow map.** 4096 to 2048 gained about 0.3 ms looking level or up, and nothing looking down. Blockier shadows. The web build is already at 2048.
3. **Reuse the shadow map between frames.** Removing the whole pass saved 1.2 to 1.6 ms, so that was the ceiling before culling and the 4096 map. It is lower now. Shadows of moving things could lag, and the sun always moves.
4. **Draw the sky last, or near chunks first.** No gain on the M4, whose GPU already skips hidden pixels. Other GPUs, like the Chromebook's, may gain, so test there.
5. **Merge chunks into fewer draw calls.** Not measured. Only worth trying if the CPU becomes the limit.

Fewer shadow samples (16 to 1) and turning off high DPI gave nothing above the noise.

## Raw benchmark (2026-12-12)

Milliseconds per frame, native, lower is better: the median of 4 runs, with the lowest and highest in brackets. Each row changes one thing from the base, which had culling and the cheaper sky, a 6144 shadow map, per-pixel noise and `RENDER_SCALE` 1.3.

| Variant | Level | Up | Down |
| --- | --- | --- | --- |
| Base | 6.89 (6.61-7.14) | 7.95 (7.76-8.35) | 6.32 (6.04-6.67) |
| Sky shader before `6a41e4c` | 7.94 (7.58-9.32) | 9.01 (8.83-10.33) | 6.69 (5.78-8.04) |
| Baked ground noise | 6.40 (6.26-6.41) | 7.73 (7.68-8.03) | 5.48 (5.33-5.57) |
| Baked sky noise | 5.29 (5.14-5.69) | 3.87 (3.77-3.93) | 6.58 (5.73-8.58) |
| Both baked | 4.68 (4.55-5.24) | 4.35 (3.92-6.65) | 4.61 (4.03-7.12) |
| 1 shadow sample | 6.63 (6.47-10.27) | 7.87 (7.50-10.10) | 6.17 (5.62-11.49) |
| Shadow map 4096 | 6.42 (6.06-6.60) | 7.04 (6.65-7.34) | 5.80 (5.49-5.89) |
| Shadow map 2048 | 6.15 (6.06-6.74) | 6.76 (6.42-8.22) | 5.89 (5.58-6.98) |
| Shadow pass culled | 6.66 (6.62-6.75) | 7.27 (7.14-7.58) | 5.83 (5.72-6.02) |
| No shadow pass | 5.66 (4.27-5.70) | 6.40 (6.38-6.92) | 4.91 (4.41-6.15) |
| Sky drawn last | 6.92 (6.64-7.44) | 8.30 (8.03-8.55) | 6.14 (5.60-7.54) |
| Near chunks first | 6.87 (6.77-7.06) | 8.00 (7.94-14.30) | 6.38 (6.11-8.34) |
| `RENDER_SCALE` 1.0 | 5.41 (5.32-5.65) | 5.73 (5.46-6.03) | 5.50 (5.07-6.54) |
| `RENDER_SCALE` 1.5 | 8.44 (8.20-8.48) | 9.20 (8.90-9.43) | 7.69 (7.39-7.95) |
| No high DPI | 6.81 (6.69-7.23) | 7.71 (7.52-8.33) | 6.25 (5.98-6.36) |
| No frustum culling | 7.05 (6.83-9.41) | 7.96 (7.71-9.22) | 6.01 (5.79-6.66) |
| No sky | 4.79 (4.50-5.93) | 3.73 (3.08-5.09) | 7.16 (5.58-7.95) |
| No meshes | 5.67 (5.64-5.83) | 8.04 (7.90-8.53) | 3.74 (3.35-4.04) |
| Both baked, map 4096, shadow cull, sky last | 3.88 (3.81-4.67) | 3.79 (3.21-5.16) | 5.08 (4.22-6.93) |
| The same at `RENDER_SCALE` 1.0 | 4.37 (3.03-5.34) | 3.94 (2.80-5.07) | 3.41 (2.32-5.23) |

How far to trust it:

- Treat differences under about 0.5 ms as noise, more where the brackets are wide. Looking down was the noisiest.
- Savings don't add up: the fixes overlap.
- Compare rows with each other, not with fps in the game.
- The sun was stuck at least 44 degrees up (fixed in `a0a5378`), so low sun and night were never measured.
- The Chromebook was never benchmarked this way. Its GPU is far weaker, so the order there may differ.

## Measuring again

- **Native:** Release build, VSync off, no fps cap, fixed seed and camera (looking level, up and down). Skip the first 40 frames, then take the median of 120. Call `glFinish()` before reading the clock, or you only time the CPU. Run the variants in a shuffled order, several times each, so heat doesn't favour one.
- **Web:** browsers cap at the screen's refresh rate. To uncap, set `layout.frame_rate` to 0 in Firefox's `about:config` (-1 puts it back), or start Chromium with `--disable-frame-rate-limit --disable-gpu-vsync`.
- **Check the build type:** `grep CMAKE_BUILD_TYPE build-web/CMakeCache.txt` should say `Release`. If it's empty, raylib is built without optimisation.
- **The target device:** always finish with a run on the Chromebook. The M4 hides GPU costs.
- The benchmark was a throwaway copy of the game and is not in the repo.
