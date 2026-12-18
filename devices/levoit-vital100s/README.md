[← Back](../../README.md)

# Levoit Vital 100S - Custom Firmware (ESPHome)

This page is the guide for ESPHome on the Vital 100S, with the `levoit`
component. Home Assistant then has the features below, with no cloud. This
model is supported. Adding your own ESP32 is the recommended route. Flashing
the original ESP32-C3 also works. The [install guide](../../docs/installing.md)
has the steps that are the same for all devices. This page has the steps that
are particular to the Vital 100S.

## Quick Facts

| Item | Value |
|------|-------|
| Model | Vital 100S |
| Tested MCU FW | 1.0.5 |
| ESP Module | ESP32-C3-SOLO-1 |
| MCU | Chipsbank CBM7?32FLQ16, LQFP-48 (U2, marking in `images/Vital100s-board_back.jpg`; the fifth character reads as 3 or J). No public datasheet found |
| Board | Vital 100S-C_V1.3P1.4 20221027 |
| Fan Speeds | 4 |
| CADR (spec) | 221 m³/h |
| Noise | 23–52 dB |
| Room Size | 9–52 m² (97–560 ft²) |
| ESPHome | 2026.6.0+ |
| PM Sensor | PM1003 |

## Features

| Feature | Type | Notes |
|---------|------|-------|
| Fan | fan | 4 speeds, presets: Manual / Auto / Sleep / Pet |
| Auto Mode | select | Default / Quiet / Efficient |
| Auto Mode Room Size | number | 9–52 m² |
| Auto Mode High Fan Time | text_sensor | Remaining high-speed runtime in efficient mode |
| Efficiency Counter | sensor | Seconds remaining at high fan speed |
| Display | switch | Toggle LED display |
| Child Lock | switch | |
| Light Detect | switch | Auto-dims display when ambient light is low |
| PM2.5 | sensor | µg/m³ |
| AQI | sensor | As reported by MCU |
| Current CADR | sensor | m³/h, updated every 5s |
| Filter Life Left | sensor | % remaining |
| Filter Low | binary_sensor | On when < 5% |
| Filter Lifetime | number | Configurable in months |
| Reset Filter Stats | button | Resets CADR/runtime counters |
| Timer | number | Run timer in minutes |
| MCU Version | text_sensor | |
| Error | text_sensor | "Ok" or "Sensor Error" |

## Known issue: Auto mode reports 25% at the lowest fan rate

