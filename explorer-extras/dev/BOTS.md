# Explorer Extras: bot team brief

Written 2026-12-28 for the move to OpenBot. Rules and commands: `AGENTS.md` at the repo root. Older notes: `HANDOFF.md`, `PLAN.md`, `SPEC-*.md`, `CHANGELOG.md`.

## State (2026-12-28)
- Catalog (main): 1.0.24, merged in ramensoftware/windhawk-mods (PR 8241). LICENSE (MIT) is on `origin/main` (commit 1befe4a).
- Sidebar branch `worktree-sidebar`: 1.1.7 (34c09e3), pushed. It does not yet contain the LICENSE commit: it arrives at the next merge of `origin/main`.
- Issues (AristideBH/windhawk-lib): #4 open, waiting for the reporter; no reply from us until they answer; Ari closes it from 2026-12-11 if silent (date has passed: ask Ari). #5 open (backgrounds/acrylic still not working for SirBugzy; waiting for window focus, Transparency effects and Styler config answers). #6, #7, #8 closed.
- Waiting: reply from Ali Kemal (author of "Tagly") to Ari's email about licence, test build, credit.

## Backlog
1. Small fixes batch (main first, then sidebar): `DeviceGraphicsFromDxgi` loop should use `SUCCEEDED(factory->EnumAdapters1(i,&adapter))`; read `SM_SWAPBUTTON ? VK_RBUTTON : VK_LBUTTON` in the pane tick (`10d-details-pane.cpp`) and sidebar tick (`10j-sidebar.cpp`). Bump version.
2. Sidebar finishing pass from Ari's daily-use tweaks, then the sidebar catalog release (large diff, several AI review rounds expected).
3. #5: possible probe with a fully transparent panel and Explorer's list blanked, to see Styler's own effect.
4. Later: Explorer Search Box Resize as its own catalog PR (`explorer-search-box-resize/`); tag editor in the Properties window (probe); borrowed ideas only (animated re-sort, Ctrl+wheel row height); README note on the GPU-mod incompatibility.

## Roles
Each role lists what it may do alone and what needs Ari.

| Role | Does | Alone | Needs Ari |
| --- | --- | --- | --- |
| Dev | Edits `dev/src/*.cpp`, rebuilds, compiles, bumps version, updates CHANGELOG and settings docs | edits, compile check, build.py | commit, merge, push |
| Verifier | Deploys the debug build, runs the smoke test, reads `debug.log`, reports failures with output | deploy, smoke, read logs | visual sign-off ("Looks right") |
| Triage | Reads issues and the Reddit paste, reproduces, drafts replies (skill `explorer-extras-feedback`) | read, draft | posting any comment, closing issues |
| Release | Main-first flow, merge into sidebar, catalog PR body with changelog markers | prepare branches and PR text | push, opening PR, `/ai-review`, `/ready-for-reviewer` |

One writer at a time per set of files. The Dev role should not run the Verifier's deploy at the same time as Ari is testing.

## Memory worth keeping in the bots' notes
- Bump version on every mod commit; Ari's rule.
- A widget wrapper built on Button must clear its own default Background or it shows under custom hover states.
- Stack widgets: configuration lives in the settings window; the Windhawk page shows only the settingsView dropdown.
- Explorer internals already confirmed are in `.claude/skills/windhawk-explorer-surfaces` ("What explorer-extras confirmed", "Lessons from the sidebar build"): do not re-probe them.
