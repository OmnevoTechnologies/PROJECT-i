# PROJECT-i game roadmap

The game side of PROJECT-i. The physics core has its own roadmap in `physics-core`.
Rules for how the two fit together are in `CLAUDE.md`.

## Built so far

- Unreal Engine 5.8 project skeleton (`ProjectI.uproject`, game and editor targets, config).
- `ShipCore`: an earlier embedded physics library (materials, engines built from sub-components,
  ship mass and delta-v, a simple planar flight simulation, autopilot). 10 standalone tests pass.
- Unreal wrappers: ship design component, test-flight pawn, game mode, catalog helpers.
  **Never compiled in Unreal.**
- Research reference index (`Docs/References/`).

## Not yet done on the owner's machine

- Unreal Engine 5.8 installed (was blocked by the Epic launcher's greyed-out install button).
- Visual Studio 2022, Git, Git LFS, Claude Code on the laptop.
- First compile of this project.
- Project pushed to GitHub (blocked until the GitHub account is linked).

## Steps ahead

Work that does **not** need the physics core can proceed. Flight waits for the core.

### Can proceed before the core is validated

- **Hangar room**: one level with a build grid.
- **Part placement**: place structure, tanks, engines, payload bay, flight computer and gyro/IMU
  piece by piece.
- **Ship file output**: the designer writes the ship as the versioned JSON format defined by
  physics-core (waits on that format doc for the exact fields).
- **Input mapping**: player controls mapped to *commands* (not direct steering).
- **Stats panel and HUD layout**, driven by placeholder data until telemetry is available.

### Waits for the owner's go-ahead (core validation tests passing)

- **B3: plug in the physics core.** Replace the embedded ShipCore with physics-core.
- **Design stats in the Hangar**: mass, centre of mass, thrust-to-weight, delta-v per stage, from
  the core.
- **Test flight**: the pawn sends commands to the core's flight computer and shows the state that
  comes back.
- **Live stats panel and HUD** read the core's telemetry bus.

### Changes needed to existing code at B3

- `ProjectITestFlightPawn` currently sets throttle and pitch directly on the simulation. It must
  instead send commands to the flight computer, and read telemetry for its display.
- `ProjectIShipDesignComponent` currently converts to ShipCore's C++ types. It must instead produce
  the physics-core ship JSON, with new part types: flight computer (loop rate, axes, gains),
  gyro/IMU (noise, bias drift, range, sample rate, resolution) and engine gimbal stats (range,
  speed, delay).
- The engine workbench (injector, chamber, nozzle, pump) becomes a layer that calculates the thrust
  and specific impulse written into the ship file's engine parts.

## Later (do not build yet)

- Engine workbench UI: build an engine from sub-components and watch thrust and efficiency change.
- Save and share ship designs; feed designs and flights to Adom.
- Test flight with a "gust" button.
- Side-by-side replay of two designs, or two gain settings, through the same conditions.
- Mission Control screen with live telemetry graphs.
- Flight computer tuning UI: presets for beginners, gains for advanced players.
- Designer stats showing how engine placement and nose weight change how quickly a ship can turn.
- Moon base, Adom data pipeline, shared online world, warp and propulsion labs (see the design doc).

## Open questions

- **Name**: the latest plans say "Atlas" / "atlas-game"; this repository was renamed to PROJECT-i on
  Nov 11. Which is current?
- **Step numbering**: the plan refers to "B3". The earlier B steps are not recorded in this
  repository; the owner should supply the list so the numbering here matches.
- **ShipCore**: confirm it is replaced by physics-core rather than kept alongside it.
- **Where the code lives**: this copy is in a temporary cloud session and is not yet on GitHub.
