# PROJECT-i game (Unreal Engine 5.8)

This repository is the Unreal game. Flight physics lives in a separate standalone library, the
**physics core** (`physics-core`), built by another session. This file records the rules the game
side follows.

## Working with the owner

- The owner has no coding experience. Explain new ideas briefly and plainly.
- Work one step at a time: say what is being built and why, build it, then say exactly how to check
  it worked. Do not move on until the owner confirms.
- Push back on requests that will cause problems later.
- Accuracy matters more than speed. Never invent a real-world number: look it up, cite the source,
  and say so when a figure cannot be verified.

## Rules for the game's relationship to the physics core

1. **The game never does its own flight math.** It sends the core a ship description and control
   inputs, asks what happens in the next time step, and displays the state that comes back.
2. **Every ship flies through a flight computer inside the core**: sensors -> estimator ->
   controller -> actuators. Player input goes *into* that computer as a command. The game never
   steers a ship directly (no setting attitude, pitch or gimbal angle from game code).
3. **Flight input code stays thin.** Read the player's input, turn it into a command, send it to the
   core. No smoothing, limits or control logic on the game side; those belong to the core.
4. **The ship description is a versioned JSON contract** owned by physics-core. It includes flight
   computer, gyro/IMU and engine gimbal parts with stats (loop rate, controller gains, sensor noise,
   gimbal range and speed). Re-read the format doc in physics-core whenever it is updated, and build
   the ship designer's output to match it exactly.
5. **Displays read the telemetry bus.** The live stats panel, HUD and later the Mission Control
   screen take their numbers (pitch, turn rate, gimbal angle and so on) from the core's telemetry
   bus, not from private calls into the simulation.
6. **Plugging in the physics core (step B3) is gated.** Do not start it until the owner says the
   core's validation tests pass.

## Conventions

- Display name is `PROJECT-i`; the code name is `ProjectI` (Unreal does not allow a hyphen).
- The physics core works in SI units (metres, kilograms, seconds, newtons, radians). Unreal works in
  centimetres and degrees. Convert only at the boundary, and only for display.
- Do not commit copyrighted reference PDFs (see `.gitignore` and `Docs/References/README.md`).

## Current state of the code

- `Source/ShipCore/` is an earlier, simpler physics library embedded in this project. It is slated
  to be replaced by physics-core (pending the owner's confirmation). Do not extend it.
- `Source/ProjectI/` holds the Unreal wrappers. They were written before the rules above and have
  never been compiled in Unreal; see ROADMAP.md for what must change.
