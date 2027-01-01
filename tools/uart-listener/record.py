#!/usr/bin/env python3
"""Write the log of the UART listener to a capture file.

Live, over Wi-Fi through `esphome logs` (stop with Ctrl+C):
    python tools/uart-listener/record.py --esphome tools/uart-listener/uart-listener.yaml cold_boot.txt

Live, from the listener's USB port (stop with Ctrl+C):
    python tools/uart-listener/record.py --port COM5 cold_boot.txt

From a log that is already saved (for example `esphome logs ... > x.log`):
    python tools/uart-listener/record.py --log x.log cold_boot.txt

The capture file has the format of the decoded Logic 2 captures: a header,
then one frame on each line, time (s), direction, raw bytes. Times are
seconds since the listener started. A line that is not a valid frame has a
note after the bytes. The listener sends its history again to each new log
client; the lines the recorder already has are dropped.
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
        self.rows = []
        self.notes = []
        self.boot = None
        self.last_no = None
        self.counts = {"frames": 0, "bad": 0, "partial": 0, "raw": 0, "lost": 0}

    def add(self, text):
        text = ANSI.sub("", text)
        m = LINE.search(text)
        if not m:
            w = WARN.search(text)
            if w:
                self.notes.append(w.group(1))
            return None
        boot, no, t_us, d, kind, hexs = m[1], int(m[2]), int(m[3]), m[4], m[5], m[6] or ""
        if boot != self.boot:
            if self.boot is not None:
                self.notes.append(f"the listener started again before line {len(self.rows) + 1}; "
                                  "times start at 0 again")
            self.boot, self.last_no = boot, None
        elif no <= self.last_no:
            return None  # the history again, for a new log client: already recorded
        if self.last_no is None and no > 0:
            self.notes.append(f"the first recorded line is listener line {no}: the {no} lines "
                              "before it are no longer in the history of the listener")
        if self.last_no is not None and no > self.last_no + 1:
            self.counts["lost"] += no - self.last_no - 1
        self.last_no = no
        t = t_us / 1e6
        if kind == "S":
            self.notes.append(f"the listener receives from {t:.4f} s after it started")
            return None
        b = bytes.fromhex(hexs)
        note = ""
        if kind == "F":
            self.counts["frames"] += 1
            if not checksum_ok(b):
                self.counts["bad"] += 1
                note = "\t(bad checksum)"
        elif kind == "P":
            self.counts["partial"] += 1
            note = "\t(partial frame)"
        else:
            self.counts["raw"] += 1
            note = "\t(not a frame)"
        row = (t, DIRECTION[d], hexs, note)
        self.rows.append(row)
        return row

    def text_rows(self):
        """Lines whose payload holds 6 or more printable characters in a row."""
        found = []
        for i, (t, d, hexs, note) in enumerate(self.rows):
            for m in TEXT.finditer(bytes.fromhex(hexs)[10:]):
                found.append((t, d, m.group().decode("ascii")))
        return found

    def write(self, path, title):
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
    src.add_argument("--log", help="a saved log of the listener")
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
        with open(a.log, encoding="utf-8", errors="replace") as f:
            for line in f:
                cap.add(line.rstrip("\r\n"))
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
