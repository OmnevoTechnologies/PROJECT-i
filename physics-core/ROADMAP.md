# Physics core roadmap

Status key: **Done** (built, tests pass, owner confirmed) · **Built** (tests pass, awaiting owner's
check) · **Next** · **Planned**.

The game's step B3 (plugging in the core) waits until steps 2–4 pass and the owner says so.

## Steps

| # | Step | Status |
| --- | --- | --- |
| 1 | Project setup: folders, CMake, doctest, git, README, ROADMAP.md, CLAUDE.md | Done |
| 2 | RigidBody + thrust + gravity. Mass drops as propellant burns. Stable integrator. Test: a ship with no thrust falls at about 9.81 m/s² near the surface. | Done |
| 3 | Design stats: total mass, dry mass, thrust-to-weight, centre of mass, moment of inertia, delta-v per stage. First version of the ship JSON format. | Done |
| 4 | Validation: compare the sim with the exact rocket equation and with published figures for at least one well-documented real rocket (sources cited). Plain-language report. | Done |
| 5 | Gimballed engine actuator with limits; torque from offset or tilted thrust. | Done |
| 6 | PD controller with perfect sensors holding the ship vertical through a full burn. | Done |
| 7 | Wind gust, and a side-by-side test: same gust, same seed, P-only against PD. | Done |
| 8 | Realistic gyro model (resolution, noise, drift) and a simple estimator. Show the degradation against perfect sensors. | Done |
| 9 | Flight plan with phases: vertical rise, gradual pitch-over, engine cutoff. | Done |
| 10 | Telemetry bus and flight recorder, in a versioned file format. | Done |
| 11 | Command-line launch tool: load a ship file, fly the plan, print a table. | Done |

## Second machine (6 Dec 2026)

The owner built the core on his Windows laptop with Visual Studio 2026 (18.12.1): it compiled with
no errors or warnings on the first attempt and all tests passed (73 s in a Debug build). Until
then it had only been built on Linux. This shows the code and its tests work on a second compiler;
it does not yet show the two machines produce bit-identical flights, which needs their recordings
compared.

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

## Step 3 notes

- Ship format version 1 is defined in `docs/ship-format.md`; example in `examples/`.
- Design stats (`ship_stats.h`): total, dry, propellant and payload mass; centre of mass and full
  inertia tensor, tanks full and tanks empty; per-stage delta-v, thrust-to-weight and burn time.
- "Dry mass" means everything except propellant, payload included.
- Cross-check: the designer's stage-1 delta-v for the example ship equals what the step 2
  simulation flies (4734.96 m/s).
- Flight computer gains and IMU stats are not in the format yet; they are added with the steps
  that build those modules (6 and 8).
- JSON is read with nlohmann/json 3.11.3 (MIT), kept in `third_party/` and used only inside the
  library.

## What carries over from ShipCore

`game/Source/ShipCore` is an earlier, simpler physics library. The physics core replaces it.

| ShipCore piece | Plan |
| --- | --- |
| Nozzle and engine equations (thrust and specific impulse from chamber, nozzle and propellant) | Carry over in a later step as the engine workbench layer that calculates the engine stats written into the ship file |
| Mass, centre of mass, inertia and delta-v calculations | Rewrite in step 3 against the new ship format, reusing the tested formulas |
| Material, propellant and planet figures | Verify and cite each one before reuse (they were written from memory) |
| Planar flight simulation and autopilot | Not carried over: replaced by the rigid body, flight computer and flight plan |

## Step 5 notes

- `gimbal.h`: two-axis gimbal actuator. Range, top speed and delay are always applied; an engine
  with no stated speed cannot move. The delay is rounded to a whole number of physics steps.
- A `Simulation` can now be built from a `Ship`. Every engine of the firing stage pushes at its own
  position, so tilted or off-centre thrust makes torque. Mass, centre of mass and the full inertia
  tensor are recomputed from the parts every step as the tanks drain.
- All engines receive the same swivel command. Roll control (engines swivelling in opposite
  directions) is not built.
- Simplifications: one stage fires at a time and staging events are still on the Later list; the
  swivelling nozzle's own mass and the "jet damping" of flowing propellant are ignored.
