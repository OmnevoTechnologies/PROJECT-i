# Physics core roadmap

Status key: **Done** (built, tests pass, owner confirmed) · **Built** (tests pass, awaiting owner's
check) · **Next** · **Planned**.

The game's step B3 (plugging in the core) waits until steps 2–4 pass and the owner says so.

## Steps

| # | Step | Status |
| --- | --- | --- |
| 1 | Project setup: folders, CMake, doctest, git, README, ROADMAP.md, CLAUDE.md | Done |
| 2 | RigidBody + thrust + gravity. Mass drops as propellant burns. Stable integrator. Test: a ship with no thrust falls at about 9.81 m/s² near the surface. | Built |
| 3 | Design stats: total mass, dry mass, thrust-to-weight, centre of mass, moment of inertia, delta-v per stage. First version of the ship JSON format. | Next |
| 4 | Validation: compare the sim with the exact rocket equation and with published figures for at least one well-documented real rocket (sources cited). Plain-language report. | Planned |
| 5 | Gimballed engine actuator with limits; torque from offset or tilted thrust. | Planned |
| 6 | PD controller with perfect sensors holding the ship vertical through a full burn. | Planned |
| 7 | Wind gust, and a side-by-side test: same gust, same seed, P-only against PD. | Planned |
| 8 | Realistic gyro model (resolution, noise, drift) and a simple estimator. Show the degradation against perfect sensors. | Planned |
| 9 | Flight plan with phases: vertical rise, gradual pitch-over, engine cutoff. | Planned |
| 10 | Telemetry bus and flight recorder, in a versioned file format. | Planned |
| 11 | Command-line launch tool: load a ship file, fly the plan, print a table. | Planned |

## Step 2 notes

- Result: a ship at rest 100 m above Earth's equatorial radius reaches 9.798 m/s after one second.
  That is Newton's inverse-square gravity (GM / r²) with the IERS figures in `constants.h`. The
  everyday 9.81 and the standard 9.80665 include where on Earth you stand; Earth's spin and
  flattened shape are not modelled.
- Integrator: fourth-order Runge-Kutta at 400 Hz. One full low orbit (2.2 million steps) drifts by
  less than a thousandth of a millimetre in radius.
- The body frame has +X out of the nose; the engine pushes along +X through the centre of mass.
- Deliberately simple until later steps: inertia stays constant during a burn (step 3), one
  fixed engine with no gimbal (step 5).
- The owner approved replacing ShipCore with the physics core (Dec 6).

## What carries over from ShipCore

`game/Source/ShipCore` is an earlier, simpler physics library. The physics core replaces it.

| ShipCore piece | Plan |
| --- | --- |
| Nozzle and engine equations (thrust and specific impulse from chamber, nozzle and propellant) | Carry over in a later step as the engine workbench layer that calculates the engine stats written into the ship file |
| Mass, centre of mass, inertia and delta-v calculations | Rewrite in step 3 against the new ship format, reusing the tested formulas |
| Material, propellant and planet figures | Verify and cite each one before reuse (they were written from memory) |
| Planar flight simulation and autopilot | Not carried over: replaced by the rigid body, flight computer and flight plan |

## Notes for step 4

Until air drag exists (see Later), a real rocket can only be checked on mass and delta-v figures,
not on its flight path.

## Later (do not build yet)

Atmosphere and drag · aero surfaces (flaps, fins, grid fins) · re-entry heating · structural stress ·
staging events · sensor blending · orbital mechanics with multiple bodies · orbital refuelling ·
engine reliability · flight computer presets (Stable / Responsive / Fuel-saver) · player-written
plan scripts · Starship-style boost-back and tower catch as a skill-ceiling challenge.

## Big picture to design for

- Baseline tech tier is Starship-class engineering (not the shape): an unmanned cargo carrier with
  real engine sizes and capacities. Players progress to Moon bases, research and more advanced ships.
- AI science agents (not weapons) will study player designs and flights. Their first job: given a
  ship and a mission, find controller gains and flight plans that minimise fuel use, deviation and
  stress. Scores come from this deterministic sim, so it must stay replayable and measurable.
- The game is the lab, players and agents generate candidates, reality is the judge.
- Multiplayer is a core long-term goal. Make no choice that blocks it.
