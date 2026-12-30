# Ringwatch v2 schematic (SuperMini's own charger, no TP4056).
# Every wire comes from NETS, so the drawing, the wiring table and the check agree.
# Run:  python tools/draw_schematic.py     (needs matplotlib)
import os
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import FancyBboxPatch, Circle, Rectangle

DOCS = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "docs")

NETS = {
    "CELL+":     ["BAT.+", "SW1.1"],
    "VBAT":      ["SW1.2", "U1.B+", "C1.+", "LED1.VCC"],
    "GND":       ["BAT.-", "U1.B-", "U1.GND", "C1.-", "Q1.S", "R2.2", "SW2.2"],
    "RING_GND":  ["LED1.GND", "Q1.D"],
    "RING_DATA": ["U1.GPIO6", "R1.1"],
    "RING_DIN":  ["R1.2", "LED1.DIN"],
    "GATE_DRV":  ["U1.GPIO7", "R3.1"],
    "GATE":      ["R3.2", "Q1.G", "R2.1"],
    "BUTTON":    ["U1.GPIO8", "SW2.1"],
    "TOUCH12":   ["U1.GPIO1", "PAD12.1"],
    "TOUCH3":    ["U1.GPIO2", "PAD3.1"],
    "TOUCH6":    ["U1.GPIO4", "PAD6.1"],
    "TOUCH9":    ["U1.GPIO5", "PAD9.1"],
}
# Must match the RW_BOARD_SUPERMINI block of firmware/ringwatch/ringwatch.ino
FIRMWARE = {"RING_PIN": 6, "RING_PWR_PIN": 7, "BTN_PIN": 8, "TOUCH_PINS": [1, 2, 4, 5]}


def check():
    seen = {}
    for net, pins in NETS.items():
        assert len(pins) >= 2, f"{net} goes nowhere"
        for p in pins:
            assert p not in seen, f"{p} is on both {seen[p]} and {net}"
            seen[p] = net
    assert seen[f"U1.GPIO{FIRMWARE['RING_PIN']}"] == "RING_DATA"
    assert seen[f"U1.GPIO{FIRMWARE['RING_PWR_PIN']}"] == "GATE_DRV"
    assert seen[f"U1.GPIO{FIRMWARE['BTN_PIN']}"] == "BUTTON"
    for g, n in zip(FIRMWARE["TOUCH_PINS"], ("TOUCH12", "TOUCH3", "TOUCH6", "TOUCH9")):
        assert seen[f"U1.GPIO{g}"] == n
    ino = open(os.path.join(DOCS, "..", "firmware", "ringwatch", "ringwatch.ino"), encoding="utf8").read()
    sect = ino.split("defined(RW_BOARD_SUPERMINI)")[1].split("#elif")[0].split()
    for k in ("RING_PIN", "RING_PWR_PIN", "BTN_PIN"):
        assert int(sect[sect.index(k) + 1]) == FIRMWARE[k], f"{k} differs from the firmware"
    i = sect.index("TOUCH_PINS")
    assert [int(x.strip(",")) for x in sect[i + 1:i + 5]] == FIRMWARE["TOUCH_PINS"]
    print(f"ok: {len(NETS)} nets, {len(seen)} pins, firmware pins match")


RED, BLK, BLU, ORG, PUR, GLD, INK = "#c8281e", "#222222", "#1477a8", "#b35c00", "#6b3fa0", "#a87600", "#1c1c1c"


