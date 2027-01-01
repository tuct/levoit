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

- A spare ESP32 board. The configuration is for the Seeed XIAO ESP32-C3. Other
  ESP32 boards also work, refer to [Other boards](#other-boards).
- A USB cable to the computer.
- Three wires.
- ESPHome (the listener compiles with ESPHome 2026.11.3), and Python 3 with
  `pyserial`. ESPHome installs `pyserial`.

## Wiring

| Listener pin | Connect to |
|---|---|
| GPIO3 (XIAO D1) | The MCU TX line (MCU->ESP) |
| GPIO4 (XIAO D2) | The ESP TX line (ESP->MCU), which is the MCU RX line |
| GND | GND of the device |

The device README shows the pads of the two lines. They are the same pads
that your own ESP32 uses in the section "Add your own ESP32".

> **WARNING:** Do not connect a TX pin of the listener to the device. A second
> transmitter on a line corrupts the frames between the MCU and the module.

> **CAUTION:** Do not connect the 5V or 3.3V of the device to the listener. Supply the listener
> from USB only. Two supplies on one board can cause damage.

> **CAUTION:** Do not bridge EN and GND on the debug header. The module must
> keep control of the device while the listener records.

## Procedure

1. Connect the listener to the computer with the USB cable.
2. Flash the listener:
   ```
   esphome run tools/uart-listener/uart-listener.yaml
   ```
3. Disconnect the USB cable.
4. Connect the three wires, as the table in [Wiring](#wiring) shows.
5. Connect the USB cable again.
6. Start the recorder. Use the serial port of the listener (for example
   `COM5` on Windows or `/dev/ttyACM0` on Linux):
   ```
   python tools/uart-listener/record.py --port COM5 --title "Vital 200S cold_boot" cold_boot.txt
   ```
7. Do the action on the device (for example, connect the power).
8. Press Ctrl+C to stop the recorder.

The recorder writes two files:

- `cold_boot.txt`: the frames, one frame on each line.
- `cold_boot.txt.log`: the raw log of the listener. To make the capture file
  again from the log, use `--log cold_boot.txt.log` instead of `--port`.

The header of the capture file gives the number of frames. It also shows
problems:

- `bad checksum`: the listener received a frame, but the checksum is not
  correct.
- `partial`: a frame stopped before its end.
- `not a frame`: bytes outside a frame, for example the boot log of the
  module.
- `lost`: lines that the listener could not send to the computer in time.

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
[I][uart_listener:158]: 42 12345678 M F A5 22 40 07 00 91 02 05 55 00 03 01 00
```

The fields are the line number, the start time in µs, the line (`M` = MCU TX,
`E` = ESP TX), the kind (`F` frame, `P` partial, `R` not a frame) and the
bytes. The line number increases by one for each line, so a gap shows a lost
line.