- Sign convention: with an engine behind the centre of mass, a positive `gimbalZ` swings the nose
  towards -Y (a negative turn about Z). The step 6 controller must account for this.

## Step 6 notes

- New modules: `sensors.h` (IMU, perfect mode only), `flight_computer.h` (attitude estimator and
  PD controller), `flight.h` (`Flight`: the ship, its sensors and its computer wired together;
  this is the interface the game will use).
- The pilot gives a `FlightCommand` (throttle and target orientation). The computer steers.
- The computer runs at its own loop rate and holds its output between ticks. Its estimate of
  orientation comes only from adding up gyro readings.
- Result: the example ship with its payload 0.3 m off-centre, starting 2 degrees off vertical,
  tumbles with no control and is held within 0.07 degrees with gains P = 1.0, D = 0.7 s.
- Those gains were chosen by calculation for the example ship and are not tuned for any other.
- PD has no integral term, so a constant disturbance leaves a small steady lean (the 0.07
  degrees above). Add the I term if a later step needs it removed.
- Ship format is now version 2 (gains on the flight computer part). Version 1 files still load.
- Not built: roll control, throttle control, more than one sensor.

## Step 7 notes

- `gust.h`: a gust is a force at a point on the ship with a smooth one-minus-cosine shape. With no
  atmosphere model it is given in newtons, not as a wind speed; that changes with the atmosphere
  work.
- `makeGust(seed, range)` draws a gust from a seed using SplitMix64, so results are identical on
  every compiler. `Flight::addGust` schedules gusts; this is the hook for the game's gust button.
- Side-by-side result (seed 7: a 56 kN gust at the nose for 2 s, 24 s into the flight, example
  ship): PD peaks at 2.4 degrees and is steady again 2.8 s after the gust. P-only never settles:
  the swing grows until the ship tumbles past 150 degrees.
- Why P-only grows instead of just swinging: the gimbal's delay and limited speed make each
  correction arrive late, which feeds the swing. The D term is what removes that energy.

## Step 8 notes

- `sensors.h`: the gyro now models sample rate, white noise, a constant bias drawn per flight, a
  wandering bias, resolution and range. All settings at 0 is a perfect sensor.
- Ship format version 3 stores these on the `imu` part. A flight computer with no `imu` part is
  blind. `ShipSimulationConfig::seed` fixes all sensor randomness.
- Degradation over the example ship's full burn (lopsided payload, seed 11):

  | Gyro | Tilt at burn-out | Belief wrong by | Nozzle travel |
  | --- | --- | --- | --- |
  | Perfect | 0.07 deg | 0.00 deg | 5 deg |
  | Good (ADIS16495-1 figures) | 0.11 deg | 0.05 deg | 748 deg |
  | Poor (made-up cheap sensor) | 46 deg | 46 deg | 2574 deg |

- **Source caveat:** the "good" figures (0.8 deg/hr bias stability, 0.09 deg/sqrt(hr) angle random
  walk, +/-125 deg/s) come from Analog Devices' ADIS16495 product page as returned by a web
  search. The datasheet could not be opened from the cloud session (the site refuses automated
  downloads), so its table is unchecked. Treating "bias stability" as a constant offset is a
  simplification. Verify against the datasheet before these figures go into a game part.
- Finding: gyro noise passes straight through the D term and makes the nozzle fidget (748 deg of
  travel against 5). A filter on the rate signal is the usual cure; not built.
- The estimator is still "add up the gyro". Nothing corrects its drift; that needs a second
  sensor and sensor blending (Later list).
- The noise uses `log` and `cos`, whose last digit can differ between maths libraries. Same-machine
  replays are exact; cross-machine replay of noisy flights is unproven.

## Step 9 notes

- `flight_plan.h`: `FlightPlan` (phases with duration, throttle and a start and end lean) and
  `Guidance`, which turns plan + clock into a `FlightCommand`. Guidance never reads the true state.
- Plans are JSON (`docs/flight-plan-format.md`, version 1). `Flight::setPlan(plan, downrange)`
  hands the ship to a plan; `clearPlan()` hands it back to the pilot.
- Test flight (example ship and plan): 15 s vertical rise, 100 s pitch-over to 45 degrees, 25 s
  hold, engine cutoff at 140 s. The ship stays within 0.35 degrees of the plan; the gap during the
  pitch-over is the PD controller's expected lag (lean rate x D / P = 0.45 deg/s x 0.7 = 0.32).
