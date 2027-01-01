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
                         (flash.boot "power": IO0 only, held at power-on)

The board points in wiring.json are pixel positions in the photo, of points
measured or used on a unit; say where they come from in the device's guide.
The XIAO is the photo in docs/images/xiao, seen from below.
"""

from __future__ import annotations

from itertools import combinations, permutations
import json
import math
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
    def __init__(self, height: int = H) -> None:
        self.h = height
        self.img = Image.new("RGB", (W * K, height * K), (255, 255, 255))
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

    def resistor(self, p, text: str, vertical: bool = False) -> None:
        """A resistor centred on p, over a wire, with its value beside it."""
        w, h = (16, 44) if vertical else (44, 16)
        x, y = p
        self.g.rounded_rectangle(self.s(x - w / 2, y - h / 2, x + w / 2, y + h / 2), radius=3 * K, fill=(245, 236, 215), outline=INK, width=2 * K)
        if vertical:
            self.text((x + 16, y), text, 14, True, anchor="lm")
        else:
            self.text((x, y + 12), text, 14, True, anchor="mt")

    def legend(self, x: float, y: float, rows) -> float:
        for colour, text in rows:
            self.g.rectangle(self.s(x, y - 6, x + 24, y + 6), fill=COL[colour])
            self.text((x + 36, y), text, 15, anchor="lm")
            y += 30
        return y

    def save(self, path: Path) -> None:
        self.img.resize((W, self.h), Image.LANCZOS).save(path, quality=90, optimize=True, progressive=True)


def turn(x: float, y: float, w: int, h: int, rotate: int) -> tuple[float, float]:
    """A point of a w x h photo after turning it `rotate` degrees counter-clockwise."""
    if rotate == 90:
        return y, w - x
    if rotate == 180:
        return w - x, h - y
    if rotate == 270:
        return h - y, x
    if rotate:
        # any other angle: about the centre, onto the expanded photo
        r = math.radians(rotate)
        cw, sw = abs(math.cos(r)), abs(math.sin(r))
        big_w, big_h = w * cw + h * sw, w * sw + h * cw
        dx, dy = x - w / 2, y - h / 2
        return dx * math.cos(r) + dy * math.sin(r) + big_w / 2, -dx * math.sin(r) + dy * math.cos(r) + big_h / 2
    return x, y


def square(rotate) -> bool:
    return rotate in (0, 90, 180, 270)


def cropped_size(folder: Path, spec: dict) -> tuple[float, float]:
    """Width and height of the crop once the photo is turned."""
    with Image.open(folder / spec["photo"]) as im:
        w, h = im.size
    x0, y0, x1, y1 = spec["crop"]
    if not square(spec.get("rotate", 0)):
        return x1 - x0, y1 - y0  # crop in pixels of the turned photo
    a, b = turn(x0, y0, w, h, spec.get("rotate", 0)), turn(x1, y1, w, h, spec.get("rotate", 0))
    return abs(b[0] - a[0]), abs(b[1] - a[1])


class Board:
    """The device's photo, turned so the ESP's antenna points up, cropped and
    placed; points in canvas coordinates.

    `at` and `crop` in wiring.json are pixels of the photo as it is in the
    repo; `rotate` (0, 90, 180, 270, counter-clockwise) turns photo and points.
    """

    def __init__(self, cv: Canvas, folder: Path, spec: dict, x0: float, y0: float, width: float) -> None:
        photo = Image.open(folder / spec["photo"]).convert("RGB")
        self.w, self.h = photo.size
        self.rotate = spec.get("rotate", 0)
        if self.rotate:
            photo = photo.rotate(self.rotate, expand=True, resample=Image.BICUBIC if not square(self.rotate) else Image.NEAREST, fillcolor=(255, 255, 255))
        cx0, cy0, cx1, cy1 = spec["crop"]
        if square(self.rotate):
            a, b = self._turn(cx0, cy0), self._turn(cx1, cy1)
            box = (min(a[0], b[0]), min(a[1], b[1]), max(a[0], b[0]), max(a[1], b[1]))
        else:
            # any other angle (a module set diagonally): crop in turned pixels
            box = (cx0, cy0, cx1, cy1)
        photo = photo.crop(tuple(int(round(v)) for v in box))
        self.scale = width / photo.width
        cv.img.paste(photo.resize((round(photo.width * self.scale * K), round(photo.height * self.scale * K)), Image.LANCZOS), cv.s(x0, y0))
        self.x0, self.y0, self.cx0, self.cy0 = x0, y0, box[0], box[1]
        self.box = (x0, y0, x0 + photo.width * self.scale, y0 + photo.height * self.scale)
        self.points = spec["points"]
        self.fixed = {}  # points on a panel: canvas coordinates

    def _turn(self, x: float, y: float) -> tuple[float, float]:
        return turn(x, y, self.w, self.h, self.rotate)

    def at(self, name: str) -> tuple[float, float]:
        if name in self.fixed:
            return self.fixed[name]
        x, y = self._turn(*self.points[name]["at"])
        return (self.x0 + (x - self.cx0) * self.scale, self.y0 + (y - self.cy0) * self.scale)

    def via(self, name: str) -> list[tuple[float, float]]:
        """A point's optional `via`: photo pixels the wire from it passes first,
        to keep it off a neighbouring pad."""
        out = []
        for vx, vy in self.points[name].get("via", []):
            x, y = self._turn(vx, vy)
            out.append((self.x0 + (x - self.cx0) * self.scale, self.y0 + (y - self.cy0) * self.scale))
        # `jog`: then canvas offsets from the point, easier to write than photo pixels
        px, py = self.at(name)
        out += [(px + dx, py + dy) for dx, dy in self.points[name].get("jog", [])]
        return out

    def label(self, cv: Canvas, name: str, colour: str, text: str | None = None) -> None:
        p = self.points[name]
        if "tag" in p and p["tag"] is None:
            return  # "tag": null, the photo's own silkscreen names it
        x, y = self.at(name)
        dx, dy, anchor = p.get("tag", [16, 0, "lm"])
        cv.tag((x + dx, y + dy), text or p.get("tag_text", p["label"]), colour, anchor)


def layout(folder: Path, spec: dict, extra: int = 0) -> tuple[float, int]:
    """The photo's width on the canvas, and a canvas tall enough for it and the legend.

    `layout` in wiring.json: board_width (default 1080), xiao_x, adapter_x,
    board_y (default 260: the photo's top; lower it to make room for magnifiers).
    """
    width = spec.get("layout", {}).get("board_width", 1080)
    cw, ch = cropped_size(folder, spec)
    height = width * ch / cw
    return width, max(H, int(board_top(spec) + height + extra + 30 + 7 * 30 + 50))


def board_top(spec: dict) -> float:
    return spec.get("layout", {}).get("board_y", 260)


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


GAP = 20  # centre to centre: a wire with its edge is 10 wide, the gap at least one wire


def _segments(pts):
    return list(zip(pts, pts[1:]))


def _touch(a, b, c, d) -> bool:
    """Segments ab and cd cross or touch."""
    def side(p, q, r):
        v = (q[0] - p[0]) * (r[1] - p[1]) - (q[1] - p[1]) * (r[0] - p[0])
        return 0 if abs(v) < 1e-6 else (1 if v > 0 else -1)

    def on(p, q, r):
        return min(p[0], q[0]) - 1e-6 <= r[0] <= max(p[0], q[0]) + 1e-6 and min(p[1], q[1]) - 1e-6 <= r[1] <= max(p[1], q[1]) + 1e-6

    o1, o2, o3, o4 = side(a, b, c), side(a, b, d), side(c, d, a), side(c, d, b)
    if o1 != o2 and o3 != o4:
        return True
    return (o1 == 0 and on(a, b, c)) or (o2 == 0 and on(a, b, d)) or (o3 == 0 and on(c, d, a)) or (o4 == 0 and on(c, d, b))


def _close(a, b, c, d) -> bool:
    """Parallel segments nearer than GAP along more than GAP of their length."""
    for i in (0, 1):
        j = 1 - i
        if a[j] == b[j] and c[j] == d[j]:
            lo = max(min(a[i], b[i]), min(c[i], d[i]))
            hi = min(max(a[i], b[i]), max(c[i], d[i]))
            return abs(a[j] - c[j]) < GAP and hi - lo > GAP
    return False


def _hits(box, a, b) -> bool:
    """Segment ab passes through box (grown by half a wire): Liang-Barsky clipping."""
    l, t, r, bt = box[0] - 4, box[1] - 4, box[2] + 4, box[3] + 4
    dx, dy = b[0] - a[0], b[1] - a[1]
    lo, hi = 0.0, 1.0
    for p_, q_ in ((-dx, a[0] - l), (dx, r - a[0]), (-dy, a[1] - t), (dy, bt - a[1])):
        if p_ == 0:
            if q_ < 0:
                return False
        else:
            u = q_ / p_
            if p_ < 0:
                lo = max(lo, u)
            else:
                hi = min(hi, u)
            if lo > hi:
                return False
    return True


def problems(wires, boxes) -> list[str]:
    """What a set of wires gets wrong: crossings, gaps narrower than a wire,
    wires under a tag or over another point. wires: (name, net, points it
    starts or ends on, polyline); boxes: (name, point it belongs to or None, box)."""
    out = []
    for (na, neta, _ea, pa), (nb, netb, _eb, pb) in combinations(wires, 2):
        if neta == netb:
            continue
        for s in _segments(pa):
            for t in _segments(pb):
                if _touch(*s, *t):
                    out.append(f"{na} crosses {nb}")
                elif _close(*s, *t):
                    out.append(f"{na} too close to {nb}")
    for name, owner, box in boxes:
        for wn, _net, ends, pts in wires:
            if owner is not None and owner in ends:
                continue
            if any(_hits(box, *s) for s in _segments(pts)):
                out.append(f"{wn} under {name}")
    return out


def _score(found, wires) -> float:
    length = sum(abs(b[0] - a[0]) + abs(b[1] - a[1]) for *_x, pts in wires for a, b in _segments(pts))
    return 1000 * len(found) + length


def point_boxes(cv: Canvas, board: Board, names, texts: dict | None = None) -> list:
    """The ring and the tag of each named point, as boxes for `problems`."""
    out = []
    for name in sorted(names):
        p = board.points[name]
        x, y = board.at(name)
        out.append((f"point {name}", name, (x - 11, y - 11, x + 11, y + 11)))
        if "tag" in p and p["tag"] is None:
            continue
        dx, dy, anchor = p.get("tag", [16, 0, "lm"])
        text = (texts or {}).get(name) or p.get("tag_text", p["label"])
        l, t, r, b = cv.g.textbbox(cv.s(x + dx, y + dy), text, font=font(13, True), anchor=anchor)
        out.append((f"tag {name}", None, (l / K - 5, t / K - 5, r / K + 5, b / K + 5)))
    return out


def route_sides(cv: Canvas, board: Board, spec: dict, chip: str, pins, xiao, feeds) -> float:
    """layout route "sides": power and GND leave their points to the left, down
    the margin and along under the photo into the XIAO's left row; the MCU link
    leaves to the right, over the XIAO's USB end into its right row; EN to GND on
    the board. A UART pin in the XIAO's left row (the Philips configs' D7 to D10)
    goes the power way, round underneath. Every lane order is tried; the one
    with the fewest crossings, narrow gaps and wires under tags wins, and what
    is left is printed."""
    bx0, by0, bx1, by1 = xiao
    px0, py0, px1, py1 = board.box
    rx, tx = spec["xiao"][chip]["rx"], spec["xiao"][chip]["tx"]
    link = (("MCU_TX", rx, "blue"), ("MCU_RX", tx, "yellow"))
    feeds = feeds + [(point, pin, colour, False) for point, pin, colour in link if pin in LEFT]
    right = [(point, pin, colour) for point, pin, colour in link if pin not in LEFT]
    en_gnd = spec["en_gnd"]

    also = {a for p in ("MCU_TX", "MCU_RX") for a in board.points[p].get("also", [])}
    boxes = point_boxes(cv, board, {f[0] for f in feeds} | {"MCU_TX", "MCU_RX", "EN", en_gnd} | also, {"EN": "EN → GND"})

    n = len(feeds)
    cols = [px0 - 25 - 25 * k for k in range(n)]  # 0 nearest the photo
    lanes = [py1 + 35 + 25 * k for k in range(n)]  # 0 nearest the photo
    drops = [bx0 - 40 - 30 * k for k in range(n)]  # 0 nearest the XIAO
    starts = [[board.at(f[0]), *board.via(f[0])] for f in feeds]
    # layout.power_exit "down": power pads near the photo's bottom edge drop
    # straight down to their lane instead of going round the left margin
    straight_down = spec.get("layout", {}).get("power_exit") == "down"

    def power(rank, drop):
        out = []
        for i, (point, pin, _colour, _dashed) in enumerate(feeds):
            s = starts[i]
            c, l, d, py = cols[rank[i]], lanes[rank[i]], drops[drop[i]], pins[pin][1]
            turn = [(s[-1][0], l)] if straight_down else [(c, s[-1][1]), (c, l)]
            out.append((f"{point} wire", pin, {point}, [*s, *turn, (d, l), (d, py), pins[pin]]))
        return out

    best = min((power(r, d) for r in permutations(range(n)) for d in permutations(range(n))), key=lambda w: _score(problems(w, boxes), w))

    top = min(py0 + 40, by0)
    dcols, tops, rcols = [px1 + 30, px1 + 60], [top - 25, top - 50], [bx1 + 45, bx1 + 80]

    def data(a, b, c):
        out = []
        for k, (point, pin, _colour) in enumerate(right):
            s = [board.at(point), *board.via(point)]
            x, y, r = dcols[a[k]], tops[b[k]], rcols[c[k]]
            out.append((f"{point} wire", point, {point}, [*s, (x, s[-1][1]), (x, y), (r, y), (r, pins[pin][1]), pins[pin]]))
        return out

    two = list(permutations(range(len(right))))
    if right:
        best += min((data(a, b, c) for a in two for b in two for c in two), key=lambda w: _score(problems(best + w, boxes), w))

    en, gp = board.at("EN"), board.at(en_gnd)
    via = board.via("EN")
    if via:
        ens = [[en, *via, gp]]
    else:
        ens = [[en, (gp[0], en[1]), gp], [en, (en[0], gp[1]), gp]]
        for x in (max(en[0], gp[0]) + 30, min(en[0], gp[0]) - 30):
            for y in (min(en[1], gp[1]) - 30, max(en[1], gp[1]) + 30):
                ens += [[en, (x, en[1]), (x, y), (gp[0], y), gp], [en, (en[0], y), (x, y), (x, gp[1]), gp]]
    best += min(([("EN wire", "GND", {"EN", en_gnd}, w)] for w in ens), key=lambda w: _score(problems(best + w, boxes), w))

    # `rx_divider` {top, bottom: [values]}: a resistor in the MCU TX wire right
    # of the photo, and the bottom ones from there to the XIAO's GND wire
    divider, branch = spec.get("rx_divider"), None
    if divider:
        tx_line = next(w[3] for w in best if w[0] == "MCU_TX wire")
        gnd_line = next(w[3] for w in best if w[1] == "GND" and w[0] != "EN wire")
        node, after = tx_line[-5], tx_line[-4]  # up or down to the lane over the XIAO, then along it
        node = (after[0] if node[0] == after[0] else node[0], max(node[1], after[1]))
        column = gnd_line[-2][0]
        foot = gnd_line[-2][1] + 60 + 80 * len(divider["bottom"])
        branch = [node, (node[0], foot), (column, foot)]
        # checked in two halves: above the resistors it is MCU TX, below GND
        half = foot - 40
        best_check = best + [
            ("divider", "MCU_TX", {"MCU_TX"}, [node, (node[0], half)]),
            ("divider", "GND", {spec["gnd"]["point"]}, branch[1:]),
        ]
        for warning in sorted(set(problems(best_check, boxes)) - set(problems(best, boxes))):
            print(f"  {spec['title']} {chip}: {warning}")

    for warning in sorted(set(problems(best, boxes))):
        print(f"  {spec['title']} {chip}: {warning}")
    colours = [(f[2], f[3]) for f in feeds] + [(colour, False) for _p, _pin, colour in right] + [("black", False)]
    for (_name, _net, _ends, line), (colour, dashed) in zip(best, colours):
        cv.wire(line, colour, dashed)
    if divider:
        (nx, ny), (_x, foot), (column, _y) = branch
        first = ny + 70
        cv.wire([(nx, ny), (nx, first)], "blue")
        cv.wire([(nx, first), (nx, foot), (column, foot)], "black")
        for i, value in enumerate(divider["bottom"]):
            cv.resistor((nx, first + 80 * i), value, vertical=True)
        for x, y, colour in ((nx, ny, "blue"), (column, foot, "black")):
            cv.g.ellipse(cv.s(x - 8, y - 8, x + 8, y + 8), fill=COL[colour], outline=(255, 255, 255), width=K)
        start = tx_line[-6]
        cv.resistor((nx - 90, start[1]), divider["top"])
    return lanes[-1]


def magnifier(cv: Canvas, folder: Path, board: Board, m: dict, colours: dict) -> None:
    """A close-up of pads too small on the board photo: a ring round them on the
    board, lines to the inset, and the inset with the pads ringed and named.

    m: photo, rotate (degrees counter-clockwise, any angle), crop and the
    points' `at` in pixels of the turned photo; at [x, y] and width on the canvas.
    """
    photo = Image.open(folder / m["photo"]).convert("RGB")
    if m.get("rotate"):
        photo = photo.rotate(m["rotate"], resample=Image.BICUBIC, expand=True, fillcolor=(255, 255, 255))
    cx0, cy0, cx1, cy1 = m["crop"]
    photo = photo.crop((cx0, cy0, cx1, cy1))
    x0, y0 = m["at"]
    s = m["width"] / photo.width
    x1, y1 = x0 + m["width"], y0 + photo.height * s
    # the ring round the points on the board and the two lines to the inset
    on_board = [board.at(n) for n in m["points"]]
    mx = sum(p[0] for p in on_board) / len(on_board)
    my = sum(p[1] for p in on_board) / len(on_board)
    r = max(math.dist((mx, my), p) for p in on_board) + 22
    near_y = y1 if my > y1 else y0
    for corner in ((x0, near_y), (x1, near_y)):
        d = math.dist((mx, my), corner)
        start = (mx + (corner[0] - mx) * r / d, my + (corner[1] - my) * r / d)
        for fill, w in (((255, 255, 255), 6), (INK, 2)):
            cv.g.line(cv.s(*start, *corner), fill=fill, width=w * K)
    for fill, w in (((255, 255, 255), 6), (INK, 2)):
        cv.g.ellipse(cv.s(mx - r, my - r, mx + r, my + r), outline=fill, width=w * K)
    cv.img.paste(photo.resize((round(m["width"] * K), round(photo.height * s * K)), Image.LANCZOS), cv.s(x0, y0))
    cv.g.rectangle(cv.s(x0 - 3, y0 - 3, x1 + 3, y1 + 3), outline=(255, 255, 255), width=4 * K)
    cv.g.rectangle(cv.s(x0 - 3, y0 - 3, x1 + 3, y1 + 3), outline=INK, width=2 * K)
    for name, p in m["points"].items():
        px, py = x0 + (p["at"][0] - cx0) * s, y0 + (p["at"][1] - cy0) * s
        colour = colours.get(name, "black")
        cv.ring((px, py), colour, 16)
        dx, dy, anchor = p.get("tag", [22, 0, "lm"])
        cv.tag((px + dx, py + dy), p.get("tag_text", board.points[name]["label"]), colour, anchor, 15)


def open_panel(folder: Path, m: dict):
    """A panel's (or magnifier's) photo, turned (any angle) and cropped."""
    photo = Image.open(folder / m["photo"]).convert("RGB")
    if m.get("rotate"):
        photo = photo.rotate(m["rotate"], resample=Image.BICUBIC, expand=True, fillcolor=(255, 255, 255))
    return photo.crop(tuple(m["crop"]))


def panels_height(folder: Path, spec: dict) -> float:
    return sum(30 + open_panel(folder, m).height * m["width"] / open_panel(folder, m).width + 24 for m in spec.get("panels", []))


def place_panels(cv: Canvas, folder: Path, board: Board, spec: dict) -> None:
    """`panels`: a second photo under the board for points the board photo does
    not show (a pad elsewhere on the board, from another photo). Its points are
    wired like board points; `at` and `crop` in pixels of the turned photo."""
    x0, y = board.box[0], board.box[3]
    for m in spec.get("panels", []):
        photo = open_panel(folder, m)
        s = m["width"] / photo.width
        y += 30
        cv.img.paste(photo.resize((round(m["width"] * K), round(photo.height * s * K)), Image.LANCZOS), cv.s(x0, y))
        h = photo.height * s
        cv.g.rectangle(cv.s(x0 - 3, y - 3, x0 + m["width"] + 3, y + h + 3), outline=INK, width=2 * K)
        cv.text((x0 + m["width"] + 14, y + 4), m.get("caption", ""), 14, True, fill=MUTED)
        for name, p in m["points"].items():
            board.fixed[name] = (x0 + (p[0] - m["crop"][0]) * s, y + (p[1] - m["crop"][1]) * s)
        y += h
        bx0, by0, bx1, by1 = board.box
        board.box = (bx0, by0, max(bx1, x0 + m["width"]), y)


def board_line(cv: Canvas, spec: dict, y: float) -> None:
    """`board` in wiring.json: the board revision the drawing was made on, and
    the photo it was read on, so a newer board can be told apart later."""
    b = spec.get("board")
    if b is None:
        return
    if b.get("version"):
        text = f"Board: {b['version']}, read on {b['read_on']}. Another board revision may put the pads elsewhere."
    else:
        text = "Board version: not read yet (not on the photos). Another board revision may put the pads elsewhere."
    cv.text((40, y), text, 14, True, fill=MUTED)


def add_esp(folder: Path, spec: dict, chip: str) -> None:
    pins_of = spec["xiao"][chip]
    rx, tx = pins_of["rx"], pins_of["tx"]
    down = spec.get("layout", {}).get("data_route") == "down"
    sides = spec.get("layout", {}).get("route") == "sides"
    # power feeds: the supplies, GND, and an alternative supply's own GND
    n_feeds = len(spec["power"]) + 1 + sum(1 for p in spec["power"] if p.get("alternative") and p.get("gnd"))
    n_feeds += sum(1 for pin in (rx, tx) if sides and pin in LEFT)
    width, height = layout(folder, spec, (110 if down else 35 + 25 * n_feeds if sides else 0) + panels_height(folder, spec))
    cv = Canvas(int(height))
    cv.text((40, 24), f"{spec['title']}: add a {CHIP[chip]}", 28, True)
    power = spec["power"]
    supply = " or ".join(f"{p['volts']} from {p['name']}" for p in power)
    cv.text((40, 66), f"The original module stays on the board with EN tied to GND. One supply only: {supply}.", 16, fill=MUTED)
    board_line(cv, spec, 94)
    margin = sides and spec["layout"].get("power_exit") != "down"
    board = Board(cv, folder, spec, 40 + 25 * n_feeds + 20 if margin else 40, board_top(spec), width)
    place_panels(cv, folder, board, spec)
    pins, (bx0, by0, bx1, by1) = place_xiao(cv, chip, spec.get("layout", {}).get("xiao_x", 1290), board_top(spec) + 40, 380)
    px0, py0, px1, py1 = board.box

    # power and GND over the top, to the XIAO's left row; leftmost point on
    # the highest lane, rightmost drop to the topmost pin
    feeds = [(p["point"], "5V" if p["volts"] == "5 V" else "3V3", "grey" if p.get("alternative") else "red", bool(p.get("alternative"))) for p in power]
    feeds.append((spec["gnd"]["point"], "GND", "black", False))
    # an alternative supply can bring its own GND: dashed, on a drop further out
    feeds += [(p["gnd"], "GND", "black", True) for p in power if p.get("alternative") and p.get("gnd")]
    en, gp = board.at("EN"), board.at(spec["en_gnd"])
    if sides:
        low2 = route_sides(cv, board, spec, chip, pins, (bx0, by0, bx1, by1), feeds)
    else:
        order = {"5V": 0, "GND": 1, "3V3": 2}
        # an alternative supply (dashed) on the highest lane, the rest left to right
        by_point = sorted(feeds, key=lambda f: (not f[3], board.at(f[0])[0]))
        lanes = {f[0]: 135 + 25 * i for i, f in enumerate(by_point)}
        for point, pin, colour, dashed in feeds:
            # `via` on a point: photo pixels the wire passes first, to keep it off
            # a neighbouring pad; `exit`: a sideways jog (canvas px) before it turns up
            via = board.via(point)
            sx, sy = via[-1] if via else board.at(point)
            ex = sx + board.points[point].get("exit", 0)
            drop = bx0 - 40 - 30 * (3 if pin == "GND" and dashed else order[pin])
            py = pins[pin][1]
            cv.wire([board.at(point), *via, (ex, sy), (ex, lanes[point]), (drop, lanes[point]), (drop, py), (pins[pin][0], py)], colour, dashed)
        # the MCU link under the XIAO to its pins; the two cross once: the TX/RX swap
        mtx, mrx = board.at("MCU_TX"), board.at("MCU_RX")

        def column(pin: str, deeper: bool) -> float:
            # right row: up beside the XIAO, the deeper lane outside; left row: up
            # left of the power drops, the shallower lane outside
            if pin in LEFT:
                return bx0 - (130 if deeper else 160)
            return bx1 + (80 if deeper else 45)

        if spec.get("layout", {}).get("data_route") == "down":
            # straight down out of the photo, then along under it and the XIAO: the
            # left point on the deeper lane
            tx_deeper = mtx[0] < mrx[0]
            base = max(py1, by1) + 45
            lane_tx, lane_rx = (base + 30, base) if tx_deeper else (base, base + 30)
            r_tx, r_rx = column(rx, tx_deeper), column(tx, not tx_deeper)
            cv.wire([mtx, (mtx[0], lane_tx), (r_tx, lane_tx), (r_tx, pins[rx][1]), pins[rx]], "blue")
            cv.wire([mrx, (mrx[0], lane_rx), (r_rx, lane_rx), (r_rx, pins[tx][1]), pins[tx]], "yellow")
            low2 = base + 30
        else:
            low1, low2 = by1 + 45, by1 + 75
            # a pin on the left row takes the shallower lane; both on the left: the
            # higher pin does
            if rx in LEFT and tx in LEFT:
                tx_deeper = pins[tx][1] < pins[rx][1]
            else:
                tx_deeper = tx in LEFT and rx not in LEFT
            (lt, ct), (lr, cr) = ((low2, 55), (low1, 30)) if tx_deeper else ((low1, 30), (low2, 55))
            r_tx, r_rx = column(rx, tx_deeper), column(tx, not tx_deeper)
            cv.wire([mtx, (px1 + ct, mtx[1]), (px1 + ct, lt), (r_tx, lt), (r_tx, pins[rx][1]), pins[rx]], "blue")
            cv.wire([mrx, (px1 + cr, mrx[1]), (px1 + cr, lr), (r_rx, lr), (r_rx, pins[tx][1]), pins[tx]], "yellow")
        # EN to GND on the board: up or down first, or with en_route "across" sideways first
        across = spec.get("layout", {}).get("en_route") == "across"
        via = board.via("EN")
        if via:
            cv.wire([en, *via, gp], "black")
        else:
            cv.wire([en, (gp[0], en[1]) if across else (en[0], gp[1]), gp], "black")

    colours = {f[0]: f[2] for f in feeds} | {"MCU_TX": "blue", "MCU_RX": "yellow"}
    for m in spec.get("magnifiers", []):
        magnifier(cv, folder, board, m, colours)
    for point, _pin, colour, _dashed in feeds:
        cv.ring(board.at(point), colour)
        if point != spec["en_gnd"]:
            board.label(cv, point, colour)
    for point, colour in (("MCU_TX", "blue"), ("MCU_RX", "yellow")):
        cv.ring(board.at(point), colour)
        board.label(cv, point, colour)
        # `also` on an MCU point: the same signal elsewhere (a module pin),
        # ringed and named in the wire's colour, with no wire to it
        for other in board.points[point].get("also", []):
            cv.ring(board.at(other), colour)
            board.label(cv, other, colour)
    cv.ring(en, "black")
    cv.ring(gp, "black")
    board.label(cv, "EN", "black", "EN → GND")
    board.label(cv, spec["en_gnd"], "black")
    for name, colour in (("5V", "grey"), ("GND", "black"), ("3V3", "red")):
        if any(f[1] == name for f in feeds):
            cv.tag((bx0 + 12, pins[name][1]), name, colour, "lm", 12)
    for pin, text, colour in ((rx, f"{rx} RX", "blue"), (tx, f"{tx} TX", "yellow")):
        if pin in LEFT:
            cv.tag((bx0 + 12, pins[pin][1]), text, colour, "lm", 12)
        else:
            cv.tag((bx1 - 12, pins[pin][1]), text, colour, "rm", 12)
    cv.text(((bx0 + bx1) / 2, max(low2 + 30, by1 + 40) if not (down or sides) else by1 + 20), f"{CHIP[chip]}, seen from below", 15, True, anchor="mt")

    pts = spec["points"]
    rows = []
    for p in power:
        pin = "5V" if p["volts"] == "5 V" else "3V3"
        gnd = f", {spec['points'][p['gnd']]['label']} → GND" if p.get("alternative") and p.get("gnd") else ""
        rows.append(("grey" if p.get("alternative") else "red", f"{'or ' if p.get('alternative') else ''}{p['volts']}: {p['name']} → {pin}{gnd}{' (not both)' if p.get('alternative') else ''}"))
    rows += [
        ("black", f"GND: {spec['gnd']['name']} → GND"),
        ("blue", f"{pts['MCU_TX']['label']} → {rx} (GPIO{GPIO[chip][rx]}, RX)"),
        ("yellow", f"{tx} (GPIO{GPIO[chip][tx]}, TX) → {pts['MCU_RX']['label']}"),
        ("black", f"EN → {pts[spec['en_gnd']]['label']}: holds the original module in reset"),
    ]
    if spec.get("rx_divider"):
        d = spec["rx_divider"]
        rows.append(("blue", f"Divider for {rx}: {d['top']} in the MCU TX wire, then {' + '.join(d['bottom'])} from {rx} to GND. {d['why']}"))
    y = cv.legend(40, low2 + 40 if sides else max(py1, by1) + (150 if down else 30), rows)
    cv.text((40, y + 10), f"{spec['source']} {spec.get('xiao_source', f'XIAO pins: the -{chip} config.')}", 13, fill=MUTED)
    cv.save(folder / "images" / f"wiring-xiao-{chip}.jpg")


def flash_sides(cv: Canvas, board: Board, spec: dict, feeds, adapter, texts: dict, supply=None) -> dict:
    """flash layout route "sides": the four adapter wires leave their pads to
    the right; the adapter's pins are drawn in the order that keeps them apart
    (adapters differ anyway). IO0 and EN go to the touch point on lanes of
    their own. Returns the adapter pin rows.

    supply: the box of a separate 5 V supply, above the adapter or below it
    (its top under the adapter); the feed with pin "+5V" goes to it, and its GND
    joins the adapter's GND wire beside the boxes."""
    f = spec["flash"]
    ax0, ay0, _ax1, _ay1 = adapter
    px1 = board.box[2]
    tap_en = f.get("boot") != "power"
    boxes = point_boxes(cv, board, {p for p, *_x in feeds} | {f["io0"], f["touch"]} | ({"EN"} if tap_en else set()), texts)
    cols = [px1 + 30 + 28 * k for k in range(len(feeds))]
    to_adapter = [i for i, feed in enumerate(feeds) if feed[1] != "+5V"]
    slots = [ay0 + 40 + 40 * k for k in range(len(to_adapter))]
    below = supply is not None and supply[1] > ay0
    fixed = {"+5V": supply[1] + (75 if below else 35)} if supply else {}

    def make(order, col):
        rows = {feeds[i][1]: slots[order[k]] for k, i in enumerate(to_adapter)} | fixed
        out = []
        for i, (point, pin, _colour) in enumerate(feeds):
            s = [board.at(point), *board.via(point)]
            x = cols[col[i]]
            out.append((f"{point} wire", pin, {point}, [*s, (x, s[-1][1]), (x, rows[pin]), (ax0 - 6, rows[pin])]))
        if supply:
            # the supply's GND, up beside the boxes into the adapter's GND wire
            sy = supply[1] + (35 if below else 75)
            out.append(("supply GND", "GND", set(), [(ax0 - 6, sy), (ax0 - 22, sy), (ax0 - 22, rows["GND"])]))
        return out, rows

    n = range(len(feeds))
    wires, rows = min((make(o, c) for o in permutations(range(len(to_adapter))) for c in permutations(n)), key=lambda m: _score(problems(m[0], boxes), m[0]))
    io, touch = board.at(f["io0"]), board.at(f["touch"])
    en = board.at("EN") if tap_en else io
    side = -12 if touch[0] > max(io[0], en[0]) else 12

    def touch_path(name, lane):
        p, v = board.at(name), board.via(name)
        last = v[-1] if v else p
        return [p, *v, (last[0], lane), (touch[0] + side, lane)]

    def touches_at(a):
        out = [("IO0 touch", "IO0", {f["io0"], f["touch"]}, touch_path(f["io0"], touch[1] + a))]
        if tap_en:
            out.append(("EN touch", "EN", {"EN", f["touch"]}, touch_path("EN", touch[1] - a)))
        return out

    cands = [touches_at(a) for a in (-10, 10)]
    touches = min(cands, key=lambda w: _score(problems(wires + w, boxes), w))
    for warning in sorted(set(problems(wires + touches, boxes))):
        print(f"  {spec['title']} flash: {warning}")
    for (_name, _net, _ends, line), colour in zip(wires, [c for _p, _pin, c in feeds] + ["black"]):
        cv.wire(line, colour)
    cv.wire(touches[0][3], "purple", dashed=True, width=5)
    if tap_en:
        cv.wire(touches[1][3], "green", dashed=True, width=5)
    return rows


