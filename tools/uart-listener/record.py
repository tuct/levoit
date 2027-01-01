#!/usr/bin/env python3
"""Write the log of the UART listener to a capture file.

Live, over Wi-Fi through `esphome logs` (stop with Ctrl+C):
    python tools/uart-listener/record.py --esphome tools/uart-listener/uart-listener.yaml cold_boot.txt

Live, from the listener's USB port (stop with Ctrl+C):
    python tools/uart-listener/record.py --port COM5 cold_boot.txt

From a log that is already saved (for example `esphome logs ... > x.log`):
    python tools/uart-listener/record.py --log x.log cold_boot.txt

From two or more saved logs of the same listener, merged:
    python tools/uart-listener/record.py --log a.log --log b.log cold_boot.txt

The capture file has the format of the decoded Logic 2 captures: a header,
then one frame on each line, time (s), direction, raw bytes. Times are
seconds since the listener started. A line that is not a valid frame has a
note after the bytes. The listener sends its history again to each new log
client. The recorder keeps each listener line one time, by its boot id and
line number: a line that a replay or another log has again is dropped, and a
line that was missing fills its gap. The lines are written in their order.
When recording live, the raw log is also written to <capture>.log (or to
--raw-log), so the capture can be made again with --log. The raw log holds
the host name and IP address of the listener: do not commit it.
"""

import argparse
import re
import subprocess
import sys

LINE = re.compile(
    r"\[uart_listener(?::\d+)?\]:\s+([0-9A-F]{4}) (\d+) (-?\d+) ([ME]) ([FPRS]) ?([0-9A-F]{2}(?: [0-9A-F]{2})*)?"
)
ANSI = re.compile(r"\x1b\[[0-9;]*m")
WARN = re.compile(r"\[uart_listener(?::\d+)?\]:\s+(Line queue full.*|.*receive errors)")
DIRECTION = {"M": "MCU->ESP", "E": "ESP->MCU"}
TEXT = re.compile(rb"[ -~]{6,}")


def checksum_ok(b):
    if len(b) < 6 or b[0] != 0xA5 or int.from_bytes(b[3:5], "little") + 6 != len(b):
        return False
    return (0xFF - (sum(b) - b[5])) & 0xFF == b[5]


class Capture:
    def __init__(self):
        self.boots = []  # boot ids in the order they first came
        self.lines = {}  # boot id -> {line number: (kind, time, direction, hex)}
        self.warnings = []
        self.rows = []
        self.notes = []
        self.counts = {}

    @staticmethod
    def _note(kind, hexs):
        if kind == "F":
            return "" if checksum_ok(bytes.fromhex(hexs)) else "\t(bad checksum)"
        return "\t(partial frame)" if kind == "P" else "\t(not a frame)"

    def add(self, text):
        """Keep one listener line; return its row if it is a new frame line."""
        text = ANSI.sub("", text)
        m = LINE.search(text)
        if not m:
            w = WARN.search(text)
            if w:
                self.warnings.append(w.group(1))
            return None
        boot, no, t_us, d, kind, hexs = m[1], int(m[2]), int(m[3]), m[4], m[5], m[6] or ""
        if boot not in self.lines:
            self.boots.append(boot)
            self.lines[boot] = {}
        if no in self.lines[boot]:
            return None  # the history again, or a second log: already kept
        self.lines[boot][no] = (kind, t_us / 1e6, d, hexs)
        if kind == "S":
            return None
        return (t_us / 1e6, DIRECTION[d], hexs, self._note(kind, hexs))

    def finalize(self):
        """Put the kept lines in order and count the frames, gaps and problems."""
        self.rows, self.notes = [], []
        c = self.counts = {"frames": 0, "bad": 0, "partial": 0, "raw": 0, "lost": 0}
        for i, boot in enumerate(self.boots):
            nos = sorted(self.lines[boot])
            if i > 0:
                self.notes.append(f"the listener started again before line {len(self.rows) + 1}; "
                                  "times start at 0 again")
            if nos[0] > 0:
                self.notes.append(f"the first recorded line is listener line {nos[0]}: the {nos[0]} lines "
                                  "before it are no longer in the history of the listener")
            c["lost"] += nos[-1] - nos[0] + 1 - len(nos)
            for no in nos:
                kind, t, d, hexs = self.lines[boot][no]
                if kind == "S":
                    self.notes.append(f"the listener receives from {t:.4f} s after it started")
                    continue
                note = self._note(kind, hexs)
                if kind == "F":
                    c["frames"] += 1
                    c["bad"] += note != ""
                else:
                    c["partial" if kind == "P" else "raw"] += 1
                self.rows.append((t, DIRECTION[d], hexs, note))
        self.notes += self.warnings

    def text_rows(self):
        """Lines whose payload holds 6 or more printable characters in a row."""
        found = []
        for i, (t, d, hexs, note) in enumerate(self.rows):
            for m in TEXT.finditer(bytes.fromhex(hexs)[10:]):
                found.append((t, d, m.group().decode("ascii")))
        return found

    def write(self, path, title):
        self.finalize()
        c = self.counts
        summary = f"{c['frames']} frames, " + (
            "every checksum valid" if c["bad"] == 0 else f"{c['bad']} with a bad checksum"
        )
        extra = [f"{c[k]} {k} lines" for k in ("partial", "raw", "lost") if c[k]]
        hdr = [
            f"# {title}, decoded frames",
            "# Source: tools/uart-listener (ESP32, RX only), MCU TX = MCU->ESP, ESP TX = ESP->MCU, 115200 8N1.",
            "# One frame per line: time (s since the listener started), direction, raw bytes. " + ", ".join([summary] + extra) + ".",
        ] + [f"# Note: {n}" for n in self.notes]
        with open(path, "w", encoding="utf-8", newline="\n") as f:
            f.write("\n".join(hdr) + "\n")
            for t, d, hexs, note in self.rows:
                f.write(f"{t:9.4f}\t{d}\t{hexs}{note}\n")
        return summary + ("" if not extra else ", " + ", ".join(extra))