- Phases end on time only. Ending on speed or altitude needs an estimate of those (accelerometer
  and navigation), which is not built.
- The flight has no air, so its speeds and heights are not what a real launch would give.

## Step 10 notes

- `telemetry.h`: `TelemetryBus` with six streams (`docs/telemetry.md`), published by `Flight` at
  50 packets a second per stream. Packets carry stream id, running count, time and data.
- `flight_recorder.h`: `Flight::startRecording()` keeps every packet. Recordings are text, one
  JSON object per line (`docs/flight-recording-format.md`, version 1), and load back bit-identical.
  The header stores the whole ship and plan.
- The bus has no callbacks: readers ask for the latest value or the packets of the latest step.
  This keeps flights copyable and deterministic.
- Recordings are large as text (about 32 kB per second). A compact binary form can be added
  under a new version if size becomes a problem.
- A recording can be replayed and compared but not re-flown: the initial state, pilot commands and
  gusts are not stored as inputs yet.

## Step 11 notes

- `tools/launch.cpp` builds `physics_core_launch`: ship file + plan file in; design stats, plan,
  flight table and result out. Options: `--every`, `--seed`, `--gust`, `--record`. See `README.md`.
- The table is read from the telemetry bus, the same way the game's displays will read it.
- It launches from Earth's equator only. Other bodies need their constants looked up and cited.
- It refuses a ship whose lift-off thrust-to-weight is 1 or less, and stops if the ship goes
  below ground level. There is no launch pad or ground contact in the core itself.
- With step 11 built, every step on this list is built. Open items are in the notes above and
  under Later.

## Notes for step 4

Report: `docs/validation-report.md`. Real rocket: the Apollo 11 Saturn V, from two NASA documents.
The third stage's burn towards the Moon, flown in the core, ends within 0.22 % of NASA's speed.

Until air drag exists (see Later), a real rocket can only be checked on mass and delta-v figures,
not on its flight path.

## Later (do not build yet)

Atmosphere and drag · aero surfaces (flaps, fins, grid fins) · re-entry heating · structural stress ·
staging events · sensor blending · orbital mechanics with multiple bodies · orbital refuelling ·
engine reliability · flight computer presets (Stable / Responsive / Fuel-saver) · player-written
plan scripts · Starship-style boost-back and tower catch as a skill-ceiling challenge.

### Powered landing and more controller types (noted Dec 15; not scheduled)

Bringing a ship down under power to a soft, upright touchdown on a pad, with the flight computer
controlling throttle as well as engine swivel. Controller types beyond PD: PID, LQR (gains worked
out by optimisation, re-tuned as mass changes) and MPC (plans ahead within the actuators'
limits). Needs first: throttle under computer control, descent guidance, ground contact, and for
a realistic test, the atmosphere and wind work. A single touchdown score lets controllers be
compared fairly. See idea 10 in `../docs/game-ideas.md`.

### Ground machines (owner's decision, Dec 12; not scheduled)

The game will have ground machines, "fully simulated like the ships". For the core that means,
when it is scheduled: ground contact and friction, terrain, wheels and tracks, then legs and
balance control for walkers. The same rules as flight apply: built from parts in the ship file
format (or a sibling of it), sensors and estimator, limited actuators, commands in through a
computer, telemetry out. Nothing here is designed or built. The owner wants wheeled machines and
walkers first (Dec 12), designed by players part by part, through sections. Legged machines are
much harder than wheeled ones, so wheels come first within that group and legs build on the same
ground-contact foundation.

## Big picture to design for

- Baseline tech tier is Starship-class engineering (not the shape): an unmanned cargo carrier with
  real engine sizes and capacities. Players progress to Moon bases, research and more advanced ships.
- AI science agents (not weapons) will study player designs and flights. Their first job: given a
  ship and a mission, find controller gains and flight plans that minimise fuel use, deviation and
  stress. Scores come from this deterministic sim, so it must stay replayable and measurable.
- The game is the lab, players and agents generate candidates, reality is the judge.
- Multiplayer is a core long-term goal. Make no choice that blocks it.
