# Wiring

Hardware: ESP32 dev board, MPU6050, 2x DRV8833 motor driver (call them DRV1 and DRV2), buck converter, 4 coin motors.
Rule 1: **every GND is joined together.** Rule 2: **set the buck voltage before connecting the drivers.**

## Block view
```
 5V source ──┬──────────────► ESP32 VIN
             └─► BUCK ──(3.5V)─┬─► DRV1 VM ─► motor 1, motor 2
                               └─► DRV2 VM ─► motor 3, motor 4
 ESP32 3V3 ──► MPU6050 VCC (+ DRV1/DRV2 nSLEEP)
 ESP32 GPIO21/22 ◄──► MPU6050 SDA/SCL
 ESP32 GPIO25,26 ──► DRV1 inputs     GPIO27,14 ──► DRV2 inputs
```

## Step 1: set the buck converter (nothing else connected)
1. Connect only the 5V source to buck IN+ and IN-.
2. Put a multimeter on buck OUT+ and OUT-.
3. Turn the small screw until it reads **3.5 V**. Disconnect power.

## Step 2: power wires
| # | From | To |
|---|------|----|
| 1 | 5V source + | Buck IN+ |
| 2 | 5V source + | ESP32 VIN (some boards label it 5V) |
| 3 | 5V source - | Buck IN- |
| 4 | 5V source - | ESP32 GND |
| 5 | Buck OUT- | ESP32 GND |
| 6 | Buck OUT+ | DRV1 VM |
| 7 | Buck OUT+ | DRV2 VM |
| 8 | ESP32 GND | DRV1 GND |
| 9 | ESP32 GND | DRV2 GND |

First tests: power the ESP32 from USB and the buck from a separate 5V supply or power bank (keep all GNDs joined). Do not power the motors from the ESP32 3V3 pin.

## Step 3: MPU6050 (the motion sensor)
| # | MPU6050 pin | ESP32 pin |
|---|-------------|-----------|
| 10 | VCC | 3V3 |
| 11 | GND | GND |
| 12 | SDA | GPIO21 |
| 13 | SCL | GPIO22 |
| 14 | AD0 | GND |
INT and the other pins stay unconnected.

## Step 4: DRV1 (motors 1 and 2)
| # | DRV1 pin | Connects to |
|---|----------|-------------|
| 15 | AIN1 | ESP32 GPIO25 |
| 16 | AIN2 | GND |
| 17 | BIN1 | ESP32 GPIO26 |
| 18 | BIN2 | GND |
| 19 | nSLEEP (may be called EEP/SLP) | ESP32 3V3 |
| 20 | AOUT1 and AOUT2 | motor 1 (either wire to either pin) |
| 21 | BOUT1 and BOUT2 | motor 2 |

## Step 5: DRV2 (motors 3 and 4)
| # | DRV2 pin | Connects to |
|---|----------|-------------|
| 22 | AIN1 | ESP32 GPIO27 |
| 23 | AIN2 | GND |
| 24 | BIN1 | ESP32 GPIO14 |
| 25 | BIN2 | GND |
| 26 | nSLEEP | ESP32 3V3 |
| 27 | AOUT1 and AOUT2 | motor 3 |
| 28 | BOUT1 and BOUT2 | motor 4 |
nFAULT stays unconnected on both drivers.

## Check before powering on
- Buck output reads 3.5 V, and ESP32 3V3 is not connected to the buck.
- No bare wire touches another wire.
- If a motor never spins, check that driver's nSLEEP is on 3V3 and its input pin matches the table.

## Placement
Mount the MPU6050 on the back of the hand. Put motors on the palm side or wrist, away from the sensor, so motor buzz does not read as movement.
