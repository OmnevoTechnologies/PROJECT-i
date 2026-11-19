# Ship file format

**Status: not yet defined.** The first version is written in physics core step 3, alongside the
code that reads it. Until this page carries a version number, the game should not build against it.

## What it will contain

A versioned JSON document: a format version, then a list of parts. Every part has a type, a
position, an orientation and a dry mass, plus stats for its type:

| Part type | Type-specific stats |
| --- | --- |
| Tank | Propellant mass |
| Engine | Thrust, specific impulse, gimbal range, gimbal speed, gimbal delay |
| Payload bay | Payload mass |
| Flight computer | Loop rate (Hz, default 100), axes controlled, controller gains |
| Gyro / IMU | Noise, bias drift, maximum range, sample rate, resolution |

Units will be SI (metres, kilograms, seconds, newtons, radians), stated per field.

## Change rules

- The physics core owns this format.
- Any change updates this page and the format version together.
- The game session re-reads this page whenever it changes.
