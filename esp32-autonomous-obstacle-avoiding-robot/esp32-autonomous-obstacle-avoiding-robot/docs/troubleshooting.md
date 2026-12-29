# Troubleshooting

| Symptom | Likely cause | Fix |
|---|---|---|
| Upload hangs on "Connecting..." | Board not in bootloader mode | Hold the BOOT button while uploading; use a data USB cable |
| ESP32 resets when motors start | Shared or weak supply | Use the separate 5 V buck rail; fresh, charged cells; add a 470 to 1000 µF capacitor across L298N 12V/GND and 0.1 µF across each motor |
| Motor does not move | Wiring, power, or ENA/ENB | Check ENA/ENB jumpers are fitted, grounds are joined, battery voltage is above 6.5 V |
| One motor not working | Wires, pins, or channel | Swap motors between OUT1/2 and OUT3/4 to isolate; check the IN pin wires |
| Wheel spins the wrong way | Motor wires polarity | Flip `LEFT_INVERT` / `RIGHT_INVERT` |
| Servo jitters | Weak 5 V or missing common ground | Check buck output and ground joins |
| Servo moves the wrong way | Angle orientation | Swap `ANGLE_LEFT` and `ANGLE_RIGHT` |
| Distance always "no echo" | TRIG/ECHO wiring or 5 V | Check pins 26/27, divider, HC-SR04 on 5 V |
| Distance readings jump | Soft or angled surface | Test against a flat hard object |
| Robot turns the wrong way | Servo angles reversed | Swap `ANGLE_LEFT` and `ANGLE_RIGHT` |
| Robot spins in place repeatedly | Both sides similar | Increase `FLIP_MARGIN_CM`, check readings in the Serial Monitor |
| Robot gets stuck in corners | Single sensor limits | Increase `FRONT_STOP_CM`; see Roadmap for side sensors |
| Robot stops with "sensor not reading" | Sensor fault | Check wiring and 5 V, then power-cycle |

## Useful multimeter checks

- Battery pack: 7.4 to 8.4 V
- Buck output: 5.0 V
- L298N 12V terminal while a motor runs: it should not collapse below about 6 V
- ECHO pin at GPIO 27: no more than about 3.3 V
