[← Back](./README.md)

# Levoit Classic 300S — hardware and protocol notes

Each entry comes from a real unit with the stock ESP firmware: a measurement
on it or a capture from it. Each entry names the capture in [uart/](uart/)
that it rests on. For the frame, counter and checksum, refer to
[LEVOIT_UART.md](../../LEVOIT_UART.md#frame-format).

## Hardware

### Board points

The ESP32-C3-SOLO-1 is on a small carrier board
([Figure 8](README.md#figure-8--module-carrier) of the README). The carrier
board plugs into the control board through header `JP1` (pin 1 is marked).
The carrier board has a BR1117 3.3 V regulator and two transistors, Q1 and
Q2, with 2 kΩ / 10 kΩ resistors. The transistors are likely level shifters on
the MCU link (not traced). The control board has the connectors `FAN`,
`LAMP` (B G R +) and `RTH` (RT RH). The ultrasonic power board is from Hanny.

Six unmarked pads are along the bottom edge of the module. With the antenna
up, the pads are 1–6 from the left. The traces on the unit to the left-edge
pins of the module (pin 1 at the top):

| Point | Module pin | Signal |
|---|---|---|
| Pad 1 | 2 | 3V3 |
| Pad 2 | 1 | GND |
| Pad 3 | 3 | EN |
| Pads 4–6 | not traced | TXD0, RXD0 and IO9, expected |
| Q2's single pin | 27 | MCU TX → ESP RX (IO18) |
| The via left of Q1 | 28 | ESP TX (IO19) → MCU RX |
| `VDD` / `VSS` on the control board | — | not measured |
| `JP1` | — | not traced |

On the unit, tuct confirmed pads 1–3. The *expected* signals for pads 4–6
come from the ESP32-C3-SOLO-1 of the Superior 6000S. They are not measured.

![The module carrier with the traces drawn in: red from pad 1 to the module's left-edge pin 2 and from pad 2 to pin 1, green from pad 3 to pin 3](images/09-module-pads-traced.jpg)

### UART levels

Measurements on the wires at the module pins, with the original module in
operation. The solder points connect directly to the module pins.

| Line | Idle / high | Low |
|---|---|---|
| MCU TX → ESP RX, pin 27, after the transistor | 3.97 V idle, 4.35 V high bits, spikes to 4.8 V | 0.52 V |
| ESP TX → MCU RX, pin 28 | 3.2 V | below 0.3 V (the screenshot ends there) |

The 3.97 V looks like the line held down by the input protection diode of the
ESP (3.3 V + one diode drop). The original module operates with this level.
But the level is outside the 3.6 V input rating of the ESP32. For this reason,
an added ESP uses the [divider](README.md#divider-for-the-esps-rx).

![Logic 2, the start of an MCU status frame (A5 02) on the MCU TX wire: the analog trace idles at 3.97 V, highs at about 4.35 V with spikes to 4.8 V, lows at 0.52 V](images/11-mcu-tx-level.png)

![Logic 2 over a few frames: the MCU TX wire (A0) idles at about 4.0 V with lows near 0.45 V, the ESP TX wire (A1) idles at about 3.2 V, its lows run off the bottom of the screenshot](images/12-uart-levels.png)

## Protocol

9600 8N1. The exchange is the same as on the OasisMist 450S
([session1](uart/session1.txt)):

- The ESP sends `A5 22`.
- The MCU answers `A5 12` with the counter of the ESP.
- The MCU pushes its status as `A5 02` with its own counter.

If an ESP frame receives no ACK, the ESP sends it again approximately 2 s
later. The resent frame has the same counter (session5 41.785 and 43.778,
session6 3.996 and 5.993, session7 40.690 and 42.684). Each time the MCU answers a `01 84 40`
query, its own counter continues from the ESP counter + 1 (session1 `03` to
`04`; session5 `42` to `1A`, session7 `32` to `23`, after a resent query;
session14 `79` to `04`).

### Status

The MCU pushes the status as `A5 02 .. 14 00 .. 01 85 40 00` with 16 payload
bytes. The ACK to the `01 84 40` query of the ESP carries the same 16 bytes.
Each row gives the captures that its meaning comes from.

| Frame byte | Seen | Meaning |
|---|---|---|
| 10–12 | `19 00 01` | MCU firmware, last byte first: 1.0.25, the version the app shows; the same order as on the OasisMist 450S and LV600S |
| 13 | `00` / `01` | Power: `01` on every app and panel power-on, `00` on the app power-off (session8 11.587) and when the MCU switches itself off (session3 29.190 and 79.055). Also `00` at session2 50.706, during the app set-up; the cause was not noted |
| 14 | `00` / `01` | Tank removed: `01` with the tank out, misting stops and mode and level are kept; `00` when refitted, misting resumes (session11), as in [Taxom](#other-work)'s notes |
| 15 | `00` / `01` | Water empty: `01` 1.3 s after start-up with the tank empty (session1 15.321), `00` after water was added (session3 78.336) |
| 16 | `00` / `01` | Stopped at the target: `01` while the mist is stopped because the humidity is above the target with auto-off on (session5 2.267–35.038, session7 40.780); `00` while misting, and immediately when auto-off goes off (session7 56.001). Also `01` in the last status of session4 (Manual, 52 %) |
| 17 | `64` / `00` | Display: `64` on, `00` off; follows each `01 05 A1` (session6) |
| 18 | `00` / `01` | Misting: `01` while the unit mists (session3 82.240, session4), `00` when Auto stops it at the target (session5 3.192) and starts again with `01` (42.287) |
| 19 | `2D`, `42` | Target humidity in %: 45, then 66 after the `01 80 40` that sets it (session5 41.876) |
| 20 | `00`, then 48–61 | Humidity in %: `00` at start-up, rising while misting (48, 50, 52, 55), 61 to 58 after the mist stops (session5) |
| 21 | `17` / `18` (23 / 24) | Temperature in °C, confirmed by tuct on the unit (no capture of a larger change); flips between 23 and 24 within seconds in session4, stays 24 while the room was warmed (session10) |
| 22 | `00` / `01` / `02` | Mode: `00` Auto (session5 from 2.267; also session1–3), `01` Manual (session4), `02` Sleep (session7 from 4.177) |
| 23 | `00`–`09` | Mist level: follows each `01 60 A2` in Manual (session4); `00` while stopped; misting `09` in Auto (session5), `05` in Sleep, `01` in Sleep with auto-off off above the target (session7) |
| 24 | `00` / `32` / `64` | Night light in %: 50, 100, off; follows each `01 03 A0` (session8) |
| 25 | `00` | Error code, per [Taxom](#other-work): `01` = E1 on the panel (tank sensor); not seen in these captures |

### Panel buttons

A press on the panel sends no event frame. The MCU only pushes a status
frame with the change ([session13](uart/session13.txt)).
The presses in that capture had these results:

| Button (as read from the status) | Steps |
|---|---|
| Night light | 50 %, 100 %, off |
| Mist level | Manual 1, 5, 9, then Auto; only these three levels from the panel, 1–9 from the app |
| Mode | Sleep and Auto in turn |
| Power | off |

### Commands

| Function | Frame | Payload | Capture |
|---|---|---|---|
| Power | `01 00 A0` | `01` on, `00` off | session3 10.580, 60.447; session8 11.471 |
| Night light | `01 03 A0` | `01 NN`, NN the level in %: `32` (50), `64` (100), `00` off | session8 3.701, 7.191, 8.921 |
| Mist level (Manual) | `01 60 A2` | `00 01 NN`, NN = 1–9 | session4 5.284–15.813 |
| Auto with a target | `01 80 40` | `TT LL HH 09 05 01`: target TT, then TT − 5 and TT + 5 (`2D 28 32` for 45 %, `42 3D 47` for 66 %); `09 05 01` the same both times | session5 2.135, 41.746 |
| Sleep with a target | `01 82 40` | `TT LL HH 09 05 01`, as for Auto | session7 4.057, 40.652 |
| Auto-off | `01 E5 A5` | `00` off, `01` on. Below the target no change in the status (session5); above it, off keeps misting at level 1 and on stops it (session7) | session5 61.285, 62.834; session7 55.780, 56.601 |
| Display | `01 05 A1` | `00` off, `64` on (the level, 100) | session6 1.092, 3.963, 6.031 |
| Wi-Fi LED (as in [LEVOIT_UART.md](../../LEVOIT_UART.md)) | `01 29 A1` | `00 4B 00 4B 00 00` at start-up; `02 F4 01 F4 01 00` blink when pairing starts; `02 7D 00 7D 00 00` during the app set-up; `01 7D 00 7D 00 00` when connected; `01 00 00 00 00 00`; `02 7D 00 7D 00 0A` after the 15 s reset. Layout: state (`00` off, `01` on, `02` blink), on time and off time in ms (little-endian), then a last byte, `00` everywhere except the reset. At that reset all panel indicators light up (seen on the unit), which may be what `0A` asks for; the `01 01 D1` sent 80 ms later could do it too, so the two are not yet told apart. A blink count also fits the timing (10 × 250 ms = 2.5 s, the ESP restarts 2.45 s later, session14 22.370, 24.825) | session1 13.965; session2 36.305, 46.282, 59.497; session5 2.097; session14 22.370 |
| Timer indicator | `01 6A A2` | `01` on while an app timer is set, `00` off (also sent at start-up). The duration is never sent: the stock ESP runs the timer, as on the [OasisMist 450S](../levoit-oasismist-450s/PROTOCOL.md). When it runs out the ESP sends power off (`01 00 A0`, `00`), then the indicator off (session12: a 1 min timer, 60.0 s) | session1 14.089; session9 1.460, 31.080, 36.997; session12 13.602, 73.588, 73.627 |
| Status query | `01 84 40` | none; the ACK carries the status | session1 14.382 |
| Power button held (MCU→ESP, as in [LEVOIT_UART.md](../../LEVOIT_UART.md#onoff-button-hold--cmd-01-02-d1)) | `01 02 D1` | `02` when the hold registers (approximately 5 s), `03` on release | session2 36.282, 36.734; session14 11.654 |
| Power button held 15 s (MCU→ESP) | `01 03 D1` | `04` at approximately 15 s, the reset; no release event follows | session14 21.881 |
| Restore defaults (ESP→MCU) | `01 01 D1` | `01`, sent by the stock ESP after the 15 s hold; the MCU goes off, Auto, target 45 %, then the ESP restarts | session14 22.449 |

## Other work

Two public projects cover this model. The comparison of their notes with the
captures here is from 2026-12-02. Nothing below is a copy from their notes.

- [Taxom/levoit-classic-300s-uart-protocol](https://github.com/Taxom/levoit-classic-300s-uart-protocol)
  by Maxim Pivovarov (MaxPi, "Taxom"): protocol and hardware notes from
  sniffing and a replacement controller (CC BY-NC-SA 4.0).
- [alray31/levoit-classic300s-esphome](https://github.com/alray31/levoit-classic300s-esphome):
  an ESPHome external component built on Taxom's notes, for both module
  variants.

Taxom numbers the status from the first command byte (p[0] = `01`). Thus
their p[n] is frame byte n + 6 here.

**Agrees with the captures here:**

- 9600 8N1.
- Every status byte from 13 to 24: power, water empty, stopped at the
  target, display, misting, target, humidity, temperature, mode, mist level
  and night light.
- Byte 14, tank removed (session11).
- The commands for power, night light, display and mist level.
- Auto and Sleep with their target ± 5 band and `09 05 01`.
- Auto-off and the status query.
- The timer indicator, with the timer kept by the ESP.
- The `01 02 D1` hold events `02` / `03`.
- The 15 s hold event `01 03 D1` `04` (session14).

Not in their notes: the stock ESP answers the 15 s hold with `01 01 D1`
`01`. After this, the MCU is back at its defaults (session14).

**In their notes, not seen here yet:**

| What | Where here | Their finding |
|---|---|---|
| Error code | status byte 25 | `01` = E1 on the panel, seen while moving the tank magnet |
| Rejected command | `A5 52`, payload `01 xx yy <code>` | `34` for a display value other than `00` / `64`; `14` for a mist level while off with the water empty |
| Night light | `01 03 A0` | any level 0–100, not only 50 / 100 |
| Temperature | status byte 21 | clamps at about 10 °C on their unit |

**Differs:**

- Status bytes 10–12 are `0D 00 01` on their unit and `19 00 01` on this
  one. They list them as unknown constants. Read as the MCU firmware, that
  is 1.0.13 on their unit.
- They read `01 29 A1` as a sync before mode changes. Here it reads as the
  Wi-Fi LED, as in [LEVOIT_UART.md](../../LEVOIT_UART.md). The first byte
  is off / on / blink. Two little-endian times follow (`F4 01` 500 ms,
  `7D 00` 125 ms, `4B 00` 75 ms). The pairing in session2 steps through
  blink, fast blink and on. The stock ESP sends `01 00 00 00 00` (on,
  steady) before mode changes and with display on.

**Hardware, from their notes:** older units have an ESP32-SOLO-1C with the
MCU link on GPIO16 / GPIO17. The ESP32-C3-SOLO-1 has the link on GPIO18
(RX) / GPIO19 (TX), module pins 27 / 28 here. Flashing the C3 uses GPIO20 /
21 (U0RXD / U0TXD) with GPIO9 low. The header from the control board
carries 5 V and 5 V UART levels. The level shifting is on the module
carrier (likely Q1 / Q2 here, not traced). Measured here, the level
shifting does not bring the MCU TX direction down to 3.3 V at the module.
After the transistor, module pin 27 idles at 3.97 V and highs reach
4.35 V. The ESP TX on pin 28 idles at 3.2 V ([UART levels](#uart-levels)).
The MCU looks like a SinOne SC92F84A, and the display driver like an
AiP650E. The markings are not legible on the photos here.
