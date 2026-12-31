#include "player.hpp"

#include "Assets/Models.hpp"
#include "Assets/assets.hpp"
#include "Camera/viewpoint.hpp"
#include "Input/input.hpp"
#include "Input/inputState.hpp"
#include "Items/items.hpp"
#include "Objects/objects.hpp"
#include "Raylib/collision.hpp"
#include "Renderer/renderer.hpp"
#include "Terrain/terrain.hpp"
#include "World/world.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <raylib.h>
#include <raymath.h>

constexpr const char *NEEDLE_MODEL_PATH = "assets/models/needle.glb";
// tracker's origin to just above its screen's centre, before the item's scale
constexpr Vector3 SCREEN_OFFSET = {0.0f, 0.0157f, -0.06f};
// needle size relative to the tracker's, so it still fits the screen when turned
constexpr float NEEDLE_SCALE = 2.0f / 3.0f;

Player::Player(Renderer &renderer, Assets &assets, Input &input,
               const World &world)
    : playerTextureHandle(assets.loadAsset("assets/textures/player.png")),
      renderer(renderer),
      input(input),
      world(world),
      terrain(world.getTerrain()) {
  Mesh playerMesh = GenMeshCube(
      1.0f, 1.0f, 1.0f);  // 1.0f because scale gets applied through transform
  playerModel = LoadModelFromMesh(playerMesh);

  SetMaterialTexture(&playerModel.materials[0], MATERIAL_MAP_ALBEDO,
                     assets.getTexture(playerTextureHandle));
  playerModel.materials[0].shader = renderer.getShader();

  transform.translation.y =
      terrain.getHeightAt(transform.translation.x, transform.translation.z);
  grounded = resolveCollisions();

  for (std::size_t i = 0; i < static_cast<std::size_t>(ItemType::Count); i++) {
    itemModels[i] =
        loadModelWithShader(ITEM_SPECS[i].modelPath, renderer.getShader());
  }

  needleModel = loadModelWithShader(NEEDLE_MODEL_PATH, renderer.getShader());
}

// Frees player owned items only; the shader and texture belong to Renderer and
// Assets.
Player::~Player() {
  UnloadModel(playerModel);

  unloadModelAndTextures(needleModel);
  for (std::size_t i = 0; i < static_cast<std::size_t>(ItemType::Count); i++) {
    unloadModelAndTextures(itemModels[i]);
  }
}

Vector3 Player::getBodyCentre() const {
  return Vector3Add(transform.translation, {0.0f, transform.scale.y / 2, 0.0f});
}

OBB Player::getBodyOBB() const {
  Transform body{getBodyCentre(), QuaternionIdentity(), transform.scale};
  OBB obb = GetOBBFromTransform(body, Vector3One());

  // Shrunk a hair so resting on a surface isn't counted as overlapping it.
  obb.halfExtents = Vector3SubtractValue(obb.halfExtents, COLLISION_SKIN);
  return obb;
}

bool Player::applyContact(Vector3 normal, float depth) {
  const float minFloorNormalY = std::cos(MAX_WALKABLE_SLOPE);
  float push                  = depth + CONTACT_SLOP;
  if (normal.y >= minFloorNormalY) {
    // Floor: push straight up, so a slope can't be crept down.
    transform.translation.y += push / normal.y;
    vel.y = std::max(vel.y, 0.0f);
    return vel.y <= 0.0f;
  } else if (normal.y <= -minFloorNormalY) {
    // Ceiling: push out along the normal, so it never pushes further down than
    // the overlap. On the ground, walking into it stops like a wall; in the
    // air, the player slides along it.
    transform.translation =
        Vector3Add(transform.translation, Vector3Scale(normal, push));
    // Zero for a flat ceiling, which leaves the velocity alone.
    Vector3 stopAlong =
        grounded ? Vector3Normalize({normal.x, 0.0f, normal.z}) : normal;
    float into = Vector3DotProduct(vel, stopAlong);
    if (into < 0.0f) vel = Vector3Subtract(vel, Vector3Scale(stopAlong, into));
    if (grounded) vel.y = std::min(vel.y, 0.0f);
  } else {
    // Wall: push sideways only, so a leaning wall can't be climbed. The
    // velocity into the wall is dropped and the rest slides along it.
    Vector3 sideways = {normal.x, 0.0f, normal.z};
    float length     = Vector3Length(sideways);
    Vector3 side     = Vector3Scale(sideways, 1.0f / length);

    transform.translation =
        Vector3Add(transform.translation, Vector3Scale(side, push / length));
    float into = Vector3DotProduct(vel, side);
    if (into < 0.0f) vel = Vector3Subtract(vel, Vector3Scale(side, into));
  }
  return false;
}

