[← Back to Capturing UART](../../docs/capturing-uart.md)

# UART listener

The UART listener records the two UART lines between the MCU and the Wi-Fi
module of a device. It uses a spare ESP32 and no logic analyzer. The stock
module (or your own ESP32) keeps control of the device. The listener only
receives.

The listener gives each frame its start time in microseconds. Use it to
measure the time between a frame and its ACK, and the time before a frame
is sent again. The accuracy is approximately 0.1 ms to 1 ms. A logic analyzer
is more accurate, but the listener can record for hours.

The output has the same format as the decoded Logic 2 captures in
[`devices/levoit-eleva-300x/uart/saleae/`](../../devices/levoit-eleva-300x/uart/saleae/).

## What you need

- A spare ESP32 board. The configuration is for the Seeed XIAO ESP32-C3, on
  the pins of the device configs. Other ESP32 boards also work, refer to
  [Other boards](#other-boards).
- A `secrets.yaml` adjacent to `uart-listener.yaml`, with the keys of
  [`secrets-example.yaml`](secrets-example.yaml). Do not commit it.
- ESPHome (the listener compiles with ESPHome 2026.11.3), and Python 3.
  For a recording over USB, Python also needs `pyserial`. ESPHome installs it.

## Wiring

| Listener pin | Connect to |
|---|---|
| GPIO5 (XIAO D3) | The MCU TX line (MCU->ESP) |
| GPIO6 (XIAO D4) | The ESP TX line (ESP->MCU), which is the MCU RX line |
| GND | GND of the device |

These are the RX and TX pins of the ESP32-C3 device configs (for example
[`levoit-vital200s-c3.yaml`](../../devices/levoit-vital200s/levoit-vital200s-c3.yaml)).
A XIAO ESP32-C3 that is wired as in the section "Add your own ESP32" of the
device README is already connected. The listener uses its TX wire as a
second RX.

> **WARNING:** Do not bridge EN and GND on the debug header. The bridge holds
> the stock module in reset. The stock module must control the device while
> the listener records.

> **WARNING:** Do not connect a TX pin of the listener to the device. A second
> transmitter on a line corrupts the frames between the MCU and the module.
> The listener configuration has no TX pin.

> **CAUTION:** Supply the listener from one source only: the 5V of the device
> (as in "Add your own ESP32"), or USB. Do not connect USB while the 5V of the
> device is connected. Two supplies on one board can cause damage.

## Procedure

Over Wi-Fi, with the 5V of the device as the supply:

1. Flash the listener. For the first flash, use the USB cable, and do not
   connect the listener to the device at the same time:
   ```
   esphome run tools/uart-listener/uart-listener.yaml
   ```
   A XIAO that runs a device config already can get the listener over
   Wi-Fi. Set `name:` in `uart-listener.yaml` to the name of that device
   config, and use the same `secrets.yaml`.
2. Connect the listener to the device, as the table in [Wiring](#wiring)
   shows.
3. Remove the bridge between EN and GND, if there is one.
4. Connect the power of the device.
5. Start the recorder:
   ```
   python tools/uart-listener/record.py --esphome tools/uart-listener/uart-listener.yaml --title "Vital 200S cold_boot" cold_boot.txt
   ```
6. Do the action on the device.
7. Press Ctrl+C to stop the recorder.

If the recorder cannot find the listener by name, add
`--device <IP address>`.

Over USB, with USB as the only supply: connect only the two lines and GND.
In step 5, use `--port COM5` (or `/dev/ttyACM0` on Linux) instead of
`--esphome ...`.

### Record helpers

`record.ps1` (Windows PowerShell) and `record.sh` (bash) run `record.py` for
one capture of one device:

```
.\tools\uart-listener\record.ps1 -Model levoit-vital200s -Name cold_boot
tools/uart-listener/record.sh levoit-vital200s cold_boot
```

- The capture goes to `devices/<model>/uart/listener/<name>.txt`.
- The raw log goes to `tools/uart-listener/logs/`. Git ignores this folder,
  because the raw log holds the host name and IP address of the listener.
- The helpers do not overwrite a capture or a log. Use a new name for each
  capture.
- Add `-Device <IP address>` (`--device` in bash) if the recorder cannot find
  the listener by name. Add `-Port COM5` (`--port`) to record over USB.
- The Python must have ESPHome. The helpers use `ESPHOME_PYTHON` if it is
  set. Else `record.ps1` uses the installed Python with the newest ESPHome,
  and `record.sh` uses `python3` or `python`.

Before you commit a capture, read the recorder output. The recorder gives a
warning if a frame holds text, for example a Wi-Fi name.

### History

The listener keeps the last 64 kB of lines (`history_size`), which is
approximately one to two minutes of traffic. When a log client connects,
the listener sends the history first, then the new lines. Thus the recorder
gets the lines from the start, also when it connects some seconds after the
power on. The recorder drops the lines that it has already. If the history
no longer holds the first lines, the header of the capture file says so.

The listener sends the history at approximately 50 lines each second, so the
log stream over Wi-Fi keeps up. A full history (approximately 700 lines)
takes approximately 14 s. Frames that come during the replay go into the
history, and the listener sends them after the replay, in their order.

If the header gives `lost` lines, record the same period again, then merge
the two raw logs. The recorder keeps each line of the listener one time, and
a line from the second log fills a gap in the first:

```
python tools/uart-listener/record.py --log tools/uart-listener/logs/a.log --log tools/uart-listener/logs/b.log merged.txt
```

The logs must come from the same start of the listener (the same boot id).

Times in the capture file are seconds since the listener started. With the
5V of the device as the supply, the listener starts with the device, so the
times are approximately the seconds since the power on. The header gives the
time at which the listener starts to receive. The listener does not receive
the frames before that time. To record these frames too, supply the listener
from USB and connect the power of the device after the recorder starts.

The recorder writes two files:

- `cold_boot.txt`: the frames, one frame on each line.
- `cold_boot.txt.log`: the raw log of the listener. To make the capture file
  again from the log, use `--log cold_boot.txt.log` instead of `--esphome` or `--port`.

The header of the capture file gives the number of frames. It also shows
problems:

- `bad checksum`: the listener received a frame, but the checksum is not
  correct.
- `partial`: a frame stopped before its end.
- `not a frame`: bytes outside a frame, for example the boot log of the
  module.
- `lost`: lines that the listener could not send to the computer in time,
  or that left the history before the recorder got them.

The recorder writes a note after the bytes of each line with a problem. Only
frames without a note show the real traffic.

## Other boards

Change `board:` and the two pins in `uart-listener.yaml`. Use two pins that
are not strapping pins. On an ESP32-C3, keep `hardware_uart: USB_SERIAL_JTAG`:
the ESP32-C3 has two UARTs, and the listener uses both. An ESP32 or ESP32-S3
has three UARTs, and the listener uses UART1 and UART2.

## How it works

Each line has a UART in RX mode only, with no TX pin. The UART driver sends
an event when the FIFO holds 100 bytes, or after the line is idle for
2 byte times. The listener counts back from the time of the event, at
87 µs for each byte at 115200 baud, to get the start time of each byte.
The listener then splits the bytes into frames: `A5`, type, sequence, length
(2 bytes), checksum, then the payload. A pause of more than 5 ms
(`frame_gap`) ends an incomplete frame.

Each frame is one log line:

```
[I][uart_listener:230]: 3F2A 42 12345678 M F A5 22 40 07 00 91 02 05 55 00 03 01 00
```

The fields are the boot id, the line number, the time in µs since the
listener started, the line (`M` = MCU TX, `E` = ESP TX), the kind (`F` frame,
`P` partial, `R` not a frame, `S` start) and the bytes. The boot id changes
at each start of the listener. The line number increases by one for each
line, so a gap shows a lost line. The `S` line is line 0: the time at which
the two UARTs receive.
