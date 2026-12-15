# Next Phase Plan

Goal: a trustworthy tilt angle, then a safe closed-loop path to the first balance attempt. Each step has an exit criterion; do not advance until it is met.

## Step 0: EN rewiring (PASSED 2026-10-13)

## Step 1: IMU angle, motors idle  <-- CURRENT GATE
Firmware: `firmware/mpu6050_pitch_test` (untested). Serial 115200. Run on the breadboard; PSU off.
Procedure: hold the IMU in its intended mounting orientation, still, during the ~2 s gyro calibration.
Exit criteria:
- Gyro bias printed; small (few tenths of dps or less).
- Rest angle near 0 on both columns.
- Slow forward/back tilt: both columns track; flip `ACC_SIGN` if forward should read positive.
- Fast tilt: filtered angle does not fight the accel angle; flip `GYRO_SIGN` if it does.
- Still for 60 s: filtered angle drift under about 0.5 degree.
Record: bias, resting values, final signs, mounting orientation.

## Step 1b: Perfboard main board (parallel track, docs/06)
Exit: board built in stages, `i2c_scanner` finds 0x68, `en_kill_test` passes A-D and the RESET-held test, VREF re-checked.

## Step 2: IMU + step ISR together
Merge the 250 Hz IMU loop with the Timer2 ISR (`firmware/balance_skeleton`). Verify loop period 4 ms, angle noise does not grow with pulses running, Serial does not break timing.
Exit: stable angle readout with both wheels at several speeds.

## Step 3: Prior-art check (not done yet)
Read Brokking's published YABR sketch; diff structure and constants before finalizing PID. Do not trust remembered gains.

## Step 4: Safety hardware
- EN kill on D7: done.
- Physical kill switch and fuse in the battery lead (rating from measured current).
Exit: motors disabled by firmware on command and on tilt cutoff.

## Step 5: Chassis (additive-cad skill)
- NEMA17 mounts (31 mm hole spacing, 22 mm pilot), mirrored.
- Hubs for both shaft types (#3 round, no flat).
- Wheel diameter, battery position, IMU position/orientation: decide with data.
- Main board mounting (70 x 90 mm perfboard).

## Step 6: Wheels-off-ground PID sign test
## Step 7: First balance attempt and tuning (P, then D, then I; safety cutoff active)

## Gates tied to parts
Battery: cells, 3S1P holder/BMS, XT60, 3S 12.6 V charger, fuse, switch, 12 V to 5 V buck. See 04.
