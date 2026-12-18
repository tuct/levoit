[← Back](../../README.md)

# Levoit LV600S / LUH-A602S-WEUR

Local ESPHome support for the ultrasonic warm/cool-mist LV600S. It is tested on
one EU `LUH-A602S-WEUR` with the original ESP32-SOLO-1C and MCU 1.0.56. Refer
to [Verification](#verification) for the checks on that unit.
On this model, the tested route is to flash the original ESP32. For your own
added ESP32, there are configs and wiring, but no run on hardware yet. The
[install guide](../../docs/installing.md) has the steps that all devices share.
This page has the information that is particular to the LV600S.

## Quick Facts

| Item | Value |
|------|-------|
| Model | LV600S, EU `LUH-A602S-WEUR` |
| Tested MCU FW | 1.0.56 |
| Module | ESP32-SOLO-1C / ESP32-S0WD, single core, 4 MB on the observed board. |
| MCU UART | GPIO17 TX → MCU RX, GPIO16 RX ← MCU TX, **9600 8N1**. |
| Component | `levoit` with `model: LV600S` (shared model), or the standalone [`lv600s_humidifier`](../../components/lv600s_humidifier/README.md) |

## Features

The features are power, display, Manual/Auto/Sleep, target RH 40–80%, mist 1–9,
warmth 0–3 and a timer up to 720 minutes. Original Auto and unknown mode are
display-only. The shared model exposes one ESPHome fan for power, nine mist
levels, and the presets Manual, Sleep and Humidity. Selecting a level wakes the
appliance if necessary and selects Manual. The component waits for a safe,
confirmed power-on before it sends the selection. It publishes the state that
the MCU reports.

The ESP saves the *Target Humidity Preset* number and applies it in Humidity
mode. You can enter warm mist and a timer when the device is in standby. The
ESP saves them and applies them after confirmed power-on. The standalone
configuration also has a separate mist level number to save a standby preset.
A queued warm mist level waits until the appliance leaves Sleep. A confirmed
timer start consumes its preset. If the write times out, the ESP keeps the
preset for the next power-on. Setting the timer to `0` clears the saved preset
immediately. It also requests cancellation when the MCU confirms that the
humidifier is on. A confirmed inactive timer displays `Off`. A standby device
that has sent no timer report also displays `Off`. Missing or expired timer
data during operation displays `Unknown`. A queued duration shows separately
when the countdown is still off.

| ESPHome entity | Default icon |
|---|---|
| Mist Level, Humidifying | `mdi:scent` |
| Warm Level, Heating Enabled | `mdi:heat-wave` |
| Water Tank Empty | `mdi:water-off` |
| Target Humidity | `mdi:water-percent` |
| Timer Duration | `mdi:timer` |
| Timer Remaining | `mdi:progress-clock` |

## Verification

One EU unit, MCU 1.0.56, running the standalone component over encrypted OTA:

- Power, display, Manual/Humidity/Sleep, target humidity, mist 1–9 and
  warmth 0–3. The next status report of the MCU confirmed each one.
- Tank removed, empty tank installed, refilled tank, and water running out
  during operation. The MCU goes to standby by itself approximately 10 s later.
  With an empty tank, the component rejected power-on, mist, warmth, mode,
  timer and display writes. It confirmed an explicit off.
- Timer start and cancel, and a one-minute timer that ran to expiry with
  automatic power-off.
- Standby presets for mist, warmth and timer, applied after power-on.
- Pairing and reset events from the physical power button.
- Sleep entered from Manual with no configured target. The MCU reports this
  as target 100. An earlier candidate timed out on that.

Not covered:

- The power-up handshake of the stock ESP firmware with the MCU.
- Other board or MCU revisions.
- Long-term operation.
- The actual output of the heater (warmth is the commanded level, not a
  temperature).

Original Auto is read-only.
The native tests in `components/lv600s_humidifier/tests` replay payloads from
captures of this unit inside synthetic frames. The shared-core tests also
replay the [published UART frames](uart/README.md). They exercise the confirmed
write path of the model and cover the timer and loss of live status.
Tests of the shared model also ran on the assembled EU unit with MCU 1.0.56.
The owner checked the display, mist, physical buttons and tank. Automated
checks read the fan, mode, target humidity, timer and tank states during
those tests. Refer to the [hardware verification checklist](SHARED-CORE-TEST.md).

## 1. Build the firmware

**With Home Assistant (recommended):** No Home Assistant template yet: build it manually.

**Manually:** build the files in this folder with the ESPHome CLI from a
local checkout. [Step by step](../../docs/installing.md#manually).

| File | Use |
|------|-----|
| [`levoit-lv600s-shared_dev.yaml`](levoit-lv600s-shared_dev.yaml) | `levoit:` with `model: LV600S`, the shared model; includes `network.yaml` and `common-shared.yaml` |
| [`levoit-lv600s_dev.yaml`](levoit-lv600s_dev.yaml) | The standalone `lv600s_humidifier` component; includes `common.yaml` |
| [`levoit-lv600s-shared-c3_dev.yaml`](levoit-lv600s-shared-c3_dev.yaml), [`levoit-lv600s-shared-s3_dev.yaml`](levoit-lv600s-shared-s3_dev.yaml) | The shared model on an [added](#4-add-your-own-esp32-recommended) Seeed XIAO ESP32-C3 / ESP32-S3; untested on hardware |
| `lv600s-controls.yaml` | The controls, included by `common-shared.yaml` and `common.yaml` |
| `network.yaml` | Logger, API, OTA and Wi-Fi, included by both |
| `secrets-example.yaml` | Copy to `secrets.yaml` and fill in |

There are no Device Builder files for this model yet.

1. Generate the API key with `openssl rand -base64 32`.
2. Choose unique OTA and setup access point passwords.
3. To use `levoit:` with `model: LV600S`, build
   [levoit-lv600s-shared_dev.yaml](levoit-lv600s-shared_dev.yaml) with ESPHome
   from a local checkout.

The [standalone development YAML](levoit-lv600s_dev.yaml) stays available for
existing installations. Both use the component sources of the checkout. The
shared model uses a development configuration until it ships in a stable
component release.

- This example uses ESPHome's default partition table for a **new installation**.
  For an OTA migration, keep the existing partition table and access keys.

## 2. Disassembly

[LV600S EU teardown and serial access](HARDWARE.md#disassembly) has the steps,
photos and safety warning. Before you open the appliance:

1. Unplug the mains cord.
2. Empty the appliance.
3. Dry the appliance.

## 3. Flash the original ESP32

- UART0 for flashing uses GPIO1 TX, GPIO3 RX and common GND. Bridge GPIO0 to
  GND to start the ESP32 ROM bootloader. Use an isolated external 5 V supply
  at the verified board input. Use a UART adapter with 3.3 V logic. Leave the
  VCC of the adapter disconnected. [Disassembly and serial access](HARDWARE.md)

[Power and first read](HARDWARE.md#power-and-first-read) has the pads, the 5 V
input and the first backup read. The
[install guide](../../docs/installing.md#3-flash-the-original-esp32) has the
generic procedure.

### Access and recovery

ESPHome resolves the private values at build time. Keep the private
`secrets.yaml` and generated firmware in encrypted storage. The development
example authenticates native OTA with a password. This password is different
from the API key and the setup Wi-Fi password.

For an existing installation with encrypted native OTA, use its current OTA
credential. Keep the configured access settings of the device. A physical
reset with the recovery profile clears the stored Wi-Fi login and settings.
The credentials that are compiled into the firmware survive the reset.

Keep these items in a backup that you can open without Home Assistant:

- The OTA credential that the device accepts now.
- The setup Wi-Fi password.
- Any separate portal upload password.
- The matching recovery image and partition table.

Use the current OTA credential when you install a replacement.
If the network paths are not available, recover over UART0.
[Serial recovery requirements](HARDWARE.md)

The wiring at a glance, on the board photo:

![Wiring diagram for backing up or flashing the original module: a 3.3 V USB-UART adapter with GND on CN1 GND, a 5 V supply on CN1 +5V (the adapter's 3V3 not connected), its RX on module pin 35 (TXD0) and its TX on module pin 34 (RXD0); IO0 held and EN tapped against the module shield (GND) by hand](images/wiring-flash.jpg)

## 4. Add your own ESP32 (recommended)

Configs: [`levoit-lv600s-shared-c3_dev.yaml`](levoit-lv600s-shared-c3_dev.yaml)
(Seeed XIAO ESP32-C3) and
[`levoit-lv600s-shared-s3_dev.yaml`](levoit-lv600s-shared-s3_dev.yaml) (Seeed
XIAO ESP32-S3), both with the shared model. **Untested on hardware**. The
pins of the original ESP32 and the 5 V input come from
[HARDWARE.md](HARDWARE.md#disassembly). The XIAO pins are a choice in the
configs. Flash it [over USB first](../../docs/installing.md#flash-it-first).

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
<td align="center"><img src="../../docs/images/xiao/xiao-esp32s3-pins-rx5-tx6.jpg" width="300" alt="XIAO ESP32-S3 pins from below: D4 (GPIO5) RX, D5 (GPIO6) TX"></td>
<td align="center"><img src="../../docs/images/xiao/xiao-esp32c3-pins-rx5-tx6.jpg" width="300" alt="XIAO ESP32-C3 pins from below: D3 (GPIO5) RX, D4 (GPIO6) TX"></td>
</tr>
</table>

| Signal | Original ESP32-SOLO-1C | XIAO ESP32-C3 | XIAO ESP32-S3 |
|--------|------------------------|---------------|---------------|
| MCU TX → ESP RX | GPIO16 | D3 (GPIO5) | D4 (GPIO5) |
| ESP TX → MCU RX | GPIO17 | D4 (GPIO6) | D5 (GPIO6) |
| +5 V, GND | — | 5V, GND | 5V, GND |
| Park the original | `EN` → GND | — | — |

- Take the MCU link at the GPIO16 and GPIO17 pins of the original module. The
  stock firmware uses these pins (9600 8N1). Find them by continuity, with all
  power off, as for the [serial wires](HARDWARE.md#disassembly).
- Power: the `+5V` and `GND` contacts on CN1 are the verified 5 V input on this
  board. [Figure 3](HARDWARE.md#figure-3--esp32-programming-wires-and-5-v-input)
  outlines them in green. The `RX` and `TX` pins of the connector are not
  traced. Do not use them.
- Park the original: pull its `EN` to GND.

Refer to the [install guide](../../docs/installing.md#4-add-your-own-esp32) for the generic steps.

The wiring on the board, for each XIAO config:

![Wiring diagram for a Seeed XIAO ESP32-C3: 5 V from CN1 +5V to 5V, CN1 GND to GND, module pin 27, GPIO16 (MCU TX) to D3 (RX), D4 (TX) to module pin 28, GPIO17 (MCU RX), and EN to module shield (GND)](images/wiring-xiao-c3.jpg)

![Wiring diagram for a Seeed XIAO ESP32-S3: 5 V from CN1 +5V to 5V, CN1 GND to GND, module pin 27, GPIO16 (MCU TX) to D4 (RX), D5 (TX) to module pin 28, GPIO17 (MCU RX), and EN to module shield (GND)](images/wiring-xiao-s3.jpg)

[`tools/wiring_diagrams.py`](../../tools/wiring_diagrams.py) makes the diagrams
from [`wiring.json`](wiring.json). Each diagram names the board revision that it shows.

## 5. Assembly

[What the first conversion established](HARDWARE.md#what-the-first-conversion-established)
has the reassembly notes.
Reconnect mains only when the housing is closed.
Refer to [What to check](../../docs/installing.md#5-assembly) when the unit has power.

## Hardware & protocol notes

[Wire format, commands, safety and evidence](PROTOCOL.md).
Teardown and serial access: [HARDWARE.md](HARDWARE.md).

## Credits

Prior work: [wdm230/levoit-lv600s-esphome](https://github.com/wdm230/levoit-lv600s-esphome).
This repository includes no source from that repository. The component is part
of the MIT-licensed contribution of this repository. When you change the
component, keep its protocol tests.
