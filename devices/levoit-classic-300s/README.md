[← Back](../../README.md)

# Levoit Classic 300S

Local ESPHome support for the Classic 300S ultrasonic humidifier, as
`model: CLASSIC300S` on the [`levoit`](../../components/levoit/README.md#classic-300s-humidifier)
component. **Works on an added Seeed XIAO ESP32-C3**. The XIAO ESP32-S3 config
and the original module are untested. The
[install guide](../../docs/installing.md) has the steps that all devices share.
This page has the information that is particular to the Classic 300S.

## Quick Facts

| Item | Value |
|------|-------|
| Model | Classic 300S, EU: 220–240 V, 26 W, 6 L ([Figure 1](#figure-1--rating-label)) |
| Board | `NYD 300-3(EUOH32)-UV` ([Figure 7](#figure-7--control-board-marking)) |
| Captured MCU FW | 1.0.25, with the stock Wi-Fi module on 3.0.0 |
| Module | ESP32-C3-SOLO-1 on a carrier board of its own ([Figure 8](#figure-8--module-carrier)). Older units have an ESP32-SOLO-1C ([PROTOCOL.md](PROTOCOL.md#other-work)) |
| MCU UART | Module pin 27 (IO18) RX ← MCU TX, pin 28 (IO19) TX → MCU RX, **9600 8N1** |
| Component | `levoit` with `model: CLASSIC300S` |

## Features

One fan entity controls power, mist level 1–9 and the presets Manual, Sleep and
Auto. The other controls are target humidity 30–80 %, a night light (off,
50 %, 100 %), display, auto-off and a timer. The sensors show humidity,
temperature, the running mist level, tank removed, water tank empty,
humidifying, target reached, fault and power button held.

- **Target humidity** works in Auto and Sleep. The MCU receives it together
  with the mode. Thus in Manual or when the unit is off, the component sends
  nothing and the number goes back.
- **Auto off**: an Auto and Sleep setting. When it is on, misting stops when
  the humidity is above the target, and *Target Reached* turns on. When it is
  off, the captured unit continued to mist at level 1 (Sleep). The MCU does not
  report the setting. The switch shows the last value that the component sent.
  The switch turns on by itself when *Target Reached* turns on.
- **Timer**: the MCU does not keep a timer. Like the stock firmware, the
  component counts down, shows the timer icon on the panel and sends power off
  at the end. When you switch the unit off, the timer clears.
- **Empty tank**: with the tank empty, the captured unit switched itself off
  approximately 18 s after it turned on.
- **Panel buttons** continue to work: the MCU sends every change. The panel
  steps the mist through 1, 5, 9 and Auto. Home Assistant sets 1–9.
- **Power button**: when you hold it for 5 s, *Power Button Held* turns on. The
  stock firmware resets at 15 s. The component resets nothing.

## Verification

The decode comes from [UART captures](uart/) of one EU unit with the stock ESP
firmware 3.0.0 and MCU 1.0.25. The host tests decode captured frames. They
compare the commands of the component with the commands that the stock firmware
sent. One item does not come from a capture: the fault code. It comes from
[Taxom's notes](PROTOCOL.md#other-work).

On 2026-12-02, tuct flashed the unit from Home Assistant, on an added Seeed
XIAO ESP32-C3. tuct reported it working. There is no list of what tuct tried.
There is no run on the XIAO ESP32-S3 or the original module yet.

## 1. Build the firmware

**With Home Assistant (recommended):** [Levoit ESPHome](https://github.com/tuct/levoit-esphome-ha)
→ *Add device* → **Classic 300S** → a Seeed XIAO ESP32-C3 or ESP32-S3.
[Step by step](../../docs/installing.md#with-home-assistant-recommended).

**Manually:** build the files in this folder with the ESPHome CLI, or paste
them into the Device Builder. [Step by step](../../docs/installing.md#manually).

| File | Use |
|------|-----|
| [`levoit-classic-300s-c3.yaml`](levoit-classic-300s-c3.yaml), [`…-builder-c3.yaml`](levoit-classic-300s-builder-c3.yaml) | An [added](#4-add-your-own-esp32-recommended) Seeed XIAO ESP32-C3: D3 (GPIO5) ← MCU TX, D2 (GPIO4) → MCU RX |
| [`levoit-classic-300s-s3.yaml`](levoit-classic-300s-s3.yaml), [`…-builder-s3.yaml`](levoit-classic-300s-builder-s3.yaml) | An added Seeed XIAO ESP32-S3: D4 (GPIO5) ← MCU TX, D3 (GPIO4) → MCU RX |
| [`levoit-classic-300s_dev.yaml`](levoit-classic-300s_dev.yaml) | The original ESP32-C3-SOLO-1, GPIO18/19; only as a `_dev` file until someone traces the flashing pads |
| `…-c3_dev.yaml`, `…-s3_dev.yaml` | The XIAO configs, built from this checkout's component |
| [`common.yaml`](common.yaml) | `levoit:` with `model: CLASSIC300S` and its entities |
| `network.yaml` | Logger, API, OTA and Wi-Fi |
| `secrets-example.yaml` | Copy to `secrets.yaml` and fill in |

The `-builder` files are self-contained for the Device Builder. They pull the
component from the `stable` channel.
[`make-builder-yaml.ps1`](../make-builder-yaml.ps1) generates them, so edit the others.

## 2. Disassembly

> ⚠️ **Unplug the mains cord first.** The base holds the mains-side wiring.

1. Empty the water from the tank and from the base. Water that stays in the
   base can flow onto the boards when you turn the unit over.
2. Pull off the rubber feet.
3. Remove all the screws in the bottom (Figures 2 and 3).
4. Lift the bottom off. The ultrasonic power board is adjacent to the fan
   (Figure 4).
5. Remove the 2 screws of the control board.
6. Carefully pull the board back until it comes free (Figures 5 and 6).

### Figure 1 — Rating label

<img src="images/01-rating-label.jpg" width="420" alt="Rating label: Classic 300S, 220–240 V 50/60 Hz, 26 W, 6 L; the batch number is blurred">

### Figure 2 — Base open

<img src="images/02-base-open.jpg" width="420" alt="The base open: the ultrasonic power board on the left, the control board under the white bracket at the bottom">

### Figure 3 — Base open, tank side

<img src="images/03-base-open-tank-side.jpg" width="420" alt="The base open from the tank side, with the wiring to the control board">

### Figure 4 — Power board

<img src="images/04-power-board.jpg" width="420" alt="The ultrasonic power board by Hanny next to the fan">

### Figure 5 — Control board, front

<img src="images/05-control-board-front.jpg" width="420" alt="The control board: the display, the four touch springs, the FAN, LAMP and RTH connectors, and the module carrier on the right">

### Figure 6 — Control board, back

<img src="images/06-control-board-back.jpg" width="420" alt="The back of the control board with the two ICs">

### Figure 7 — Control board marking

<img src="images/08-control-board-marking.jpg" width="420" alt="The control board&#x27;s marking NYD 300-3(EUOH32)-UV next to R29">

## 3. Flash the original ESP32

**Not possible yet:** the pads for TXD0, RXD0 and IO9 are not traced. Six pads
run along the bottom edge of the module (Figure 8). Pads 1–3 are 3V3, GND and
EN. Pads 4–6 are *expected* to be TXD0, RXD0 and IO9. The diagram marks
TXD0 and RXD0 with a `?`. Trace pads 4–6 before you connect anything ([board points](PROTOCOL.md#board-points)).

![Wiring diagram for backing up or flashing the original module: a 3.3 V USB-UART adapter with 3V3 on pad 1, GND on pad 2, its RX on pad 4 (TXD0, expected) and its TX on pad 5 (RXD0, expected); IO9 on pad 6 (expected) held and EN on pad 3 tapped against the module shield (GND) by hand](images/wiring-flash.jpg)

When the pads are known, use the procedure in the
[install guide](../../docs/installing.md#3-flash-the-original-esp32). It is the
same as on the [Superior 6000S](../levoit-superior-6000s/README.md#3-flash-the-original-esp32),
which has the same module. Back up the stock firmware first, into
`stock-firmware/` here, which git ignores. Do not commit or share the backup.
It holds the Wi-Fi credentials and the cloud keys of the unit.

### Figure 8 — Module carrier

<img src="images/07-module-carrier.jpg" width="420" alt="The ESP32-C3-SOLO-1 on its carrier board: BR1117 regulator, transistors Q1 and Q2, header JP1, and the six pads along the module&#x27;s bottom edge">

## 4. Add your own ESP32 (recommended)

Configs: [`levoit-classic-300s-c3.yaml`](levoit-classic-300s-c3.yaml) (Seeed
XIAO ESP32-C3) and [`levoit-classic-300s-s3.yaml`](levoit-classic-300s-s3.yaml)
(Seeed XIAO ESP32-S3). **Works with the XIAO ESP32-C3**. The S3 config is
untested.

The table shows each board from the top. Under it are the pins that the configs
for this model use, seen from below. RX (from the MCU's TX) is green. TX (to
the MCU's RX) is purple.

<table>
<tr><th><a href="https://www.seeedstudio.com/XIAO-ESP32S3-p-5627.html?sensecap_affiliate=3gGMlPv&referring_service=link">Seeed XIAO ESP32-S3</a></th><th><a href="https://www.seeedstudio.com/Seeed-XIAO-ESP32C3-p-5431.html?sensecap_affiliate=3gGMlPv&referring_service=link">Seeed XIAO ESP32-C3</a></th></tr>
<tr>
<td align="center"><a href="https://www.seeedstudio.com/XIAO-ESP32S3-p-5627.html?sensecap_affiliate=3gGMlPv&referring_service=link"><img src="../../docs/images/xiao/xiao-esp32s3.jpg" width="150" alt="Seeed XIAO ESP32-S3, top"></a></td>
<td align="center"><a href="https://www.seeedstudio.com/Seeed-XIAO-ESP32C3-p-5431.html?sensecap_affiliate=3gGMlPv&referring_service=link"><img src="../../docs/images/xiao/xiao-esp32c3.jpg" width="150" alt="Seeed XIAO ESP32-C3, top"></a></td>
</tr>
<tr>
<td align="center"><img src="../../docs/images/xiao/xiao-esp32s3-pins-rx5-tx4.jpg" width="300" alt="XIAO ESP32-S3 pins from below: D4 (GPIO5) RX, D3 (GPIO4) TX"></td>
<td align="center"><img src="../../docs/images/xiao/xiao-esp32c3-pins-rx5-tx4.jpg" width="300" alt="XIAO ESP32-C3 pins from below: D3 (GPIO5) RX, D2 (GPIO4) TX"></td>
</tr>
</table>

| Signal | Board point | Wire in Figure 9 |
|--------|-------------|------------------|
| 3.3 V | pad 1 | red |
| GND | pad 2 | black |
| MCU TX → ESP RX, **through the divider** | Q2's single pin (module pin 27) | yellow |
| ESP TX → MCU RX | the via left of Q1 (module pin 28) | blue |
| Park the original | pad 3 (EN) → pad 2 (GND) | — |

The pad numbers are 1–6 from the left, with the antenna up.

### Divider for the ESP's RX

The MCU TX line idles at 3.97 V with 4.35 V high bits
([measurements](PROTOCOL.md#uart-levels)). This is above the 3.6 V of the
ESP32. Put a divider in front of RX. The TX line needs no divider:

```
MCU TX (Q2's single pin) ──[ 10 kΩ ]──┬── XIAO RX (C3: D3, S3: D4)
                                      │
                              [ 22 kΩ ]─[ 4.7 kΩ ]── GND (pad 2)

XIAO TX (C3: D2, S3: D3) ───────────────── MCU RX (the via left of Q1)
```

A single 27 kΩ does the same as 22 kΩ + 4.7 kΩ. Measured on the unit: **2.8 V**
at RX, 2.6 V with the 22 kΩ alone. Aim for 2.6 to 3.4 V at idle.

Do not go above 27 kΩ. The low level is approximately 0.8 V with the internal
pull-up of the pin, which is the limit. This value is only a calculation.

The same on the board, for each XIAO config. The colours show the signals
(blue MCU TX, yellow MCU RX), not the wires in Figure 9:

![Wiring diagram for a Seeed XIAO ESP32-C3: pad 1 (3.3 V) to 3V3, pad 2 to GND, Q2's single pin (MCU TX) through 10 kΩ to D3 (RX) with 22 kΩ + 4.7 kΩ from D3 to GND, D2 (TX) to the via left of Q1 (MCU RX), EN on pad 3 to pad 2 (GND); module pins 27 and 28 ringed as the same signals](images/wiring-xiao-c3.jpg)

![Wiring diagram for a Seeed XIAO ESP32-S3: pad 1 (3.3 V) to 3V3, pad 2 to GND, Q2's single pin (MCU TX) through 10 kΩ to D4 (RX) with 22 kΩ + 4.7 kΩ from D4 to GND, D3 (TX) to the via left of Q1 (MCU RX), EN on pad 3 to pad 2 (GND); module pins 27 and 28 ringed as the same signals](images/wiring-xiao-s3.jpg)

[`tools/wiring_diagrams.py`](../../tools/wiring_diagrams.py) makes the diagrams
from [`wiring.json`](wiring.json).

- Hold the original module in reset: connect **EN** (pad 3) to GND.
- Supply the added ESP from pad 1 (3.3 V) into its 3V3 pin. Do not connect the
  USB of the ESP when pad 1 supplies it.
- The XIAO fits inside the bottom of the unit ([step 5](#5-assembly)).

Refer to the [install guide](../../docs/installing.md#4-add-your-own-esp32) for the generic steps.

### Figure 9 — Wires on the carrier

<img src="images/10-mcu-link-wired.jpg" width="420" alt="The carrier turned a quarter, antenna to the left: red and black wires on pads 1 and 2, yellow on Q2&#x27;s single pin, blue on the via next to Q1">

## 5. Assembly

1. Put the XIAO inside the bottom of the unit. Some hot glue can hold it.
2. Reverse the disassembly: control board, bottom, rubber feet.

Reconnect mains only when the housing is closed.
Refer to [What to check](../../docs/installing.md#5-assembly) when the unit has power.

## Hardware & protocol notes

[Board points, UART levels, status layout, commands, and a comparison with
other projects](PROTOCOL.md). The captures themselves: [uart/](uart/).

Not covered yet:

- Flashing the original module. Pads 4–6 are not traced, and there is no
  backup of the stock firmware.
- The XIAO ESP32-S3.
- The fault code (E1): no capture shows it.

## Credits

- Captures, measurements, photos and the hardware run: tuct.
- [Taxom/levoit-classic-300s-uart-protocol](https://github.com/Taxom/levoit-classic-300s-uart-protocol)
  (Maxim Pivovarov, MaxPi) and
  [alray31/levoit-classic300s-esphome](https://github.com/alray31/levoit-classic300s-esphome),
  compared with the captures in [PROTOCOL.md](PROTOCOL.md#other-work).