def from_port(cap, port, baud, log_path):
    try:
        import serial
    except ImportError:
        sys.exit("pyserial is missing: pip install pyserial (ESPHome already installs it)")
    ser = serial.Serial()
    ser.port = port
    ser.baudrate = baud
    ser.timeout = 0.2
    # Keep DTR and RTS low: on the ESP32 USB port they reset the chip.
    ser.dtr = False
    ser.rts = False
    ser.open()
    print(f"Recording from {port}. Press Ctrl+C to stop.", file=sys.stderr)
    pending = b""
    with open(log_path, "w", encoding="utf-8", newline="\n") as log:
        try:
            while True:
                pending += ser.read(4096)
                *lines, pending = pending.split(b"\n")
                for raw in lines:
                    text = raw.decode("utf-8", "replace").rstrip("\r")
                    log.write(text + "\n")
                    row = cap.add(text)
                    if row:
                        print(f"{row[0]:9.4f}  {row[1]}  {row[2][:60]}{row[3]}", file=sys.stderr)
        except KeyboardInterrupt:
            pass
    ser.close()


def record_lines(cap, lines, log_path):
    with open(log_path, "w", encoding="utf-8", newline="\n") as log:
        try:
            for text in lines:
                log.write(text + "\n")
                log.flush()
                row = cap.add(text)
                if row:
                    print(f"{row[0]:9.4f}  {row[1]}  {row[2][:60]}{row[3]}", file=sys.stderr)
        except KeyboardInterrupt:
            pass


def from_esphome(cap, yaml_path, device, log_path):
    cmd = [sys.executable, "-m", "esphome", "logs", yaml_path, "--device", device]
    print("Running: " + " ".join(cmd) + ". Press Ctrl+C to stop.", file=sys.stderr)
    proc = subprocess.Popen(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                            encoding="utf-8", errors="replace")
    try:
        record_lines(cap, (line.rstrip("\r\n") for line in proc.stdout), log_path)
    finally:
        proc.terminate()
        try:
            proc.wait(timeout=5)
        except subprocess.TimeoutExpired:
            proc.kill()


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    src = ap.add_mutually_exclusive_group(required=True)
    src.add_argument("--esphome", metavar="YAML", help="record over Wi-Fi with `esphome logs YAML`")
    src.add_argument("--port", help="the listener's serial port, for example COM5 or /dev/ttyACM0")
    src.add_argument("--log", action="append",
                     help="a saved log of the listener; give it more than one time to merge logs")
    ap.add_argument("--device", default="OTA",
                    help="with --esphome: the listener's IP address or host name (default: its name)")
    ap.add_argument("--baud", type=int, default=115200, help="serial speed of the logger (USB ignores it)")
    ap.add_argument("--raw-log", help="where to write the raw log when recording live (default: <out>.log)")
    ap.add_argument("--title", help="first header line, for example 'Vital 200S cold_boot'")
    ap.add_argument("out", help="the capture file to write, for example cold_boot.txt")
    a = ap.parse_args()

    cap = Capture()
    raw_log = a.raw_log or a.out + ".log"
    if a.esphome:
        from_esphome(cap, a.esphome, a.device, raw_log)
    elif a.port:
        from_port(cap, a.port, a.baud, raw_log)
    else:
        for path in a.log:
            with open(path, encoding="utf-8", errors="replace") as f:
                for line in f:
                    cap.add(line.rstrip("\r\n"))
    cap.finalize()
    if not cap.rows:
        sys.exit("No listener lines found.")
    summary = cap.write(a.out, a.title or a.out.rsplit(".", 1)[0])
    print(f"{a.out}: {summary}", file=sys.stderr)
    text = cap.text_rows()
    if text:
        print(f"WARNING: {len(text)} frames hold text. Look at them before you commit the capture:",
              file=sys.stderr)
        for t, d, txt in text[:10]:
            print(f"  {t:9.4f}  {d}  {txt!r}", file=sys.stderr)


if __name__ == "__main__":
    main()
