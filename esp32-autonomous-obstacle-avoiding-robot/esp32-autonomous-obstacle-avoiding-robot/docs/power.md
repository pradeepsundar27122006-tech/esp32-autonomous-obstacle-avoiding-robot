# Power design

## Supply

Two 18650 Li-ion cells in series: **7.4 V nominal**, 8.4 V fully charged, about 6.0 V when empty.

Do **not** use two rectangular 9V batteries in series (18 V). It exceeds the motor rating and the batteries cannot supply the motor current.

## Rails

| Rail | Source | Feeds |
|---|---|---|
| Motor rail | Battery through the switch to L298N 12V | Both TT motors |
| 5 V logic rail | LM2596 buck, set to 5.0 V | ESP32 VIN, SG90 servo, HC-SR04 |

## Why two rails

Motors draw large current spikes at start-up and stall. On a shared supply those spikes cause voltage dips that reset the ESP32 and make the servo jitter. A separate regulated rail isolates the electronics.

## L298N voltage drop

The L298N is a bipolar driver and drops roughly 1.5 to 2 V. On a 7.4 V pack the motors see about 5.5 to 6.4 V, which suits TT motors rated for 3 to 6 V.

## Approximate current budget

| Part | Typical | Peak |
|---|---|---|
| TT motor (each) | 150 to 250 mA | about 1 A stall |
| SG90 servo | 100 to 250 mA | about 650 mA stall |
| ESP32 | 80 to 240 mA | about 500 mA |
| HC-SR04 | 15 mA | 15 mA |

Two 18650 cells (2000 mAh or more) comfortably supply this.

## Safety

- Use a switch and disconnect the pack when not in use.
- Insulate all exposed battery wiring. Never short Li-ion cells.
- Charge cells only with a proper 18650 charger.
- Avoid deep discharge. Recharge when the pack reads below about 6.5 V.
- Never connect USB and the 5 V rail to the ESP32 at the same time.
- Set the buck output with a multimeter before connecting the ESP32.
