# Crash-site plan

Everything here is built on `feature/crash-site`; the PR comes at the end.

## Already done

1. game starts just before midday, rather than sunrise
2. the ship spawns 200-300 meters away from the player
3. collapsed parachute resting on the ground

## Before the inventory

1. Put the player on the ground at spawn: `getHeightAt`, then `resolveCollisions()`, in `Player`'s constructor.
2. Wake up inside the crash cutscene (Stage 2 has one cutscene): after the blackout, hold on black, then fade in at the
   player's eyes. The last key is the player's viewpoint, so taking control doesn't jump.

## Next: the inventory

There is always a selected slot, and it holds whatever is in it (an empty slot = empty hands).

**Slot numbering:** in code a slot is the inventory index, 0 to 2 (`selectedSlot`, `inventory[i]`). The player sees
1 to 3. Anything shown on screen, debug overlay included, uses 1 to 3: add 1 only where the number is drawn.

### 1. Add a player inventory

a. Done: `src/Items/items.hpp` with `ItemType`, `Item` and `ITEM_NAMES`.

b. Done: `Inventory` (`std::array<std::optional<Item>, INVENTORY_SLOTS>`) on `Player`, `INVENTORY_SLOTS` = 3.

c. Done: `int selectedSlot{0}`, so slot 1 is selected on waking.

d. Done: the crash cutscene hands the tracker over at `BLACKOUT_TIME` (`ItemHandout`, `Player::giveItem`), not the
   constructor.

e. `input_kbm.cpp` already matches: keys 1 to 9 give 0 to 8 (`key - KEY_ONE`). Key 0 means nothing.

f. In `Player::update`, read `input.getHotbarSlot()` and set `selectedSlot` if it is 0 to `INVENTORY_SLOTS - 1`.
   Ignore anything else: keys 4 to 9 still send a number. Cutscenes skip `Player::update`, so they block switching.

g. Gamepad: add `UpHotbarSlot` and `DownHotbarSlot` to `Action` (LB/RB, from sandboxNetwork, without the repeat
   cooldown). `input_kbm.cpp` needs a `KEY_NULL` row for each. Wrap over `INVENTORY_SLOTS` positions, and add that
   before the `%`, or stepping down from 0 goes negative.

h. Done: `getHeldItem()` returns `inventory[selectedSlot]` (empty if the slot is).

i. Debug overlay rows: the selected slot and each slot's item, numbered 1 to 3.

**Check (debug overlay):** keys 1 to 3 select slots 1 to 3; 0 and 4 to 9 change nothing; LB/RB wrap 3 → 1 and 1 → 3.

### 2. Draw the held item

a. Make a placeholder tracker, `assets/models/tracker.glb` (a small box with a screen is enough; metres, origin at the grip).

b. Add a `constexpr` `ITEM_SPECS`, one row per `ItemType`: path, scale and hand offset. Add a `static_assert` on its size,
   like `SPECS` in `objects.cpp`. Scale is one `float`: `shader.vs` gets normals wrong when the axes differ.

c. Move the model loading and unloading in `objects.cpp` into two shared functions, and use them in both places. Loading
   sets every material's shader; unloading frees the textures, which `UnloadModel` doesn't, and skips raylib's default one.

d. Add `std::array<Model, ItemType::Count>` (cast to `size_t`) to `Player`, indexed by `ItemType`. Load it in a loop in
   the constructor and unload it in the destructor.

e. In `Player::draw`, if `getHeldItem()` has an item, build its pose from `getViewpoint()`:

- position = eye position + the hand offset rotated by the view rotation (+X right, +Y up, -Z forward)
- rotation = the view rotation
- matrix = `poseMatrix(scale, pose)`, then submit every mesh with its own material, like `Objects::draw`

   Tricky: the offset must be rotated *before* the eye position is added, or the item swings around the world origin.

f. Tune the offset in play. Start near `{0.25, -0.2, -0.6}`: the body box reaches 0.4 m from the eyes and casts shadows,
   so anything closer is always in shade.

**Check:** the tracker stays still on screen while looking up, down and around; it vanishes on 0 and in cutscenes; it
goes dark at night. Holding it through a wall is fine for now.

## After that: the tracker and the buried ship (GOAL.md Stage 2, step 9)

Outline only; add detail when the inventory is done.

### 3. The tracker leads to the ship

a. `World` gets a getter for the wreck's position. `Player` already has a `const World &`.

b. While held, the tracker shows the direction to the ship, measured on X/Z only and relative to where the player faces.

c. Decide in play how it shows that. Suggested first version: a needle on the model that turns, as it needs no HUD or text.

**Check:** with several seeds, following only the tracker reaches the ship.

### 4. The buried ship

a. Sink the wreck deeper (`SHIP_SINK_DEPTH` in `world.cpp`). The colliders use the same matrix, so they follow.

b. Keep enough showing above the dust to recognise it from close by, on slopes too.

**Check:** with several seeds, it looks buried, not floating or gone, and the player can't walk through what shows.

### 5. Finish

a. Web build and Chromebook: 30 fps at 720p with the tracker held.

b. Play from the start: crash, wake, select the tracker, find the ship. That is Stage 2's finish line.

c. PR for `feature/crash-site`, when the creator says so.

## Not in this plan

Picking up and dropping items, stacking, a hotbar on screen, swapping animations, the tracker model on the belt.
