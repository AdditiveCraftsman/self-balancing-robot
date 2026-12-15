# Test Log

Chronological. "Result" is what Carlos reported; "Inference" is Claude's and unverified.

| # | Test | Setup | Result | Inference / note |
|---|---|---|---|---|
| 1 | I2C scan | Nano + GY-521 | Device at 0x68 | Use Serial.print, not Serial.printf, on AVR |
| 2 | MPU6050 raw read | same | accel/gyro values sane | Raw path validated |
| 3 | DMP6 example | same | hung at "Initializing DMP" | Dropped; YABR does not need the DMP |
| 4 | Single driver + motor | STEP D3, DIR D4, VREF 1.24 V, 12 V adapter | 200 steps = 1 rev each way; supply 10.63 to 10.84 V | Failed Dupont jumpers earlier caused no motion/one-way rotation |
| 5 | Motor selection | resistance measurements | #2 and #3 chosen (about 2.6 ohm raw) | #3 has shorter, flat-less shaft |
| 6 | Two drivers, blocking, full step, 50 sps | D3/D4 and D5/D6 | Both 1 rev each way; "kinda shaky"; rail min 11.72 V (ATX PSU); 10 min, cool | Shake = full-step coarseness |
| 7 | 1/16 microstep | M2 to 5 V | Smooth; VREF 0.99 V and 1.02 V | Baseline |
| 8 | Timer2 ISR ramp | `stepper_isr_ramp`, DIR_R_FWD = LOW | Smooth; opposite shaft directions | Mirroring in software |
| 9 | Stall ladder 1 | to 7142 sps, 4000 sps/s^2 | No stalls/skips | about 134 RPM |
| 10 | Stall ladder 2 | 8333, 10000, 12500 sps | No stalls, smooth | about 234 RPM; edge never found |
| 11 | EN rewiring + `en_kill_test` | EN to D7, 10 k pull-up | PASS A-D; RESET-held: shafts free (2026-10-13) | Pull-up works on these carriers |
| 12 | Full staged rewire incl. GY-521 | doc 01 stages | PASS through Stage 5 | Then boards swapped: D1 = 1.02 V, D2 = 0.99 V |
| 13 | MPU6050 pitch test, motors idle | `mpu6050_pitch_test` | **PENDING** | Step 1 |
| 14 | CI compile, all 6 sketches | GitHub Actions, arduino-cli, `arduino:avr:nano` | PASS 2026-12-15: all 6 compile, no sketch warnings. Largest: balance_skeleton 7974 B flash (25%), 452 B RAM (22%) | Compile only, not hardware |

## Quantization table (50 kHz tick, 3200 steps/rev at 1/16)
ticks 31 gives 1613 sps; 15 gives 3333; 7 gives 7143; 6 gives 8333; 5 gives 10000; 4 gives 12500. Minimum 2 ticks enforced (DIR setup).

## Template
| Date | Test | Firmware | Supply (V, source) | VREF D1/D2 | Result | Temps | Notes |
|---|---|---|---|---|---|---|---|
| | | | | | | | |
