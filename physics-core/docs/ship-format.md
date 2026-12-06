# Ship file format

**Format version: 3.** The core writes version 3 and still reads versions 1 and 2.

| Version | Added | Physics core step |
| --- | --- | --- |
| 1 | First version | 3 |
| 2 | Flight computer gains `gain_p` and `gain_d_s` | 6 |
| 3 | Gyro (`imu`) settings | 8 |

A ship file is a JSON text file describing a ship as a list of parts. The physics core owns this
format; the game reads and writes it. A complete example is in
`../examples/two-stage-test-ship.json`.

## Conventions

- **Units are SI** and each field name ends with its unit: `_m` metres, `_kg` kilograms,
  `_s` seconds, `_n` newtons, `_rad` radians, `_hz` times per second.
- **Ship frame**: `+X` points out of the nose. The origin is the designer's choice (the base of
  the rocket is usual).
- **Part frame**: each part is treated as a cylinder lying along its own `+X` axis. An engine
  pushes the ship along its own `+X`.
- **Stages**: stage 1 fires first and is dropped first. A part belongs to the stage it is dropped
  with. Anything that stays to the end (payload, flight computer) carries the highest stage number.

## Top level

| Field | Type | Meaning |
| --- | --- | --- |
| `format` | text | Always `"projecti-ship"` |
| `version` | whole number | Format version. This page describes `3` |
| `name` | text | The ship's name |
| `parts` | list | The parts, below |

## Every part

| Field | Required | Meaning |
| --- | --- | --- |
| `id` | yes | Text, unique within the ship |
| `type` | yes | One of the part types below |
| `stage` | yes | Whole number, 1 or more |
| `position_m` | yes | `[x, y, z]`: centre of the part, in the ship frame |
| `orientation` | no | `[w, x, y, z]` unit quaternion turning the part frame into the ship frame. Left out means not rotated: `[1, 0, 0, 0]` |
| `dry_mass_kg` | yes | Mass of the part itself, with nothing in it |
| `length_m` | yes | Length of the part's cylinder. `0` with radius `0` means a point |
| `radius_m` | yes | Radius of the part's cylinder |

## Extra fields by part type

| `type` | Field | Required | Meaning |
| --- | --- | --- | --- |
| `structure` | (none) | | Nose cones, interstages: mass only |
| `tank` | `propellant_mass_kg` | yes | Propellant when full |
| `engine` | `thrust_n` | yes | Thrust at full throttle |
| | `specific_impulse_s` | yes | Efficiency (higher burns less propellant for the same push) |
| | `gimbal_range_rad` | no, default 0 | How far the nozzle can swivel either side of centre. 0 is a fixed engine |
| | `gimbal_rate_rad_per_s` | no, default 0 | Fastest swivel speed. Must be above 0 if the range is above 0 |
| | `gimbal_delay_s` | no, default 0 | Time between a command and the nozzle starting to move |
| `payload_bay` | `payload_mass_kg` | yes | Cargo carried |
| `flight_computer` | `loop_rate_hz` | no, default 100 | Control loop rate. Must divide evenly into 400 (20, 100 or 400) |
| | `gain_p` | no, default 0 | Controller gain P: radians of engine swivel per radian the ship points wrong. Version 2 |
| | `gain_d_s` | no, default 0 | Controller gain D: radians of engine swivel per radian-per-second of turning. Version 2 |
| `imu` | `sample_rate_hz` | no, default 0 | Readings per second. 0 means every physics step. Version 3 |
| | `noise_density_rad_per_s_per_rthz` | no, default 0 | Random jitter, in rad/s per square-root-hertz (the datasheet's "angle random walk") |
| | `bias_rad_per_s` | no, default 0 | Typical size of the constant hidden error; the actual error is drawn fresh each flight |
| | `bias_walk_rad_per_s_per_rts` | no, default 0 | How fast that error wanders, in rad/s per square-root-second |
| | `resolution_rad_per_s` | no, default 0 | Size of one step in the reading. 0 means perfectly fine |
| | `range_rad_per_s` | no, default 0 | Fastest turn it can report. 0 means no limit |

## What the core checks

A file is refused, with a plain-language list of reasons, if: it is not JSON; `format` or `version`
is wrong; a required field is missing or of the wrong kind; a part type is unknown; two parts share
an id; a mass, length or radius is negative; an engine has no thrust or specific impulse; a
swivelling engine has no swivel speed; or a flight computer's rate does not divide into 400.

Fields the core does not know are ignored, so the game may add its own (colour, mesh name).

An `imu` with every setting at 0 is a perfect sensor. A flight computer on a ship with no `imu`
part is blind: it believes the ship never turns. If a ship has several, the first is used.

A flight computer with both gains at 0 never moves the engines: it must be tuned before it can
steer. If a ship has several flight computers, the first in the list is in charge.

## Known simplifications

- A part's mass, and anything inside it, is spread evenly through its cylinder. Real tanks are
  thin shells and propellant settles to one end.
- An engine has one thrust and one specific impulse. Sea-level against vacuum figures wait for the
  atmosphere work.
- An engine's thrust acts at its `position_m`, which is also its swivel point.

## Planned additions (each will raise the version)

- Flight computer: axes controlled (today it always steers pitch and yaw, never roll).

## Change rules

- The physics core owns this format.
- Any change updates this page and `kShipFormatVersion` in `include/physics_core/ship.h` together.
- The game session re-reads this page whenever it changes.
