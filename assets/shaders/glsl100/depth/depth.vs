#version 100

// Shadow pass: only depth is kept, so position is all it needs.

// raylib fills these by name
attribute vec3 vertexPosition;

uniform mat4 mvp;  // the sun camera's view-projection times the model matrix

void main() { gl_Position = mvp * vec4(vertexPosition, 1.0); }
