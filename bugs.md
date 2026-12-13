# Bugs

## The player's body is still visible during cutscenes

Reported by the creator, 2026-12-09. `c5eb60a` ("Don't draw the player's body during a cutscene") was meant to fix the
body box filling the view at the end of the crash cutscene, but it can still be seen.

- The change is `if (!cutscenes.active()) player.draw();` in `Engine::frame`.
- Not investigated yet. Two reviews of PR #19 read the code and found nothing else submitting the player model.
- To check: that the running build includes `c5eb60a`; whether something else draws the player box (debug boxes, the
  shadow pass); and the frame the cutscene ends on.
