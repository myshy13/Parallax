# Formatting guide

- Limit comments to one line.
- Preferably OOP.
- Section banners: `// ==== name ==== //`.
- Align runs of consecutive `=` assignments (clang-format `AlignConsecutiveAssignments`).
- Include project headers from `src/`: `#include "Engine/engine.hpp"`. A header in the same directory as the file is
  included by bare name: `#include "heightPoints.hpp"`.
- Include what you use: if a file uses something, include its header there, in both the `.cpp` and the `.hpp`.
  Never rely on another file having included it.
- 1 raylib unit = 1 metre.
- Keep `#ifdef` out of rendering and game code. raylib already hides the platform; see `docs/RENDERING.md`.
- Every shader exists in both `assets/shaders/glsl330/` and `assets/shaders/glsl100/`, loaded through `GLSL_VERSION`.
  The creator writes the `glsl330` shader; Claude ports it to `glsl100`. The two may differ in quality (octaves, layers,
  taps) so native can look better and the web/Chromebook build stays cheap, but they must do the same job and share
  uniform names. Default settings may differ between native and Chromebook too.
- `constexpr` constants over `#define`; no `static` functions in headers
  (`inline` or `constexpr` instead).
- When a value is repeated, move it to a new `constexpr` variable.
- Australian spelling in the creator's own names (`groundColour`, `normalise`); library and GLSL names stay as they are
  (`Color`, `colDiffuse`). Point out American spellings in the creator's names during review.
- Don't delete an explanatory comment to satisfy "one line" — shorten it.
- Don't use `auto`: write the type, so the reader doesn't have to work it out. Point out `auto` in review.
- Formatting wise, the creator is always correct
