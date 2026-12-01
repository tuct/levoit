#!/usr/bin/env python3
"""Wiring diagrams on a device's own board photo.

    pip install pillow numpy
    python tools/wiring_diagrams.py devices/levoit-oasismist-450s

Reads `wiring.json` in the device folder and writes, next to it in images/:

    wiring-xiao-c3.jpg   an added Seeed XIAO ESP32-C3: power, GND, the MCU link,
                         and EN of the original module tied to GND
    wiring-xiao-s3.jpg   the same for a Seeed XIAO ESP32-S3
    wiring-flash.jpg     a USB-UART adapter on the original module's UART0, to
                         back up or flash it; IO0 and EN touched to GND by hand

The board points in wiring.json are pixel positions in the photo, of points
measured or used on a unit; say where they come from in the device's guide.
The XIAO is the photo in docs/images/xiao, seen from below.
"""

from __future__ import annotations

import json
from pathlib import Path
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFont

REPO = Path(__file__).resolve().parents[1]
XIAO_DIR = REPO / "docs" / "images" / "xiao"

K = 2  # drawn at 2x, saved at 1x
W, H = 1800, 900
FONTS = {
    False: ("C:/Windows/Fonts/segoeui.ttf", "DejaVuSans.ttf"),
    True: ("C:/Windows/Fonts/segoeuib.ttf", "DejaVuSans-Bold.ttf"),
}
INK = (33, 33, 33)
MUTED = (100, 110, 120)
COL = {
    "red": (211, 47, 47),
    "black": (30, 30, 30),
    "blue": (25, 118, 210),
    "yellow": (245, 185, 0),
    "grey": (140, 140, 140),
    "purple": (123, 31, 162),
    "green": (0, 200, 83),
}
TAG_FILL = {"yellow": (255, 213, 79)}
TAG_INK = {"yellow": INK}

# The XIAO from below, USB at the top: left row 5V, GND, 3V3, D10..D7; right row D0..D6
LEFT = ["5V", "GND", "3V3", "D10", "D9", "D8", "D7"]
RIGHT = ["D0", "D1", "D2", "D3", "D4", "D5", "D6"]
ROWS = [0.127, 0.251, 0.375, 0.499, 0.624, 0.748, 0.872]  # pin rows as a share of the board, without USB
CHIP = {"c3": "Seeed XIAO ESP32-C3", "s3": "Seeed XIAO ESP32-S3"}
GPIO = {
    "c3": {"D0": 2, "D1": 3, "D2": 4, "D3": 5, "D4": 6, "D5": 7, "D6": 21, "D7": 20, "D8": 8, "D9": 9, "D10": 10},
    "s3": {"D0": 1, "D1": 2, "D2": 3, "D3": 4, "D4": 5, "D5": 6, "D6": 43, "D7": 44, "D8": 7, "D9": 8, "D10": 9},
}


def font(size: float, bold: bool = False) -> ImageFont.FreeTypeFont:
    for name in FONTS[bold]:
        try:
            return ImageFont.truetype(name, int(size * K))
        except OSError:
            continue
    raise SystemExit("no font found: install DejaVu Sans")


class Canvas:
    def __init__(self) -> None:
        self.img = Image.new("RGB", (W * K, H * K), (255, 255, 255))
        self.g = ImageDraw.Draw(self.img)

    def s(self, *v: float) -> tuple[int, ...]:
        return tuple(int(round(x * K)) for x in v)

    def _dashes(self, pts, fill, width):
        for (x0, y0), (x1, y1) in zip(pts, pts[1:]):
            n = max(1, int(max(abs(x1 - x0), abs(y1 - y0)) / 12))
            for i in range(0, n, 2):
                t0, t1 = i / n, min(1, (i + 1) / n)
                self.g.line(self.s(x0 + (x1 - x0) * t0, y0 + (y1 - y0) * t0, x0 + (x1 - x0) * t1, y0 + (y1 - y0) * t1), fill=fill, width=width * K)

    def wire(self, pts, colour: str, dashed: bool = False, width: int = 6) -> None:
        c = COL[colour]
        edge = (255, 255, 255) if colour == "black" or dashed else tuple(max(0, v - 80) for v in c)
        if dashed:
            self._dashes(pts, edge, width + 4)
            self._dashes(pts, c, width)
            return
        for fill, w in ((edge, width + 4), (c, width)):
            for a, b in zip(pts, pts[1:]):
                self.g.line(self.s(*a, *b), fill=fill, width=w * K)
            for p in pts[1:-1]:
                r = w / 2
                self.g.ellipse(self.s(p[0] - r, p[1] - r, p[0] + r, p[1] + r), fill=fill)

    def ring(self, p, colour: str, r: float = 11) -> None:
        box = self.s(p[0] - r, p[1] - r, p[0] + r, p[1] + r)
        self.g.ellipse(box, outline=(255, 255, 255), width=6 * K)
        self.g.ellipse(box, outline=COL[colour], width=3 * K)

    def tag(self, p, text: str, colour: str, anchor: str = "lm", size: float = 13) -> None:
        f = font(size, True)
        l, t, r, b = self.g.textbbox(self.s(*p), text, font=f, anchor=anchor)
        pad = 5 * K
        self.g.rounded_rectangle((l - pad, t - pad, r + pad, b + pad), radius=6 * K, fill=TAG_FILL.get(colour, COL[colour]), outline=(255, 255, 255), width=K)
        self.g.text(self.s(*p), text, font=f, fill=TAG_INK.get(colour, (255, 255, 255)), anchor=anchor)

    def text(self, p, text: str, size: float = 14, bold: bool = False, fill=INK, anchor: str = "la") -> None:
        self.g.text(self.s(*p), text, font=font(size, bold), fill=fill, anchor=anchor)

    def legend(self, x: float, y: float, rows) -> float:
        for colour, text in rows:
            self.g.rectangle(self.s(x, y - 6, x + 24, y + 6), fill=COL[colour])
            self.text((x + 36, y), text, 15, anchor="lm")
            y += 30
        return y

    def save(self, path: Path) -> None:
        self.img.resize((W, H), Image.LANCZOS).save(path, quality=90, optimize=True, progressive=True)


