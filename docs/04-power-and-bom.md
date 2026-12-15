# Power and Bill of Materials

## Have (bench-verified)
| Item | Qty | Status |
|---|---|---|
| Arduino Nano V3 | 1 (plus another Nano and an Uno R3) | working |
| GY-521 MPU-6050 | 1 | working on I2C 0x68 |
| DRV8825 StepStick with heat sink (Alpha 3D Lab, $3.95 each) | 2 (+1 spare) | working, R250 |
| Creality 42-40 NEMA17, BJ42D22-23V01 and BJ42D22-23V16 | 2 | wheel motors |
| Spare steppers | 3 | spares |
| 12 V 2 A wall adapter / ATX bench PSU | 1 each | bench only |
| 100 uF electrolytic per driver on VMOT | 2 | working (voltage rating not recorded) |
| 10 k resistor, EN pull-up | 1 | fitted |

## Perfboard main board (2026-12-15, see docs/06 and hardware/bom.csv)
| Item | Qty | Status |
|---|---|---|
| Perfboard 70 x 90 mm, 24 x 30 holes, single-sided pads | 1 | have |
| Female header, 20-pin strips | 5 strips minimum (2x15 Nano, 4x8 drivers, 1x8 GY-521; one pin lost per cut) | have (count not confirmed) |
| JST board header, 4-pin, to match motor cables | 2 | series/pitch to confirm |
| Screw terminal 2-pos 5.08 mm (12 V in) | 1 | unknown if on hand |
| 2-pin male header (5 V in) | 1 | likely on hand |
| 100 uF electrolytic, 35 V preferred (25 V min) | 2 | reuse if rating is OK |
| 10 k 1/4 W | 1 | reuse |
| Wire: 20-22 AWG for 12 V / power GND, 24-26 AWG for logic | - | |
| 1x4 male header (J5 serial), 2x2 male header + 2 jumper shunts (JP1) | 1 each | likely on hand |
| Resistors 2.2 k and 3.3 k 1/4 W (TX divider) | 1 each | unknown |
| HC-05 Bluetooth module (Android phone remote) | 1 | to source |
| nRF24L01+ x2 (robot + handheld), 3.3 V regulator, 10 uF + 100 nF caps | later | to source; handheld uses the spare Uno or Nano |

## Battery pack (plan)
- Molicel P26A 18650 x3 (2600 mAh, 25 A continuous), 18650batterystore.com.
- 3S1P 40 A BMS removable-cell holder (eBay).
- XT60 pigtail.
- 3S charger, **12.6 V termination verified** (not 8.4 V).
Status: in transit; none had arrived as of 2026-10-06.

## Unsourced
| Item | Notes |
|---|---|
| Fuse (inline, holder) | rating from measured current |
| Main switch | carries battery current |
| Buck 12 V (to 12.6 V) -> 5 V | feeds the perfboard 5 V header J2 |

## Power design questions
1. 3S pack: 12.6 V full, ~10.8 V nominal, sags toward 9 V. Retest the speed ladder near 10 V.
2. Peak battery current with both motors accelerating: not measured. Needed for fuse/switch.
3. Nano supply: buck to 5 V pin (chosen for now: J2 header) vs Vin.
4. USB plugged while J2 is powered: check the Nano's USB diode (meter, diode mode) before relying on it.
5. BMS 40 A limit vs real peak current.
