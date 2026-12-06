#version 330 core

in vec2 fragTexCoord;
in vec3 fragNormal;
in vec3 fragView;
in vec4 fragLightPos;

const float GAMMA = 2.2; // sRGB is about linear^(1/2.2); matches light.hpp
const int MAX_LIGHTS = 4; // must match Lighting.hpp and ground.fs

// raylib fills these by name: the material's texture and the DrawModel tint
uniform sampler2D texture0;
uniform vec4 colDiffuse;
uniform vec3 lightDir[MAX_LIGHTS];
uniform vec3 lightColour[MAX_LIGHTS];
uniform int lightCount;
uniform vec3 skyAmbient;     // light from the sky above, linear
uniform vec3 groundAmbient;  // sunlight bounced off the ground below, linear
uniform sampler2D shadowMap;      // depth from the sun, bound by Lighting::setShadow
uniform int shadowMapResolution;  // texels per side

uniform vec3 fogColour;  // linear; the sky's horizon colour
uniform float fogStart;  // metres from the camera (X and Z only)
uniform float fogEnd;

out vec4 finalColor;

const float shininess = 48.0;
const float specStrength = 0.4;

// Weights for the 4 texels around a point t (0 to 1) past the second texel's
// centre, from a cubic B-spline: a smooth bell close to a Gaussian, as in The
// Witness's shadows. Unlike a box they change smoothly as t moves, so shadow
// edges don't step. They always add up to 1.
vec4 bsplineWeights(float t) {
  float t2 = t * t;
  float t3 = t2 * t;
  return vec4(1.0 - 3.0 * t + 3.0 * t2 - t3,
              4.0 - 6.0 * t2 + 3.0 * t3,
              1.0 + 3.0 * t + 3.0 * t2 - 3.0 * t3,
              t3) / 6.0;
}

// How much of the sun reaches this pixel: 1.0 lit, 0.0 shadowed, soft at the
// edges from a weighted 4x4 texel block. ground.fs and shader.fs must match.
float shadowLit(vec3 n) {
  // No map yet (the first night, before the first shadow pass): lightVP is all
  // zeros, and dividing by w = 0 would make every value NaN.
  if (fragLightPos.w <= 0.0) return 1.0;

  // Light clip space (-1 to 1) to shadow map coordinates and depth (0 to 1).
  vec3 p = fragLightPos.xyz / fragLightPos.w;
  p      = p * 0.5 + 0.5;

  // Beyond the map or the sun camera's far plane there's no data: treat as lit.
  if (p.x < 0.0 || p.x > 1.0 || p.y < 0.0 || p.y > 1.0 || p.z > 1.0) return 1.0;

  // Slope-scaled bias in texels: the flatter the sun hits a surface, the more
  // its depth changes across one texel (tan of the angle). The map's depth
  // range equals its width, so one texel of depth is texelSize.x; 1.5 covers
  // the neighbouring texels the filter reads, and the cap stops shadows
  // detaching at grazing angles.
  float cosTheta = clamp(dot(n, lightDir[0]), 0.05, 1.0);
  float tanTheta = sqrt(1.0 - cosTheta * cosTheta) / cosTheta;

  vec2 texelSize = vec2(1.0 / float(shadowMapResolution));
  float bias = texelSize.x * min(1.5 * tanTheta + 0.5, 5.0);

  vec2 texelPos = p.xy * float(shadowMapResolution) - 0.5;  // whole at centres
  vec2 base     = floor(texelPos);
  vec2 f        = texelPos - base;  // 0 to 1 between centres
  vec4 wx       = bsplineWeights(f.x);
  vec4 wy       = bsplineWeights(f.y);

  float lit = 0.0;
  for (int x = 0; x < 4; x++) {
    for (int y = 0; y < 4; y++) {
      vec2 uv      = (base + vec2(x - 1, y - 1) + 0.5) * texelSize;
      float stored = texture(shadowMap, uv).r;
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
  vec3 N = normalize(fragNormal);
  vec3 V = normalize(fragView);

  float lit = shadowLit(N);  // once, not per light

  // up-facing surfaces see the sky, down-facing ones the ground, walls half each
  vec3 diffuse = mix(groundAmbient, skyAmbient, N.y * 0.5 + 0.5);
  vec3 specular = vec3(0.0);

  for (int i = 0; i < MAX_LIGHTS; i++) {
    if (i >= lightCount) break;

    // the sun is light 0, and only it casts shadows
    float shade = (i == 0) ? lit : 1.0;
    float nDotL = max(dot(N, lightDir[i]), 0.0) * shade;
    diffuse += nDotL * lightColour[i];

    if (nDotL > 0.0) {
      vec3 H = normalize(lightDir[i] + V);
      // shade too, or a highlight would shine in a soft shadow edge
      specular += pow(max(dot(N, H), 0.0), shininess) * lightColour[i] * shade;
    }
  }

  vec4 albedo = texture(texture0, fragTexCoord);
  // Lighting adds and multiplies light, which only works in linear values, so
  // the sRGB colours go linear here and back to sRGB once at the end.
  // Specular is made from lightColour, which is already linear.
  vec3 colour = pow(albedo.rgb, vec3(GAMMA)) * pow(colDiffuse.rgb, vec3(GAMMA)) * diffuse + specular * specStrength;

  // Fog is mixed into the lit colour, in linear light, so it isn't darkened by shadow.
  float fogFactor = smoothstep(fogStart, fogEnd, length(fragView.xz));
  colour = mix(colour, fogColour, fogFactor);

  finalColor  = vec4(pow(colour, vec3(1.0 / GAMMA)), albedo.a * colDiffuse.a);
}
