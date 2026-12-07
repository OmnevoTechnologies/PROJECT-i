# Game (Unreal Engine 5.8) — rules

Read the repository-level `../CLAUDE.md` first. This file holds the rules for the Unreal game.
Flight physics lives in the neighbouring folder `../physics-core`, built by another session.

## Rules

- **Game logic in C++.** Blueprints only for UI layout and level glue.
- **The game never does its own flight maths.** All mass, thrust, gravity and motion come from the
  physics core, through **one thin adapter** that converts units (the core uses metres and radians;
  Unreal uses centimetres and degrees). Convert only in that adapter.
- **Parts are data-driven**, using the ship JSON format documented in
  `../physics-core/docs/ship-format.md`. Re-read that page whenever it changes.
- **Keep systems modular**: hangar, designer, stats and flight are each their own module.
- **For any Unreal Editor work, give click-by-click steps and wait for the owner.**

## How the game uses the physics core

1. **Every ship flies through a flight computer inside the core**: sensors -> estimator ->
   controller -> actuators. Player input goes *into* that computer as a command. The game never
   steers a ship directly (no setting attitude, pitch or gimbal angle from game code).
2. **Flight input code stays thin.** Read the player's input, turn it into a command, send it to
   the core. No smoothing, limits or control logic on the game side.
3. **The ship file includes flight computer, gyro/IMU and engine gimbal parts** with stats (loop
   rate, gains, noise, gimbal range and speed). The designer must be able to place and save them.
4. **Displays read the telemetry bus.** The live stats panel, HUD and later the Mission Control
   screen take their numbers (pitch, turn rate, gimbal angle and so on) from the core's telemetry
   bus, not from private calls into the simulation.
5. **B3 is gated.** Do not start plugging in the physics core until the owner says the core's
   validation tests pass.

## Conventions

- Display name `PROJECT-i`; code name `ProjectI`. The step list's "ProjectAtlas" means this project.

## Driving the Unreal editor

The owner chose (Dec 7) to have Claude drive the editor for B2 through Unreal 5.8's experimental
Unreal MCP plugin. That only works from a session running on the owner's laptop, where the project
is at `C:\Gameverse\PROJECT-i`. The build brief is `docs/b2-hangar.md`. Save the level and
commit after each working stage, and show the owner a screenshot before calling a stage done.

## Current state of the code

- `Source/ShipCore/` is an earlier, simpler physics library embedded in this project. It is
  replaced by the physics core at B3. Do not extend it.
- `Source/ProjectI/` holds Unreal wrappers written before these rules. They compile in Unreal
  5.8.4; see `ROADMAP.md` for what must change. `ProjectIFirstPersonCharacter` and
  `ProjectIHangarGameMode` were added for B2.
