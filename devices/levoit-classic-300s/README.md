[← Back](../../README.md)

# Levoit Classic 300S

> ✅ **Runs on an added XIAO ESP32-C3.** Flashed from Home Assistant on the EU
> unit (MCU 1.0.25) and reported working by tuct on 2026-12-02; there is no
> list of what was tried. The XIAO S3 and the original module are untested.
> `model: CLASSIC300S` on the
> [`levoit`](../../components/levoit/README.md#classic-300s-humidifier)
> component is decoded from the [captures](uart/).

## Quick Facts

| Item | Value |
|------|-------|
| Model | Classic 300S, EU (220–240 V, 26 W, 6 L tank) ([Figure 1](#figure-1--rating-label)) |
| Board | Control board `NYD 300-3(EUOH32)-UV` ([Figure 8](#figure-8--control-board-marking)) with the display, connectors `FAN`, `LAMP` (B G R +), `RTH` (RT RH) ([Figure 5](#figure-5--control-board-front)); the ultrasonic power board by Hanny ([Figure 4](#figure-4--power-board)) |
| Captured MCU FW | 1.0.25, with the Wi-Fi module on 3.0.0 (as the app reports them) |
| Module | ESP32-C3-SOLO-1 on a carrier board with a BR1117 3.3 V regulator, two transistors and header `JP1` to the control board ([Figure 7](#figure-7--module-carrier)). Older units carry an ESP32-SOLO-1C with the link on GPIO16 / 17 instead ([PROTOCOL.md](PROTOCOL.md#other-work)) |
| MCU UART | Module pin 27 (ESP RX) and pin 28 (ESP TX), as on the [Superior 6000S](../levoit-superior-6000s/README.md)'s ESP32-C3-SOLO-1; wired on the unit left of the module: MCU TX on Q2's single pin, MCU RX on the via left of Q1 ([Figure 10](#figure-10--mcu-link-wired)); **9600 8N1** ([session1](uart/session1.txt)) |
| Component | `levoit`, `model: CLASSIC300S`; configs: [XIAO C3](levoit-classic-300s-c3.yaml), [XIAO S3](levoit-classic-300s-s3.yaml), [original module](levoit-classic-300s_dev.yaml) (`_dev` only: the flashing pads are not traced) |

## Features

From the user manual; the captures are linked where they have been taken.

- Modes: Sleep, Auto, Manual; mist levels 1–9 in Manual ([session4](uart/session4.txt)); a target humidity in Auto ([session5](uart/session5.txt)) and in Sleep ([session7](uart/session7.txt))
- Auto-off ([session5](uart/session5.txt)), display on and off ([session6](uart/session6.txt))
- Timer, with an indicator on the panel: the ESP runs it, switches the indicator and powers the unit off when it ends ([session9](uart/session9.txt), [session12](uart/session12.txt))
- Night light: off, 50 %, 100 % ([session8](uart/session8.txt))
- Power button: hold 5 s to pair with the VeSync app ([session2](uart/session2.txt)), hold 15 s to reset ([session14](uart/session14.txt))
- Humidity and temperature (°C) in the status ([PROTOCOL.md](PROTOCOL.md#status))

## Status

| Step | State |
|------|-------|
| PCB photos, chip markings | photos and the board marking below; the MCU markings are not legible yet (a SinOne SC92F84A per [Taxom](PROTOCOL.md#other-work)) |
| UART pins and baud | pads 1–3 traced, the MCU link on module pins 27 / 28 ([Pins](#pins)), 9600 8N1; pads 4–6 open |
| Stock firmware backup (local only, [never committed](.gitignore)) | open |
| [UART captures](uart/) | session1–14: start-up, pairing, empty tank, every app setting, the tank pulled while misting, a timer running out, the panel buttons, the 15 s reset |
| Status and command decode ([PROTOCOL.md](PROTOCOL.md)) | every app command and status bytes 10–24; 25 from Taxom only |
| `model:` on the component | `CLASSIC300S`, checked against the captured frames; compiles |
| Hardware test | works on an added XIAO ESP32-C3 (tuct, 2026-12-02); XIAO S3 and original module open |

## Pins

The module sits on a small carrier board ([Figure 7](#figure-7--module-carrier))
that plugs into the control board through header `JP1` (pin 1 marked). Next
to `JP1` are two transistors (Q1, Q2) with 2 kΩ / 10 kΩ resistors, likely
level shifters on the MCU link. Six unmarked through-hole pads run along the
module's bottom edge.

Traced on the unit ([Figure 9](#figure-9--module-pads-traced)), with the
antenna up, the pads numbered 1–6 from the left and the module's left-edge
pins 1, 2, 3 from the top:

| Point | Module pin | Function | Source |
|---|---|---|---|
| Pad 1 | 2 | `TODO`, 3V3 expected | traced |
| Pad 2 | 1 | `TODO`, GND expected | traced |
| Pad 3 | 3 | `TODO`, EN expected | traced |
| Pads 4–6 | `TODO` | `TODO`: TX, RX and IO9 for flashing are the ones still missing | |
| MCU TX | 27 (ESP RX) | Q2's single pin, the yellow wire in [Figure 10](#figure-10--mcu-link-wired) | wired |
| MCU RX | 28 (ESP TX) | the via left of Q1, the blue wire in [Figure 10](#figure-10--mcu-link-wired) | wired |
| `JP1` pins 1–5 | — | to the control board: `TODO` | |

The functions are expected from the ESP32-WROOM-32-style numbering the
Superior 6000S's pins follow (pin 1 GND, 2 3V3, 3 EN), not measured. Check
them with a meter before flashing.

## Flashing the original ESP32

Not done yet. The steps will be those of the
[Superior 6000S](../levoit-superior-6000s/README.md#3-flash-the-original-esp32),
which has the same module:

1. Back up the stock firmware (`esptool read-flash 0 ALL backup.bin`) into
   [stock-firmware/](stock-firmware/), which git ignores: it holds the Wi-Fi
   credentials and the unit's cloud keys.
2. A USB-UART adapter at 3.3 V on the module's programming UART (its TX to
   the module's RX, its RX to the module's TX), **IO9 held low** during reset
   for download mode, then released and power-cycled after flashing.
3. The pads are in [Pins](#pins): pad 1 3V3, pad 2 GND and pad 3 EN are
   expected; TX, RX and IO9 are still to be traced.

## Wiring

On the module photo, for backing up or flashing the original module and for
an added XIAO. Points marked `?` are expected, not measured (see [Pins](#pins)):
pads 4–6. The XIAO is wired to the MCU link left of the module, where it was
soldered on the unit ([Figure 10](#figure-10--mcu-link-wired)): MCU TX on Q2's
single pin, MCU RX on the via left of Q1; module pins 27 / 28 are ringed as
the same signals. The diagrams colour the link by direction (blue MCU TX,
yellow MCU RX), not by the wires in Figure 10. The
configs for the XIAO C3 and S3 use the same pins as the diagrams, the
ones of the Superior 6000S and Eleva 300X.

> ⚠️ **The MCU TX line is above 3.3 V.** Measured on the wires at the
> module pins (the solder points connect straight to them), with the stock
> module running ([Figure 11](#figure-11--mcu-tx-level),
> [Figure 12](#figure-12--uart-levels)):
>
> | Line | Idle / high | Low |
> |---|---|---|
> | MCU TX → ESP RX, pin 27, after the transistor | 3.97 V idle, 4.35 V high bits, spikes to 4.8 V | 0.52 V |
> | ESP TX → MCU RX, pin 28 | 3.2 V | below 0.3 V (the screenshot ends there) |
>
> The idle at 3.97 V looks like the line held down by the ESP's input
> protection diode (3.3 V + one diode drop). The stock module lives with
> this; a XIAO's RX on the same wire would see the same, outside the
> ESP32's 3.6 V input rating. **Put a divider in front of the XIAO's RX**
> (below). The XIAO's TX on pin 28 is within its levels.

### Divider for the XIAO's RX

```
MCU TX (Q2's single pin) ──[ 10 kΩ ]──┬── XIAO RX (C3: D3, S3: D4)
                                      │
                              [ 22 kΩ ]─[ 4.7 kΩ ]── GND (pad 2)

XIAO TX (C3: D2, S3: D3) ───────────────── MCU RX (the via left of Q1), no resistor
```

22 kΩ and 4.7 kΩ in series are 26.7 kΩ; a single 27 kΩ is the same within
tolerance. Measured on the unit: **2.8 V** at the XIAO's RX, 2.6 V with the
22 kΩ alone. The ESP32-C3 reads above about 2.5 V as high and below about
0.8 V as low. The low level was not measured; with the RX pin's internal
pull-up it is calculated at about 0.8 V, so do not go above 27 kΩ. Measure
your own before connecting the pin: 2.6 to 3.4 V at idle.

![Wiring diagram for backing up or flashing the original module: a 3.3 V USB-UART adapter with 3V3 on pad 1, GND on pad 2, its RX on pad 4 (TXD0, expected) and its TX on pad 5 (RXD0, expected); IO9 on pad 6 (expected) held and EN on pad 3 tapped against the module shield (GND) by hand](images/wiring-flash.jpg)

![Wiring diagram for a Seeed XIAO ESP32-C3: pad 1 (3.3 V) to 3V3, pad 2 to GND, Q2's single pin (MCU TX) through 10 kΩ to D3 (RX) with 22 kΩ + 4.7 kΩ from D3 to GND, D2 (TX) to the via left of Q1 (MCU RX), EN on pad 3 to pad 2 (GND); module pins 27 and 28 ringed as the same signals](images/wiring-xiao-c3.jpg)

![Wiring diagram for a Seeed XIAO ESP32-S3: pad 1 (3.3 V) to 3V3, pad 2 to GND, Q2's single pin (MCU TX) through 10 kΩ to D4 (RX) with 22 kΩ + 4.7 kΩ from D4 to GND, D3 (TX) to the via left of Q1 (MCU RX), EN on pad 3 to pad 2 (GND); module pins 27 and 28 ringed as the same signals](images/wiring-xiao-s3.jpg)

The diagrams are made by [`tools/wiring_diagrams.py`](../../tools/wiring_diagrams.py)
from [`wiring.json`](wiring.json); each names the board revision it was drawn on.

## Opening the unit

> ⚠️ **Unplug the unit before opening it.** Part of the control board sits on
> mains.

1. Empty the water: the tank and the base. Water left in the base runs
   onto the boards when the unit is turned over.
2. Pull off the rubber feet.
3. Undo all the screws in the bottom and lift the bottom off
   ([Figure 2](#figure-2--base-open)).
4. Undo the 2 screws of the control board and carefully pull the board
   back until it comes free ([Figure 5](#figure-5--control-board-front)).

### Figure 1 – Rating label

![Rating label: Classic 300S, 220–240 V 50/60 Hz, 26 W, 6 L](images/01-rating-label.jpg)

### Figure 2 – Base open

![The base open: the ultrasonic power board on the left, the control board under the white bracket at the bottom](images/02-base-open.jpg)

### Figure 3 – Base open, tank side

![The base open from the tank side, with the wiring to the control board](images/03-base-open-tank-side.jpg)

### Figure 4 – Power board

![The ultrasonic power board by Hanny next to the fan](images/04-power-board.jpg)

### Figure 5 – Control board, front

![The control board: the display, the four touch springs, the FAN, LAMP and RTH connectors, and the module carrier on the right](images/05-control-board-front.jpg)

### Figure 6 – Control board, back

![The back of the control board with the two ICs](images/06-control-board-back.jpg)

### Figure 7 – Module carrier

![The ESP32-C3-SOLO-1 on its carrier board: BR1117 regulator, transistors Q1 and Q2, header JP1](images/07-module-carrier.jpg)

### Figure 8 – Control board marking

![The control board's marking NYD 300-3(EUOH32)-UV next to R29](images/08-control-board-marking.jpg)

### Figure 9 – Module pads traced

![The module carrier with the traces drawn in: red from pad 1 to the module's left-edge pin 2 and from pad 2 to pin 1, green from pad 3 to pin 3](images/09-module-pads-traced.jpg)

### Figure 10 – MCU link wired

![The carrier turned a quarter, antenna to the left: red and black wires on pads 1 and 2, yellow on Q2's single pin, blue on the via next to Q1](images/10-mcu-link-wired.jpg)

### Figure 11 – MCU TX level

![Logic 2, the start of an MCU status frame (A5 02) on the MCU TX wire: the analog trace idles at 3.97 V, highs at about 4.35 V with spikes to 4.8 V, lows at 0.52 V](images/11-mcu-tx-level.png)

### Figure 12 – UART levels

![Logic 2 over a few frames: the MCU TX wire (A0) idles at about 4.0 V with lows near 0.45 V, the ESP TX wire (A1) idles at about 3.2 V, its lows run off the bottom of the screenshot](images/12-uart-levels.png)

## Credits

- Photos, wiring and UART captures: this unit, 2026-12-02.
- The protocol and hardware notes of
  [Taxom/levoit-classic-300s-uart-protocol](https://github.com/Taxom/levoit-classic-300s-uart-protocol)
  (Maxim Pivovarov, MaxPi) and the ESPHome component
  [alray31/levoit-classic300s-esphome](https://github.com/alray31/levoit-classic300s-esphome),
  compared in [PROTOCOL.md](PROTOCOL.md#other-work).
