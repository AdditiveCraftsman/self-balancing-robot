"""Perfboard concept placement for the self-balancing robot main board (rev A, CONCEPT).

Board: 70 x 90 mm, 24 x 30 holes, 2.54 mm pitch, single-sided pads.
Grid: hole (c, r). c = 0..23 left->right, r = 0..29 bottom->top, TOP VIEW (component side).
Origin: hole (0,0) = bottom-left hole in the top view. x = c*2.54, y = r*2.54 (mm).
Underside (solder side) view is this image flipped left<->right (c -> 23-c), r unchanged.

Status of numbers:
  - Pin orders: Nano V3 and GY-521 = manufacturer nominal; DRV8825 motor-side order = Pololu
    nominal and CONFLICTS with docs/01 (which lists 2A,1A,1B,2B). Unresolved: read your silkscreen.
  - Body sizes and heights = nominal / inference, NOT measured. See docs/06.
Run:  python3 layout_concept.py   -> layout_concept_top.png + pins.csv + check report on stdout
"""
import csv, itertools, math
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import Rectangle, Circle

COLS, ROWS, P = 24, 30, 2.54
BOARD_W, BOARD_H = 70.0, 90.0
MX = (BOARD_W - (COLS - 1) * P) / 2   # edge margin x (mm)
MY = (BOARD_H - (ROWS - 1) * P) / 2

def xy(c, r):
    return MX + c * P, MY + r * P

pins = []      # (ref, pin_name, c, r, net)
bodies = []    # (ref, x0, y0, x1, y1, z0, z1, label)  mm, plan + height band

def add_pins(ref, names, cells, nets):
    for n, (c, r), net in zip(names, cells, nets):
        pins.append((ref, n, c, r, net))

def body_from_holes(ref, c0, r0, c1, r1, w_mm, h_mm, z0, z1, label=None):
    """Body centred on the centre of holes (c0,r0)-(c1,r1); w along x, h along y."""
    x0, y0 = xy(c0, r0); x1, y1 = xy(c1, r1)
    cx, cy = (x0 + x1) / 2, (y0 + y1) / 2
    bodies.append((ref, cx - w_mm / 2, cy - h_mm / 2, cx + w_mm / 2, cy + h_mm / 2, z0, z1, ref if label is None else label))

HDR_H = 8.5       # female header height (nominal, inference)
PCB_T = 1.6

# ---------------- U1 Arduino Nano V3 (USB end at the RIGHT, near board edge) ----------------
# Row A (r=14) k=0..14 left->right; Row B (r=8). Pin 1 (TX) at the end away from USB.
rowA = ["TX", "RX", "RST", "GND", "D2", "D3", "D4", "D5", "D6", "D7", "D8", "D9", "D10", "D11", "D12"]
rowB = ["VIN", "GND", "RST", "5V", "A7", "A6", "A5", "A4", "A3", "A2", "A1", "A0", "AREF", "3V3", "D13"]
netA = {"GND": "GND_L", "D3": "STEP_L", "D4": "DIR_L", "D5": "STEP_R", "D6": "DIR_R", "D7": "EN",
        "TX": "TX_N", "RX": "RX_N"}
netB = {"GND": "GND_L", "5V": "+5V", "A5": "SCL", "A4": "SDA", "A0": "VBAT_SENSE(rsv)"}
add_pins("U1", [f"A:{n}" for n in rowA], [(8 + k, 14) for k in range(15)], [netA.get(n, "NC") for n in rowA])
add_pins("U1", [f"B:{n}" for n in rowB], [(8 + k, 8) for k in range(15)], [netB.get(n, "NC") for n in rowB])
body_from_holes("U1", 8, 8, 22, 14, 43.2, 18.0, HDR_H, HDR_H + PCB_T + 3.0, "U1 Nano")
body_from_holes("U1hdrA", 8, 14, 22, 14, 15 * P, 2.5, 0, HDR_H, "")
body_from_holes("U1hdrB", 8, 8, 22, 8, 15 * P, 2.5, 0, HDR_H, "")

