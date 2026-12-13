#version 330 core

uniform float noiseSize;  // width of the texture in pixels, 1024

out vec4 finalColor;

const float noisePeriod = 64.0;  // noise cells across the texture

// ==== noise ==== //
float hash(vec2 p) {
  return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453);
}

float valueNoise(vec2 p, float period) {
  vec2 i = floor(p);
  vec2 f = fract(p);
  vec2 u = f * f * (3.0 - 2.0 * f); // smoothstep weight, avoids grid creases

  float a = hash(mod(i, period));
  float b = hash(mod(i + vec2(1.0, 0.0), period));
  float c = hash(mod(i + vec2(0.0, 1.0), period));
  float d = hash(mod(i + vec2(1.0, 1.0), period));

  return mix(mix(a, b, u.x), mix(c, d, u.x), u.y);
}

float fbm(vec2 p, int octaves) {
  float sum       = 0.0;
  float amplitude = 0.5;

  float period = noisePeriod;
  for (int i = 0; i < octaves; i++) {
    sum       += amplitude * valueNoise(p, period);
    p         *= 2.0;
    amplitude *= 0.5;
    period    *= 2.0;
  }

  return sum; // 0 to just under 1
}

void main() {
  vec2 pos = gl_FragCoord.xy / noiseSize * noisePeriod;

  finalColor = vec4(fbm(pos, 4), fbm(pos, 2), 0.0, 1.0);
}