def flash(folder: Path, spec: dict) -> None:
    f = spec["flash"]
    # the flash header can be on another photo: then flash has its own photo, crop and points
    spec = {**spec, **{key: f[key] for key in ("photo", "crop", "points", "layout", "rotate") if key in f}}
    below = spec.get("layout", {}).get("flash_route") == "below"
    sides = spec.get("layout", {}).get("route") == "sides"
    width, height = layout(folder, spec, 130 if below else 0)
    cv = Canvas(height)
    cv.text((40, 24), f"{spec['title']}: back up or flash the original ESP32", 28, True)
    # flash.supply {point, name}: the board runs from its own 5 V pad and a
    # separate supply; the adapter's 3V3 stays unconnected
    supply = f.get("supply")
    if supply and not sides:
        raise SystemExit("flash.supply needs layout route sides")
    # flash.boot "power": IO0 held to GND while the board gets power; EN is not used
    tap_en = f.get("boot") != "power"
    if not tap_en and not sides:
        raise SystemExit("flash.boot needs layout route sides")
    how = "Hold IO0 to GND, tap EN to GND: download mode." if tap_en else "Hold IO0 to GND while the board gets power: download mode."
    if supply:
        cv.text((40, 66), "A 3.3 V USB-UART adapter on the module's UART0 and a 5 V supply on the board's own 5 V pad (the adapter's 3V3", 16, fill=MUTED)
        cv.text((40, 90), "stays unconnected), unit unplugged from mains. " + how, 16, fill=MUTED)
    else:
        cv.text((40, 66), "A 3.3 V USB-UART adapter on the module's UART0, unit unplugged from mains. " + how, 16, fill=MUTED)
    board_line(cv, spec, 118 if supply else 94)
    board = Board(cv, folder, spec, 40, 260, width)
    px0, py0, px1, py1 = board.box
    ax0 = spec.get("layout", {}).get("adapter_x", 1330)
    ax0, ay0, ax1, ay1 = ax0, 300, ax0 + 310, 540
    cv.g.rounded_rectangle(cv.s(ax0, ay0, ax1, ay1), radius=14 * K, fill=(38, 50, 56), outline=(0, 0, 0), width=2 * K)
    cv.g.rounded_rectangle(cv.s(ax1 - 4, ay0 + 80, ax1 + 50, ay0 + 150), radius=6 * K, fill=(176, 190, 197), outline=(90, 100, 105), width=2 * K)
    cv.text((ax1 + 23, ay0 + 115), "USB", 12, True, anchor="mm")
    cv.text(((ax0 + ax1) / 2 + 20, ay1 - 30), "USB-UART adapter, 3.3 V", 14, True, fill=(236, 239, 241), anchor="mm")
    # the flash header can have its own GND; else the board's GND point
    gnd, v33 = f.get("gnd", spec["gnd"]["point"]), supply["point"] if supply else f["power"]
    wires = [(gnd, "GND", "black"), (v33, "+5V" if supply else "3V3", "red"), (f["txd0"], "RX", "blue"), (f["rxd0"], "TX", "yellow")]
    box5 = None
    if supply:
        below5 = supply.get("place") == "below"
        box5 = (ax0, ay1 + 50, ax1 - 70, ay1 + 160) if below5 else (ax0, ay0 - 160, ax1 - 70, ay0 - 50)
        cv.g.rounded_rectangle(cv.s(*box5), radius=14 * K, fill=(120, 30, 30), outline=(0, 0, 0), width=2 * K)
        cv.text(((box5[0] + box5[2]) / 2 + 20, box5[3] - 22), "5 V / 1 A supply", 14, True, fill=(255, 235, 235), anchor="mm")
        for name, y in ((("GND", box5[1] + 35), ("+5V", box5[1] + 75)) if below5 else (("+5V", box5[1] + 35), ("GND", box5[1] + 75))):
            cv.g.rectangle(cv.s(ax0 - 6, y - 8, ax0 + 10, y + 8), fill=(214, 175, 90), outline=INK, width=K)
            cv.text((ax0 + 18, y), name, 14, True, fill=(255, 235, 235), anchor="lm")
    touch_label = spec["points"][f["touch"]]["label"]
    short = spec["points"][f["touch"]].get("short", touch_label)
    # layout.short_touch_tags: "IO0: hold" / "EN: tap" where the header is crowded
    terse = spec.get("layout", {}).get("short_touch_tags")
    io_tag = "IO0: hold" if terse else f"IO0: hold to the {short}"
    en_tag = "EN: tap" if terse else f"EN: tap to the {short}"
    if sides:
        rows = flash_sides(cv, board, spec, wires, (ax0, ay0, ax1, ay1), {f["io0"]: io_tag, "EN": en_tag}, box5)
        if supply:
            rows.pop("+5V")
            rows["3V3"] = ay0 + 40 + 40 * len(rows)
    elif below:
        # all four along under the photo: the leftmost pad on the deepest lane
        # and the outermost column, to the lowest adapter pin
        wires.sort(key=lambda w: board.at(w[0])[0])
        order = [w[1] for w in reversed(wires)]
        rows = {name: ay0 + 40 + 36 * i for i, name in enumerate(order)}
        for i, (point, pin, colour) in enumerate(wires):
            sx, sy = board.at(point)
            lane = py1 + 30 + 28 * (len(wires) - 1 - i)
            col = ax0 - 40 - 28 * (len(wires) - 1 - i)
            cv.wire([(sx, sy), (sx, lane), (col, lane), (col, rows[pin]), (ax0 - 6, rows[pin])], colour)
    else:
        rows = {"GND": ay0 + 40, "3V3": ay0 + 80, "RX": ay0 + 140, "TX": ay0 + 172}
        first, second = sorted((gnd, v33), key=lambda p: board.at(p)[0])
        lanes = {first: 160, second: 185}
        for point, pin, colour, drop in ((gnd, "GND", "black", ax0 - 40), (v33, "3V3", "red", ax0 - 70)):
            sx, sy = board.at(point)
            ex = sx + board.points[point].get("exit", 0)
            cv.wire([(sx, sy), (ex, sy), (ex, lanes[point]), (drop, lanes[point]), (drop, rows[pin]), (ax0 - 6, rows[pin])], colour)
        tx0, rx0 = board.at(f["txd0"]), board.at(f["rxd0"])
        cv.wire([tx0, (ax0 - 110, tx0[1]), (ax0 - 110, rows["RX"]), (ax0 - 6, rows["RX"])], "blue")
        cv.wire([rx0, (ax0 - 140, rx0[1]), (ax0 - 140, rows["TX"]), (ax0 - 6, rows["TX"])], "yellow")
    for name, y in rows.items():
        cv.g.rectangle(cv.s(ax0 - 6, y - 8, ax0 + 10, y + 8), fill=(214, 175, 90), outline=INK, width=K)
        cv.text((ax0 + 18, y), name + ("  (not connected)" if supply and name == "3V3" else ""), 14, True, fill=(236, 239, 241), anchor="lm")
    if not sides:
        # IO0 and EN are done by hand against a GND point: dotted, not wires
        io, en, touch = board.at(f["io0"]), board.at("EN"), board.at(f["touch"])
        if spec.get("layout", {}).get("touch_route") == "up":
            # straight up or down to the touch point's height, then across to it
            side = -12 if touch[0] > io[0] else 12
            cv.wire([io, (io[0], touch[1] + 10), (touch[0] + side, touch[1] + 10)], "purple", dashed=True, width=5)
            cv.wire([en, (en[0], touch[1] - 10), (touch[0] + side, touch[1] - 10)], "green", dashed=True, width=5)
        else:
            cv.wire([io, (touch[0] + 14, io[1]), (touch[0] + 14, touch[1] + 12)], "purple", dashed=True, width=5)
            ex = en[0] + board.points["EN"].get("exit", 0)
            side = -12 if touch[0] > ex else 12
            cv.wire([en, (ex, en[1]), (ex, touch[1]), (touch[0] + side, touch[1])], "green", dashed=True, width=5)
    for point, colour in ((gnd, "black"), (v33, "red"), (f["txd0"], "blue"), (f["rxd0"], "yellow"), (f["io0"], "purple"), ("EN", "green"), (f["touch"], "black")):
        if point == "EN" and not tap_en:
            continue
        cv.ring(board.at(point), colour)
    board.label(cv, gnd, "black")
    board.label(cv, v33, "red")
    board.label(cv, f["txd0"], "blue")
    board.label(cv, f["rxd0"], "yellow")
    board.label(cv, f["io0"], "purple", io_tag)
    if tap_en:
        board.label(cv, "EN", "green", en_tag)
    board.label(cv, f["touch"], "black")
    pts = spec["points"]
    v33_name = pts[v33].get("name", pts[v33]["label"])
    gnd_name = pts[gnd].get("name", pts[gnd]["label"])
    y = cv.legend(40, max(py1, box5[3] if box5 else 0) + (160 if below else 30), [
        ("red", f"5 V: 5 V / 1 A supply + → {v33_name}; the adapter's 3V3 stays unconnected" if supply else f"3.3 V: {v33_name} → adapter 3V3"),
        ("black", f"GND: {gnd_name} → adapter GND{', and the supply −' if supply else ''}"),
        ("blue", f"{pts[f['txd0']]['label']} pad → adapter RX"),
        ("yellow", f"adapter TX → {pts[f['rxd0']]['label']} pad"),
        *([
            ("purple", f"by hand: hold IO0 against the {touch_label} ..."),
            ("green", "... and tap EN against it once: the module starts in its ROM bootloader"),
        ] if tap_en else [
            ("purple", f"by hand: hold IO0 against the {touch_label} while you connect the adapter to USB, then release it"),
        ]),
    ])
    # `chip` in wiring.json: the original module's chip for esptool (esp32, esp32c3, ...)
    cv.text((40, y + 10), f"esptool --chip {spec.get('chip', 'esp32')} --before no-reset --after no-reset read-flash 0 ALL stock.bin   (twice, and compare)", 14, True, fill=MUTED)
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