# ---------------- U2 / U3 DRV8825 (same orientation, logic col left, motor col right) ----------------
logic = ["EN", "M0", "M1", "M2", "RST", "SLP", "STP", "DIR"]           # top -> bottom
motor = ["VMOT", "GND", "2B", "2A", "1A", "1B", "FLT", "GND2"]        # top -> bottom (POLOLU NOMINAL, unresolved)
def driver(ref, cl, sig_step, sig_dir, mot):
    cm = cl + 5
    rows = list(range(24, 16, -1))                                      # r24 .. r17
    ln = {"EN": "EN", "M0": "GND_L", "M1": "GND_L", "M2": "+5V", "RST": "+5V", "SLP": "+5V",
          "STP": sig_step, "DIR": sig_dir}
    mn = {"VMOT": "+12V", "GND": "GND_P", "2B": f"{mot}_2B", "2A": f"{mot}_2A", "1A": f"{mot}_1A",
          "1B": f"{mot}_1B", "FLT": "NC", "GND2": "NC(gnd int.)"}
    add_pins(ref, logic, [(cl, r) for r in rows], [ln[n] for n in logic])
    add_pins(ref, motor, [(cm, r) for r in rows], [mn[n] for n in motor])
    body_from_holes(ref, cl, 17, cm, 24, 15.2, 20.3, HDR_H, HDR_H + PCB_T + 6.0, f"{ref} DRV8825")
    body_from_holes(ref + "hdrL", cl, 17, cl, 24, 2.5, 8 * P, 0, HDR_H, "")
    body_from_holes(ref + "hdrM", cm, 17, cm, 24, 2.5, 8 * P, 0, HDR_H, "")
driver("U2", 3, "STEP_L", "DIR_L", "ML")     # D1 in the docs (STEP D3 / DIR D4)
driver("U3", 15, "STEP_R", "DIR_R", "MR")    # D2 in the docs (STEP D5 / DIR D6)

# ---------------- U4 GY-521 (pins along x, module body hangs toward the bottom edge) ----------------
imu = ["VCC", "GND", "SCL", "SDA", "XDA", "XCL", "AD0", "INT"]
imun = {"VCC": "+5V", "GND": "GND_L", "SCL": "SCL", "SDA": "SDA"}
add_pins("U4", imu, [(12 + i, 5) for i in range(8)], [imun.get(n, "NC") for n in imu])
x0, y0 = xy(12, 5); x1, _ = xy(19, 5)
cx = (x0 + x1) / 2
bodies.append(("U4", cx - 10.6, y0 - 16.4 + 1.3, cx + 10.6, y0 + 1.3, HDR_H, HDR_H + PCB_T + 1.0, "U4 GY-521"))
body_from_holes("U4hdr", 12, 5, 19, 5, 8 * P, 2.5, 0, HDR_H, "")

# ---------------- connectors ----------------
add_pins("J1", ["+12V", "GND"], [(2, 28), (4, 28)], ["+12V", "GND_P"])          # 5.08 mm screw terminal
body_from_holes("J1", 2, 28, 4, 28, 10.2, 7.6, 0, 10.0, "J1 12V in")
add_pins("J2", ["+5V", "GND"], [(3, 11), (3, 10)], ["+5V", "GND_L"])             # 2-pin male header, 5 V in
body_from_holes("J2", 3, 10, 3, 11, 2.5, 5.08, 0, 8.5, "J2 5V in")
for ref, cj, mot in (("J3", 11, "ML"), ("J4", 23, "MR")):                         # JST-XH 4P, 2.5 mm pitch
    add_pins(ref, ["1", "2", "3", "4"], [(cj, 22), (cj, 21), (cj, 20), (cj, 19)],
             [f"{mot}_2B", f"{mot}_2A", f"{mot}_1A", f"{mot}_1B"])
    body_from_holes(ref, cj, 19, cj, 22, 5.75, 12.4, 0, 7.0, f"{ref} motor")

# ---------------- passives ----------------
add_pins("C1", ["+", "-"], [(10, 25), (10, 26)], ["+12V", "GND_P"])
add_pins("C2", ["+", "-"], [(22, 25), (22, 26)], ["+12V", "GND_P"])
for ref, c in (("C1", 10), ("C2", 22)):
    bx, by = xy(c, 25.5)
    bodies.append((ref, bx - 3.15, by - 3.15, bx + 3.15, by + 3.15, 0, 11.0, ref + " 100uF"))
add_pins("R1", ["1", "2"], [(13, 24), (13, 20)], ["EN", "+5V"])                  # 10 k, lying, 4-hole span
body_from_holes("R1", 13, 20, 13, 24, 2.4, 6.3, 0, 3.0, "R1 10k")

