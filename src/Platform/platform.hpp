#pragma once

// Calls frame(userData) once per frame. Native returns when the window closes;
// the web never returns, so nothing after it runs there.
void runMainLoop(void (*frame)(void *userData), void *userData);
