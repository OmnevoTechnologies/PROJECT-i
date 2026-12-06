# Flight plan file format

**Format version: 1** (physics core step 9). Example: `../examples/rise-pitch-cutoff.plan.json`.

A flight plan is a JSON text file listing phases flown one after another. Guidance follows it by
the clock alone.

## Top level

| Field | Type | Meaning |
| --- | --- | --- |
| `format` | text | Always `"projecti-flight-plan"` |
| `version` | whole number | `1` |
| `name` | text | The plan's name (optional) |
| `phases` | list | The phases, in the order they are flown |

## Each phase

| Field | Required | Meaning |
| --- | --- | --- |
| `name` | no | Shown in displays and reports |
| `duration_s` | yes | How long the phase lasts. Must be more than 0 |
| `throttle` | yes | 0 (engine off) to 1 (full), held for the whole phase |
| `pitch_start_rad` | yes | Lean from straight up at the start: 0 is vertical, about 1.571 is horizontal |
| `pitch_end_rad` | yes | Lean at the end. The lean changes steadily from start to end |

For a smooth flight, each phase should start at the lean the previous one ended on.

## What is not in the file

- **Which way to lean.** The compass direction ("downrange") is given when the plan is started,
  so one plan can be flown in any direction.
- **Conditions.** Phases end on time only. "Cut the engine at a target speed" needs the computer
  to estimate speed, which it cannot do yet.

When the plan ends the engine is off and the ship keeps pointing where the last phase finished.
