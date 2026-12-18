[← Back](../../README.md)

# Levoit Core 200S - Custom Firmware (ESPHome)

This page shows how to put ESPHome on the Core 200S and Core 200S-P. The
`levoit` component connects the unit to Home Assistant without the cloud. This
model is supported. The recommended route is to add your own ESP32. You can
also flash the original ESP32. The [install guide](../../docs/installing.md)
has the steps that are the same for all devices. This page has the steps that
are particular to the Core 200S.

## Quick Facts

| Item | Value |
|------|-------|
| Model | Core 200S |
| Tested MCU FW | 2.0.11 |
| ESP Module | ESP32-SOLO-1C |
| MCU | SinOne SC95F8616P, LQFP-48: a 1T 8051 core with 64 KB flash (U1, marking in `images/core200sp-board.jpg`) |
| Board | EH-BY-41916-C-V1.0 (SinOne) |
| Fan Speeds | 3 |
| CADR (spec) | 167 m³/h |
| Noise | 24–48 dB |
| Room Size | up to 40 m² (430 ft²) |
| ESPHome | 2026.6.0+ |
| PM Sensor | None  |

## Features

| Feature | Type | Notes |
|---------|------|-------|
| Fan | fan | 3 speeds, presets: Manual / Sleep |
| Display | switch | Toggle LED display |
| Child Lock | switch | |
| Night Light | select | Off / Mid / Full |
| Current CADR | sensor | m³/h, updated every 5s |
| Filter Life Left | sensor | % remaining |
| Filter Low | binary_sensor | On when < 5% |
| Filter Lifetime | number | Configurable in months |
| Reset Filter Stats | button | Resets CADR/runtime counters |
| Timer | number | Run timer in minutes |
| MCU Version | text_sensor | |

> This model has no PM2.5 / AQI sensor and no Auto mode.

## Routes onto the device

There are two routes to put ESPHome on this unit. The two routes use **different
serial pads** on the logic board. Select one route before you solder.

