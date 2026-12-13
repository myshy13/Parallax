#pragma once

// Calls frame(userData) every frame; native returns on close, the web never does.
void runMainLoop(void (*frame)(void *userData), void *userData);
