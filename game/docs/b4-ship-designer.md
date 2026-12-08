# B4: ship designer v1 (build brief)

What to build for step B4, written so any session can pick it up. Status and decisions are in
`../ROADMAP.md`. Rules are in `../CLAUDE.md` and `../../CLAUDE.md`.

**Status: done (Dec 7). All four stages confirmed by the owner; see `../ROADMAP.md`.**

## Goal

In the hangar, the player stacks parts on the build pad (engines, tanks, payload bay, nose, flight
computer, gyro), adds, removes and reorders them, and saves and loads the design as a ship file in
the physics core's format (`../../physics-core/docs/ship-format.md`, version 3).

Not in B4: design stats such as mass and delta-v (B5), flying (B6), tuning flight computer gains
(on the Later list), side boosters (later).

## Decisions

### Where part numbers come from (owner chose A, Dec 7)

The rules forbid inventing real-world figures. Two options:

- **A. Made-up test parts for now (recommended).** The catalogue starts with the parts of the
  physics core's example ship (`two-stage-test-ship.json`): round made-up numbers, already
  checked to fly in the core's tests. Every part is labelled "test part, made-up figures" in the
  game. Real parts with cited sources replace them later; the catalogue is a data file, so that
  needs no code change.
- **B. Real parts now.** Research and cite real engines and tanks (thrust, specific impulse,
  masses) before building the designer. More accurate sooner, but slower, and some figures may not
  be verifiable.

### How the player opens the designer (owner chose B, Dec 7)

- A. Press Tab anywhere in the hangar. Not chosen.
- **B. Walk to a console in the hangar and press E (chosen).** A designer console stands on the
  hangar floor near the player start, facing the pad. Within a few metres of it, looking at it, a
  prompt shows "E: Ship designer". E opens the panel with the mouse pointer; E or Esc closes it,
  and the player walks on.

### Fixed for v1

- **One straight stack.** Parts sit one on top of the next, in list order, bottom first. The game
  works out each part's position from the lengths of the parts below it (layout, not physics).
- **Stages.** Each part carries a stage number (1 fires first). The player can change it; a new
  part takes the stage of the part below it.
- **Flight computer and gyro** are parts the player places like any other, with the settings from
  the catalogue. Changing their gains comes later (Later list: flight computer tuning UI).
- **Saved ships** go in `game/Saved/Ships/` as `<name>.ship.json` (each player's own; not in git).
  Saving and loading go through the core: `shipToJson`, `loadShipFromJson`, `validateShip`. If the
  core refuses a ship, its plain-language reasons are shown.
- **The stand-in rocket is removed.** The designed ship stands on the pad instead. The B3 test cube
  stays until the owner says it can go.

## How the game shows a ship

- Ship frame: +X out of the nose. Standing on the pad, the nose points up, so the ship's +X is
  Unreal's +Z. This conversion is added to the adapter (`ProjectIPhysicsAdapter`) with tests, like
  every other conversion.
- Each part is drawn as a simple shape sized from its `length_m` and `radius_m`: cylinders for
  tanks, payload bays and engines, a cone for the nose, a small box for a point part (gyro).
  Colour by type. No art: that is B7.

## Pieces

| Piece | Where | What it does |
| --- | --- | --- |
| Parts catalogue | `game/Data/parts-catalogue.json` | The parts the player can pick, in ship-format fields plus a display name and a "made-up" flag |
| `ProjectIDesigner` module | `game/Source/ProjectIDesigner/` | The designer, its own module (systems stay modular). Uses `ProjectIPhysics` for the core |
| Design model | `ProjectIDesigner` | The part list: add, remove, move up/down, set stage, stack positions, save, load |
| Ship on the pad | `ProjectIDesigner` | An actor on the build pad that draws the current design |
| Designer console | `ProjectIDesigner` | A console on the hangar floor; E opens the panel when the player is close and looking at it |
| Designer panel | `ProjectIDesigner` | The on-screen panel: catalogue, part list with buttons, ship name, save, load, messages |

The panel is laid out in C++ for v1, so it can be built and reviewed without editor work. A styled
version can replace it at B7.

## Stages (stop after each for the owner)

1. **Catalogue and ship conversion.** The catalogue file, the design model, conversion to and from
   the core's ship, the ship-to-Unreal axis conversion in the adapter. Automated tests: the core's
   example ship loads, converts and saves back unchanged; a ship built from the catalogue passes
   the core's checks; stacking puts each part right on top of the one below.
2. **Ship on the pad.** The design is drawn on the build pad; the stand-in rocket is removed. Owner
   checks a built-in test design in Play.
3. **Designer console and panel.** Walk to the console, E opens the panel, E or Esc closes it; add, remove, reorder, change stage; the ship on the pad
   updates as you go. Owner builds a ship in Play.
4. **Save and load.** Name a ship, save it, load it back; bad files show the core's reasons. Owner
   saves, quits, reopens and loads.

Commit after each confirmed stage and update `../ROADMAP.md`.

## Done when

1. The owner builds a ship in the hangar from the catalogue, including a flight computer and gyro.
2. Add, remove and reorder work, and the ship on the pad follows.
3. The ship saves as a ship file the physics core accepts, and loads back the same.
4. The owner has seen it and confirmed.
