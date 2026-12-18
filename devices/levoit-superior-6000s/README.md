[← Back](../../README.md)
# Levoit Superior 6000S — Humidifier

> 🚧 **Early support.** The protocol work comes from
> [Jyers/esphome-projects](https://github.com/Jyers/esphome-projects), ported onto
> this repo's `levoit` component. The user egoleos confirms the ESP module and
> its MCU link pins on an **LEH-S601S-WUS** in
> [discussion #78](https://github.com/tuct/levoit/discussions/78), with initial
> working tests. The module is an ESP32-C3-SOLO-1, with the link on GPIO18 /
> GPIO19. Not all entities are verified yet, so please report back.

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
| ESP module | Espressif ESP32-C3-SOLO-1 (LEH-S601S-WUS, [#78](https://github.com/tuct/levoit/discussions/78)) |
| MCU link | UART, 115200 8N1 — same framing as the purifiers; module pins 27 (IO18, ESP RX) / 28 (IO19, ESP TX) |
| Fan speeds | **9** (the purifiers have 3–4) |
| Status | 🚧 pins confirmed, initial tests working ([#78](https://github.com/tuct/levoit/discussions/78)) |

## Features

| Platform | `type` | Notes |
|----------|--------|-------|
| `fan` | — | on/off, speeds **1–9**, modes Manual / Sleep / Auto / Humidity / Dry |
| `number` | `humidity_target` | target relative humidity (%) |
| `number` | `timer` | **hours**, 0–12, 0 = off (refer to the note below) |
| `number` | `filter_lifetime_months` | filter interval |
| `sensor` | `humidity` | measured RH (%) |
| `sensor` | `temperature` | measured temperature (°C) |
| `sensor` | `filter_life_mcu` | filter life as the MCU reports it |
| `sensor` | `filter_life_left` | filter life derived from runtime |
| `sensor` | `timer_current` | hours remaining |
| `select` | `auto_profile` | 50% / 55%: the target of the Auto mode |
| `select` | `humidity_subtype` | Smart / Fan, in Humidity mode |
| `select` | `dry_level` | Low / High — refer to the note below |
| `switch` | `display` · `child_lock` | |
| `switch` | `auto_dry_power_off` | run a drying cycle after power off |
| `switch` | `auto_dry_water_empty` | run a drying cycle when the tank runs dry |
| `binary_sensor` | `water_tank_empty` · `humidifying` · `dry_active` | |
| `binary_sensor` | `cover_open` · `filter_low` | |
| `button` | `reset_filter_stats` | |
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

No documentation yet. Refer to the [general notes](../../docs/installing.md#2-disassembly)
in the install guide.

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
