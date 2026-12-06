#include "Lighting.hpp"
#include "Lighting/light.hpp"
#include "World/world.hpp"
#include <algorithm>
#include <raylib.h>
#include <raymath.h>
#include <rlgl.h>

// a direction shorter than this can't be normalised
constexpr float MIN_DIR_LENGTH = 1e-6f;

// ==== shaders ==== //
void Lighting::addShader(const Shader &shader) {
  int dirLoc           = GetShaderLocation(shader, "lightDir[0]");
  int colourLoc        = GetShaderLocation(shader, "lightColour[0]");
  int countLoc         = GetShaderLocation(shader, "lightCount");
  int skyAmbientLoc    = GetShaderLocation(shader, "skyAmbient");
  int groundAmbientLoc = GetShaderLocation(shader, "groundAmbient");
  int viewLoc          = GetShaderLocation(shader, "viewPos");
  int lightVPLoc       = GetShaderLocation(shader, "lightVP");
  int shadowMapLoc     = GetShaderLocation(shader, "shadowMap");
  int shadowResLoc     = GetShaderLocation(shader, "shadowMapResolution");
  int fogColourLoc     = GetShaderLocation(shader, "fogColour");
  int fogStartLoc      = GetShaderLocation(shader, "fogStart");
  int fogEndLoc        = GetShaderLocation(shader, "fogEnd");

  litShaders.emplace_back(shader, dirLoc, viewLoc, colourLoc, countLoc,
                          skyAmbientLoc, groundAmbientLoc, fogColourLoc,
                          fogStartLoc, fogEndLoc, lightVPLoc, shadowMapLoc,
                          shadowResLoc);
}

// ==== ambient ==== //
void Lighting::setAmbient(Color sky, Color ground) {
  skyAmbient    = colourToLinear(sky);
  groundAmbient = colourToLinear(ground);
}

// ==== lights ==== //
Light *Lighting::findLight(int id) {
  for (auto &l : lights)
    if (l.id == id) return &l;
  return nullptr;
}

// alpha is ignored
int Lighting::createLight(Vector3 toLight, Color colour) {
  if (lights.size() >= MAX_LIGHTS) return -1;
  if (Vector3Length(toLight) < MIN_DIR_LENGTH) {
    TraceLog(LOG_WARNING, "Lighting: light direction has zero length");
    return -1;
  }
  int id      = nextId++;
  Light light = {id, Vector3Normalize(toLight), colour};

  lights.push_back(light);

  return light.id;
}

std::optional<Light> Lighting::getLight(int id) const {
  auto it = std::find_if(lights.begin(), lights.end(),
                         [&](const Light &l) { return l.id == id; });
  if (it == lights.end()) return std::nullopt;
  return *it;
}

// newLight.id is ignored; the light keeps the id it was found by
void Lighting::setLight(int id, const Light &newLight) {
  Light *light = findLight(id);
  if (light == nullptr) return;
  if (Vector3Length(newLight.dir) < MIN_DIR_LENGTH) {
    TraceLog(LOG_WARNING, "Lighting: light direction has zero length");
    return;
  }
  *light     = newLight;
  light->id  = id;                            // ensure the id isn't broken
  light->dir = Vector3Normalize(light->dir);  // shader expects a unit vector
}

void Lighting::removeLight(int id) {
  std::erase_if(lights, [&](const Light &l) { return id == l.id; });
}

// ==== upload ==== //
void Lighting::upload(Vector3 viewPos) {
  Vector3 directions[MAX_LIGHTS] = {};
  Vector3 colours[MAX_LIGHTS]    = {};
  int lightCount                 = static_cast<int>(lights.size());

  // createLight caps the count at MAX_LIGHTS, so this stays inside the arrays
  for (int i = 0; i < lightCount; i++) {
    colours[i]    = colourToLinear(lights[i].colour);
    directions[i] = lights[i].dir;
  }

  for (const LitShader &litShader : litShaders) {
    SetShaderValue(litShader.shader, litShader.countLoc, &lightCount,
                   SHADER_UNIFORM_INT);
    SetShaderValueV(litShader.shader, litShader.colourLoc, colours,
                    SHADER_UNIFORM_VEC3, MAX_LIGHTS);
    SetShaderValueV(litShader.shader, litShader.dirLoc, directions,
                    SHADER_UNIFORM_VEC3, MAX_LIGHTS);
    SetShaderValue(litShader.shader, litShader.skyAmbientLoc, &skyAmbient,
                   SHADER_UNIFORM_VEC3);
    SetShaderValue(litShader.shader, litShader.groundAmbientLoc, &groundAmbient,
                   SHADER_UNIFORM_VEC3);
    SetShaderValue(litShader.shader, litShader.viewLoc, &viewPos,
                   SHADER_UNIFORM_VEC3);
  }
}

void Lighting::setFog(Color horizonColour, float fogStart, float fogEnd) {
  Vector3 horizonLinear = colourToLinear(horizonColour);

  for (const LitShader &litShader : litShaders) {
    SetShaderValue(litShader.shader, litShader.fogStartLoc, &fogStart,
                   SHADER_UNIFORM_FLOAT);
    SetShaderValue(litShader.shader, litShader.fogColourLoc, &horizonLinear,
                   SHADER_UNIFORM_VEC3);
    SetShaderValue(litShader.shader, litShader.fogEndLoc, &fogEnd,
                   SHADER_UNIFORM_FLOAT);
  }
}

void Lighting::setShadow(const Matrix &lightVP, const Texture2D &depth) {
  int res        = depth.width;
  const int slot = SHADOW_SLOT;

  // The sampler reads a texture slot, so bind the depth texture to ours first.
  // Slots are shared by every shader, so once is enough. Back to slot 0 after,
  // or raylib's next texture bind lands on ours.
  rlActiveTextureSlot(slot);
  rlEnableTexture(depth.id);
  rlActiveTextureSlot(0);

  for (const LitShader &litShader : litShaders) {
    SetShaderValueMatrix(litShader.shader, litShader.lightVPLoc, lightVP);
    SetShaderValue(litShader.shader, litShader.shadowResLoc, &res,
                   SHADER_UNIFORM_INT);

    SetShaderValue(litShader.shader, litShader.shadowMapLoc, &slot,
                   SHADER_UNIFORM_INT);
  }
}

// Call after the main pass, so the next shadow pass doesn't render into a
// texture that is still bound for reading.
void Lighting::unbindShadow() {
  rlActiveTextureSlot(SHADOW_SLOT);
  rlDisableTexture();
  rlActiveTextureSlot(0);
}
