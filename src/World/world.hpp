#pragma once

#include "Camera/viewpoint.hpp"
#include "Objects/objects.hpp"
#include "Raylib/collision.hpp"
#include "Renderer/renderer.hpp"
#include "Terrain/terrain.hpp"
#include <cstdint>
#include <raylib.h>
#include <raymath.h>
#include <unordered_map>
#include <vector>

constexpr float DAY_RAMP_START =
    0.0f;  // sun height where light starts; keep >= 0
constexpr float DAY_RAMP_END = 0.25f;  // sun height of full daylight

constexpr float SKY_FACTOR_START = -.31f;
constexpr float SKY_FACTOR_END   = .1f;

constexpr float SUN_TINT_STRENGTH =
    0.06f;                               // how fast the sun reddens; 0.05-0.08
constexpr float AIRMASS_OFFSET = 0.03f;  // stops air mass blowing up at 0

constexpr float HORIZON_HAZE =
    0.45f;  // how far the horizon is paled toward white

constexpr float AMBIENT_DAY_CEIL    = 0.3f;
constexpr float AMBIENT_NIGHT_FLOOR = 0.15f;
// How much of the sun's light the dust bounces back up onto shaded surfaces.
constexpr float GROUND_BOUNCE = 0.5f;

// the sun's colour above the atmosphere; getSunColour() tints it by height
constexpr Color SUN_COLOUR = Color{252, 219, 182, 255};

constexpr float VIEW_RADIUS_M = 192.0f;  // chunks touching this get meshes
constexpr float CUTSCENE_VIEW_RADIUS_M = VIEW_RADIUS_M * 2;
// Meshes unload this far beyond the view radius, so the edge doesn't thrash.
constexpr float UNLOAD_MARGIN_M = 32.0f;

constexpr int MESH_BUILD_MAX = 2;  // chunk meshes built per frame

constexpr float FOG_END_MARGIN   = 12.f;
constexpr float FOG_START_MARGIN = 90.f;

class World {
public:
  World(Renderer &renderer);
  ~World();

  // getters
  float getGravity() const { return gravity; }
  float getDayPhase() const { return elapsed / dayLengthSecs; }
  float getDayLength() const { return dayLengthSecs; }

  // Everything the player can't walk through; built once, nothing here moves.
  const std::vector<OBB> &getColliders() const { return colliders; }

  void update(float dt, Vector3 playerPos, Vector3 cameraPos,
              float viewRadius);
  void draw();  // upload to renderer

  Vector3 getSunDirection() const;
  float getDayFactor() const;
  float getSkyFactor() const;
  Color getSunColour() const;

  int64_t getSeed() const { return seed; }

  Terrain &getTerrain() { return terrain; }
  const Terrain &getTerrain() const { return terrain; }

  Vector3 getShipPosition() const { return shipPose.position; }
  Viewpoint getShipPose() const { return shipPose; }

  void setPose(ObjectId id, const Viewpoint &pose);
  void resetPoses();

  void placeOnGround(ObjectId object, Vector2 groundPos, float yaw);

private:
  float dayFactor{};
  float skyFactor{};
  Vector3 sunDirection{};

  std::unordered_map<int64_t, Mesh> chunkMeshes;

  uint32_t seed{};
  float elapsed{0.f};
  float dayLengthSecs{-1.f};
  Color skyColour{BLACK};
  std::vector<OBB> colliders;

  Viewpoint shipPose{};

  Renderer &renderer;
  Objects objects;
  Lighting &lighting;
  Terrain terrain;
  Material groundMaterial;  // chunk meshes; shader belongs to Renderer

  Color dustColour{BLACK};

  float gravity = 9.8f;

  Mesh buildChunkMesh(const Chunk &);
  Viewpoint placeShipOnTerrain() const;
};
