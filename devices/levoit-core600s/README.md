[← Back](../../README.md)

# Levoit Core 600S - Custom Firmware (ESPHome)

This page shows how to put ESPHome on the Core 600S. The `levoit` component
connects the unit to Home Assistant without the cloud. This model is
supported. The recommended route is to add your own ESP32. Before you flash
the original ESP32, check which module your unit has. The
[install guide](../../docs/installing.md) has the steps that are the same for
all devices. This page has the steps that are particular to the Core 600S.

## Quick Facts

| Item | Value |
|------|-------|
| Model | Core 600S |
| Tested MCU FW | 2.0.1 |
| ESP Module | ESP32-SOLO-1C or ESP32-C3-SOLO-1. Both found in retail units. Check yours |
| Fan Speeds | 4 |
| CADR (spec) | 641 m³/h |
| Noise | 26–54 dB |
| Room Size | 9–147 m² (97–1,582 ft²) |
| ESPHome | 2026.6.0+ |
| PM Sensor | Luftme LD15 |

## Features

| Feature | Type | Notes |
|---------|------|-------|
| Fan | fan | 4 speeds, presets: Manual / Auto / Sleep |
| Auto Mode | select | Default / Quiet / Room Size / ECO |
| Auto Mode Room Size | number | 9–147 m² |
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

## 1. Build the firmware

**With Home Assistant (recommended):** [Levoit ESPHome](https://github.com/tuct/levoit-esphome-ha)
→ *Add device* → **Core 600S** → the original ESP (ESP32-SOLO-1C only), Seeed XIAO ESP32-C3 or
ESP32-S3. [Step by step](../../docs/installing.md#with-home-assistant-recommended).

**Manually:** Use the files in this folder. Build them with the ESPHome CLI or
paste them into the Device Builder. Select the config that matches your module.
[Step by step](../../docs/installing.md#manually).

| Board | ESPHome CLI | Device Builder / web builder |
|-------|-------------|------------------------------|
| original ESP32-SOLO-1C | `levoit-core600s.yaml` | `levoit-core600s-builder.yaml` |
| Seeed XIAO ESP32-C3 | `levoit-core600s-c3.yaml` | `levoit-core600s-builder-c3.yaml` |
| Seeed XIAO ESP32-S3 | `levoit-core600s-s3.yaml` | `levoit-core600s-builder-s3.yaml` |

```bash
esphome run levoit-core600s-c3.yaml
```

```bash
esphome run levoit-core600s-s3.yaml
```

## 2. Disassembly

1. Remove the base and the filter from the upper assembly.
2. Turn the upper assembly upside down.

<img src="images/C600S_underside_annotated.jpg" width="420" alt="Levoit Core 600S Underside">

3. Remove the screws highlighted in green.
4. Optional: Remove the screws highlighted in blue. Then you can remove the fan grille and the gasket piece. This makes it easier to remove the fan. Be careful: the PM2.5 sensor is then loose.

<img src="images/C600S_inside_upper_assembly.jpg" width="420" alt="Levoit Core 600S Upper Inside">

5. To release the fan, remove the screws behind the plastic plugs in each handle.

<img src="images/C600S_handle_screws.jpg" width="420" alt="Levoit Core 600S Handle Screws">

6. Remove the handles.
7. Carefully slide the fan assembly out a small distance.

Some cables connect to the control board. The control board is clipped into the top fan grille. The holes from the handles make it relatively easy to disconnect these cables from the control board.

<img src="images/C600S_handle_access_hole.jpg" width="420" alt="Levoit 600S Access Hole">

8. Carefully disconnect these cables.
9. Pull the fan assembly out.

<img src="images/C600S_unplugging_cables.jpg" width="420" alt="Levoit 600S Unplugging Cables">

You now have access to the ESP32 for flashing.

<img src="images/C600S_top_case.jpg" width="420" alt="Levoit 600S Top Case">

## 3. Flash the original ESP32

The board has the labels of the ESP32 programming header on both sides. Thus you do not have to remove the board from the case. If you do not replace the ESP32, write down which ESP32 your unit has. So far, units with **ESP32-C3-SOLO-1** and units with **ESP32-SOLO-1C** are known.

The header for the ESP32 is highlighted in blue. Connect your UART adapter to this header. Make sure that TX and RX are the right way around. TX and RX on this board are the TX and RX of the ESP32. Sometimes, labels match your adapter instead. Note: The header uses **3V3**, *not 5V*.

The header for the microcontroller is highlighted in yellow. Do not use this header to flash ESPHome.

<img src="images/C600S_control_board_annotated.jpg" width="420" alt="Levoit 600S Control Board">

The recommended route is to replace the original module with a new ESP module.

**Recommended modules:** refer to [Add your own ESP32](#4-add-your-own-esp32-recommended).

`levoit-core600s.yaml`, its builder file and the Home Assistant *original*
template are for the **ESP32-SOLO-1C** (`esp32dev`, UART on GPIO16/17). There
is no config for an original **ESP32-C3-SOLO-1** yet. On a unit with that
module, [add your own ESP32](#4-add-your-own-esp32-recommended).

Make a backup first. Then [flash and, if needed, restore](../../docs/installing.md#3-flash-the-original-esp32):

```bash
esptool read_flash 0 ALL levoit-core600s-backup.bin
esphome run levoit-core600s.yaml
```

The board photo shows the wiring:

![Wiring diagram for backing up or flashing the original module: a 3.3 V USB-UART adapter with GND on header GND, 3V3 on header 3V3, its RX on TXD and its TX on RXD; IO0 held and EN tapped against the module shield (GND) by hand](images/wiring-flash.jpg)

## 4. Add your own ESP32 (recommended)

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

> TODO: add wiring photos and pin mapping

The diagrams show the wiring on the board for each XIAO config:

![Wiring diagram for a Seeed XIAO ESP32-C3: 3.3 V from J1 3V3 to 3V3, J1 GND to GND, TP36 (MCU TX) to D3 (RX), D2 (TX) to TP31 (MCU RX), and EN to J1 GND](images/wiring-xiao-c3.jpg)

![Wiring diagram for a Seeed XIAO ESP32-S3: 3.3 V from J1 3V3 to 3V3, J1 GND to GND, TP36 (MCU TX) to D4 (RX), D3 (TX) to TP31 (MCU RX), and EN to J1 GND](images/wiring-xiao-s3.jpg)

[`tools/wiring_diagrams.py`](../../tools/wiring_diagrams.py) makes the
diagrams from [`wiring.json`](wiring.json). Each diagram names the board
revision that it shows.

Refer to [Wiring, parking the original, strapping pins](../../docs/installing.md#4-add-your-own-esp32)
in the install guide.

## 5. Assembly

Do the disassembly steps in the opposite order:

1. Slide the fan assembly back in.
2. Connect the cables to the control board again, through the holes from the
   handles.
3. Install the handles again.
4. Install the screws behind their plastic plugs again.
5. If you removed the screws highlighted in blue, install the fan grille and
   the gasket piece again. Be careful with the loose PM2.5 sensor.
6. Install the screws highlighted in green again.
7. Install the base and the filter.

When the unit has power again, refer to
[What to check](../../docs/installing.md#5-assembly).

## Hardware & protocol notes

[PROTOCOL.md](./PROTOCOL.md) describes how the UART protocol of the Core 600S
differs from the Core 300S/400S. It covers status push, ACK, Light Detect, the
status byte layout and the room size encoding.
