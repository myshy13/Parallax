# Class backlog

Changes to existing code to make when a class is added. Only what isn't obvious from the class itself.
Remove an entry once done, and a class's heading once it's empty.

## Physics objects (an entity class with physics, not written yet)

- Cutscenes must be able to move them (`CutsceneRunner`, `docs/GOAL.md` Stage 2). While a track drives an object, physics must not move it, and it goes back to physics when the cutscene ends. Skip puts it at the track's last position.
- Tracks name an object by id or handle, not by pointer: objects can be created and destroyed.
