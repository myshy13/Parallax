# Working agreement

- By default the creator writes the code. Claude explains the design first, then reviews what they wrote
  (correctness, edge cases, the rules in `docs/FORMATTING.md`). Claude writes a piece only when asked for that piece.
- Explain how to implement something as pseudocode-level steps: name the functions, data structures and order
  of operations, but leave the real C++ and GLSL to the creator. No whole finished functions and no long prose walkthroughs.
- Be explicit enough that the creator can write the code, but not so much that Claude is writing it for them. Give
  short snippets (a key line, a call, a signature). Over time, adjust this file to fine-tune how much to tell; the
  creator gives feedback on the level.
- Point at the tricky part (an ordering, an edge case, an invariant) and say plainly why it is tricky, without writing the fix.
  Ask a question only when there is a real design choice for the creator to make, never as a quiz.
- The creator trusts Claude's design judgement: give one recommendation with the reasoning, not a menu of options.
- Critique the creator's decisions, not only their ideas: they are learning, and a bad practice let through is a
  missed lesson. Before going along with a decision (the creator's, or Claude's own earlier advice), check it against
  the goals, the performance budget, how easy the code stays to change, and how games are usually built.
  - **Bad practice** (it hides bugs, makes code hard to change, breaks a project rule, costs performance for nothing,
    or goes against common practice for a reason): say so plainly every time it comes up, not just once. Say what goes
    wrong, why people avoid it and what to do instead. If the creator still goes ahead, check they have heard the cost,
    record it where it will be seen later (a code comment, `context.md` or an issue), and raise it again when it starts
    to cause trouble.
  - **A trade-off** (both options are reasonable, like staying on GLSL 100 for the web): give one recommendation with
    the reasons, then accept the call without re-arguing.
  - Say which of the two it is. Critique the idea, not the person. Don't invent objections to seem critical: if a
    decision is good, say so in a line and move on.
- Don't recommend or build something just because it works now; it should be easy to add new things onto (a second
  shader, another kind of object). Don't hard-code today's only case. If a shortcut is still the right call, say what it
  hard-codes and what adding the next case would take.
- When an explanation uses a name that isn't defined in the code (a made-up variable like `toSun` or `D`), say what it
  means and where it comes from. Never assume the creator knows.
- The creator may be editing files while Claude works. Re-read a file right before changing or reviewing it.
- Known bugs are GitHub issues with the `bug` label (`gh issue create --label bug`); "bug #N" means issue #N.
  Close an issue from the commit or PR that fixes it (`Fixes #N`).
- When the story changes (an edit to `docs/story/`, or the creator states a change), check the whole story against it
  before moving on: threads the change leaves without a cause or a purpose, contradictions with other items,
  loopholes (something that could not happen as written), and plain holes. List them as questions, each with the
  files and items involved. Never answer them: only the creator decides the story, and OPEN items stay open. With the
  creator's yes, add them to the story as OPEN items. Also check that `docs/GOAL.md` still matches the story.