class Board:
    """The device's photo, cropped and placed; points in canvas coordinates."""

    def __init__(self, cv: Canvas, folder: Path, spec: dict, x0: float, y0: float, width: float) -> None:
        photo = Image.open(folder / spec["photo"]).convert("RGB").crop(tuple(spec["crop"]))
        self.scale = width / photo.width
        cv.img.paste(photo.resize((round(photo.width * self.scale * K), round(photo.height * self.scale * K)), Image.LANCZOS), cv.s(x0, y0))
        self.x0, self.y0, self.cx0, self.cy0 = x0, y0, spec["crop"][0], spec["crop"][1]
        self.box = (x0, y0, x0 + photo.width * self.scale, y0 + photo.height * self.scale)
        self.points = spec["points"]

    def at(self, name: str) -> tuple[float, float]:
        x, y = self.points[name]["at"]
        return (self.x0 + (x - self.cx0) * self.scale, self.y0 + (y - self.cy0) * self.scale)

    def label(self, cv: Canvas, name: str, colour: str, text: str | None = None) -> None:
        p = self.points[name]
        x, y = self.at(name)
        dx, dy, anchor = p.get("tag", [16, 0, "lm"])
        cv.tag((x + dx, y + dy), text or p.get("tag_text", p["label"]), colour, anchor)


def place_xiao(cv: Canvas, chip: str, x0: float, y0: float, height: float):
    cut = Image.open(XIAO_DIR / f"xiao-esp32{chip}-bottom.png").convert("RGBA")
    scale = height / cut.height
    cut = cut.resize((round(cut.width * scale * K), round(cut.height * scale * K)), Image.LANCZOS)
    cv.img.paste(cut, cv.s(x0, y0), cut)
    alpha = np.asarray(cut)[..., 3] > 128
    # the board without its pins (left / right) and the USB socket (top): the
    # rows and columns that are mostly board
    cols = np.nonzero(alpha.sum(axis=0) > 0.6 * alpha.sum(axis=0).max())[0]
    rows = np.nonzero(alpha.sum(axis=1) > 0.6 * alpha.sum(axis=1).max())[0]
    bx0, bx1 = cols.min() / K + x0, cols.max() / K + x0
    by0, by1 = rows.min() / K + y0, rows.max() / K + y0
    pins = {n: (bx0 - 4, by0 + f * (by1 - by0)) for n, f in zip(LEFT, ROWS)}
    pins.update({n: (bx1 + 4, by0 + f * (by1 - by0)) for n, f in zip(RIGHT, ROWS)})
    return pins, (bx0, by0, bx1, by1)


