# ESP32 Autonomous Obstacle-Avoiding Robot

[![Platform](https://img.shields.io/badge/platform-ESP32-blue)](https://www.espressif.com/en/products/socs/esp32)
[![Framework](https://img.shields.io/badge/framework-Arduino-00979D)](https://www.arduino.cc/)
[![License: MIT](https://img.shields.io/badge/license-MIT-green)](LICENSE)

A fully autonomous two-wheel robot car built around an **ESP32**. It drives forward on its own, detects obstacles with a servo-mounted **HC-SR04** ultrasonic sensor, scans left and right, and turns towards the side with more free space. There is no remote control, no Bluetooth and no Wi-Fi control: power it on and it explores.

> Add a photo or GIF of your robot here: `docs/images/robot.jpg`

---

## Features

- Starts driving automatically a few seconds after power-on
- Continuous front-distance monitoring with a median filter to reject noisy readings
- Servo-based left/right scanning when an obstacle is detected
- Automatic direction choice (more free space wins)
- Anti-oscillation logic: it does not flip-flop between directions when both sides are similar
- Stuck detection and a recovery manoeuvre (back up and turn around)
- Sensor-timeout handling, with a safe full stop if the sensor stops responding
- Serial Monitor debug output at 115200 baud
- Differential steering (no steering servo needed)

## How it works

```mermaid
flowchart TD
    A[Power on, 3 s start delay] --> B[Measure front distance]
    B --> C{Obstacle closer than 25 cm?}
    C -- No --> D[Drive forward]
    D --> B
    C -- Yes --> E[Stop and back up slightly]
    E --> F{3 obstacles within 4 s?}
    F -- Yes --> H[Recovery: reverse and turn about 180 degrees]
    F -- No --> G[Scan left and right]
    G --> I{Both sides blocked?}
    I -- Yes --> H
    I -- No --> J[Turn towards the side with more space]
    H --> B
    J --> B
```

Details of the decision logic are in [docs/algorithm.md](docs/algorithm.md).

## Hardware

| Qty | Part | Notes |
|---|---|---|
| 1 | ESP32 DevKit (ESP32-WROOM-32) | Main controller |
| 1 | HC-SR04 ultrasonic sensor | Distance measurement |
| 1 | SG90 micro servo | Rotates the ultrasonic sensor |
| 1 | L298N motor driver | Drives both motors |
| 2 | TT DC geared motors + wheels | Differential drive |
| 1 | Caster or ball wheel | Front support |
| 2 | 18650 Li-ion cells + holder | 7.4 V pack |
| 1 | LM2596 buck converter | Set to 5.0 V for ESP32, servo, sensor |
| 1 | 1 kΩ and 1 × 2 kΩ resistor | ECHO voltage divider |
| 1 | Power switch | Main on/off |
| - | Chassis, jumper wires | |

Full list: [hardware/BOM.md](hardware/BOM.md)

## Pinout

| Function | ESP32 pin | Connects to |
|---|---|---|
| Left motor direction | GPIO 25 | L298N IN1 |
| Left motor direction | GPIO 33 | L298N IN2 |
| Right motor direction | GPIO 5 | L298N IN3 |
| Right motor direction | GPIO 18 | L298N IN4 |
| Scan servo signal | GPIO 13 | SG90 signal wire |
| Ultrasonic trigger | GPIO 26 | HC-SR04 TRIG |
| Ultrasonic echo | GPIO 27 | HC-SR04 ECHO through a 1k/2k divider |

The L298N **ENA** and **ENB** jumper caps stay on, so the motors run at a fixed speed. The L298N 5V pin is not used.

> The HC-SR04 ECHO pin outputs 5 V. **Never connect it directly to an ESP32 pin.** Use the divider: ECHO → 1 kΩ → GPIO 27, and GPIO 27 → 2 kΩ → GND.

Full wiring tables and diagram: [docs/wiring.md](docs/wiring.md)

## Power

```
2x18650 (7.4 V) ─► Switch ─┬─► L298N 12V ──► motors
                           └─► LM2596 buck (5.0 V) ─┬─► ESP32 VIN
                                                    ├─► Servo
                                                    └─► HC-SR04 VCC
All grounds joined (battery -, buck, L298N, ESP32, servo, sensor)
```

Motors run from the battery through the L298N. The electronics run from a separate regulated 5 V rail, which keeps motor current spikes from resetting the ESP32. See [docs/power.md](docs/power.md).

## Getting started

1. **Install** the Arduino IDE and add ESP32 board support (Boards Manager → "esp32" by Espressif).
2. **Install the library** *ESP32Servo* (Library Manager).
3. **Build the circuit** following [docs/wiring.md](docs/wiring.md). Set the buck converter to 5.0 V with a multimeter *before* connecting the ESP32.
4. **Run the test sketches** in `firmware/tests/` in order (see [docs/testing.md](docs/testing.md)).
5. **Open** `firmware/obstacle_avoiding_robot/obstacle_avoiding_robot.ino`, select your ESP32 board and port, and upload with the battery switched **off** (USB only).
6. **Unplug USB**, switch on the battery, and place the robot on the floor.

> Never power the ESP32 from USB and from the 5 V rail at the same time.

## Calibration

The main settings are at the top of the sketch:

| Setting | Default | Purpose |
|---|---|---|
| `LEFT_INVERT`, `RIGHT_INVERT` | `false` | Flip a wheel that spins the wrong way |
| `ANGLE_LEFT`, `ANGLE_RIGHT` | 150, 30 | Swap if left and right are reversed |
| `FRONT_STOP_CM` | 25 | Obstacle stop distance |
| `BLOCKED_CM` | 20 | A side below this counts as blocked |
| `TURN_90_MS` | 450 | Pivot time for about 90 degrees (tune on your floor) |

More in [docs/calibration.md](docs/calibration.md).

## Repository layout

```
.
├── firmware/
│   ├── obstacle_avoiding_robot/   Main autonomous sketch
│   └── tests/                     Step-by-step hardware test sketches
├── docs/                          Wiring, power, algorithm, testing, troubleshooting
├── hardware/                      Bill of materials
├── CHANGELOG.md
├── CONTRIBUTING.md
└── LICENSE
```

## Known limitations

- A single ultrasonic sensor can miss thin objects (chair legs), soft surfaces, and surfaces at steep angles.
- The robot cannot see to the sides or rear while driving, so backing up is blind.
- Fixed motor speed (ENA/ENB jumpers fitted), so it cannot slow down near obstacles.
- Turn angle is timed, not measured, so it depends on battery level and floor surface.

## Roadmap

- [ ] PWM speed control on ENA/ENB (slow down near obstacles)
- [ ] Two side-facing ultrasonic or ToF sensors
- [ ] IMU (gyro) for accurate turn angles
- [ ] Bumper switch as a last-resort collision sensor
- [ ] Battery-voltage monitoring
- [ ] Custom PCB

## License

Released under the [MIT License](LICENSE).