In **Auto** mode with Very Good air quality (blue indicator), the unit decreases
the fan to its whisper-quiet sleep speed (below manual level 1). But the fan
slider in Home Assistant continues to show **25%**. This is the lowest of the 4
discrete speed steps. Issue [#72](https://github.com/tuct/levoit/issues/72)
reports this.

On the wire (`0x00 0x55` status payload), the MCU reports two fan-speed fields:

| DP | Name | Value in Auto-low | Used for |
|----|------|-------------------|----------|
| `0x04` | `FanLevel` | `0` (sleep speed; manual levels are `1`–`4`) | The fan entity's speed (clamped to `1..4` -> 25 / 50 / 75 / 100%) and CADR tracking |
| `0x05` | `FanSpeed` | `1` (`1`–`4`) | Parsed and logged (`vital_status.cpp`) |

The 4-speed `Fan` entity of ESPHome represents speeds `1..4` (`25%..100%`) only
when the fan is `ON`. In Home Assistant, `0%` means `OFF`. Thus the component
clamps `FanLevel = 0` to speed `1` (`25%`) on the fan slider, to keep the
entity `ON`. But
`Current CADR` and filter wear tracking apply the 63% sleep-speed derating
(`34 m³/h` instead of `55 m³/h` on Vital 100S).

## 1. Build the firmware

**With Home Assistant (recommended):** [Levoit ESPHome](https://github.com/tuct/levoit-esphome-ha)
→ *Add device* → **Vital 100S** → the original ESP, Seeed XIAO ESP32-C3 or
ESP32-S3. [Step by step](../../docs/installing.md#with-home-assistant-recommended).

**Manually:** the files in this folder, built with the ESPHome CLI or pasted
into the Device Builder. [Step by step](../../docs/installing.md#manually).

| Board | ESPHome CLI | Device Builder / web builder |
|-------|-------------|------------------------------|
| original ESP32-C3-SOLO-1 | `levoit-vital100s.yaml` | `levoit-vital100s-builder.yaml` |
| Seeed XIAO ESP32-C3 | `levoit-vital100s-c3.yaml` | `levoit-vital100s-builder-c3.yaml` |
| Seeed XIAO ESP32-S3 | `levoit-vital100s-s3.yaml` | `levoit-vital100s-builder-s3.yaml` |
| ESP32 dev kit, [custom hardware](#custom-hardware-if-pcbmcu-is-fried) | `vital100-custom.yaml` | — |

```bash
esphome run levoit-vital100s.yaml
```

## 2. Disassembly

Remove the top cover to access the PCB. First, carefully open the left side.
Use a plastic pry tool or a kitchen knife:

<img src="./images/Vital100s-open_top_01_small.jpg" width="420" alt="Open Vital 100s">

Each side has hooks. You must apply some force, but be gentle:

<img src="./images/Vital100s-open_top_03_small.jpg" width="420" alt="Open Vital 100s">

Open both sides. Then pull the top cover firmly upward:

<img src="./images/Vital100s-open_top_04_small.jpg" width="420" alt="Open Vital 100s">

Be careful with the cables. Slide them out of the holder on the right side:

<img src="./images/Vital100s-open_top_05_cables_small.jpg" width="420" alt="Open Vital 100s">

The PCB is now fully accessible:

<img src="./images/Vital100s-open_top_06_small.jpg" width="420" alt="Open Vital 100s">

### Debug Header Pinout

| Pin | Signal |
|-----|--------|
| 1 | EN (reset) |
| 2 | GND |
| 3 | 3.3V |
| 4 | TX |
| 5 | RX |
| 6 | IO0 |

<img src="./images/Vital100s-board_pinout_small.jpg" width="420" alt="Board pinout">

The labels "GPIO 17/TX" and "GPIO 16/RX" on the two test pads in this photo
are wrong. The ESP32-C3-SOLO-1 has no GPIO16/17 there. TP57 is module pin 28
(`IO19`, the MCU's RX). TP64 is module pin 27 (`IO18`, the MCU's TX). Section 4
shows the same pads.
<img src="./images/Vital100s-board_connector_small.jpg" width="420" alt="Board connector">

## 3. Flash the original ESP32

Connect a USB-UART adapter (3.3V TTL) to the [debug header](#debug-header-pinout).
Cross TX and RX:
- Adapter TX → MCU RX
- Adapter RX → MCU TX

Connect **IO0 to GND before powering on** to enter bootloader mode.

Then [back up, flash and, if needed, restore](../../docs/installing.md#3-flash-the-original-esp32):

```bash
esptool read_flash 0 ALL levoit-vital100s-backup.bin
esphome run levoit-vital100s.yaml
```

> Note: The backup can fail if a watchdog protects it. In that case, supply
> external power and try again.

Refer to the [component README](../../components/levoit/README.md) for the UART
pin mapping of each board.

The board photo below shows the wiring:

![Wiring diagram for backing up or flashing the original module: a 3.3 V USB-UART adapter with GND on header GND, 3V3 on header 3.3V, its RX on header TX and its TX on header RX; IO0 held and EN tapped against the module shield (GND) by hand](images/wiring-flash.jpg)

## 4. Add your own ESP32 (recommended)

When you add your own ESP and keep the original module, the original firmware
does not change. You do not desolder anything, so the change is fully
reversible.

**Recommended modules:**
- [Seeed XIAO ESP32-S3](https://www.seeedstudio.com/XIAO-ESP32S3-p-5627.html?sensecap_affiliate=3gGMlPv&referring_service=link)
- [Seeed XIAO ESP32-C3](https://www.seeedstudio.com/Seeed-XIAO-ESP32C3-p-5431.html?sensecap_affiliate=3gGMlPv&referring_service=link)

The table shows each board from the top. Under each board, it shows the pins
that the configs for this model use, seen from below. RX (from the MCU's TX)
is green. TX (to the MCU's RX) is purple.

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

Photo by [@gorischek](https://github.com/tuct/levoit/issues/72), used with
permission:

<img src="./images/Vital100s-esp_installed_small.jpg" width="420" alt="Vital 100S with a XIAO ESP32 installed">

The photo shows these items, from top to bottom:

* The **original ESP32** in its shield can at the top. It is still installed,
  with wires connected to its pads.
* A **Seeed Studio XIAO**, flat on the board in the free space to the right of
  the MCU. Fine enamelled wire connects it.
* A **XIAO FPC Antenna A-01**, the flexible external antenna. It is attached to
  the inside of the housing, and its cable goes to the XIAO's u.FL connector.
* **Hot glue at every wire anchor**. The hot glue lets the installation survive
  the vibration of the fan.

### Wiring

Use four wires, plus one more wire to silence the original module:

| Connection | Where |
|-----------|-------|
| `3.3V`, `GND` | Debug header pins 3 and 2 |
| ESP `RX` ← MCU `TX` | Test pad adjacent to R92, at the corner of the original module. **TP64** in the pinout photo, **TP54** on other boards. Same net as module pin 27 (`IO18`) |
| ESP `TX` → MCU `RX` | Test pad **TP57**, adjacent to header pin 6 (`IO0`). Same net as module pin 28 (`IO19`) |
| Original ESP32 `EN` → `GND` | Debug header **pin 1**, connected to pin 2 |

The MCU link is **not** on the debug header. Header pins 4 and 5 are the
flashing UART of the original module. The [pinout photo](#debug-header-pinout)
labels them *UART - Flash FW*. The ESP ↔ MCU UART uses the two test pads that
the photo labels *UART ESP <> MCU*. On the original ESP32-C3, these are
GPIO18/19 (refer to `levoit-vital100s.yaml`). When you hold the original module
in reset, the TX/RX pins of the header have no useful connection.

If a pad label does not match, use the module as the reference. The FCC user
manual of the ESP32-C3-SOLO-1 (FCC ID 2AC7Z-ESPC3SOLO) gives its pinout. Hold
the module so that you can read its text. Pins 25-28 are then the bottom four
pins on the right side, counted upwards: `IO9`, `IO10`, `IO18`, `IO19`. A beep
test from each pad to pins 27 and 28 confirms the pair.

The debug header has `EN` on pin 1. Thus you can hold the original module in
reset directly from the header, with no probing. Do not connect the TX of your
ESP until you hold the original module in reset. If you do, both modules drive
the same line.

> **Use an external antenna.** The board is low in a plastic housing, adjacent
> to a metal fan assembly. The onboard antenna of the XIAO works. But if your
> Wi-Fi is marginal, the FPC antenna in the photo is a worthwhile upgrade. The
> XIAO variants with a u.FL connector need their antenna switch set in firmware.

The diagrams below show the wiring on the board for each XIAO config:

![Wiring diagram for a Seeed XIAO ESP32-C3: 3.3 V from header pin 3 to 3V3, header pin 2 to GND, TP64 (MCU TX) to D3 (RX), D4 (TX) to TP57 (MCU RX), and EN to header pin 2 GND](images/wiring-xiao-c3.jpg)

![Wiring diagram for a Seeed XIAO ESP32-S3: 3.3 V from header pin 3 to 3V3, header pin 2 to GND, TP64 (MCU TX) to D4 (RX), D5 (TX) to TP57 (MCU RX), and EN to header pin 2 GND](images/wiring-xiao-s3.jpg)

[`tools/wiring_diagrams.py`](../../tools/wiring_diagrams.py) makes the diagrams
from [`wiring.json`](wiring.json). Each diagram names the board revision that it
shows.

The install guide has more on [wiring, parking the original, strapping pins](../../docs/installing.md#4-add-your-own-esp32).

## 5. Assembly

Reverse the disassembly:

1. Slide the cables back into the holder on the right side.
2. Fit the top cover back onto its hooks on both sides.

For your own ESP32, the [photo in step 4](#4-add-your-own-esp32-recommended)
shows one placement:

* The XIAO is flat on the board, to the right of the MCU.
* The FPC antenna is attached to the inside of the housing.
* Hot glue is at every wire anchor.

Reassemble and enjoy! After you apply power, refer to
[What to check](../../docs/installing.md#5-assembly).

## Other routes

### Custom Hardware (if PCB/MCU is fried)

This full custom replacement build uses these parts:

* 7× [Touch buttons](https://amzn.to/4sZdCNO)
* 1× [4-Digit TM1637 Display](https://www.az-delivery.de/products/4-digit-display)
* 16× LEDs, 3mm white, 2.7V
* Diode 1N4000
* [ESP32 dev kit V4](https://amzn.to/4qLOvwh)
* Level Shifter
* DC-DC Converter MP1584

**Fan PWM info:** 24V, 5V signal, 1.6kHz, duty cycle 10–90% (`min: 0.1`, `max: 0.9`)
**Fan speed signal:** 5V, frequency = speed (0=off, 60Hz=slowest, 185Hz=max)

The config for this build is `vital100-custom.yaml`.

#### Custom Schematics

<img src="./images/custom_schematics.png" width="600" alt="Schematics">

The AZ-Delivery TM1637 display drives the 16 LEDs: SEG1=LED1, SEG2=LED2, ...

<img src="./images/TM1637.jpg" width="49%" alt="TM1637">
<img src="./images/leds_to_tm1637.png" width="49%" alt="LEDs to TM1637">
