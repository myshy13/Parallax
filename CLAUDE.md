# Project Steering Core

CRITICAL: Do not edit code without asking the creator first. This covers `src/`, shaders and build files. Running commands (builds, tests, the game) is fine.

Before writing any code, read and follow the project docs:

- Use `docs/GOAL.md` for the current stage, its finish line, build order, scope and performance budget.
- Use `docs/RENDERING.md` for units, web and native differences, renderer structure and what to do when it gets slow.
- Use `docs/BACKLOG.md` for changes to existing code that are due when a given class is added. Check it when adding a class.
- `docs/VISION.md` is the parking lot. Don't build from it, and put ideas that aren't needed for the current finish line there.

At the start of a session, read `context.md` (repo root) for where the last session stopped. If it doesn't exist,
create it from `docs/GOAL.md`, `git status` and `git log`, then carry on. Update it before the creator leaves.

See [README.md](README.md) for build/run commands.

Do not delete the build folders (even if you created them) unless they are temporary.

> **Note:** If the docs are outdated, tell the creator and update them before you do anything else.

## Rules

These files are part of this one. They load with it, and every rule in them applies:

- @docs/LEARNING.md: why the project exists and how much to teach.
- @docs/WORKING.md: who writes the code, how to explain, reviewing, bugs.
- @docs/GIT.md: branches, PRs, merging and commits.
- @docs/FORMATTING.md: code style and conventions.

> **Note:** Edit these files if they need to be updated.
