# Assembly record: SBR main board

Project / revision / date: self-balancing robot main board, rev A, 2026-12-15.
Maturity: **CONCEPT placement.** Not routed, not dry-fitted, not built. Do not solder from this yet.
Canonical files: this doc; `hardware/perfboard/layout_concept.py` (source of positions); generated `hardware/perfboard/pins.csv`, `layout_concept_top.png`, `check_report.txt`.

## Constraints and coordinate frame
- Carrier: perfboard 70 x 90 mm, 24 x 30 holes, single-sided round pads (Carlos). Pitch assumed 2.54 mm; hole and pad diameters **not measured**. Edge margins computed as (70 - 23 x 2.54)/2 = 5.8 mm and (90 - 29 x 2.54)/2 = 8.2 mm, assuming the hole grid is centred (**unverified**).
- Grid: hole (c, r), c = 0..23 along the 70 mm side, r = 0..29 along the 90 mm side. Origin (0,0) = bottom-left hole seen from the component side (TOP VIEW).
- Underside (solder side) view: flip left/right, c -> 23 - c; r unchanged. Pin IDs never change with the view.
- Protected allocations (verified wiring, docs/01): D3/D4 -> D1 STEP/DIR, D5/D6 -> D2 STEP/DIR, D7 -> EN with 10 k pull-up to 5 V, A4/A5 -> SDA/SCL, M0/M1 GND, M2/RST/SLP 5 V, FLT open.
- Access: Nano USB at the c = 22 end, at the board edge. Both VREF pots reachable from above with drivers seated. Motor JST plugs insert from above. 12 V screw terminal at the r = 28 edge.
- Zones: power (r 25-29: 12 V in, caps), drivers + motor connectors (r 17-24), logic (Nano r 8-14), IMU (r 0-5, farthest from motor wiring).

## Components and terminals
| ID | Part | Evidence | Placement (pins) | Notes |
|---|---|---|---|---|
| U1 | Arduino Nano V3 in 2x15 female header | pin order manufacturer nominal | row A r14 c8-22 (TX at c8 ... D12 at c22); row B r8 c8-22 (VIN at c8 ... D13 at c22) | USB end at c22. **Check against your Nano silkscreen.** |
| U2 | DRV8825 "D1" (STEP D3, DIR D4) in 2x8 female | logic order verified in use; motor-side order **unresolved** | logic col c3 r24..r17: EN, M0, M1, M2, RST, SLP, STP, DIR; motor col c8 r24..r17: VMOT, GND, 2B, 2A, 1A, 1B, FLT, GND (Pololu nominal) | VREF 1.02 V board |
| U3 | DRV8825 "D2" (STEP D5, DIR D6) | same | logic col c15, motor col c20, same row order | VREF 0.99 V board |
| U4 | GY-521 in 1x8 female | pin order manufacturer nominal | r5 c12-19: VCC, GND, SCL, SDA, XDA, XCL, AD0, INT | module body hangs toward r0 edge |
| J1 | 2-pos 5.08 mm screw terminal, 12 V in | nominal | +12V (2,28), GND (4,28) | XT60 pigtail lands here |
| J2 | 2-pin male header, 5 V in (future buck) | nominal | +5V (3,11), GND (3,10) | |
| J3 | JST 4-pin, motor on U2 | series/pitch **unconfirmed** (assumed XH 2.5 mm) | pins 1-4 at (11,22..19) = 2B, 2A, 1A, 1B | |
| J4 | JST 4-pin, motor on U3 | same | (23,22..19) | |
| C1, C2 | 100 uF electrolytic, 35 V preferred | rating of current caps unknown | C1 + (10,25), - (10,26); C2 + (22,25), - (22,26) | **polarity: stripe = minus** |
| R1 | 10 k 1/4 W, lying | reuse | (13,24) EN, (13,20) +5V | |
| J5 | 1x4 male header, universal serial (HC-05 now; ESP-01 adapter / iBUS receiver later) | added 2026-12-15 | RX_in (0,12), TX_out (0,13), GND (0,14), +5V (0,15) | TX_out is 3.0 V logic (divider). Module TX -> RX_in is passed straight to Nano D0 |
| JP1 | 2x2 male header + 2 jumper shunts, upload jumper | added 2026-12-15 | TX pair (5,13)-(4,13), RX pair (5,12)-(4,12); shunts sit horizontally | **remove both shunts before every USB upload** (D0/D1 shared with the USB chip) |
| R4 | 2.2 k 1/4 W, end-standing | divider top | (3,13) TX_J, (2,13) TX_OUT | 5 V x 3.3/5.5 = 3.0 V at J5.TX_out |
| R5 | 3.3 k 1/4 W, end-standing | divider bottom | (2,14) TX_OUT, (1,14) GND | |
| rsv | nRF24L01+ (2x4) + 3.3 V regulator + 10 uF/100 nF at the module | reserved 2026-12-15 | area c20-23, r0-6 (near D9-D13 at c19-22) | not placed; module likely stands vertical; antenna at the board edge |
| rsv | R2/R3 battery divider to A0 | parked | area c0-6, r1-6 | decide with power design (moved 2026-12-15 to free the corner near the SPI pins) |

Female headers needed: 2x15 + 4x8 + 1x8 = 70 positions. From 20-pin strips with one pin lost per cut: 5 strips.

