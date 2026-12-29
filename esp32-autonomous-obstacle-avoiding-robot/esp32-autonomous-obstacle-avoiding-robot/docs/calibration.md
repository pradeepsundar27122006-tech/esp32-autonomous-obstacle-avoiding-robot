# Calibration

## Wheel direction

Run `04_motor_direction_test`. If a wheel runs backwards for "FORWARD", set its flag to `true` (`LEFT_INVERT` or `RIGHT_INVERT`) in both the test and the main sketch.

## Scan direction

Run `05_scan_test` and hold an object to the robot's left. The LEFT distance should drop. If the RIGHT distance drops instead, swap `ANGLE_LEFT` and `ANGLE_RIGHT`.

## Turn angle

Set `TURN_90_MS` so a pivot turns about 90 degrees on your floor.

1. Trigger a turn and mark the start and end headings.
2. Too little turn: increase `TURN_90_MS` by 50 ms. Too much: decrease it.
3. Recheck when the battery is fresh and when it is lower, since turn angle depends on battery voltage.

## Distances

| Setting | Effect |
|---|---|
| `FRONT_STOP_CM` | Higher means it reacts earlier. Increase it if the robot bumps objects before stopping. |
| `BLOCKED_CM` | Threshold below which a side counts as blocked. |
| `FLIP_MARGIN_CM` | Larger values make it keep its last turn direction more often. |
