# Firmware index

Board: Arduino Nano V3 (ATmega328P). In the Arduino IDE choose Board "Arduino Nano", Processor "ATmega328P" (try "Old Bootloader" if the upload fails), pick the COM port, Serial Monitor at 115200. Each sketch lives in a folder with the same name (Arduino requirement). Open the `.ino` file directly from this repo folder.

| Sketch | Purpose | Status |
|---|---|---|
| `i2c_scanner/` | Find the MPU6050 at 0x68 | Hardware-verified |
| `en_kill_test/` | Verifies the EN-on-D7 kill wiring (free/hold/run/kill sequence) | Hardware-verified 2026-10-13. Re-run after the perfboard move |
| `stepper_isr_ramp/` | Timer2 ISR step generator, `setSpeeds()` API, ramp demo | Hardware-verified with EN tied to GND. D7 EN init added afterward; `en_kill_test` exercised the same ISR + EN logic |
| `stall_ladder/` | Unloaded speed ladder to 12500 sps (about 234 RPM) | Hardware-verified; no stalls or skips. D7 EN init added afterward |
| `mpu6050_pitch_test/` | Raw MPU6050 + complementary filter, motors idle | **UNTESTED. Current gate (Step 1)** |
| `balance_skeleton/` | ISR + IMU + PID stub + tilt cutoff, motors disabled | **UNTESTED. Structure only** |

"Compiles" is checked automatically on every push by `.github/workflows/compile.yml` (arduino-cli, `arduino:avr:nano`). Compiling is not the same as working on hardware.

Conventions: 1/16 microstepping (M2 = 5 V). Step rate unit is microsteps/s; 3200 per revolution. `DIR_L_FWD = HIGH`, `DIR_R_FWD = LOW` (mirrored). Timer2 belongs to the ISR; do not use `analogWrite()`/`tone()`.

EN: drivers are enabled by driving D7 LOW (active LOW, 10 k pull-up keeps them disabled at reset). Every sketch that moves motors must do `pinMode(7, OUTPUT); digitalWrite(7, LOW);` in `setup()`.
