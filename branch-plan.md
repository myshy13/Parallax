# Crash-site plan

## Already done

1. game starts just before midday, rather than sunrise
2. the ship spawns 200-300 meters away from the player
3. collapsed parachute resting on the ground

## Next:

 4. Add a player inventory

     a. Add a new struct above the Player class: `enum ItemType { Tracker, Count}; struct Item { ItemType type; /* add new items later */ }`

     b. Add a new member to `Player`: array<optional<Item>, 3> inventory. (3 slots).

     c. Add a currently selected item integer `int selectedItem` in `Player`
     
     d. Add a selector for it (steal from sandboxNetwork) which sets the `selectedItem` member

 5. Draw the selected Item

    e. add a `vector<Model>` to `Player` to store the item models.

    f. make an `ITEM_SPECS` constexpr and a static assert for it

    g. write a for loop in the `Player` constructor which loads each model.

    h. each frame, submit the currently selected item's model to renderer if it exists