// ==== collision response ==== //
bool Player::resolveCollisions() {
  bool onFloor = false;

  for (int pass = 0; pass < MAX_RESOLVE_PASSES; pass++) {
    bool anyHit = false;

    for (const OBB &collider : world.getColliders()) {
      Contact contact = GetContactOBB(getBodyOBB(), collider);
      if (!contact.hit) continue;
      anyHit = true;

      if (applyContact(contact.normal, contact.depth)) onFloor = true;
    }

    // Highest ground under the centre and corners, in world X/Z: the box never yaws.
    Vector3 feet            = getPosition();
    const float hx          = transform.scale.x / 2;
    const float hz          = transform.scale.z / 2;
    const Vector2 offsets[] = {
        {0, 0}, {-hx, -hz}, {hx, -hz}, {-hx, hz}, {hx, hz}};
    float groundY    = -INFINITY;
    Vector2 groundAt = {0, 0};
    for (Vector2 o : offsets) {
      float h = terrain.getHeightAt(feet.x + o.x, feet.z + o.y);
      if (h > groundY) {
        groundY  = h;
        groundAt = o;
      }
    }

    if (feet.y < groundY) {
      Vector3 n = terrain.getNormalAt(feet.x + groundAt.x, feet.z + groundAt.y);
      float depth = (groundY - feet.y) * n.y;
      anyHit      = true;
      onFloor |= applyContact(n, depth);
    }

    if (!anyHit) break;
  }
  return onFloor;
}

void Player::draw() {
  Matrix scale =
      MatrixScale(transform.scale.x, transform.scale.y, transform.scale.z);
  Matrix rotation        = QuaternionToMatrix(transform.rotation);
  Vector3 centre         = getBodyCentre();
  Matrix translation     = MatrixTranslate(centre.x, centre.y, centre.z);
  Matrix transformMatrix = scale * rotation * translation;
  // No shadow: looking down swings the held item inside the body box.
  renderer.submit(DrawCommand{&playerModel.meshes[0], &playerModel.materials[0],
                              transformMatrix, false});

  Viewpoint eyes = getViewpoint();

  // ==== inventory ==== //
  std::optional<Item> held = getHeldItem();
  if (held.has_value()) {
    const ItemSpec &spec = itemSpec(held->type);
    const Model &model   = itemModels[static_cast<std::size_t>(held->type)];

    Vector3 itemPosition = eyes.position + Vector3RotateByQuaternion(
                                               spec.handOffset, eyes.rotation);

    Matrix mat = poseMatrix({spec.scale, spec.scale, spec.scale},
                            Viewpoint{itemPosition, eyes.rotation});
    // No shadow either, or it would float on the ground without a body.
    for (int i = 0; i < model.meshCount; i++) {
      renderer.submit(DrawCommand{&model.meshes[i],
                                  &model.materials[model.meshMaterial[i]], mat,
                                  false});
    }

    // ==== tracker needle ==== //
    if (held->type == ItemType::Tracker) {
      // Spin on the screen first, then tilt with the tracker.
      Quaternion needleRotation = QuaternionMultiply(
          eyes.rotation,
          QuaternionFromAxisAngle({0.0f, 1.0f, 0.0f}, getShipAngle()));
      Vector3 needlePosition =
          eyes.position +
          Vector3RotateByQuaternion(
              spec.handOffset + SCREEN_OFFSET * spec.scale, eyes.rotation);

      float needleScale = spec.scale * NEEDLE_SCALE;
      Matrix needleMat  = poseMatrix({needleScale, needleScale, needleScale},
                                     Viewpoint{needlePosition, needleRotation});
      for (int i = 0; i < needleModel.meshCount; i++) {
        renderer.submit(DrawCommand{
            &needleModel.meshes[i],
            &needleModel.materials[needleModel.meshMaterial[i]], needleMat,
            false});
      }
    }
  }
}

Viewpoint Player::getViewpoint() const {
  // Pitch applies first, then yaw; the other order makes the camera roll.
  Quaternion viewRotation = QuaternionMultiply(
      transform.rotation, QuaternionFromAxisAngle({1.0f, 0.0f, 0.0f}, pitch));

  Vector3 head = Vector3Add(transform.translation,
                            {0.0f, transform.scale.y - EYE_DROP, 0.0f});

  return Viewpoint{head, viewRotation};
}