def draw():
    fig, ax = plt.subplots(figsize=(16, 10))
    ax.set_xlim(0, 160); ax.set_ylim(0, 100); ax.set_aspect("equal"); ax.axis("off")
    T = lambda x, y, s, c=INK, fs=10, ha="left", **k: ax.text(x, y, s, color=c, fontsize=fs, ha=ha, va="center", **k)
    W = lambda pts, c, lw=2.0: ax.plot(*zip(*pts), color=c, lw=lw, solid_joinstyle="round", solid_capstyle="round", zorder=2)
    dot = lambda x, y, c: ax.add_patch(Circle((x, y), .65, color=c, zorder=4))
    box = lambda x, y, w, h, fc="white", ec=INK: ax.add_patch(FancyBboxPatch((x, y), w, h, boxstyle="round,pad=0,rounding_size=1.2", fc=fc, ec=ec, lw=1.6, zorder=3))
    def res(x, y, c, vert=False):
        w, h = (2.2, 6) if vert else (6, 2.2)
        ax.add_patch(Rectangle((x - w / 2, y - h / 2), w, h, fc="white", ec=c, lw=1.6, zorder=3))
    def gnd(x, y):
        for i, w in enumerate((2, 1.25, .5)):
            ax.plot([x - w, x + w], [y - i * .8] * 2, color=BLK, lw=1.8, zorder=3)

    T(4, 96, "Ringwatch v2 circuit", fs=20, weight="bold")
    T(4, 92, "ESP32-S3 SuperMini, 12-LED ring, 4 touch pads, 250 mAh protected LiPo. All ground symbols are joined.", "#555", 10.5)

    # battery and power switch
    box(5, 63, 19, 13, "#fff6e8")
    T(14.5, 72.5, "BAT  LiPo", ha="center", weight="bold"); T(14.5, 69, "3.7 V 250 mAh", ha="center", fs=9)
    T(14.5, 66, "with protection PCB", ha="center", fs=8.5)
    T(22.8, 74.6, "+", RED, 12, "right", zorder=5); T(22.8, 64.5, "−", BLK, 12, "right", zorder=5)
    W([(24, 74), (31, 74)], RED); W([(31, 74), (36.4, 76.2)], RED); W([(37, 74), (54, 74)], RED)
    for x in (31, 37): ax.add_patch(Circle((x, 74), .8, fc="white", ec=RED, lw=1.6, zorder=4))
    T(34, 79, "SW1 slide switch", ha="center", fs=9)
    W([(24, 65), (28, 65), (28, 62)], BLK); gnd(28, 62)

    # board
    box(58, 36, 32, 44, "#e8f5ec", "#245c38")
    T(74, 77, "U1  ESP32-S3 SuperMini", ha="center", weight="bold"); T(74, 73.6, "charges the cell at ~100 mA", ha="center", fs=8.5, c="#245c38")
    T(74, 38.5, "USB-C: charging and upload", ha="center", fs=8.5, c="#245c38")
    left = {"B+": 70, "B−": 66, "GND": 62, "GPIO1": 56, "GPIO2": 52, "GPIO4": 48, "GPIO5": 44}
    for n, y in left.items(): T(59.5, y, n, fs=9.5, zorder=5)
    right = {"GPIO6": 66, "GPIO7": 54, "GPIO8": 44}
    for n, y in right.items(): T(88.5, y, n, fs=9.5, ha="right", zorder=5)
    # VBAT to B+
    W([(50, 74), (50, 70), (58, 70)], RED); dot(50, 74, RED)
    # overwrite the short stub: VBAT rail runs up and across to the ring
    W([(54, 74), (54, 86), (140, 86), (140, 79)], RED); dot(54, 74, RED)
    T(97, 88, "VBAT 3.0–4.2 V, straight from the cell (not the 5V pin)", RED, 10, "center")
    W([(58, 66), (50, 66), (50, 59)], BLK); W([(58, 62), (50, 62)], BLK); dot(50, 62, BLK); gnd(50, 59)

    # touch pads
    for g, n, y in (("GPIO1", "12 o'clock", 56), ("GPIO2", "3 o'clock", 52), ("GPIO4", "6 o'clock", 48), ("GPIO5", "9 o'clock", 44)):
        W([(58, y), (32, y)], GLD)
        ax.add_patch(Rectangle((28, y - 1.4), 4, 2.8, fc="#e2b64a", ec=GLD, lw=1.4, zorder=3))
        T(26.5, y, n, ha="right", fs=9.5)
    T(16, 60, "TOUCH PADS", GLD, 9.5, "center", weight="bold")
    ax.text(5, 39.5, "Foil or copper tape, about 10 mm.\nSeparate short wires, away from the LED wires.", color="#555", fontsize=9, va="center")

    # ring
    ax.add_patch(Circle((132, 67), 11.5, fc="none", ec="#333", lw=15, alpha=.16, zorder=1))
    import math
    for i in range(12):
        a = math.pi / 2 - i * math.pi / 6
        ax.add_patch(Rectangle((132 + 11.5 * math.cos(a) - 1.1, 67 + 11.5 * math.sin(a) - 1.1), 2.2, 2.2, fc="#ffb347" if i in (10,) else "#8a5be0" if i == 2 else "#eeeeee", ec="#444", lw=1, zorder=3))
    T(132, 69, "LED1", ha="center", weight="bold"); T(132, 65.6, "12-LED ring", ha="center", fs=9.5); T(132, 62.8, "WS2812B / SK6812", ha="center", fs=8)
    T(141.5, 80.7, "VCC", RED, 9)
    dot(140, 79, RED); dot(118.5, 66, BLU); T(117.6, 68, "DIN", BLU, 9, "right")
    # data
    W([(90, 66), (118.5, 66)], BLU); res(103, 66, BLU); T(103, 69, "R1  330 Ω", BLU, 9, "center"); T(103, 62.8, "fit at the ring end", "#555", 8, "center")
    # capacitor
    W([(152, 86), (152, 72.6)], RED); W([(140, 86), (152, 86)], RED); dot(140, 86, RED)
    for y in (72.6, 71): ax.plot([149.5, 154.5], [y, y], color=INK, lw=2.4, zorder=3)
    W([(152, 71), (152, 66)], BLK); gnd(152, 66); T(155, 77.5, "C1", fs=9); T(153, 75, "47 µF", fs=8.5)
    # mosfet
    W([(132, 55.5), (132, 48)], BLK); dot(132, 55.5, BLK); T(133.5, 53, "GND", BLK, 9)
    box(124, 34, 16, 14, "#fff1df", ORG); T(132, 42.5, "Q1  AO3400", ha="center", fs=9.5, weight="bold", zorder=5); T(132, 39.6, "ring on/off", ha="center", fs=8.5, zorder=5)
    T(133, 46.6, "D", ORG, 9, zorder=5); T(133, 35.4, "S", ORG, 9, zorder=5); T(125, 41, "G", ORG, 9, zorder=5)
    W([(132, 34), (132, 29)], BLK); gnd(132, 29)
    W([(90, 54), (110, 54), (110, 41), (124, 41)], ORG); res(100, 54, ORG); T(100, 57, "R3  100 Ω", ORG, 9, "center")
    dot(116, 41, ORG); W([(116, 41), (116, 29)], ORG); res(116, 35, ORG, True); T(114, 35, "R2  100 kΩ", ORG, 9, "right"); gnd(116, 29)
    # button
    W([(90, 44), (97, 44), (97, 31)], PUR); W([(97, 25), (97, 21)], BLK); gnd(97, 21)
    for y in (31, 25): ax.add_patch(Circle((97, y), .8, fc="white", ec=PUR, lw=1.6, zorder=4))
    W([(99, 31), (99, 25)], PUR); W([(99, 28), (101, 28)], PUR); T(95, 28, "SW2 button", PUR, 9, "right")

    ax.add_patch(FancyBboxPatch((4, 2.5), 76, 29, boxstyle="round,pad=0,rounding_size=1", fc="#fafafa", ec="#cccccc"))
    notes = ["Before you connect the battery",
             "1. Check your SuperMini has B+ and B− pads and a charger. Some clones do not.",
             "2. Check polarity with a multimeter. There is no reverse-battery protection.",
             "3. Leave the BOOST jumper open. Bridged, it charges at 300 mA: too much for 250 mAh.",
             "4. Use a cell with its own protection PCB. The board has no low-battery cut-off.",
             "5. SW1 must be ON to charge. OFF cuts the cell from everything.",
             "6. If you see 5V on this board while on battery, it is only cell voltage minus a diode.",
             "7. Slide SW1 OFF before uploading code. Unplug after about 3 hours of charging."]
    for i, s in enumerate(notes): T(6, 28.8 - i * 3.4, s, fs=10.5 if i == 0 else 8.6, weight="bold" if i == 0 else "normal")
    for ext in ("svg", "png", "pdf"):
        fig.savefig(os.path.join(DOCS, f"circuit-v2.{ext}"), dpi=130, bbox_inches="tight", facecolor="white")


if __name__ == "__main__":
    check(); draw()