## Electrical nets
| Net | Members | Notes |
|---|---|---|
| +12V | J1.+12V, U2.VMOT, U3.VMOT, C1.+, C2.+ | 20-22 AWG |
| GND_P (power ground) | J1.GND, U2.GND (beside VMOT), U3.GND, C1.-, C2.- | 20-22 AWG |
| GND_L (logic ground) | U1.GND (both), U2.M0, U2.M1, U3.M0, U3.M1, U4.GND, J2.GND | |
| GND tie | ONE link GND_L -> U2.GND (beside VMOT), as on the breadboard | GND_L and GND_P are one node, joined at one point |
| +5V | U1.5V, U2/U3 M2+RST+SLP, U4.VCC, R1.2, J2.+5V | |
| EN | U1.D7, U2.EN, U3.EN, R1.1 | |
| STEP_L / DIR_L | U1.D3 -> U2.STP, U1.D4 -> U2.DIR | |
| STEP_R / DIR_R | U1.D5 -> U3.STP, U1.D6 -> U3.DIR | |
| SDA / SCL | U1.A4 -> U4.SDA, U1.A5 -> U4.SCL | short, straight, away from motor leads |
| TX_N / TX_J | U1.TX (D1) -> JP1 -> R4 | 5 V logic |
| TX_OUT | R4.2, R5.1, J5.TX_out | 3.0 V logic to the module RX |
| RX_N / RX_EXT | J5.RX_in -> JP1 -> U1.RX (D0) | module TX to Nano RX; run RX_EXT (0,12)-(4,12) as insulated wire, it passes next to J2 +5V and TX_OUT pads |
| GND_L / +5V | also J5.GND, R5.2, J5.+5V | |
| ML_1A..ML_2B | U2 1A/1B/2A/2B -> J3 | |
| MR_1A..MR_2B | U3 1A/1B/2A/2B -> J4 | |
| Unconnected | FLT, second motor-side GND (internally tied on carrier), Nano VIN, 3V3, AREF, D2, D8 (D9-D13 reserved for nRF24), A0-A3, A6, A7; GY-521 XDA, XCL, AD0 (0x68), INT | |

Ratsnest totals and adjacency list: `hardware/perfboard/check_report.txt`.

## Placement alternatives and selection
| Alternative | Pros | Cons |
|---|---|---|
| A: Nano in the centre, drivers flanking and mirrored | short STEP/DIR on one side | drivers mirrored, so VMOT ends sit at opposite ends; 12 V bus crosses the board; IMU close to motor leads |
| **B (selected): three zones, top to bottom: power, drivers, logic, IMU** | both drivers in the same orientation, so VMOT/GND are on the same row (r24/r23) and the 12 V bus is one short run; motor JSTs 3 holes from their pins; I2C links 3 holes straight; IMU farthest from motor current | D3/D4 runs to U2 are about 14 holes; STEP/DIR pairs cross once (insulated wire, fine) |

Why B: the noisy, high-current wiring (12 V, motor coils) stays in the top half and the sensitive I2C in the bottom. Same-net pins sit in the same column (driver 5 V pins r19-r21 and GND pins r22-r23 are adjacent, so each group is a short solder bridge).

## Checks done on the concept (script, from intended positions, not from a model)
- No two parts share a hole; all pins inside the grid; no body past the board edge.
- No 3D box overlap between bodies, using **nominal** sizes and heights (female header 8.5 mm, module PCB 1.6 mm, JST 7 mm, cap 6.3 x 11 mm). Not measured.
- Adjacent pads on different nets (bridge risk, isolation-test list): driver M2 (+5V) next to M1 (GND) and EN next to M0 (GND) on both drivers; VMOT next to GND on both drivers; adjacent JST and Nano pins. Full list in `check_report.txt`.

## Serial header notes (2026-12-15)
- HC-05: VCC on J5.+5V (the common breakout boards have their own 3.3 V regulator; check yours), RX gets 3.0 V from the divider. HC-05 TX (3.3 V) into Nano RX is above the 3.0 V input-high threshold but marginal on CH340 clones (a 1 k resistor from the USB chip also sits on D0): test at your baud rate before relying on it.
- Never use SoftwareSerial in the balance firmware: it holds interrupts off per byte and would disturb the Timer2 step ISR.
- Link-loss rule for any remote: no valid packet for about 0.5 s (initial value, tune later) -> drive command zero.

## Open questions (block routing)
1. DRV8825 motor-side silkscreen order on your boards (doc 01 vs Pololu disagree).
2. JST series and pitch of the motor plugs (XH 2.5 mm? PH 2.0 mm?). Do you have the matching board headers?
3. Nano silkscreen: confirm TX/VIN at the end away from USB.
4. Do you have a 2-pos 5.08 mm screw terminal? If not: solder the XT60 pigtail leads straight into the board with strain relief.
5. Cap voltage rating on the current 100 uF parts.
6. Measured: perfboard pad diameter, and whether the hole grid is centred on the board.

## Validation and tutorial stages (planned)
| Stage | Check | Expected |
|---|---|---|
| 1 Dry fit | all headers, JSTs, terminal placed, nothing soldered | modules seat, plugs insert, USB reachable |
| 2 Low parts | R1, bridges | |
| 3 Headers / connectors | solder one pin, check square, finish | |
| 4 Routing | power buses, then signals, then I2C | |
| 5 Unpowered | continuity per net; isolation for every pair in the adjacency list; 5V-GND and 12V-GND not near 0 ohm; EN to 5V about 10 k | |
| 6 Powered stages | reuse docs/01 Stages 1-5 on the board (`i2c_scanner`, `en_kill_test`, VREF) | 0x68; kill test A-D pass |

## Learning record
2026-12-15: added J5 universal serial header, JP1 upload jumper, R4/R5 divider; reserved nRF24 corner near D9-D13; moved battery divider reservation to c0-6. Script check after the change: no hole clash, no edge or 3D box overlap, 100 holes used.
2026-12-15: concept B chosen over a mirrored-driver layout because same-orientation drivers put both VMOT/GND pins on one row. Driver pin-order conflict found between doc 01 and Pololu; routing waits for the silkscreen.
