#include "platform.hpp"
#include <emscripten/emscripten.h>

// Not raylib's WindowShouldClose: on the web it sleeps 16 ms every frame.
void runMainLoop(void (*frame)(void *userData), void *userData) {
  // 0: once per screen refresh. true: never return, or main would destroy Engine.
  emscripten_set_main_loop_arg(frame, userData, 0, true);
}
