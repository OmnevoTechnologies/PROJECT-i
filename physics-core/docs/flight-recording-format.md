# Flight recording file format

**Format version: 1** (physics core step 10).

A recording is a text file with one JSON object per line. The first line is the header; every
other line is one telemetry packet, in the order they were published. Numbers are written so that
loading gives back exactly the same values.

## Line 1: the header

| Field | Meaning |
| --- | --- |
| `format` | Always `"projecti-flight-recording"` |
| `version` | `1` |
| `core_version` | Version of the physics core that flew the flight |
| `time_step_s` | Physics time step (0.0025 for 400 Hz) |
| `telemetry_rate_hz` | Packets per second per stream |
| `seed` | The random seed of the flight |
| `gravitational_parameter_m3_per_s2` | Gravity strength of the body flown around (0 for none) |
| `firing_stage` | Which stage was firing |
| `ship` | The complete ship file (see `ship-format.md`) |
| `plan` | The complete flight plan, if one was flown (see `flight-plan-format.md`) |
| `streams` | The streams recorded: `id`, `name`, and `channels` (each with `name` and `unit`). See `telemetry.md` |

## Every other line: one packet

| Field | Meaning |
| --- | --- |
| `s` | Stream id |
| `n` | Packet count within that stream: 0, 1, 2, ... A gap means a packet is missing |
| `t` | Time, seconds since the flight began |
| `d` | The data: one number per channel of that stream, in the header's channel order |

## Size

About 32 kB per second of flight for the example ship (six streams at 50 packets a second). A
three-minute flight is roughly 6 MB.

## Not recorded

The starting position and orientation are not stored separately (they are the first `vehicle`
packet), and neither are pilot commands or gusts as inputs (their effects are in the
`flight_computer`, `guidance` and `environment` streams). A recording can therefore be replayed
and compared, but not yet re-flown from its inputs alone.
