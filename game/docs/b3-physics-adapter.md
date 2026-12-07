# B3: plug in the physics core (build brief)

What to build for step B3, written so any session can pick it up. Status and decisions are in
`../ROADMAP.md`. Rules are in `../CLAUDE.md` and `../../CLAUDE.md`.

## Goal

The game uses the physics core for motion, through one thin adapter that converts units and axes.
Proven by a test object that falls inside the hangar under the core's gravity. The old embedded
`Source/ShipCore` library is removed.

## Gate

B3 waited for the owner's word that the core's tests pass. Physics core steps 2 to 4 (and all
others to step 11) are Done. On Dec 7 the core was rebuilt on the owner's laptop from the current
code and its full test suite passed (Visual Studio 2026, Debug, 86 s). The owner said to start B3.

## How the core gets into the game

The core is **built on its own and linked into the game as a finished library**. It is not compiled
as Unreal game code. Reasons:

- **Maths settings.** Unreal 5.8 compiles game builds with `/fp:fast` and editor builds with
  `/fp:precise` (`UnrealBuildTool/Platform/Windows/VCToolChain.cs` in the 5.8 engine install). The
  core requires `/fp:strict` for repeatable flights (`physics-core/CMakeLists.txt`). Building it
  separately keeps its own settings, exactly as tested.
- **One copy of the code.** The game uses the core's own files from `../physics-core`. Nothing is
  copied into `game/`.
- **The core stays sealed.** B3 does not change anything inside `physics-core/`.

Details:

- A script, `game/Tools/BuildPhysicsCore.bat`, runs CMake on `../physics-core` with the same
  compiler Unreal uses (MSVC v143, 14.44; Visual Studio 2026's own newer compiler makes libraries
  Unreal's linker may refuse) and Unreal's runtime library setting (Release, `/MD`). It builds only
  the `physics_core` library, not the tests or launch tool, into `game/ThirdParty/PhysicsCore/`
  (ignored by git; rebuild with the script).
- The script must be run again whenever the physics core changes.
- The core's JSON reader reports bad files by throwing C++ exceptions. Unreal turns exceptions off
  by default, so the module that calls the core turns them on and catches them at the boundary.

## Pieces

| Piece | Where | What it does |
| --- | --- | --- |
| Build script | `game/Tools/BuildPhysicsCore.bat` | Builds the core library for Unreal, as above |
| `ProjectIPhysics` module | `game/Source/ProjectIPhysics/` | Its own Unreal module (systems stay modular). Links the library and holds the adapter |
| Adapter | `ProjectIPhysics` | The only place units and axes are converted (see below). No physics in it |
| Test drop actor | `ProjectIPhysics` | A cube that falls under the core's gravity; for B3 only |

## What the adapter converts

| | Physics core | Unreal |
| --- | --- | --- |
| Length | metres | centimetres |
| Angles | radians | degrees |
| Axes | right-handed | left-handed (X forward, Y right, Z up) |
| Origin | centre of the Earth | the hangar floor centre |

- Axes: Unreal's Y is flipped to the core's Y. Rotations are converted to match.
- Origin: the hangar floor centre is placed on the core's Earth surface at
  (0, 0, `kEarthEquatorialRadius`), from the core's `constants.h`, so "up" in the hangar is the
  core's +Z. The game does not repeat the radius figure; it reads the core's constant.
- Every conversion has an automated test that goes there and back and checks nothing changed.

## The test drop

- A 1 m cube released at rest 100 m above the hangar floor, beside the pad.
- The core is a plain falling body: Earth's gravity from the core's constants, no engine, no air
  (the core has no atmosphere yet).
- Steps the core at its fixed 400 Hz however fast the game draws frames. The game only decides how
  many fixed steps to run each frame; the core does the motion.
- On screen while it falls: time since release, height above the floor, falling speed. These come
  from the core's state through the adapter.
- Expected result: speed grows by about 9.8 m/s each second, as in physics core step 2 (9.798 m/s
  after one second near the surface). The cube lands after about 4.5 s; landing just stops it, as
  the core has no ground contact.

## Removing ShipCore

`Source/ShipCore` and the game classes that exist only to wrap it are deleted:
`ProjectITestFlightPawn`, `ProjectIShipDesignComponent`, `ProjectICatalogLibrary`,
`ProjectIShipTypes` and `ProjectIShipConvert`. B4 (designer) and B6 (flight) rebuild them on the
physics core. They stay in git history; ShipCore's engine equations are wanted later for the engine
workbench (see `../../physics-core/ROADMAP.md`).

## Stages (stop after each for the owner)

1. Build script: the core library builds for Unreal.
2. `ProjectIPhysics` module linked in: the game compiles and the editor opens.
3. Adapter with its conversion tests: tests pass.
4. Test drop in the hangar: the owner presses Play and watches the cube fall.
5. ShipCore and its wrapper classes removed: the game compiles, Play still works.

Commit after each confirmed stage and update `../ROADMAP.md`.

## Done when

1. The cube falls in the hangar, moved only by the physics core.
2. The on-screen speed matches the core's gravity.
3. ShipCore is gone and the game still compiles and plays.
4. The owner has seen it and confirmed.
