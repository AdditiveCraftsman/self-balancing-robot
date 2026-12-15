# Self Balancing Robot: Status and Handoff

Last updated: 2026-12-15. Read this first in a fresh chat, then 01 (wiring), 02 (test log), 03 (next phase), 06 (perfboard).
Repo: https://github.com/AdditiveCraftsman/self-balancing-robot (local clone: `C:\Users\Carlos\Documents\Claude\self-balancing-robot`).
The Claude Project docs under `sbr/` were the source of this repo on 2026-12-15. From now on the repo is the canonical copy.

## One-line state
Motor bench phase complete (2x DRV8825 + 2x NEMA17, 1/16 microstep, Timer2 ISR, unloaded to 12500 sps, no stalls). EN kill on D7 verified. **Current gate: Step 1, IMU pitch test (not yet run).** In parallel: moving the breadboard to a perfboard main board (concept placement drafted, docs/06).

## Architecture (Path B)
Arduino Nano V3 (ATmega328P) + 2x DRV8825 StepStick + 2x NEMA17 + GY-521 (MPU-6050), Brokking YABR-style firmware (raw accel/gyro, complementary filter, PID to step rate). DMP was tried and dropped (hung at init; YABR does not use it).

## Verified on hardware (facts)
- IMU at I2C 0x68, raw accel/gyro readings sane.
- Both drivers and both wheel motors (#2 and #3) work, individually and together.
- 1/16 microstepping (M2 tied to 5 V): smooth. Full-step at 50 steps/s was "kinda shaky".
- Nonblocking Timer2 ISR step generator works; ramps smooth; opposite shaft rotation with `DIR_R_FWD = LOW` (mirrored mounting).
- VREF (after the 2026-10-13 board swap): driver on D3/D4 (D1) = 1.02 V, driver on D5/D6 (D2) = 0.99 V. R250, so I_FS about 0.82 A and 0.79 A. VREF belongs to the physical board.
- Stall ladder, unloaded, ramp 4000 steps/s^2: up to 12500 steps/s (about 234 RPM) with no stalls or skips. Pull-out speed never found.
- 10-minute full-step run: rail minimum 11.72 V (ATX bench PSU), motors cool, drivers warm not hot.
- EN on D7 with 10 k pull-up to 5 V: `en_kill_test` phases A-D pass; RESET-held test leaves shafts free (2026-10-13).
- Full staged rewire including GY-521 passed through Stage 5 (2026-10-13).

## NOT verified / open
1. `mpu6050_pitch_test` has never been run. Axis assumptions, `ACC_SIGN`, `GYRO_SIGN` untested.
2. Motors #2 and #3 current rating unconfirmed (about 2.6 ohm raw per winding). Running at about 0.8 A has been thermally fine.
3. Resonance on the extended ladder: read as no problem, not explicitly re-confirmed.
4. Motor #3 has a shorter shaft with no flat; motor #2 has a flat. Wheel hubs must handle both.
5. Unloaded results say nothing about loaded torque or acceleration.
6. 100 uF VMOT capacitor voltage rating not recorded (want 25 V minimum, 35 V preferred).
7. Exact winding-to-pin pairing not recorded. Keep what physically works; flip DIR constants rather than rewiring.
8. **DRV8825 motor-side pin order conflict:** doc 01 lists (from the GND/DIR end) GND, FLT, 2A, 1A, 1B, 2B, GND, VMOT; Pololu's carrier is GND, FLT, 1B, 1A, 2A, 2B, GND, VMOT. Read the silkscreen on your boards before the perfboard routing is frozen (docs/06).
9. Nothing has been compiled by an independent toolchain until the repo CI (first run 2026-12-15, see 02).

## Hardware not yet in hand / not sourced
Battery cells, holder, charger: in transit since Sep; none arrived as of 2026-10-06 (status since then not recorded). Fuse, main switch, buck converter unsourced. Wheels, chassis, motor mounts not designed.

## Decisions made (keep)
- Wheel motors: #2 (BJ42D22-23V01) and #3 (BJ42D22-23V16). Others are spares.
- 1/16 microstepping, M0/M1 GND, M2 5 V, on both drivers. Hard-wired on the perfboard (no jumpers).
- Right wheel DIR inverted in firmware for mirrored mounting.
- No `analogWrite()` or `tone()` (Timer2 is owned by the step ISR).
- EN on Nano D7 (both EN pins joined) with a 10 k pull-up to 5 V: drivers disabled at boot/reset.
- FLT left unconnected. Basis: Pololu's carrier ties FAULT to SLEEP through 10 k and has a 1.5 k series resistor; nothing needed on our side. Generic carriers assumed similar (not measured).
- Blocking sketches are bench-only.
- 2026-12-15: repo created (public); perfboard main board on the 70 x 90 mm (24 x 30 hole) single-sided board, all modules in female headers, motors on JST connectors, 12 V screw terminal, 5 V input header for a future buck. Blender model: perfboard only for now.
- 2026-12-15: controller stays the Nano (ESP8266 rejected as main controller: WiFi jitter risk on step timing, 3.3 V logic, all verified work is on the Nano). Remote control: phone (Android) over Bluetooth HC-05 first, on a universal 4-pin serial header J5 (5V, GND, TX at 3.0 V via divider, RX) with upload jumper JP1 on D0/D1. Later upgrade chosen: nRF24L01+ on SPI (CE D9, CSN D10, D11-D13) with a DIY joystick handheld; space reserved on rev A. Any remote needs a firmware link-loss timeout that zeroes the drive command.

## Corrections to earlier guidance (do not repeat)
- RST and SLP must be HIGH (tied to 5 V). No separate logic VDD pin on this carrier.
- VREF measure: black on driver GND, red on the pot wiper.
- Motor #1 ("MOONS'") does not match the Wantai datasheet. Treat all motor ratings as unconfirmed unless a datasheet matches measured resistance.
- Measured winding resistances are raw (0.1 ohm lead offset not subtracted).
- Motors have 4 active leads in a 6-position connector (positions 1-4 and 3-6 are the windings).
- `delayMicroseconds()` is reliable only up to 16383 us on AVR.
- `(Wire.read() << 8) | Wire.read()` has unspecified evaluation order; use `rd16()`.

## Next, in order
1. **Step 1: run `mpu6050_pitch_test` on the breadboard**, motors idle. Record bias, rest values, signs. This also informs where/how the IMU sits on the main board.
2. Confirm the DRV8825 motor-pin silkscreen order and the open perfboard questions in docs/06; approve the placement.
3. Hole-by-hole routing table, then the Blender model of the main board.
4. Build the perfboard in stages, re-run `i2c_scanner` and `en_kill_test` on it.
5. Step 2 onward of docs/03.

## Parked ideas
- MPU INT to D2 (YABR does not need it).
- HC-05 phone remote + Android app (after first balance; header J5 is on rev A).
- nRF24L01+ link + DIY joystick handheld (Uno or spare Nano as transmitter). Separate sub-project after the HC-05 remote works. Check Nordic datasheet for 5 V tolerance of the logic pins before wiring.
- ESP-01 WiFi bridge (fits J5 via a 5 V ESP-01 adapter).
- Battery voltage divider to A0 (space reserved on the perfboard; decide with the power design).

## Working preferences for this build
Direct, concise, precise. Verify against datasheets/measurements. Say "I don't know" when it applies. Mark facts vs inference. Step-by-step wiring with voltages and pin numbers. Power off before connecting. Prior-art check before building new tools.
