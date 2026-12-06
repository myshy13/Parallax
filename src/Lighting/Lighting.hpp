#pragma once

#include "Lighting/light.hpp"
#include <optional>
#include <raylib.h>
#include <vector>

constexpr int MAX_LIGHTS         = 4;  // must stay in sync with shaders
constexpr Vector3 defaultAmbient = {0.3, 0.3, 0.3};

// a copy of the shader (only its id is used) and where its uniforms live
struct LitShader {
  Shader shader;

  // ==== locations ==== //
  int dirLoc{-1};
  int viewLoc{-1};

  // light and colours
  int colourLoc{-1};
  int countLoc{-1};

  // colours
  int skyAmbientLoc{-1};
  int groundAmbientLoc{-1};
  int fogColourLoc{-1};

  // fog
  int fogStartLoc{-1};
  int fogEndLoc{-1};

  // shadows
  int lightVPLoc{-1};
  int shadowMapLoc{-1};
  int shadowResLoc{-1};
};

class Lighting {
private:
  static constexpr int SHADOW_SLOT = 7;

  std::vector<Light> lights;
  // light from the sky above and bounced off the ground below, both linear
  Vector3 skyAmbient{defaultAmbient};
  Vector3 groundAmbient{defaultAmbient};
  int nextId{0};

  std::vector<LitShader> litShaders;

  Light *findLight(int id);

public:
  // toLight points from the surface towards the light; returns -1 if rejected
  int createLight(Vector3 toLight, Color colour);
  // a copy, because the lights vector can move when lights are added or removed
  std::optional<Light> getLight(int id) const;
  void setLight(int id, const Light &newLight);
  void removeLight(int id);
  void addShader(const Shader &shader);

  // ==== shadows ==== //
  // Binds the depth texture and sets lightVP; unbindShadow undoes the bind.
  void setShadow(const Matrix &lightVP, const Texture2D &depth);
  void unbindShadow();

  // ==== setters ==== //
  // The shaders blend the two by which way a surface faces; alpha is ignored.
  void setAmbient(Color sky, Color ground);
  void setFog(Color horizonColour, float fogStart, float fogEnd);

  void upload(Vector3 viewPos);
};
