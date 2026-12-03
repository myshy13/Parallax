#include "Engine/engine.hpp"
#include <cstdlib>
#include <ctime>
#include <raylib.h>

int main() {
  srand(time(NULL));
  unsigned int flags = FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT;
#ifdef __APPLE__
  flags |= FLAG_WINDOW_HIGHDPI;
#endif
  Engine engine({
      1280,
      720,
      "Parallax",
      0,
      1.0f / 60,
  });

  engine.run();
}
