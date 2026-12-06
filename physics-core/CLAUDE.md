# Physics core — rules

Read the repository-level `../CLAUDE.md` first. This file holds the rules for the physics core.

## What this is

A standalone C++ library with **no dependency on Unreal**. It builds and runs its tests on its own
(CMake, doctest, git). It is a sealed box: the game sends a ship description and control inputs,
asks "what happens next time step?", and gets state back.

## Core rules

- **Units**: SI internally (metres, kilograms, seconds, newtons, radians). Degrees only for display.
- **Precision**: double precision everywhere. No global state.
- **Full 3D from the start** (orientation as a quaternion). Early tests may fly in a flat plane.
- **Fixed timestep**: physics advances in fixed steps, independent of frame rate. Default
  **400 Hz** (400 steps per second). This was changed from the original 120 Hz because flight
  computers run at 20, 100 or 400 Hz and each must tick on a whole number of physics steps.
- **Deterministic**: same inputs + same random seed = same flight, every time. Needed for
  multiplayer, replays and fair testing by AI agents. Guaranteed on the same build of the program;
  identical results across different computers is a design goal that must be tested on real
  machines before it is relied on. The build forbids fast-math and floating-point contraction.
- **Truth and belief are separate.** The controller never reads the true state. It only sees what
  sensors and the estimator report.
- **Actuators always have limits**: maximum angle, maximum movement speed, response delay. Never
  allow an unlimited actuator.
- **Torque is real.** Every force is applied at its actual point on the ship. Off-centre or tilted
  thrust makes torque (about T × sin(tilt) × distance from the centre of mass); spin changes by
  torque ÷ moment of inertia.
- **Never invent a real-world number.** Cite the source in the code or the test. ShipCore's
  material and propellant figures (in `game/Source/ShipCore`) were written from memory without
  sources: verify and cite each one before reusing it here.

## Architecture

Every ship flies like a real rocket. Each box is its own module:

```
FlightPlan -> Guidance -> Controller -> Actuators -> RigidBody + Forces
                              ^                            |
                       StateEstimator <- Sensors <- True state
                              |
                        Telemetry bus -> HUD, Mission Control, recorder
```

The player, an AI pilot or an autopilot is one more input to the flight computer. Nothing outside
the core steers a ship directly.

- **RigidBody**: true position, velocity, orientation, spin. Mass, centre of mass and moment of
  inertia computed from the ship's parts.
- **Forces**: thrust (direction from the gimbal), inverse-square gravity, wind gusts.
- **Sensors**: read truth imperfectly (resolution, noise, drifting bias, maximum range, sample
  rate). Start with a "perfect" mode.
- **StateEstimator**: starts simple (sum turn rate × dt); later blends several sensors.
- **FlightPlan**: target over time, in phases.
- **Controller**: PID per axis (pitch, yaw, roll; throttle later).
- **Actuators**: gimballed engines first.
- **Telemetry**: every subsystem publishes numbers on a bus at a fixed rate, in a simple packet
  format (header with stream ID and packet count, then data).

## The ship description

Versioned JSON, documented in `docs/ship-format.md`. A list of parts, each with type, position,
orientation, dry mass and type-specific stats. The flight computer's loop rate is a part stat
(default 100 Hz), and controller gains save with the ship.

## Layout

| Path | Contents |
| --- | --- |
| `include/physics_core/` | Public headers: everything the game is allowed to use |
| `src/` | Implementation |
| `tests/` | doctest tests, one file per module |
| `tools/` | Command-line launch tool (`physics_core_launch`) |
| `docs/` | File formats (ship, flight plan, recording), telemetry streams and validation reports |
| `examples/` | Example ship and flight plan files (made-up unless a source is cited) |
| `third_party/doctest/` | The test framework (single header, v2.4.11, MIT licence) |
| `third_party/nlohmann/` | JSON reader (single header, v3.11.3, MIT licence); never exposed in public headers |

## Build and test

```
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

Warnings are treated as errors. Every new module gets tests in the same change.