def add_esp(folder: Path, spec: dict, chip: str) -> None:
    pins_of = spec["xiao"][chip]
    rx, tx = pins_of["rx"], pins_of["tx"]
    cv = Canvas()
    cv.text((40, 24), f"{spec['title']}: add a {CHIP[chip]}", 28, True)
    power = spec["power"]
    supply = " or ".join(f"{p['volts']} from {p['name']}" for p in power)
    cv.text((40, 66), f"The original module stays on the board with EN tied to GND. One supply only: {supply}.", 16, fill=MUTED)
    board = Board(cv, folder, spec, 40, 260, 1080)
    pins, (bx0, by0, bx1, by1) = place_xiao(cv, chip, 1290, 300, 380)
    px0, py0, px1, py1 = board.box

    # power and GND over the top, to the XIAO's left row; leftmost point on
    # the highest lane, rightmost drop to the topmost pin
    feeds = [(p["point"], "5V" if p["volts"] == "5 V" else "3V3", "grey" if p.get("alternative") else "red", bool(p.get("alternative"))) for p in power]
    feeds.append((spec["gnd"]["point"], "GND", "black", False))
    order = {"5V": 0, "GND": 1, "3V3": 2}
    # an alternative supply (dashed) on the highest lane, the rest left to right
    by_point = sorted(feeds, key=lambda f: (not f[3], board.at(f[0])[0]))
    lanes = {f[0]: 135 + 25 * i for i, f in enumerate(by_point)}
    for point, pin, colour, dashed in feeds:
        sx, sy = board.at(point)
        drop = bx0 - 40 - 30 * order[pin]
        py = pins[pin][1]
        cv.wire([(sx, sy), (sx, lanes[point]), (drop, lanes[point]), (drop, py), (pins[pin][0], py)], colour, dashed)
    # the MCU link under the XIAO to its right row; the two cross once: the TX/RX swap
    mtx, mrx = board.at("MCU_TX"), board.at("MCU_RX")
    low1, low2 = by1 + 45, by1 + 75
    cv.wire([mtx, (px1 + 30, mtx[1]), (px1 + 30, low1), (bx1 + 45, low1), (bx1 + 45, pins[rx][1]), pins[rx]], "blue")
    cv.wire([mrx, (px1 + 55, mrx[1]), (px1 + 55, low2), (bx1 + 80, low2), (bx1 + 80, pins[tx][1]), pins[tx]], "yellow")
    # EN to GND on the board
    en, gp = board.at("EN"), board.at(spec["en_gnd"])
    cv.wire([en, (en[0], gp[1]), gp], "black")

    for point, _pin, colour, _dashed in feeds:
        cv.ring(board.at(point), colour)
        board.label(cv, point, colour)
    for point, colour in (("MCU_TX", "blue"), ("MCU_RX", "yellow")):
        cv.ring(board.at(point), colour)
        board.label(cv, point, colour)
    cv.ring(en, "black")
    cv.ring(gp, "black")
    board.label(cv, "EN", "black", "EN → GND")
    board.label(cv, spec["en_gnd"], "black")
    for name, colour in (("5V", "grey"), ("GND", "black"), ("3V3", "red")):
        if any(f[1] == name for f in feeds):
            cv.tag((bx0 + 12, pins[name][1]), name, colour, "lm", 12)
    cv.tag((bx1 - 12, pins[rx][1]), f"{rx} RX", "blue", "rm", 12)
    cv.tag((bx1 - 12, pins[tx][1]), f"{tx} TX", "yellow", "rm", 12)
    cv.text(((bx0 + bx1) / 2, low2 + 30), f"{CHIP[chip]}, seen from below", 15, True, anchor="mt")

    pts = spec["points"]
    rows = []
    for p in power:
        pin = "5V" if p["volts"] == "5 V" else "3V3"
        rows.append(("grey" if p.get("alternative") else "red", f"{'or ' if p.get('alternative') else ''}{p['volts']}: {p['name']} → {pin}{' (not both)' if p.get('alternative') else ''}"))
    rows += [
        ("black", f"GND: {spec['gnd']['name']} → GND"),
        ("blue", f"{pts['MCU_TX']['label']} → {rx} (GPIO{GPIO[chip][rx]}, RX)"),
        ("yellow", f"{tx} (GPIO{GPIO[chip][tx]}, TX) → {pts['MCU_RX']['label']}"),
        ("black", f"EN → {pts[spec['en_gnd']]['label']}: holds the original module in reset"),
    ]
    y = cv.legend(40, py1 + 30, rows)
    cv.text((40, y + 10), f"{spec['source']} XIAO pins: the -{chip} config.", 13, fill=MUTED)
    cv.save(folder / "images" / f"wiring-xiao-{chip}.jpg")


