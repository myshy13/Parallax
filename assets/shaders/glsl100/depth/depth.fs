#version 100

precision mediump float;

// The shadow map has no colour attachment; the GPU writes depth by itself.
// Skipping gl_FragColor is allowed, but some GLES drivers dislike it, so write
// a constant.
void main() { gl_FragColor = vec4(1.0); }
