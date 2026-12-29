# Testing procedure

Run the sketches in `firmware/tests/` in this order. Do not move on until each step works.

| Step | Sketch | What it verifies | Expected result |
|---|---|---|---|
| 1 | `01_board_test` | Board, upload, serial | Chip info printed, LED blinks |
| 2 | `02_servo_test` | Scan servo and 5 V rail | Smooth sweep, no jitter |
| 3 | `03_ultrasonic_test` | HC-SR04 and ECHO divider | Distances track a moving hand |
| 4 | `04_motor_direction_test` | Both motors and directions | Forward, backward, pivots, full stop |
| 5 | `05_scan_test` | Servo and sensor together | Left, centre, right distances correct |
| 6 | Main sketch (wheels in air) | Decision logic | Wheels stop and turn towards open space |
| 7 | Main sketch (floor) | Full behaviour | Navigates around obstacles and corners |

## Notes

- For motor tests, lift the robot so the wheels spin freely.
- If a wheel spins the wrong way, flip `LEFT_INVERT` or `RIGHT_INVERT` in the sketch.
- If "More space" points to the wrong side in test 5, swap `ANGLE_LEFT` and `ANGLE_RIGHT`.
- Keep the first floor runs short and watch the robot.
