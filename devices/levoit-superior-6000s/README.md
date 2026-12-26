[← Back](../../README.md)
# Levoit Superior 6000S — Humidifier

> 🚧 **Early support.** The protocol work comes from
> [Jyers/esphome-projects](https://github.com/Jyers/esphome-projects), ported onto
> this repo's `levoit` component. Users in
> [discussion #78](https://github.com/tuct/levoit/discussions/78) run it on the original
> ESP32-C3-SOLO-1 of three units. Refer to [Board revisions](#board-revisions).
> Not all entities are verified yet, so please report back.

The Superior 6000S is an evaporative humidifier. It uses the **same MCU
protocol** as the Levoit air purifiers. Thus it needs no new component, only
`model: SUPERIOR6000S` on the existing
[`levoit`](../../components/levoit/README.md) component.
This page gives the steps to flash the original ESP32-C3-SOLO-1.
Your own ESP32 on the MCU link uses the `-c3` / `-s3` configs, which are untested so far.
The [install guide](../../docs/installing.md) has the steps that all devices
share. This page has the information that is particular to the Superior 6000S.

## Quick Facts

| Item | Value |
|------|-------|
| Model | Superior 6000S |
| Brand | Levoit (VeSync) |
| Type | Evaporative humidifier |
| Tank | 6 L |
| Component | [`levoit`](../../components/levoit/README.md), `model: SUPERIOR6000S` |
| ESP module | Espressif ESP32-C3-SOLO-1 on all known units ([Board revisions](#board-revisions)) |
| MCU link | UART, 115200 8N1 — same framing as the purifiers; module pins 27 (IO18, ESP RX) / 28 (IO19, ESP TX) |
| Fan speeds | **9** (the purifiers have 3–4) |
| Status | 🚧 runs on three units; timer and filter reset confirmed on hardware ([#78](https://github.com/tuct/levoit/discussions/78)) |

## Board revisions

Each row is one unit from [discussion #78](https://github.com/tuct/levoit/discussions/78). All units
use the ESP32-C3-SOLO-1, with the MCU link on GPIO18 (ESP RX) / GPIO19 (ESP TX)
at 115200 baud.

| Model | Board marking | MCU firmware (reported) | Programming connection | Confirmed on hardware | Reported by |
|---|---|---|---|---|---|
| LEH-S601S-WUS | CB-6000S V1.2 | — | Programming UART pads; the pad with the label *IO0* is GPIO9 | Humidity, temperature, target, filter life (MCU), Sleep and Auto | egoleos |
| LEH-S601S-WCA | — | 2.0.11 | — | Humidity target readback, Humidity Mode Smart / Fan, Auto Dry (Water Empty), 1 h timer, filter reset | baudneo |
| LEH-S602S-WUS | HT-PCB-1321-B2509A-C-V03, dated 2025-07-17, on the front side of the board | 1.0.9 | Header J1, refer to [J1 on the LEH-S602S-WUS](#j1-on-the-leh-s602s-wus) | Humidity, temperature, fan modes and speeds, target, filter life, display, child lock, cover open, tank empty, Auto Dry (Water Empty) | fisherbln; captures by jasongill |

The label on the front side of the LEH-S602S-WUS board says *MCU1 1.0.05* and
*WIFI1 1.0.02*. Over UART, its MCU reports 1.0.9. MCU 2.0.11 sends a longer
status (107 bytes) with the extra tags `19`, `1B`, `1C`, `1D` and `2C`. The
component logs these tags but does not decode them yet.

## Features

| Platform | `type` | Notes |
|----------|--------|-------|
| `fan` | — | on/off, speeds **1–9**, modes Manual / Sleep / Auto / Humidity / Dry |
| `number` | `humidity_target` | target relative humidity (%) |
| `number` | `timer` | **hours**, 0–12, 0 = off (refer to the note below) |
| `sensor` | `humidity` | measured RH (%) |
| `sensor` | `temperature` | measured temperature (°C) |
| `sensor` | `filter_life_mcu` | filter (wick) life as the MCU reports it; `filter_low` is on below 5 % |
| `sensor` | `timer_current` | hours remaining |
| `sensor` | `fan_output` | the fan level the MCU runs now, 0 when the unit idles. The `fan` entity shows the selected speed, 1–9 |
| `select` | `auto_profile` | 50% / 55%: the target of the Auto mode |
| `select` | `humidity_subtype` | Smart / Fan, in Humidity mode |
| `select` | `dry_level` | Low / High — refer to the note below |
| `switch` | `display` · `child_lock` | |
| `switch` | `auto_dry_power_off` | run a drying cycle after power off |
| `switch` | `auto_dry_water_empty` | run a drying cycle when the tank runs dry |
| `binary_sensor` | `water_tank_empty` · `humidifying` · `dry_active` | |
| `binary_sensor` | `cover_open` · `filter_low` | |
| `button` | `reset_filter_stats` | also resets the MCU's filter counter (`02 44 55`) |
| `text_sensor` | `mcu_version` · `esp_version` | |

## Two things that behave differently from the purifiers

**The timer runs on the ESP, not the MCU.** On this device the MCU does not count
down on its own. It only stores a "remaining" value that the component sends to
it. Thus the component owns the countdown and refreshes the MCU one time each
minute. When the countdown reaches zero, the component sends the zero a few
times before it switches the device off. The MCU sometimes misses a single zero.
Here the `timer` number is in **hours**, but the purifiers use minutes.

**`dry_level`** changes Low/High immediately during drying. Otherwise it keeps
the choice for the next **Dry** preset request. MCU reports when drying is
inactive do not erase that choice. On MCU 1.0.9 the level command also starts
drying. Thus a level selection when drying is inactive does not send the command
([capture](uart/dry_controls.txt)).

## Tank removed and tank empty

When you lift the tank out, `cover_open` turns on. Approximately 0.5 s later,
`water_tank_empty` also turns on. Thus `water_tank_empty` alone does not mean
that the tank needs water. For a refill alert, use `water_tank_empty` on
together with `cover_open` off. This is reported on an LEH-S602S-WUS in
[#78](https://github.com/tuct/levoit/discussions/78).

## 1. Build the firmware

**With Home Assistant (recommended):** [Levoit ESPHome](https://github.com/tuct/levoit-esphome-ha)
→ *Add device* → **Superior 6000S** → the original ESP, Seeed XIAO ESP32-C3 or
ESP32-S3. [Step by step](../../docs/installing.md#with-home-assistant-recommended).

**Manually:** build the files in this folder with the ESPHome CLI, or paste
them into the Device Builder. [Step by step](../../docs/installing.md#manually).

### Files

| File | Purpose |
|------|---------|
| [`levoit-superior-6000s.yaml`](./levoit-superior-6000s.yaml) | Flash the original ESP32-C3-SOLO-1. Pulls the component from git |
| [`levoit-superior-6000s_dev.yaml`](./levoit-superior-6000s_dev.yaml) | Same, but builds against this repo's local `components/` |
| [`levoit-superior-6000s-builder.yaml`](./levoit-superior-6000s-builder.yaml) | Everything inlined, for the ESPHome Device Builder (generated) |
| [`levoit-superior-6000s-c3.yaml`](./levoit-superior-6000s-c3.yaml) / [`_dev`](./levoit-superior-6000s-c3_dev.yaml) / [`builder-c3`](./levoit-superior-6000s-builder-c3.yaml) | A replacement Seeed XIAO ESP32-C3 on the MCU link (RX GPIO5 = pad D3 to module pin 27, TX GPIO4 = pad D2 to pin 28, as on the working Eleva install); untested |
| [`levoit-superior-6000s-s3.yaml`](./levoit-superior-6000s-s3.yaml) / [`_dev`](./levoit-superior-6000s-s3_dev.yaml) / [`builder-s3`](./levoit-superior-6000s-builder-s3.yaml) | A replacement Seeed XIAO ESP32-S3 on the MCU link (RX GPIO5 = pad D4 to module pin 27, TX GPIO4 = pad D3 to pin 28, as confirmed for the LEH-S601S-WUS in [#78](https://github.com/tuct/levoit/discussions/78)); untested with an S3 |
| [`common.yaml`](./common.yaml) | All the entities. Both configs include it |
| [`secrets-example.yaml`](./secrets-example.yaml) | Copy to `secrets.yaml` and fill in |

## 2. Disassembly

There are no disassembly steps yet. Refer to the [general notes](../../docs/installing.md#2-disassembly)
in the install guide.

The LEH-S602S-WUS has one control board. The photos show its two sides. The
back side has the MCU, the ESP32-C3-SOLO-1 and the header J1. The front side has
the display, the key springs, the connectors, the board marking and the label
with the firmware versions.

<table>
<tr><th>Back side</th><th>Front side</th></tr>
<tr>
<td align="center"><img src="images/s602s-main-board.jpg" width="400" alt="Superior 6000S LEH-S602S-WUS board, back side, with the MCU, the ESP32-C3-SOLO-1 and header J1"></td>
<td align="center"><img src="images/s602s-display-board.jpg" width="400" alt="Superior 6000S LEH-S602S-WUS board, front side, with the display and the marking HT-PCB-1321-B2509A-C-V03"></td>
</tr>
</table>

## 3. Flash the original ESP32

1. **Back up the stock firmware** (`esptool read-flash 0 ALL backup.bin`).
2. Connect a USB-UART adapter (3.3 V) to the module's **programming UART pads**.
   Connect its TX to the module's RX and its RX to the module's TX.
3. Hold **GPIO9** low during reset for download mode. On the C3, the pad with
   the label *IO0* is GPIO9.
4. Flash [`levoit-superior-6000s.yaml`](./levoit-superior-6000s.yaml) through
   the programming UART pads.
5. After flashing, release GPIO9.
6. Power-cycle the device.

The MCU link (GPIO18 / GPIO19) is separate from the programming pads. It needs
no extra wiring on the original module. The config logs on UART0 (the
programming pads). ESPHome warns that GPIO18/19 are the USB pins. This warning
is expected.

Refer to the [install guide](../../docs/installing.md#3-flash-the-original-esp32)
for the generic procedure.

### J1 on the LEH-S602S-WUS

The board of the LEH-S602S-WUS has a 6-pad header with the label **J1**.
It is on the back side, adjacent to the lower edge of the module. The pin order, as
printed, is **IO0, RXD0, TXD0, GND, +3V3, EN**. IO0 is GPIO9. A right-angle
1×6 pin header fits, and the case closes over it.

> **Do not connect the humidifier to mains power when you flash.** A bench
> supply powers the board through +3V3.

1. Disconnect the humidifier from mains power.
2. Connect the TX of a 3.3 V USB-UART adapter to **RXD0**.
3. Connect the RX of the adapter to **TXD0**.
4. Connect the GND of the adapter to **GND**.
5. Connect **IO0** to **GND**.
6. Supply 3.3 V from a bench supply to **+3V3**.
7. Back up the stock firmware:
   `esptool --before no-reset read-flash 0 ALL backup.bin`.
8. Flash [`levoit-superior-6000s.yaml`](./levoit-superior-6000s.yaml). J1 has
   no reset line, so esptool needs `--before no-reset`.
9. Disconnect IO0 from GND.
10. Power-cycle the board.

<table>
<tr><th>J1, before the header</th><th>J1 with a right-angle header</th></tr>
<tr>
<td align="center"><img src="images/s602s-j1-closeup.jpg" width="400" alt="Header J1 on the back side of the LEH-S602S-WUS board: IO0, RXD0, TXD0, GND, +3V3, EN"></td>
<td align="center"><img src="images/s602s-j1-header-fitted.jpg" width="300" alt="Right-angle 1x6 pin header soldered to J1, adjacent to the ESP32-C3-SOLO-1"></td>
</tr>
</table>

## 4. Add your own ESP32 (recommended)

To keep the original module instead, connect your own ESP to the MCU link. Use
the `-c3` or `-s3` config from [Files](#files).

**Recommended modules:**
- [Seeed XIAO ESP32-S3](https://www.seeedstudio.com/XIAO-ESP32S3-p-5627.html?sensecap_affiliate=3gGMlPv&referring_service=link)
- [Seeed XIAO ESP32-C3](https://www.seeedstudio.com/Seeed-XIAO-ESP32C3-p-5431.html?sensecap_affiliate=3gGMlPv&referring_service=link)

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

There are no wiring photos for this model yet. Refer to [Wiring, parking the original, strapping pins](../../docs/installing.md#4-add-your-own-esp32)
in the install guide.

## 5. Assembly

Reverse the disassembly. There are no notes specific to this model yet. Refer to [what to check when it has power](../../docs/installing.md#5-assembly).

## Credits

Protocol reverse-engineering and the original implementation:
**[Jyers](https://github.com/Jyers)** — refer to
[Jyers/esphome-projects](https://github.com/Jyers/esphome-projects).

Hardware details, tests and captures in [discussion #78](https://github.com/tuct/levoit/discussions/78):
**egoleos** (LEH-S601S-WUS), **baudneo** (LEH-S601S-WCA, MCU 2.0.11),
**fisherbln** (LEH-S602S-WUS, board photos) and **jasongill** (UART captures).