| Route | Serial pads | Original firmware |
|-------|-------------|-------------------|
| [Add your own ESP32](#4-add-your-own-esp32-recommended) | `RX` / `TX` test pads in the middle of the board: the link between the ESP32 and the MCU | Kept. The original module is only disabled (`EN` to GND) |
| [Flash the original ESP32](#3-flash-the-original-esp32) | `TXD` / `RXD` on the ISP1 header adjacent to the module: the ESP32's own UART0 | Overwritten. Make a backup first |

> **Do not flash through the `RX` / `TX` test pads.** These pads carry the
> traffic between the ESP32 and the MCU. A USB-UART adapter on these pads cannot
> reach the bootloader of the ESP32. Then esptool fails with
> `No serial data received` or `Invalid head of packet (0xFF)`, because it
> receives MCU traffic.
>
> The `RX` test pad is also the MCU-to-ESP32 line. The pad can lift when you
> remove the wire. Then ESPHome sends commands but never receives a frame. The
> log shows only `>>> TX:`, and `MCU Version` stays unknown. This looks exactly
> like the [pin swap](#the-mcu-uart-pins). Before you suspect the YAML, check
> continuity from the `RX` test pad to the module pin of your `rx_pin` (GPIO16
> by default). Do not pull the flashing wires off. Remove them with heat.

## 1. Build the firmware

**With Home Assistant (recommended):** [Levoit ESPHome](https://github.com/tuct/levoit-esphome-ha)
→ *Add device* → **Core 200S** → the original ESP, Seeed XIAO ESP32-C3 or
ESP32-S3. [Step by step](../../docs/installing.md#with-home-assistant-recommended).

**Manually:** Use the files in this folder. Build them with the ESPHome CLI or
paste them into the Device Builder. [Step by step](../../docs/installing.md#manually).

| Board | ESPHome CLI | Device Builder / web builder |
|-------|-------------|------------------------------|
| original ESP32-SOLO-1C | `levoit-core200s.yaml` | `levoit-core200s-builder.yaml` |
| Seeed XIAO ESP32-C3 | `levoit-core200s-c3.yaml` | `levoit-core200s-builder-c3.yaml` |
| Seeed XIAO ESP32-S3 | `levoit-core200s-s3.yaml` | `levoit-core200s-builder-s3.yaml` |

```bash
esphome run levoit-core200s.yaml
```

The original-ESP32 files use rx `GPIO16` / tx `GPIO17` for the MCU. Every
Core 200S and 200S-P flashed on its own module needed these pins so far. Refer
to [The MCU UART pins](#the-mcu-uart-pins).

## 2. Disassembly

1. Turn the unit upside down.
2. Remove the base cover and the filter to expose the screws.
3. Remove all screws. Do not overtighten them when you reassemble the unit, because they are soft metal.
4. Push a pry tool between the tabs to separate the base and the top sleeve. The top must go inside.
5. Unscrew the logic board / top module.
6. Disconnect the logic board.

<img src="./images/teardown_1.jpg" width="420" alt="Teardown">

### PCB

<img src="./images/pcb_back.jpg" width="420" alt="PCB back">

<img src="./images/pcb_front.jpg" width="420" alt="PCB front">

## 3. Flash the original ESP32

### Prerequisites

On this board, TXD0 and RXD0 are on the **ISP1** header adjacent to the module.
The header labels are `+5V`, `GND`, `TXD`, `RXD`. `ISP1` is printed on the
other side. Use **ISP1**, not the `RX` / `TX` test pads in the middle of the
board. Refer to [Routes onto the device](#routes-onto-the-device).

1. Solder wires to **TXD0, RXD0, IO0, GND**.
2. Connect the wires to a USB-UART converter (3.3V TTL).
3. Connect converter RX to `TXD`.
4. Connect converter TX to `RXD`.

On a Core 200S-P, the header labels from left to right are `GND` `EN` `TXD`
`RXD` `IO0` `+5V` (photos by [@fuccimain](https://github.com/tuct/levoit/discussions/54)):

<img src="./images/core200sp-flash-header.jpg" width="49%" alt="Flash header labelled GND, EN, TXD, RXD, IO0, +5V on a Core 200S-P"> <img src="./images/core200sp-board.jpg" width="49%" alt="The Core 200S-P logic board with the flash header soldered in">

(This header also has `EN` and `IO0`. They are useful for the bootloader step
below.)

**Power the board from its own +5V pad, not from the 3V3 of the USB-UART
converter.** The 3V3 output of a CP2102/CH340 adapter is too weak for the
module. The boot log then shows `Brownout detector was triggered` in a loop.
esptool reports flash ID `ff`/`ff` and "Failed to communicate with the flash
chip". This looks like a defective flash, but the flash is not defective. Use
a 5 V / 1 A supply on the **+5V** pad of the board. The on-board regulator
makes the 3.3 V. Connect the GND of the supply to the GND of the converter.
With this supply, you can read and write the full 4 MB without a single
brownout. Leave the converter's 3V3 and 5V pins unconnected.

To enter bootloader mode, connect **IO0 to GND before you power on**. On the
ESP32-SOLO-1C, antenna up, IO0 is the bottom pin of the right-hand row (pin 25).

On one Core 200S-P (ESP32-S0WD rev 1.0, 4 MB flash, manufacturer `0x20` device
`0x4016`), the stock image has a two-slot OTA layout. `ota_0` is at `0x10000`
and `ota_1` is at `0x190000`. The image also has `nvs`, `usercfg`, `storage`
and `log` partitions. Erase the whole flash before you write the ESPHome
factory image.

### The MCU UART pins

On the original ESP32-SOLO-1C, the MCU uses `GPIO16` (ESP RX, MCU TX) and
`GPIO17` (ESP TX, MCU RX). This is the same as on the Core 300S and 400S. The
original-ESP32 files in this folder use these pins. Every unit flashed on its
own module so far needed them:

| Unit | Board | MCU FW | `rx_pin` | `tx_pin` | Report |
|------|-------|--------|----------|----------|--------|
| Core 200S-P | stock banner `Device model: Core200s_MCU` / `Hardware version: 2.0`, Wi-Fi FW 1.1.15 | — | `GPIO16` | `GPIO17` | [#60](https://github.com/tuct/levoit/issues/60) |
| Core 200S (EU) | `EH-BY-41916-C-V1.0`, label `U1:V2.0.11` `U2:V1.0.04` | 2.0.11 | `GPIO16` | `GPIO17` | [#240](https://github.com/tuct/levoit/issues/240) |

Until December 2026, these files had the two pins the other way round (rx
`GPIO17` / tx `GPIO16`). That pairing came from a unit that ran on a Seeed XIAO
wired to the test pads. It never came from the original module. If you flashed
a unit with the old defaults, swap the two pins.

If the pins are the wrong way round, the ESPHome log shows `>>> TX:` frames
every few seconds. The log never shows a received frame. `MCU Version` stays
unknown, and the fan entity does not follow the buttons on the unit. Wi-Fi and
the Home Assistant connection work correctly. Thus it looks like an ESPHome
problem, but the cause is only the two pins.

### Backup Existing Firmware

```bash
esptool --baud 115200 read_flash 0 ALL levoit-core200s-backup.bin
```

Read the flash two times and compare the two files (`cmp`). If the two reads
are different, the backup is not valid. The image holds your Wi-Fi credentials
and the VeSync pairing. Keep it private.

> Note: The backup can fail on some boards. Continue at your own risk.

Then [flash and, if needed, restore](../../docs/installing.md#3-flash-the-original-esp32):

```bash
esphome run levoit-core200s.yaml
```

Refer to the [component README](../../components/levoit/README.md) for the UART
pin mapping of each board.

The board photo shows the wiring:

![Wiring diagram for backing up or flashing the original module: a 3.3 V USB-UART adapter with GND on ISP1 GND, a 5 V supply on ISP1 +5V (the adapter's 3V3 not connected), its RX on TXD and its TX on RXD; IO0 held and EN tapped against the module shield (GND) by hand](images/wiring-flash.jpg)

## 4. Add your own ESP32 (recommended)

When you replace the original ESP32, the original firmware stays intact. You
can easily switch back. This route uses the `RX` / `TX` test pads (the ESP32-to-MCU link), not the
`TXD` / `RXD` flashing pads on ISP1.

**Wiring (Seeed XIAO ESP32-S3):**

| PCB | XIAO ESP32-S3 |
|-----|----------|
| EN | GND |
| 3.3V | 3.3V |
| GND | GND |
| RX | GPIO05 (pad D4) |
| TX | GPIO04 (pad D3) |

On the board, these two pads have the labels `TXD` and `RXD`. `TXD` (by R31) is
the MCU's TX and goes to the ESP's RX. `RXD` (by R32) is the MCU's RX. The
photo below and the diagrams show this wiring. The pad labels are the MCU's
names. The table uses the ESP's names. These pads are not the `TXD` / `RXD` of
ISP1.

<img src="./images/pcb_wire_s3.jpg" width="420" alt="PCB ESP32-S3 wiring">

> Pull the `EN` pin of the original ESP32 to GND to disable it.

**Recommended modules:**
- [Seeed XIAO ESP32-S3](https://www.seeedstudio.com/XIAO-ESP32S3-p-5627.html?sensecap_affiliate=3gGMlPv&referring_service=link)
- [Seeed XIAO ESP32-C3](https://www.seeedstudio.com/Seeed-XIAO-ESP32C3-p-5431.html?sensecap_affiliate=3gGMlPv&referring_service=link)

The table shows each board from the top. Under each board are the pins that
this model's configs use, seen from below. RX (from the MCU's TX) is green. TX
(to the MCU's RX) is purple.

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

The diagrams show the wiring on the board for each XIAO config:

![Wiring diagram for a Seeed XIAO ESP32-C3: 3.3 V from 3V3 pad to 3V3, GND pad to GND, TXD by R31 (MCU TX) to D3 (RX), D2 (TX) to RXD by R32 (MCU RX), and EN to GND pad](images/wiring-xiao-c3.jpg)

![Wiring diagram for a Seeed XIAO ESP32-S3: 3.3 V from 3V3 pad to 3V3, GND pad to GND, TXD by R31 (MCU TX) to D4 (RX), D3 (TX) to RXD by R32 (MCU RX), and EN to GND pad](images/wiring-xiao-s3.jpg)

[`tools/wiring_diagrams.py`](../../tools/wiring_diagrams.py) makes the
diagrams from [`wiring.json`](wiring.json). Each diagram names the board
revision that it shows.

Refer to [Wiring, parking the original, strapping pins](../../docs/installing.md#4-add-your-own-esp32)
in the install guide.

## 5. Assembly

**Placement of new ESP**

There is no room for the ESP32 inside the unit. I put mine outside in the airstream. I had to break out a small part to put the wires through.

<img src="./images/esp_1.jpg" width="420" alt="custom esp">

<img src="./images/esp_2.jpg" width="420" alt="custom esp">

<img src="./images/esp_3.jpg" width="420" alt="custom esp">

<img src="./images/esp_4.jpg" width="420" alt="custom esp">

<img src="./images/esp_5.jpg" width="420" alt="custom esp">

<img src="./images/esp_6.jpg" width="420" alt="custom esp">

1. Connect the logic board again.
2. Attach the logic board / top module with its screws.
3. Put the top sleeve back onto the base.
4. Install the screws again. Do not overtighten them, because they are soft metal.
5. Install the filter and the base cover.

When the unit has power again, refer to
[What to check](../../docs/installing.md#5-assembly).

## Hardware & protocol notes

[PROTOCOL.md](./PROTOCOL.md) describes the UART protocol as captured from the
stock firmware. It covers the status byte map and the display byte pair. It
also tells why filter life is not on the wire. It also has the commands and
the symptoms from [#60](https://github.com/tuct/levoit/issues/60).