# ---------------- universal serial header + upload jumper (added 2026-12-15) ----------------
# J5 takes HC-05 (now), ESP-01 adapter or an iBUS receiver (later). Nano TX is 5 V, so the
# header TX pin goes through divider R4/R5 (2.2k / 3.3k -> 5 V x 3.3/5.5 = 3.0 V).
# JP1: 2x2 male header, two jumper shunts. Remove BOTH shunts before uploading over USB
# (D0/D1 are shared with the Nano's USB-serial chip).
add_pins("JP1", ["TX_N", "TX_J", "RX_N", "RX_J"], [(5, 13), (4, 13), (5, 12), (4, 12)],
         ["TX_N", "TX_J", "RX_N", "RX_EXT"])
body_from_holes("JP1", 4, 12, 5, 13, 5.08, 5.08, 0, 8.5, "JP1 upload")
add_pins("J5", ["RX_in", "TX_out", "GND", "+5V"], [(0, 12), (0, 13), (0, 14), (0, 15)],
         ["RX_EXT", "TX_OUT", "GND_L", "+5V"])
body_from_holes("J5", 0, 12, 0, 15, 2.5, 4 * P, 0, 8.5, "J5 serial")
add_pins("R4", ["1", "2"], [(3, 13), (2, 13)], ["TX_J", "TX_OUT"])     # 2.2k, end-standing
body_from_holes("R4", 2, 13, 3, 13, 5.0, 2.4, 0, 8.0, "R4")
add_pins("R5", ["1", "2"], [(2, 14), (1, 14)], ["TX_OUT", "GND_L"])    # 3.3k, end-standing
body_from_holes("R5", 1, 14, 2, 14, 5.0, 2.4, 0, 8.0, "R5")

# reserved areas - not placed yet
RESERVED = [("nRF24 + 3V3 rsv\n(CE D9, CSN D10,\nSPI D11-D13)", 20, 0, 23, 6),
            ("VBAT div rsv\n(R2/R3 -> A0)", 0, 1, 6, 6)]

# ---------------- checks ----------------
report = []
holes = {}
for ref, n, c, r, net in pins:
    if not (0 <= c < COLS and 0 <= r < ROWS):
        report.append(f"OUT OF GRID: {ref}.{n} at ({c},{r})")
    if (c, r) in holes:
        report.append(f"HOLE CLASH: {ref}.{n} and {holes[(c, r)]} at ({c},{r})")
    holes[(c, r)] = f"{ref}.{n}"
for b in bodies:
    if b[1] < 0 or b[2] < 0 or b[3] > BOARD_W or b[4] > BOARD_H:
        report.append(f"BODY PAST BOARD EDGE: {b[0]} x[{b[1]:.1f},{b[3]:.1f}] y[{b[2]:.1f},{b[4]:.1f}]")
def own(a, b):   # same physical group (module and its own headers)
    return a[:2] == b[:2]
for a, b in itertools.combinations(bodies, 2):
    if own(a[0], b[0]):
        continue
    ox = min(a[3], b[3]) - max(a[1], b[1])
    oy = min(a[4], b[4]) - max(a[2], b[2])
    oz = min(a[6], b[6]) - max(a[5], b[5])
    if ox > 0 and oy > 0 and oz > 0:
        report.append(f"BODY OVERLAP (3D box): {a[0]} x {b[0]}  ({ox:.1f} x {oy:.1f} x {oz:.1f} mm)")
# adjacent pads on different nets (bridge risk) - orthogonal neighbours only
adj = set()
pinnet = {(c, r): (f"{ref}.{n}", net) for ref, n, c, r, net in pins}
for (c, r), (nm, net) in pinnet.items():
    for dc, dr in ((1, 0), (0, 1)):
        o = pinnet.get((c + dc, r + dr))
        if o and net != o[1] and not net.startswith("NC") and not o[1].startswith("NC"):
            adj.add(f"{nm}({net}) | {o[0]}({o[1]})")

# nets
nets = {}
for ref, n, c, r, net in pins:
    if net.startswith("NC"):
        continue
    nets.setdefault(net, []).append((ref, n, c, r))

def mst(pts):
    """Prim MST over grid points; returns edges and total length in holes (Manhattan)."""
    if len(pts) < 2:
        return [], 0
    inside, edges, total = {0}, [], 0
    while len(inside) < len(pts):
        best = None
        for i in inside:
            for j in range(len(pts)):
                if j in inside:
                    continue
                d = abs(pts[i][2] - pts[j][2]) + abs(pts[i][3] - pts[j][3])
                if best is None or d < best[0]:
                    best = (d, i, j)
        d, i, j = best
        inside.add(j); edges.append((pts[i], pts[j])); total += d
    return edges, total

