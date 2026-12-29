# Navigation algorithm

## Main loop

1. Measure the front distance (median of 3 readings).
2. If the distance is at least 25 cm, drive forward and repeat.
3. If it is under 25 cm, or three readings in a row return no echo, handle the obstacle.

## Obstacle handling

1. Stop the motors.
2. Count how many obstacles occurred within the last 4 seconds. At 3 or more, run the recovery manoeuvre.
3. Back up about 300 ms so the sensor has room to scan.
4. Scan left, then right, with a median-filtered reading at each angle. Return the sensor to centre.
5. A failed reading is treated as 0 cm (blocked), the safe assumption.
6. If both sides are under 20 cm, run the recovery manoeuvre.
7. Otherwise turn towards the side with more space.

## Preventing oscillation

- **Hysteresis:** if left and right differ by less than 10 cm and a turn happened within the last 4 seconds, keep turning the same way.
- **Escalation:** each repeated obstacle in a short window lengthens the turn by 150 ms.
- **Recovery:** after repeated obstacles, back up for 700 ms and turn about 180 degrees, in the opposite direction to the last turn.

## Fault handling

- Invalid readings (outside 2 to 400 cm or timeouts) are discarded.
- If both scans fail three times in a row, the robot stops permanently and prints the reason to the Serial Monitor.
