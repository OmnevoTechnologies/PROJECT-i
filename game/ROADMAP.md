# Game roadmap

The Unreal side of PROJECT-i. The physics core has its own roadmap in `../physics-core/ROADMAP.md`.
Rules are in `CLAUDE.md`.

Status key: **Done** (owner confirmed) · **Partly** · **Next** · **Planned** · **Gated** (waits for
the owner's go-ahead).

## Steps

| # | Step | Status |
| --- | --- | --- |
| B1 | Install check and empty project: confirm the Unreal Engine 5 version, Visual Studio (2026, or 2022 version 17.14 or later) with the C++ game workload, and git. A C++ project that compiles and opens. README, ROADMAP.md, CLAUDE.md. | Done (Dec 7) |
| B2 | The hangar: a tall high-bay building sized for a ~120 m rocket, blocked out with basic shapes, lighting, a build pad in the centre, and a first-person character to walk around inside it. | Done (Dec 6) |
| B3 | Plug in the physics core with the unit-converting adapter. Prove it with a test object falling under the core's gravity. | Done (Dec 7) |
| B4 | Ship designer v1: stack parts on the build pad (engines, tanks, payload bay, nose). Add, remove, reorder. Save and load in the shared ship format. | Done (Dec 7) |
| B5 | Live stats panel: mass, thrust-to-weight and delta-v from the core, updating during building. | Planned |
| B6 | Roll out and launch: open the hangar doors, move to a pad, throttle up, the physics core drives the flight, every flight recorded. | Planned |
| B7 | Visual pass: gritty "used future" materials, lighting, atmosphere. | Planned |

## B1 status

| Item | State |
| --- | --- |
| Project files (`ProjectI.uproject`, targets, config, modules) | Written. The step list calls the project "ProjectAtlas"; it was renamed PROJECT-i (`ProjectI` in code) on Nov 11. |
| README, ROADMAP.md, CLAUDE.md | Done |
| Unreal Engine 5.8 installed | Done: 5.8.4 (Dec 7). The AMD graphics driver had to be updated from 22.20 first; the old one crashed the editor on start. |
| Visual Studio 2026 (or 2022 17.14+) with the C++ game workload. Epic's setup page lists both as supported for 5.8 and recommends 2026; forum reports say 5.8 project generation can also need the "MSVC v143 (14.44)" build tools component. | Done: Visual Studio Community 2026 (18.12.1) with both C++ workloads, Windows 11 SDK 10.0.26100 and the MSVC v143 14.44 build tools (Dec 6) |
| Git and Git LFS | Done: git 2.56.1, git-lfs 3.8.1 (Dec 6) |
| Project compiles | Done (Dec 7): `Build.bat ProjectIEditor Win64 Development` succeeds on the owner's laptop, using the MSVC 14.44 toolchain and Windows SDK 10.0.26100. One fix was needed: struct member functions in ShipCore were not exported from its DLL. |
| Project opens in the editor | Done (Dec 7): the editor opens on the owner's laptop with the default open-world level. A Shader Model 6 notice appeared; the owner enabled SM6 in Project Settings and committed Unreal's version of `Config/DefaultEngine.ini` (his first push). |

B1 was finished on the owner's Windows laptop on Dec 7. The project lives at
`C:\Gameverse\PROJECT-i` there.

## B2 status

Brief: `docs/b2-hangar.md`.

| Item | State |
| --- | --- |
| First-person character (`ProjectIFirstPersonCharacter`) and `ProjectIHangarGameMode`, in C++ | Done: compiles, and the owner walked the hangar in Play (Dec 6): W A S D, mouse, Space and Shift all work. |
| Hangar game mode set as the project default | Done in `Config/DefaultEngine.ini` |
| Unreal MCP plugin enabled, so a Claude session on the laptop can drive the editor | Done (Dec 7): Unreal MCP and EditorToolset enabled, server starts on 127.0.0.1:8000, `game/.mcp.json` generated |
| A Claude session on the laptop connected to the editor | Done (Dec 6): a local session drives the editor through the server at 127.0.0.1:8000. The session was started in the repository root, so it calls the server directly over HTTP instead of loading `game/.mcp.json`; starting the session in `game/` loads the tools natively. |
| Stage 1: level, floor, walls, roof, door opening | Done (Dec 6), owner confirmed. `/Game/Maps/Hangar`, made from the Basic template (its floor removed; sun, sky, fog kept for stage 3). Pieces are in the Outliner folder Hangar/Shell. Added a 1 km ground slab outside, 10 cm below the hangar floor, so the player can walk out of the door. |
| Stage 2: build pad, stand-in rocket, player start | Done (Dec 6), owner confirmed. Orange pad (`MI_BuildPad`), grey-blue stand-in rocket `StandInRocket_RemoveAtB4` (`MI_StandInRocket`), both in Outliner folder Hangar/BuildPad. Player start at x = -30 m facing the pad. |
| Stage 3: lighting | Done (Dec 6), owner confirmed. Sun aimed in through the door (pitch -35, yaw 180). Nine ceiling point lights, 3 x 3 grid 30 m apart at 145 m, attenuation 160 m, 800 cd each (a game lighting choice balanced against the template's sun, not a real-world figure). Faint shadow artefacts on the rocket and one wall, left for B7. |
| Stage 4: startup and default maps, Play test | Done (Dec 6), owner confirmed. Hangar set as Editor Startup Map and Game Default Map. Owner pressed Play: starts on foot in the hangar, walked to the pad, looked up the rocket, walked out of the door. |

B2 is finished.

## B3 status

Brief: `docs/b3-physics-adapter.md`.

| Stage | State |
| --- | --- |
| Gate | Met (Dec 7): the physics core was rebuilt from current code on the owner's laptop and all its tests passed; the owner said to start B3. |
| 1. Build script `Tools/BuildPhysicsCore.bat` | Done (Dec 7), owner ran it: builds `physics_core.lib` with MSVC 14.44 (the compiler Unreal uses), `/fp:strict`, Release `/MD`, into `ThirdParty/PhysicsCore/Win64/` (ignored by git). Re-run whenever the physics core changes. |
| 2. `ProjectIPhysics` module linked in | Done (Dec 7), owner confirmed: the game compiles, the editor opens, and the log shows "Physics core 0.1.0 linked (physics rate 400 Hz)". Exceptions are on in this module only. |
| 3. Adapter and conversion tests | Done (Dec 7), owner confirmed: `ProjectIPhysicsAdapter` converts cm/m, degrees/radians, the Y-axis flip (handedness), the hangar origin on the core's Earth surface, and rotations. Five automation tests (`ProjectI.Physics.Adapter.*`) pass; a deliberately broken rotation made the rotation test fail. Run them in the editor: Tools > Session Frontend > Automation. |
| 4. Test drop in the hangar | Done (Dec 7), owner watched it in Play. `AProjectIPhysicsTestDrop` (`PhysicsCoreTestDrop_B3` in Hangar/Tests, 100 m up, 15 m beside the pad) is moved only by the core at 400 Hz fixed steps. Measured: lands after 4.520 s at 44.29 m/s; expected from the core's gravity at the floor (9.798 m/s²) 4.518 s and 44.27 m/s, the difference being the last 1/400 s step. Shows time, height and speed on screen. Remove at B4 or later with the stand-in rocket. |
| 5. Remove ShipCore and its wrapper classes | Done (Dec 7), owner confirmed Play still works. Removed `Source/ShipCore`, `Tests/ShipCoreTests`, the test flight pawn, ship design component, catalog helpers, ship types and the unused old `ProjectIGameMode` (it only spawned the test flight pawn). Last version in commit `3371d69`. Game compiles; adapter tests pass. |

B3 is finished.

## B4 status

Brief: `docs/b4-ship-designer.md`.

| Stage | State |
| --- | --- |
| Plan | Agreed (Dec 7). Owner chose made-up test parts for the catalogue (the core's example ship parts, labelled made-up; real cited parts later) and a console in the hangar opened with E. |
| 1. Catalogue and ship conversion | Done (Dec 7), owner confirmed all 11 tests pass in the editor. `Data/parts-catalogue.json` holds 8 made-up test parts (written as a ship file, so the core checks every number; each part labelled `made_up`). New module `ProjectIDesigner`: the catalogue, the design (one straight stack, bottom first; point parts mount at the centre of the part below), conversion to and from the core ship and its file text. Adapter gained the upright-ship conversion. Tests: `ProjectI.Designer.*` (5, including rebuilding the core example ship exactly) and `ProjectI.Physics.Adapter.UprightShip`. |
| 2. Ship on the pad | Done (Dec 7), owner checked it in Play. `AProjectIShipOnPad` (`ShipOnPad` in Hangar/BuildPad, on the pad top at z = 50 cm) draws the design as basic shapes sized from each part (cylinders; cone for the nose; 50 cm box for a point part, so the gyro sits hidden inside the flight computer), coloured by type (display choice). Until the player builds one it shows the core example ship (36.5 m) built from the catalogue. Stand-in rocket removed. Tests: `ProjectI.Designer.ShipOnPad.*` (2); 13 tests pass. |
| 3. Designer console and panel | Done (Dec 7), owner built ships in Play. `AProjectIDesignerConsole` (`DesignerConsole` in Hangar/Designer, 4 m right of the walk to the pad): within 4 m and looking at it shows "E: Ship designer"; E opens the Slate panel `SProjectIDesignerPanel` (mouse pointer, player stops); E, Esc or Close closes it. Panel: catalogue buttons add a part on top; part list top first with stage -/+, Up, Down, X; Remove all; height and part count; the core's checks (green, or orange with its reasons). Every change redraws the ship on the pad. Changes last only until Play stops (saving is stage 4). No automated tests for the panel itself; the design model under it is tested. |
| 4. Save and load | Done (Dec 7), owner saved a ship, restarted the editor and loaded it back. Panel: Name box and Save; Saved ships list with Load. `FProjectIShipLibrary` writes `Saved/Ships/<name>.ship.json` (not in git) through the core's `shipToJson`, only if `validateShip` accepts the ship; loads through `loadShipFromJson`, showing the core's reasons if refused. Unsafe file-name characters become `_`; saving onto an existing name asks for a second click. E types a letter while the name box has focus. Tests: `ProjectI.Designer.ShipLibrary.*` (3); 16 tests pass. |

B4 is finished. Next: B5, the live stats panel.

## How the physics-core plan changes these steps

- **B4** adds flight computer and gyro/IMU parts, and gimbal stats on engines, because the ship
  format now includes them. The format is at version 3: flight computer gains (physics core step 6) and gyro settings
  (step 8) are both in.
- **B5** reads design stats from the core (`computeShipStats`). Live values come from the
  telemetry bus, which now exists: `flight.telemetry().latestValue(...)`, with the streams listed
  in `../physics-core/docs/telemetry.md`.
- **B6** sends player input to the core's flight computer as commands, through the core's
  `Flight` class (`physics_core/flight.h`): `setCommand` with a throttle and a target orientation. The flight HUD reads the
  telemetry bus. Recording uses the core's flight recorder.

### Code removed at B3, to rebuild on the physics core

- The test flight pawn (rebuilt at B6: it must send commands to the flight computer and read
  telemetry for its display) and the ship design component (rebuilt at B4 as the `ProjectIDesigner`
  module, done) were removed with ShipCore. Last version: commit `3371d69`.
- The engine workbench idea (injector, chamber, nozzle, pump) becomes a layer that calculates the
  thrust and specific impulse written into the ship file's engine parts.

## Working with more than one person (Dec 12)

The owner's brother is being set up on a second computer in another state, using the guide
linked from the top-level `README.md`. Rules while two people work:

- `git pull` before starting, `git push` when done.
- **One person per Unreal level or asset at a time.** `.umap` and `.uasset` files cannot be
  merged; agree who has which before opening it.
- Each person uses their own GitHub, Epic and Claude accounts.
- Git LFS file locking (which would enforce the level rule automatically) is not switched on.
  It changes how every contributor's checkout behaves, so it waits for the owner's go-ahead.

## Console (owner's requirement, Dec 8)

The game must ship on console. Work stays on PC for now, with these consequences:

- **Gamepad controls** are added alongside keyboard and mouse. The first-person character has
  keyboard and mouse only so far; gamepad mappings are to be added once the owner has a controller
  to tune them with.
- **B4 (ship designer) and B5 (stats panel) are designed for a controller from the start.**
  Retrofitting controller support onto a mouse-only builder is the expensive mistake to avoid.
- Console builds themselves need approval from each console maker and their development kits.
  That is a business step for later, not a coding one.

## After B7 (decided by the owner on Dec 8; not yet broken into steps)

Details and the owner's wording are in idea 3 of `../docs/game-ideas.md`.

1. **Factory joined to the tall hangar.** Bigger, longer and flatter than the hangar. The player
   builds and runs it. Components are fabricated there, held in inventory storage, then stacked in
   the hangar.
2. **Components take time and resources**, but the game starts in the year 2050, so technology
   that exists by then is available from the start. Advanced technology is researched.
3. **The Moon site** comes after Earth. No atmosphere: everything is enclosed.
4. **Mars** later: open-air (unroofed) sites. People wear a light pressure suit with an
   oxygen-from-CO2 unit built in. The owner chose this over a mask alone, to stay true to real
   science.

## Later (do not build yet)

- Test flight with a "gust" button.
- Side-by-side replay of two designs, or two gain settings, through the same conditions.
- Mission Control screen with live telemetry graphs.
- Flight computer tuning UI: presets for beginners, gains for advanced players.
- Designer stats showing how engine placement and nose weight change how quickly a ship can turn.
- Engine workbench UI: build an engine from sub-components.
- Save and share ship designs; feed designs and flights to Adom.
- Moon base, shared online world, warp and propulsion labs (see the design doc).
- Ideas the owner has asked to keep, not yet scheduled: `../docs/game-ideas.md`.
- An AI assistant the player talks to (Adom for humans; each faction can have its own), stores,
  and a knowledge base of the universe (owner, Dec 24): idea 11 of `../docs/game-ideas.md`. The
  owner placed it **last in the step order for now**. Depends on a map, items and places that do
  not exist yet.
- Look and feel reference (owner, Dec 12): idea 7 of `../docs/game-ideas.md` describes a grounded,
  worn, panel-over-machinery look. The owner decided it is the look of **one faction**, not the
  whole game. Reference only; nothing is copied.
- Ground machines (owner, Dec 12): the game will have them, fully simulated like the ships. That
  is physics-core work first (see its roadmap). Kinds, roles and timing not decided.
- Factions (owner, Dec 12): none named yet; there will be hundreds. Faction looks therefore have
  to be data (style family plus colours and markings), not hand-made one by one.
- First contact (owner, Dec 12): not in the game for now.
- Build sites beyond the tall hangar (owner's direction, Dec 8): the B2 hangar is the current-Earth
  stack hangar only. Factories, inventory storage, open-air build arenas, and different sites on
  the Moon and Mars are described in idea 3 of `../docs/game-ideas.md`.