# ---------------- draw ----------------
COLORS = {"+12V": "#d62728", "GND_P": "#222222", "GND_L": "#555555", "+5V": "#ff7f0e", "EN": "#9467bd",
          "STEP_L": "#1f77b4", "DIR_L": "#17becf", "STEP_R": "#1f77b4", "DIR_R": "#17becf",
          "SDA": "#2ca02c", "SCL": "#8fd18f"}
def ncol(net):
    if net.startswith(("ML_", "MR_")):
        return {"1A": "#e377c2", "1B": "#e377c2", "2A": "#bcbd22", "2B": "#bcbd22"}[net[-2:]]
    return COLORS.get(net, "#bbbbbb")

fig, ax = plt.subplots(figsize=(8.5, 10.5), dpi=130)
ax.add_patch(Rectangle((0, 0), BOARD_W, BOARD_H, fc="#e9d9a6", ec="#7a6a3a", lw=1.5))
for c in range(COLS):
    for r in range(ROWS):
        x, y = xy(c, r)
        ax.add_patch(Circle((x, y), 0.9, fc="#c98c3a", ec="none", alpha=0.45))
for name, c0, r0, c1, r1 in RESERVED:
    (x0, y0), (x1, y1) = xy(c0, r0), xy(c1, r1)
    ax.add_patch(Rectangle((x0 - 1.2, y0 - 1.2), x1 - x0 + 2.4, y1 - y0 + 2.4, fc="none", ec="#999", ls="--"))
    ax.text((x0 + x1) / 2, (y0 + y1) / 2, name, ha="center", va="center", fontsize=6, color="#666")
for b in bodies:
    if b[7] == "":
        ax.add_patch(Rectangle((b[1], b[2]), b[3] - b[1], b[4] - b[2], fc="#333", ec="none", alpha=0.25))
        continue
    ax.add_patch(Rectangle((b[1], b[2]), b[3] - b[1], b[4] - b[2], fc="none", ec="#1b3b6f", lw=1.2))
    ax.text((b[1] + b[3]) / 2, b[4] - 1.6, b[7], ha="center", va="top", fontsize=6.5, color="#1b3b6f",
            fontweight="bold")
for net, pts in nets.items():
    edges, _ = mst(pts)
    for a, b in edges:
        (xa, ya), (xb, yb) = xy(a[2], a[3]), xy(b[2], b[3])
        ax.plot([xa, xb], [ya, yb], color=ncol(net), lw=1.0, alpha=0.8)
for ref, n, c, r, net in pins:
    x, y = xy(c, r)
    ax.add_patch(Circle((x, y), 0.75, fc=ncol(net) if not net.startswith("NC") else "white", ec="k", lw=0.4))
    short = n.split(":")[-1]
    ax.text(x + 0.9, y + 0.6, short, fontsize=3.6, color="#000")
for c in range(0, COLS, 2):
    ax.text(xy(c, 0)[0], 1.5, str(c), ha="center", fontsize=5)
for r in range(0, ROWS, 2):
    ax.text(1.2, xy(0, r)[1], str(r), va="center", fontsize=5)
ax.set_xlim(-2, BOARD_W + 2); ax.set_ylim(-2, BOARD_H + 2); ax.set_aspect("equal"); ax.axis("off")
ax.set_title("SBR main board rev A - CONCEPT placement, TOP VIEW (component side)\n"
             "Lines = nets (shortest-tree ratsnest), not routes. Driver motor-pin order unconfirmed.",
             fontsize=8)
fig.tight_layout()
fig.savefig("layout_concept_top.png")

with open("pins.csv", "w", newline="") as f:
    w = csv.writer(f)
    w.writerow(["ref", "pin", "col", "row", "net"])
    for p in sorted(pins, key=lambda p: (p[0], p[2], -p[3])):
        w.writerow(p)

print("== nets (members, ratsnest length in holes) ==")
for net, pts in sorted(nets.items()):
    _, L = mst(pts)
    print(f"{net:14s} {len(pts):2d} pins  {L:3d} holes  " + ", ".join(f"{a}.{b.split(':')[-1]}" for a, b, *_ in pts))
print("== problems ==")
print("\n".join(report) if report else "none")
print("== adjacent pads on different nets (plan an isolation check) ==")
print("\n".join(sorted(adj)) if adj else "none")
print(f"holes used: {len(holes)} of {COLS*ROWS}")
