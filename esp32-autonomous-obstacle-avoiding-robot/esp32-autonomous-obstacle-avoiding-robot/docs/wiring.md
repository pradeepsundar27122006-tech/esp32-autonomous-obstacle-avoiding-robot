# Wiring

Build with the battery **disconnected** and the switch **off**. Double-check polarity before the first power-on.

## Power

| From | To |
|---|---|
| Battery + (2x18650) | Switch input |
| Switch output | L298N **12V** and buck **IN+** |
| Battery - | L298N **GND** and buck **IN-** |

## Buck converter output (set to 5.0 V first)

| From | To |
|---|---|
| Buck **OUT+** | ESP32 **VIN**, servo **red**, HC-SR04 **VCC** |
| Buck **OUT-** | ESP32 **GND**, servo **brown**, HC-SR04 **GND** |

## Common ground

L298N **GND** must also be joined to an ESP32 **GND** pin.

## ESP32 to L298N

| ESP32 | L298N |
|---|---|
| GPIO 25 | IN1 |
| GPIO 33 | IN2 |
| GPIO 5 | IN3 |
| GPIO 18 | IN4 |

ENA and ENB jumpers stay fitted. L298N 5V pin stays unconnected.

## L298N to motors

| L298N | Motor |
|---|---|
| OUT1, OUT2 | Left motor |
| OUT3, OUT4 | Right motor |

## ESP32 to servo and ultrasonic sensor

| ESP32 | Connects to |
|---|---|
| GPIO 13 | Servo signal (orange or yellow) |
| GPIO 26 | HC-SR04 TRIG |
| GPIO 27 | Junction of the 1k and 2k resistors |

### ECHO voltage divider

```
HC-SR04 ECHO ──[ 1 kΩ ]──┬── ESP32 GPIO 27
                         │
                      [ 2 kΩ ]
                         │
                        GND
```

This gives about 3.3 V at the ESP32 pin.

## Diagram

![Wiring diagram](images/wiring-diagram.svg)

## Pre-power checklist

- [ ] Nothing connected to GPIO 16 or 17 (not used)
- [ ] Servo signal on GPIO 13
- [ ] Buck set to 5.0 V (measured)
- [ ] All grounds joined
- [ ] USB unplugged when running on battery
- [ ] No bare wire ends touching
- [ ] Wheels lifted for the first run

## Pin notes

- GPIO 5 is a boot-strapping pin and can briefly go high at power-up, so the right motor may twitch for a moment. This is harmless.
- GPIO 18 is used for the right motor, so the servo must not use it.
