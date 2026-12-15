# Hardware and Wiring Reference (breadboard build, verified 2026-10-13)

Power OFF before changing any connection. Never connect or disconnect a motor with VMOT powered.
The perfboard version of this wiring is in 06-perfboard-assembly-record.md. Same nets, new physical layout.

## Pin map (Arduino Nano V3, 5 V logic)

| Nano pin | Goes to | Notes |
|---|---|---|
| D3 | Driver 1 STEP | PORTD bit 3 |
| D4 | Driver 1 DIR | PORTD bit 4 |
| D5 | Driver 2 STEP | PORTD bit 5 |
| D6 | Driver 2 DIR | PORTD bit 6 |
| D7 | both driver EN pins, joined (active LOW) | 10 k pull-up to 5 V; verified 2026-10-13 |
| D2 | reserved: MPU6050 INT | not connected |
| A4 | MPU6050 SDA | I2C |
| A5 | MPU6050 SCL | I2C |
| 5V | RST, SLP, M2 of both drivers; EN pull-up; GY-521 VCC | |
| GND | all logic grounds | plus ONE wire Nano GND to the D1 GND pin beside VMOT |

Timer2 is used by the step ISR. Do not use analogWrite()/tone().

## DRV8825 carrier (purple, Pololu-style; Alpha 3D Lab, $3.95 each with heat sink)
Pin labels as recorded on 2026-10-06: DIR, STP, SLP, RST, M2, M1, M0, EN on one side; GND, FLT, 2A, 1A, 1B, 2B, GND, VMOT on the other. No logic VDD pin.
**Open:** Pololu's carrier reads GND, FLT, 1B, 1A, 2A, 2B, GND, VMOT on that side. Confirm on your boards (silkscreen, from the GND end next to DIR to the VMOT end next to EN).

| Driver pin | Connection |
|---|---|
| STP | Nano D3 (driver 1) / D5 (driver 2) |
| DIR | Nano D4 / D6 |
| EN | Nano D7 (both EN pins joined) plus 10 k pull-up to 5 V. LOW = enabled; HIGH or undriven = disabled |
| RST, SLP | 5 V (both must be HIGH) |
| M0, M1 | GND |
| M2 | 5 V (1/16 microstep) |
| FLT | unconnected (Pololu: tied to SLEEP through 10 k on the carrier, 1.5 k series protection) |
| VMOT | +12 V with its own 100 uF electrolytic right at the driver (mind polarity) |
| GND (next to VMOT) | supply negative |
| 1A/1B, 2A/2B | motor windings |

Microstep table (M2 M1 M0): 000 full, 001 1/2, 010 1/4, 011 1/8, 100 1/16, 101/110/111 1/32.
Timing minimums: STEP high/low 1.9 us, DIR setup/hold about 650 ns. The ISR gives a ~20 us pulse.

## Current limit
R_sense = 0.25 ohm (R250). I_FS = VREF / (5 x 0.25) = 0.8 x VREF.
Measured after the 2026-10-13 board swap: **D1 (D3/D4) = 1.02 V (about 0.82 A), D2 (D5/D6) = 0.99 V (about 0.79 A).** VREF belongs to the physical board, not the label. (Before the swap it was the other way round.)
Measure with black lead on driver GND, red lead on the potentiometer wiper. Accuracy degrades below 1 V.

## Motors
| # | Label | Raw winding R (both pairs) | Role |
|---|---|---|---|
| 2 | Creality 42-40, BJ42D22-23V01 | 2.6 ohm | wheel, flat on shaft |
| 3 | Creality, BJ42D22-23V16 | 2.6 ohm | wheel, shorter shaft, **no flat** |
| 1 | "MOONS'" label | about 3.5 to 3.6 ohm | spare, rating unknown |
| 4 | Creality 42-34, BJ42D15-26V12 | one of 5.6 or 6.1 ohm | spare, 0.84 A noted |
| 5 | Creality 42-34 "MOONS'" | the other of 5.6 or 6.1 ohm | spare, rating unknown |

Resistances are raw (0.1 ohm lead offset not subtracted). Current rating of #2/#3 unconfirmed.
Motor-side connector: 6 positions, 4 active leads. Windings are positions 1-4 and 3-6; 2 and 5 unused. Pairing: positions 1 and 4 to 1A/1B, 3 and 6 to 2A/2B. Board-side plug: JST (Carlos, 2026-12-15; series and pitch to confirm).
Wheels mirrored: `DIR_L_FWD = HIGH`, `DIR_R_FWD = LOW`. Which motor sits on which driver: not recorded.

## IMU (GY-521, MPU-6050)
I2C address 0x68. Registers: PWR_MGMT_1 0x6B = 0, CONFIG 0x1A = 0x03 (DLPF ~42 Hz), GYRO_CONFIG 0x1B = 0x08 (+/-500 dps, 65.5 LSB/dps), ACCEL_CONFIG 0x1C = 0x00 (+/-2 g), data block from 0x3B (14 bytes).
Mounting orientation on the chassis: **not decided**. The IMU sketch assumes board upright, board Y up, board Z forward.
GY-521 VCC is fed 5 V and uses its onboard regulator. No level shifter.

## Power during bench
USB for the Nano. 12 V wall adapter (2 A) or ATX bench PSU for VMOT. Rail readings: 10.63 to 10.84 V (single motor, wall adapter); minimum 11.72 V (two drivers, ATX PSU).

## Every wire, by net (breadboard build, BUILT and verified through Stage 5)
| Net | Connects together |
|---|---|
| +12 V | PSU +12 V; D1 VMOT; D2 VMOT; + lead of each 100 uF cap |
| Power GND | PSU GND; D1 GND beside VMOT; D2 GND beside VMOT; - lead (striped) of each cap |
| Logic GND | Nano GND; D1 M0, M1; D2 M0, M1; GY-521 GND; plus ONE wire Nano GND to D1 GND beside VMOT |
| +5 V | Nano 5V; D1 RST, SLP, M2; D2 RST, SLP, M2; one end of 10 k; GY-521 VCC |
| EN | Nano D7; D1 EN; D2 EN; other end of 10 k |
| Signals | D3 to D1 STP; D4 to D1 DIR; D5 to D2 STP; D6 to D2 DIR |
| I2C | A4 to GY-521 SDA; A5 to GY-521 SCL |
| Unconnected | D1/D2 FLT; GY-521 AD0 (0x68), INT, XDA, XCL; Nano D2 |
| Motors | winding pair 1-4 to 1A/1B, 3-6 to 2A/2B |

## Rebuild order with checkpoints (reuse for the perfboard)
Stage 0. USB unplugged, PSU off and unplugged from the drivers.
Stage 1 (IMU only): 5V, GND, A4, A5 to the GY-521. Flash `i2c_scanner`. Pass: "I2C device found at address 0x68".
Stage 2 (driver logic, no VMOT, no motors): add +5 V, Logic GND, EN, Signals and the 10 k. Unpowered checks: 5V to GND not near 0 ohm; EN node to D7 near 0 ohm; EN node to 5V about 10 k.
Stage 3 (motors, no VMOT): meter-confirm each pair (about 2.6 ohm raw, open between pairs), connect.
Stage 4 (VMOT, PSU OFF): +12 V and Power GND with caps fitted, striped lead to GND. VMOT to GND must not stay near 0 ohm.
Stage 5 (power-up): flash `en_kill_test` with PSU off, then PSU on. Hold RESET: shafts free. Release and run the sequence. Re-check VREF.
Power-down order: PSU off first, then USB.
