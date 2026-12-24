# PROJECT-i — rules common to every session

Two workstreams share this repository: `physics-core/` and `game/`. Read this file, then the
`CLAUDE.md` and `ROADMAP.md` in the folder you are working in.

## Working with the owner

- The owner has no coding experience. Explain new ideas briefly and plainly.
- Windows laptop (Lenovo Legion, AMD graphics), 10–20 hours a week.
- Work one step at a time. For each step: say what is being built and why, build it, then say
  exactly how to check it worked. Do not move on until the owner confirms.
- For any Unreal Editor work, give click-by-click steps and wait.
- Push back on requests that will cause problems later.
- No rush. Accuracy and doing it right matter more than speed.

## Names

- The project is **PROJECT-i** (capital PROJECT, hyphen, lowercase i). Older notes say "Atlas" or
  "ProjectAtlas"; those mean this project.
- In code, where a hyphen is not allowed, use `ProjectI`.
- The AI core is **Adom**; the company is **Omnevo**.
- Adom is also the assistant players talk to inside the game (owner, Dec 24), by push-to-talk.
  Adom is the human factions' assistant; other factions can have their own, with other names.
- The game's story starts in the year **2050** (owner, Dec 8). Technology that exists by then is
  available from the start; more advanced technology is researched in play.

## Platforms

- **Console is a required target** (owner, Dec 8): "I want to make it for console no matter what."
  Development is on PC first; nothing may be built in a way that only works with a mouse and
  keyboard.
- Every control gets a gamepad mapping as well as keyboard and mouse. Screens (the ship designer
  especially) must be usable with a controller and readable from a sofa.
- The physics core has no platform dependencies and must stay that way.

## Rules that span both halves

- **The game never does its own flight maths.** All mass, thrust, gravity and motion come from the
  physics core.
- **The ship file format is the contract.** It is defined in `physics-core/docs/ship-format.md`.
  The physics core owns it; the game reads and writes it. Change the doc and the version number
  together, and tell the other session.
- **Never invent a real-world number.** Look figures up, cite the source in the code or test, and
  say so plainly when a figure cannot be verified.
- **Do not commit copyrighted reference PDFs** (see `docs/references/README.md`).
- Update the relevant `ROADMAP.md` whenever a step is finished or the plan changes.
