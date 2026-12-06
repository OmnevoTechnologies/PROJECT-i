# Telemetry streams

Every flight publishes these streams on its telemetry bus, 50 times a second by default
(`ShipSimulationConfig::telemetryRateHz`). Displays read them with
`flight.telemetry().latestValue(streamId, "channel")`. A stream exists only if the ship has that
subsystem.

Every packet carries: the stream id, a running packet count (0, 1, 2, ... per stream), the time in
seconds since the flight began, then one number per channel.

| Id | Stream | Channels (unit) |
| --- | --- | --- |
| 1 | `vehicle` (the true state) | `position_x/y/z` (m), `velocity_x/y/z` (m/s), `orientation_w/x/y/z`, `turn_rate_x/y/z` (rad/s), `mass` (kg), `propellant` (kg), `distance_from_centre` (m), `speed` (m/s), `turn_rate` (rad/s), `tilt_from_vertical` (rad) |
| 2 | `engines` | `thrust` (N), then for each engine N: `engine_N_gimbal_y`, `engine_N_gimbal_z` (rad): where the nozzle really is |
| 3 | `imu` (ship has a gyro) | `turn_rate_x/y/z` (rad/s): what the gyro reports, errors included |
| 4 | `flight_computer` (ship has one) | `believed_orientation_w/x/y/z`, `error_x/y/z` (rad), `command_throttle`, `command_gimbal_y`, `command_gimbal_z` (rad) |
| 5 | `guidance` | `phase` (number of the plan phase from 0; -1 with no plan), `throttle`, `pitch` (rad) |
| 6 | `environment` | `gust_force_x/y/z` (N) |

Notes:

- Positions and velocities are in the world frame, with the planet's centre at the origin.
  Altitude is `distance_from_centre` minus the planet's radius, which the display supplies.
- `vehicle` is the truth; `imu` and `flight_computer` are what the ship measures and believes.
  Showing both side by side is how a player sees a sensor leading the computer astray.
- Adding a channel or stream is allowed at any time. Renaming or removing one is a breaking change
  for the game and for old recordings.
