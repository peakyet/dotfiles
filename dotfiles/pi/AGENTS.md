# Pi agents on this machine

Desktop notifications go through Mako on this machine. Tell the person when
you need them and when the work is done, with the helper next to the mako
config: it sets the app-name and summary that the mako config matches, so the
card chimes, and an input request stays on screen until clicked.

- **Blocked on the person** (a question, a choice, a permission or an
  approval that ends your turn waiting for them) — before you end your turn:
  `~/.config/mako/agent-notify needs-input "<one line: what you need>"`
- **Task finished** (the work they asked for is done):
  `~/.config/mako/agent-notify finished "<one line: what was done>"`

Send one notification at each of those moments, none for routine progress.
