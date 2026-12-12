# PROJECT-i — Gameverse Mission Control

One repository holding everything for PROJECT-i, a real-physics space game: Sol first, galaxy later.

| Folder | What it is | Start here |
| --- | --- | --- |
| `physics-core/` | The flight physics, as a standalone C++ library with no dependency on Unreal. A sealed box: a ship description and control inputs go in, the next moment of flight comes out. | `physics-core/README.md` |
| `game/` | The Unreal Engine 5.8 game: hangar, ship designer, stats, flight. Does no flight maths of its own. | `game/README.md` |
| `docs/` | Material shared by both: research references, and the game ideas inbox (`docs/game-ideas.md`). | `docs/references/README.md` |

**Setting up a new computer:** follow the step-by-step guide "PROJECT-i: getting set up" at
https://claude.ai/artifact/UAd1sHNtMcncFgueL2Xeoo (accounts, installs, building, opening the game,
and the working rules for two people).

Each of `physics-core/` and `game/` has its own `CLAUDE.md` (rules), `ROADMAP.md` (plan and status)
and `README.md` (how to build and check). `CLAUDE.md` at this level holds the rules common to both.

The contract between the two halves is the ship file format: `physics-core/docs/ship-format.md`.

## Suggested location on Windows

Clone to a short path with no spaces, for example `C:\Gameverse\PROJECT-i`. Unreal's build tools
can fail on long paths and are less reliable with spaces in folder names.
