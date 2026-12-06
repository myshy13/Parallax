#version 100

precision mediump float;

varying highp vec2 fragWorldXZ; // highp: mediump is too coarse at tens of metres
varying vec3 groundNormal;
varying highp vec4 fragLightPos; // highp: shadow depths need the precision
varying vec3 fragView; // surface -> camera, from the vertex shader

const float GAMMA = 2.2; // sRGB is about linear^(1/2.2); matches light.hpp
const int MAX_LIGHTS = 4; // must match Lighting.hpp and shader.fs

uniform vec4 colDiffuse;
uniform vec3 lightDir[MAX_LIGHTS];
uniform vec3 lightColour[MAX_LIGHTS];
uniform int lightCount;
uniform vec3 skyAmbient;     // light from the sky above, linear
uniform vec3 groundAmbient;  // sunlight bounced off the ground below, linear
uniform highp vec2 seedOffset; // highp: values up to ~100 are too coarse in mediump
uniform sampler2D shadowMap;      // depth from the sun, bound by Lighting::setShadow
uniform int shadowMapResolution;  // texels per side

uniform vec3 fogColour;  // linear; the sky's horizon colour
uniform float fogStart;  // metres from the camera (X and Z only)
uniform float fogEnd;

const vec3 dustDark  = vec3(0.4, 0.2, 0.094);
const vec3 dustLight = vec3(0.749, 0.431, 0.286);

const vec3 rockColour = vec3(0.26, 0.2, 0.17);

// ==== noise ==== //

const float noiseScale = 0.1; // noise units per metre
const int   octaves    = 4;

float hash(highp vec2 p) {
  return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453);
}

float valueNoise(highp vec2 p) {
  highp vec2 i = floor(p);
  highp vec2 f = fract(p);
  vec2 u = f * f * (3.0 - 2.0 * f); // smoothstep weight, avoids grid creases

  float a = hash(i);
  float b = hash(i + vec2(1.0, 0.0));
  float c = hash(i + vec2(0.0, 1.0));
  float d = hash(i + vec2(1.0, 1.0));

  return mix(mix(a, b, u.x), mix(c, d, u.x), u.y);
}

float fbm(highp vec2 p) {
  float sum       = 0.0;
  float amplitude = 0.5;

  for (int i = 0; i < octaves; i++) {
    sum       += amplitude * valueNoise(p);
    p         *= 2.0;
    amplitude *= 0.5;
  }

  return sum; // 0 to just under 1
}

// Weights for the 4 texels around a point t (0 to 1) past the second texel's
// centre, from a cubic B-spline: a smooth bell close to a Gaussian. They
// always add up to 1. Same as glsl330.
vec4 bsplineWeights(float t) {
  float t2 = t * t;
  float t3 = t2 * t;
  return vec4(1.0 - 3.0 * t + 3.0 * t2 - t3,
              4.0 - 6.0 * t2 + 3.0 * t3,
              1.0 + 3.0 * t + 3.0 * t2 - 3.0 * t3,
              t3) / 6.0;
}

// How much of the sun reaches this pixel: 1.0 lit, 0.0 shadowed. Same job as
// glsl330's. highp: depths differ by fractions of a texel, finer than mediump.
float shadowLit(vec3 n) {
  // No map yet (the first night, before the first shadow pass): lightVP is all
  // zeros, and dividing by w = 0 would make every value NaN.
  if (fragLightPos.w <= 0.0) return 1.0;

  // Light clip space (-1 to 1) to shadow map coordinates and depth (0 to 1).
  highp vec3 p = fragLightPos.xyz / fragLightPos.w;
  p            = p * 0.5 + 0.5;

  // Beyond the map or the sun camera's far plane there's no data: treat as lit.
  if (p.x < 0.0 || p.x > 1.0 || p.y < 0.0 || p.y > 1.0 || p.z > 1.0) return 1.0;

  // Slope-scaled bias in texels, as in glsl330: the map's depth range equals
  // its width, so one texel of depth is texelSize.x.
  float cosTheta       = clamp(dot(n, lightDir[0]), 0.05, 1.0);
  float tanTheta       = sqrt(1.0 - cosTheta * cosTheta) / cosTheta;
  highp vec2 texelSize = vec2(1.0 / float(shadowMapResolution));
  highp float bias     = texelSize.x * min(1.5 * tanTheta + 0.5, 5.0);

  highp vec2 texelPos = p.xy * float(shadowMapResolution) - 0.5;  // whole at centres
  highp vec2 base     = floor(texelPos);
  vec2 f              = texelPos - base;  // 0 to 1 between centres
  float lit           = 0.0;

  vec4 wx = bsplineWeights(f.x);
  vec4 wy = bsplineWeights(f.y);
  for (int x = 0; x < 4; x++) {
    for (int y = 0; y < 4; y++) {
      highp vec2 uv      = (base + vec2(float(x - 1), float(y - 1)) + 0.5) * texelSize;
      highp float stored = texture2D(shadowMap, uv).r;
      if (p.z - bias <= stored) lit += wx[x] * wy[y];
    }
  }

  // Fade out over the map's outer tenth, so shadows don't end in a hard line.
  // Depth too: at a low sun, ground away from the sun leaves through the far
  // plane before the sides.
  float edge = max(max(abs(p.x - 0.5), abs(p.y - 0.5)), abs(p.z - 0.5)) * 2.0;
  return mix(lit, 1.0, smoothstep(0.9, 1.0, edge));
}

void main() {
  vec3 n     = normalize(groundNormal);
  // up-facing surfaces see the sky, down-facing ones the ground, walls half each
  vec3 light = mix(groundAmbient, skyAmbient, n.y * 0.5 + 0.5);

  float lit = shadowLit(n);  // once, not per light

  // loop bound must be constant in ES 1.00, so skip unused lights instead
  for (int i = 0; i < MAX_LIGHTS; i++) {
    if (i >= lightCount) break;

    // the sun is light 0, and only it casts shadows
    float shade = (i == 0) ? lit : 1.0;
    light += max(dot(n, lightDir[i]), 0.0) * lightColour[i] * shade;
  }

  float slope      = 1.0 - n.y;
  float rockAmount = smoothstep(0.15, 0.3, slope);

  vec3 colour  = mix(dustDark, dustLight, fbm(fragWorldXZ * noiseScale + seedOffset));
  colour       = mix(colour, rockColour, rockAmount);

  // Lighting adds and multiplies light, which only works in linear values, so
  // the sRGB colours go linear here and back to sRGB once at the end.
  colour       = pow(colour, vec3(GAMMA));
  vec3 result  = colour * pow(colDiffuse.rgb, vec3(GAMMA)) * light;

  // Fog is mixed into the lit result, in linear light, so it isn't darkened by shadow.
  // Divided by fogEnd first: squaring a distance of ~200 in length() could pass
  // mediump's guaranteed range (16384); this keeps the values near 1.
  float fogDist   = length(fragView.xz / fogEnd);
  float fogFactor = smoothstep(fogStart / fogEnd, 1.0, fogDist);
  result          = mix(result, fogColour, fogFactor);

  gl_FragColor = vec4(pow(result, vec3(1.0 / GAMMA)), colDiffuse.a);
}
