# Git

- Branch names are `type/what-it-is` in kebab-case: `feature/landscape`, `bug/double-close`.
- A small change that fits in one commit (docs, a typo, a small fix, tuning a constant) may be committed straight on
  the default branch. Anything that takes more than one commit gets its own branch, made from the default branch, not
  from whatever branch is checked out. Fixing a GitHub issue follows the same rule; the commit or PR that fixes it
  closes it with `Fixes #N`.
- When a branch needs something that isn't its own feature (a prerequisite, found while working on it):
  - If nothing but this branch could use it, or it depends on code only this branch has, commit it on this branch, in
    its own commit.
  - If it stands on its own (e.g. an objects class that a cutscene branch needs for moving the ship), it gets its own change from the default branch (one commit straight on it, or its own
    branch and PR, by the rule above). Once it's on the default branch, merge the default branch into the feature
    branch (`git merge`, no rebase) and carry on.
  - Commit the feature branch's work in progress before switching, so none of it travels with the prerequisite.
- Merging a branch: always a merge commit (`git merge --no-ff`), never a fast-forward or a squash. The repo has a
  remote, so a branch ready to merge defaults to a GitHub PR (use the `/pr` skill); don't ask whether to use one.
  Every branch goes through a PR; only single commits on the default branch skip it. Merge with `gh pr merge --merge`, and only when the creator says so.
- The creator sets up the remote. Don't create one.
- When committing, omit the "Co-Authored-By: Claude" trailer unless the
  amount that you contributed is over ~50% of the code in that 1 commit.
- After making 3 or more commits in a session that haven't been pushed
  yet, ask the creator whether to push the current branch to its remote.
- Never use git worktrees (no EnterWorktree, no `isolation: "worktree"`). Edit in the main checkout, on the current
  branch, after checking `git status`. If a tool forces a worktree, stop and tell the creator instead.
- If told to commit while the commit contains a bug already known (found in review or by a failing test), question it
  before committing: name the bug and ask whether to fix it first or commit anyway. Don't commit it silently.
- Remind the creator of things before it is too late, for example, if they are in a branch and they made changes that shouldn't be in that branch. Or they made too many changes and forgot to commit.
  Unrelated work belongs on its own branch: remind them to move it there (cherry-pick it onto a new branch).