def flash(folder: Path, spec: dict) -> None:
    f = spec["flash"]
    cv = Canvas()
    cv.text((40, 24), f"{spec['title']}: back up or flash the original ESP32", 28, True)
    cv.text((40, 66), "A 3.3 V USB-UART adapter on the module's UART0, unit unplugged from mains. Hold IO0 to GND, tap EN to GND: download mode.", 16, fill=MUTED)
    board = Board(cv, folder, spec, 40, 260, 1080)
    px0, py0, px1, py1 = board.box
    ax0, ay0, ax1, ay1 = 1330, 300, 1640, 540
    cv.g.rounded_rectangle(cv.s(ax0, ay0, ax1, ay1), radius=14 * K, fill=(38, 50, 56), outline=(0, 0, 0), width=2 * K)
    cv.g.rounded_rectangle(cv.s(ax1 - 4, ay0 + 80, ax1 + 50, ay0 + 150), radius=6 * K, fill=(176, 190, 197), outline=(90, 100, 105), width=2 * K)
    cv.text((ax1 + 23, ay0 + 115), "USB", 12, True, anchor="mm")
    cv.text(((ax0 + ax1) / 2 + 20, ay1 - 30), "USB-UART adapter, 3.3 V", 14, True, fill=(236, 239, 241), anchor="mm")
    rows = {"GND": ay0 + 40, "3V3": ay0 + 80, "RX": ay0 + 140, "TX": ay0 + 172}
    for name, y in rows.items():
        cv.g.rectangle(cv.s(ax0 - 6, y - 8, ax0 + 10, y + 8), fill=(214, 175, 90), outline=INK, width=K)
        cv.text((ax0 + 18, y), name, 14, True, fill=(236, 239, 241), anchor="lm")
    gnd, v33 = spec["gnd"]["point"], f["power"]
    first, second = sorted((gnd, v33), key=lambda p: board.at(p)[0])
    lanes = {first: 160, second: 185}
    for point, pin, colour, drop in ((gnd, "GND", "black", ax0 - 40), (v33, "3V3", "red", ax0 - 70)):
        sx, sy = board.at(point)
        cv.wire([(sx, sy), (sx, lanes[point]), (drop, lanes[point]), (drop, rows[pin]), (ax0 - 6, rows[pin])], colour)
    tx0, rx0 = board.at(f["txd0"]), board.at(f["rxd0"])
    cv.wire([tx0, (ax0 - 110, tx0[1]), (ax0 - 110, rows["RX"]), (ax0 - 6, rows["RX"])], "blue")
    cv.wire([rx0, (ax0 - 140, rx0[1]), (ax0 - 140, rows["TX"]), (ax0 - 6, rows["TX"])], "yellow")
    # IO0 and EN are done by hand against a GND point: dotted, not wires
    io, en, touch = board.at(f["io0"]), board.at("EN"), board.at(f["touch"])
    cv.wire([io, (touch[0] + 14, io[1]), (touch[0] + 14, touch[1] + 12)], "purple", dashed=True, width=5)
    cv.wire([en, (en[0], touch[1]), (touch[0] - 12, touch[1])], "green", dashed=True, width=5)
    for point, colour in ((gnd, "black"), (v33, "red"), (f["txd0"], "blue"), (f["rxd0"], "yellow"), (f["io0"], "purple"), ("EN", "green"), (f["touch"], "black")):
        cv.ring(board.at(point), colour)
    board.label(cv, gnd, "black")
    board.label(cv, v33, "red")
    board.label(cv, f["txd0"], "blue")
    board.label(cv, f["rxd0"], "yellow")
    touch_label = spec["points"][f["touch"]]["label"]
    short = spec["points"][f["touch"]].get("short", touch_label)
    board.label(cv, f["io0"], "purple", f"IO0: hold to the {short}")
    board.label(cv, "EN", "green", f"EN: tap to the {short}")
    board.label(cv, f["touch"], "black")
    pts = spec["points"]
    v33_name = next(p["name"] for p in spec["power"] if p["point"] == v33)
    y = cv.legend(40, py1 + 30, [
        ("red", f"3.3 V: {v33_name} → adapter 3V3"),
        ("black", f"GND: {spec['gnd']['name']} → adapter GND"),
        ("blue", f"{pts[f['txd0']]['label']} pad → adapter RX"),
        ("yellow", f"adapter TX → {pts[f['rxd0']]['label']} pad"),
        ("purple", f"by hand: hold IO0 against the {touch_label} ..."),
        ("green", "... and tap EN against it once: the module starts in its ROM bootloader"),
    ])
    cv.text((40, y + 10), "esptool --chip esp32 --before no-reset --after no-reset read-flash 0 ALL stock.bin   (twice, and compare)", 14, True, fill=MUTED)
    cv.save(folder / "images" / "wiring-flash.jpg")


def main(argv: list[str]) -> int:
    if not argv:
        print(__doc__)
        return 2
    for arg in argv:
        folder = Path(arg)
        spec = json.loads((folder / "wiring.json").read_text(encoding="utf-8"))
        for chip in spec.get("xiao", {}):
            add_esp(folder, spec, chip)
        if "flash" in spec:
            flash(folder, spec)
        print(f"{folder}: done")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
