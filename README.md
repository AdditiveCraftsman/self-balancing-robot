# Self-Balancing Robot

A two-wheel self-balancing robot built from salvaged 3D-printer parts, as a self-taught electronics milestone: sensors, a microcontroller, stepper drivers, real-time control, and a lot of debugging.

**Hardware:** Arduino Nano V3 · 2x DRV8825 (1/16 microstep) · 2x NEMA17 (Creality 42-40) · GY-521 (MPU-6050) · 3S Li-ion (planned)
**Firmware approach:** Brokking YABR-style: raw accel/gyro, complementary filter, PID to step rate, Timer2 ISR step generator.

## Status (2026-12-15)
| Gate | State |
|---|---|
| Motor bench (drivers, microstepping, ISR, speed ladder) | Verified on hardware |
| EN kill switch on D7 | Verified on hardware |
| IMU pitch test | **Next** |
| Perfboard main board | Concept placement ([docs/06](docs/06-perfboard-assembly-record.md)) |
| Chassis, battery, balancing | Not started |

Full status: [docs/00-STATUS-AND-HANDOFF.md](docs/00-STATUS-AND-HANDOFF.md)

![Perfboard concept placement](hardware/perfboard/layout_concept_top.png)

## Repo map
| Path | Contents |
|---|---|
| `docs/` | status/handoff, wiring, test log, next-phase plan, power and BOM, perfboard assembly record |
| `firmware/` | Arduino sketches, one folder each ([index](firmware/README.md)); compiled by CI on every push |
| `hardware/` | BOM, perfboard layout script, pin/net list, check report |
| `cad/blender/` | Blender model of the main board (coming) |
| `CLAUDE.md` | working rules for Claude sessions on this repo |

## Safety
Power off before any wiring change. Never plug or unplug a motor with VMOT powered. Motors stay disabled in `balance_skeleton` (`ENABLE_MOTORS 0`) until the pitch test, EN kill test and wheels-off-ground sign test pass.