void Player::update(float dt, float gravity, bool handleInput) {
  // No dt here: a mouse delta is already the movement for this frame.
  Vector2 look = input.getLook();
  if (!handleInput) look = {0, 0};
  yaw -= look.x * LOOK_SENSITIVITY;
  pitch = Clamp(pitch - look.y * LOOK_SENSITIVITY, -MAX_PITCH, MAX_PITCH);

  // The body only yaws, so the cube doesn't tilt when looking up.
  transform.rotation = QuaternionFromAxisAngle({0.0f, 1.0f, 0.0f}, yaw);

  Vector3 lookForward = Vector3RotateByQuaternion(FORWARD, transform.rotation);

  Vector3 moveForward = lookForward;
  moveForward.y       = 0.0f;
  moveForward         = Vector3Normalize(moveForward);

  Vector3 right =
      Vector3RotateByQuaternion({1.0f, 0.0f, 0.0f}, transform.rotation);
  Vector3 moveRight = right;

  moveRight.y = 0.0f;
  moveRight   = Vector3Normalize(moveRight);

  Vector2 move = input.getMove();
  if (!handleInput) move = {0, 0};

  Vector3 moveDir = {0, 0, 0};
  moveDir         = Vector3Add(moveDir, Vector3Scale(moveForward, move.y));
  moveDir         = Vector3Add(moveDir, Vector3Scale(moveRight, move.x));

  if (Vector3Length(moveDir) > 1.0f) {
    moveDir = Vector3Normalize(moveDir);
  }

  if (grounded && input.down(Action::Jump) && handleInput) {
    vel.y += JUMP_SPEED;
    grounded = false;
  }

  // Push and damp in one exact step, so top speed doesn't depend on frame rate.
  const float dampBase = 0.7f;  // per 1/60 s
  const float damping  = powf(dampBase, dt * 60.0f);
  vel.x = vel.x * damping + moveDir.x * TOP_SPEED * (1.0f - damping);
  vel.z = vel.z * damping + moveDir.z * TOP_SPEED * (1.0f - damping);

  // ==== move, then push out ==== //
  bool wasGrounded = grounded;  // after the jump above, so a jump isn't snapped

  // y uses this frame's starting vel.y, so vel.y is updated after the move.
  Vector3 step          = {vel.x * dt, vel.y * dt - 0.5f * gravity * dt * dt,
                           vel.z * dt};
  transform.translation = Vector3Add(transform.translation, step);
  vel.y -= gravity * dt;
  vel.y    = std::max(vel.y, -TERMINAL_VELOCITY);
  grounded = resolveCollisions();

  // Walking downhill leaves the ground a little below; look for it and drop on.
  if (wasGrounded && !grounded && vel.y <= 0.0f) {
    Vector3 savedPos = transform.translation;
    Vector3 savedVel = vel;
    transform.translation.y -= GROUND_SNAP;
    grounded = resolveCollisions();
    if (!grounded) {
      transform.translation = savedPos;
      vel                   = savedVel;
    }
  }

  // ==== hotbar ==== //
  const std::optional<int> requestedSlot = input.getHotbarSlot();
  if (handleInput && requestedSlot.has_value() && requestedSlot >= 0 &&
      requestedSlot < INVENTORY_SLOTS) {
    selectedSlot = *requestedSlot;
  }
  if (handleInput && input.pressed(Action::NextHotbarSlot)) {
    selectedSlot = (selectedSlot + 1) % INVENTORY_SLOTS;
  }
  if (handleInput && input.pressed(Action::PreviousHotbarSlot)) {
    // + INVENTORY_SLOTS first: in C++, -1 % 3 is -1, not 2
    selectedSlot = (selectedSlot - 1 + INVENTORY_SLOTS) % INVENTORY_SLOTS;
  }
}

bool Player::giveItem(Item item) {
  for (std::optional<Item> &slot : inventory) {
    if (slot.has_value()) continue;
    slot = item;
    return true;
  }
  return false;
}

float Player::getShipAngle() const {
  Vector3 toShip  = world.getShipPosition() - transform.translation;
  toShip.y        = 0.0f;
  Vector3 forward = Vector3RotateByQuaternion(FORWARD, transform.rotation);
  return atan2f(forward.z * toShip.x - forward.x * toShip.z,
                forward.x * toShip.x + forward.z * toShip.z);
}
