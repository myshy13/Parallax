#include "platform.hpp"
#include <raylib.h>

void runMainLoop(void (*frame)(void *userData), void *userData) {
  while (!WindowShouldClose()) frame(userData);
}
