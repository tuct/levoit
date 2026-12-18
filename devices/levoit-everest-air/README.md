[← Back](../../README.md)

# Levoit Everest Air - Custom Firmware (ESPHome)

This page is the guide for ESPHome on the Everest Air, with the `levoit`
component. Home Assistant then has the features below, with no cloud. Adding
your own ESP32 is the recommended route. Flashing the original module also
works. The [install guide](../../docs/installing.md) has the steps that are the
same for all devices. This page has the steps that are particular to the
Everest Air.

## Quick Facts

| Item | Value |
|------|-------|
| Model | Everest Air |
| Tested MCU FW | 1.0.2 |
| ESP Module | ESP32-SOLO-1 |
| Board | xxx |
| Fan Speeds | 3 + Turbo |
| CADR (spec) | 612 m³/h |
| Noise | 24–56 dB |
| Room Size | 9–123 m² (97–1328 ft²) |
| ESPHome | 2026.6.0+ |
| PM Sensor | PM1.0 / PM2.5 / PM10 |

## Features

| Feature | Type | Notes |
|---------|------|-------|
| Fan | fan | 3 manual speeds + presets: Manual / Auto / Sleep / Turbo |
| Auto Mode | select | Default / Eco |
| Display | switch | Toggle LED display |
| Child Lock | switch | |
| Light Detect | switch | Auto-dims display when ambient light is low |
| PM1.0 | sensor | µg/m³ (3-channel PM monitor) |
| PM2.5 | sensor | µg/m³ |
| PM10 | sensor | µg/m³ (3-channel PM monitor) |
| AQI | sensor | As reported by MCU |
| Current CADR | sensor | m³/h, updated every 5s |
| Filter Life Left | sensor | % remaining |
| Filter Low | binary_sensor | On when < 5% |
| Filter Lifetime | number | Configurable in months |
| Reset Filter Stats | button | Resets CADR/runtime counters |
| Timer | number | Run timer in minutes |
| MCU Version | text_sensor | |
| Vent Angle | number | EverestAir-specific motorized louver, 45–90° |
| Cover Open | binary_sensor | Back/filter door open. The unit powers off when the door is open |

## Cover Open Sensor

The unit has a cover open sensor. To make the unit run when the cover is open,
trick the sensor. Use a magnet opt mid, as the photo shows:

<img src="./images/cover_sensor_hack_1.jpg" width="420" alt="Board pinout">

## 1. Build the firmware

**With Home Assistant (recommended):** [Levoit ESPHome](https://github.com/tuct/levoit-esphome-ha)
→ *Add device* → **Everest Air** → the original ESP, Seeed XIAO ESP32-C3 or
ESP32-S3. [Step by step](../../docs/installing.md#with-home-assistant-recommended).

**Manually:** the files in this folder, built with the ESPHome CLI or pasted
into the Device Builder. [Step by step](../../docs/installing.md#manually).

| Board | ESPHome CLI | Device Builder / web builder |
|-------|-------------|------------------------------|
| original ESP32-SOLO-1 | `levoit-everest-air.yaml` | `levoit-everest-air-builder.yaml` |
| Seeed XIAO ESP32-C3 | `levoit-everest-air-c3.yaml` | `levoit-everest-air-builder-c3.yaml` |
| Seeed XIAO ESP32-S3 | `levoit-everest-air-s3.yaml` | `levoit-everest-air-builder-s3.yaml` |

```bash
esphome run levoit-everest-air.yaml
```

## 2. Disassembly

Remove the 3 black screws from the top:

<img src="./images/back_remove_skrews.jpg" width="420" alt="Remove Skrews">

Carefully start to open the top from the back. Pull up with help from some
clips:

<img src="./images/back_open.jpg" width="420" alt="Open">

Pull up the left side and the right side. Then remove the top:

<img src="./images/opened.jpg" width="420" alt="Open">

### Debug Header Pinout

Six pads are adjacent to the module. The table gives them in the order of their
silkscreen, from the end nearest the module ([photo](./images/uart_connected.jpg)):

| Pad | Signal |
|-----|--------|
| `TXD0` | the module's UART0 TX |
| `RXD0` | the module's UART0 RX |
| `GND` | GND |
| `3.3V` | 3.3 V |
| `IO0` | boot mode: low at reset starts the ROM bootloader |
| `EN` | reset, active low |

## 3. Flash the original ESP32

Connect a USB-UART adapter (3.3V TTL) to the [debug header](#debug-header-pinout).
Cross TX and RX:
- Adapter TX → `RXD0`
- Adapter RX → `TXD0`

Connect **IO0 to GND before powering on** to enter bootloader mode.

Then [back up, flash and, if needed, restore](../../docs/installing.md#3-flash-the-original-esp32):

```bash
esptool read_flash 0 ALL levoit-everest-air-backup.bin
esphome run levoit-everest-air.yaml
```

> Note: The backup can fail if a watchdog protects it. In that case, supply
> external power and try again.

Refer to the [component README](../../components/levoit/README.md) for the UART
pin mapping of each board.

The board photo below shows the wiring:

![Wiring diagram for backing up or flashing the original module: a 3.3 V USB-UART adapter with GND on header GND, 3V3 on header 3V3, its RX on TXD0 and its TX on RXD0; IO0 held and EN tapped against the module shield (GND) by hand](images/wiring-flash.jpg)

## 4. Add your own ESP32 (recommended)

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

Connect EN (reset) to GND on the debug header. This disables the original ESP32.

Pinout:

<img src="./images/Uart_pins.jpg" width="49%" alt="Board pinout">
<img src="./images/power_pins.jpg" width="49%" alt="Board pinout">

<img src="./images/all_connected.jpg" width="420" alt="Board pinout">

The UART pads for each config:

| Board | Config | UART pads |
|-------|--------|-----------|
| Seeed XIAO ESP32-C3 | `levoit-everest-air-c3.yaml` | D4 to TP82, D3 to TP33, as on a tested unit |
| Seeed XIAO ESP32-S3 | `levoit-everest-air-s3.yaml` | the same GPIO5 / GPIO6, on the S3 pads D4 (to TP33) and D5 (to TP82); untested |

The diagrams below show the wiring on the board for each XIAO config:

![Wiring diagram for a Seeed XIAO ESP32-C3: 5 V from +5 V to 5V, GND next to +5 V to GND, TP33 (MCU TX) to D3 (RX), D4 (TX) to TP82 (MCU RX), and EN to header GND](images/wiring-xiao-c3.jpg)

![Wiring diagram for a Seeed XIAO ESP32-S3: 5 V from +5 V to 5V, GND next to +5 V to GND, TP33 (MCU TX) to D4 (RX), D5 (TX) to TP82 (MCU RX), and EN to header GND](images/wiring-xiao-s3.jpg)

[`tools/wiring_diagrams.py`](../../tools/wiring_diagrams.py) makes the diagrams
from [`wiring.json`](wiring.json). Each diagram names the board revision that it
shows.

The install guide has more on [wiring, parking the original, strapping pins](../../docs/installing.md#4-add-your-own-esp32).

## 5. Assembly

Reverse the disassembly:

1. Put the top back on over its clips.
2. Install the 3 black screws on top again.

Reassemble and enjoy! After you apply power, refer to
[What to check](../../docs/installing.md#5-assembly).

## Hardware & protocol notes

[PROTOCOL.md](./PROTOCOL.md) gives the serial protocol, the vent louver
commands and the status TLV map.
