[← Back](../../README.md)

# Levoit Vital 200S (Pro) - Custom Firmware (ESPHome)

The Vital 200S uses the same protocol as the Vital 100S. @dnsefe tested it with
the original ESP.

This page is the guide for ESPHome on the Vital 200S and 200S Pro, with the
`levoit` component. Home Assistant then has the features below, with no cloud.
Adding your own ESP32 is the recommended route. Flashing the original ESP32-C3
also works. The [install guide](../../docs/installing.md) has the steps that
are the same for all devices. This page has the steps that are particular to
the Vital 200S.

## Quick Facts

| Item | Value |
|------|-------|
| Model | Vital 200S / Vital 200S Pro |
| Tested MCU FW | 1.0.5 |
| ESP Module | ESP32-C3-SOLO-1 |
| Board | `Vital 200S-V1.2P1.4SP5` (read on one unit; other revisions not seen yet) |
| Fan Speeds | 4 |
| CADR (spec) | 415 m³/h |
| Noise | 23–58 dB |
| Room Size | 9–87 m² (97–936 ft²) |
| ESPHome | 2026.6.0+ |
| PM Sensor | PM1003 |

## Features

| Feature | Type | Notes |
|---------|------|-------|
| Fan | fan | 4 speeds, presets: Manual / Auto / Sleep / Pet |
| Auto Mode | select | Default / Quiet / Efficient |
| Auto Mode Room Size | number | 9–87 m² |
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
| Sleep Mode Type | select | Default / Custom1 / Custom2. The sleep settings below need a custom type |
| Quick Clean | switch, number, select | On/off, minutes, fan speed Minimum / 1–4 |
| White Noise | switch, number, select | On/off, minutes, fan speed Minimum / 1–4. It is fan noise, not a speaker |
| Sleep | number, select | Minutes, fan speed Minimum / 1–4 / Auto |
| Daytime | switch, select | On or off after sleep, work mode Auto / 1–4 / Pet |
| MCU Version | text_sensor | |
| Error | text_sensor | "Ok" or "Sensor Error" |

## Home Assistant Device Dashboard

### Fan
<img width="420" alt="image" src="https://github.com/user-attachments/assets/f5a88bef-3bc6-46f4-8645-e4db452c200d" />

### Sensors
<img width="411" height="522" alt="image" src="https://github.com/user-attachments/assets/3e8132f2-d138-42f1-a4b3-b448a05de7c1" />

### Configuration
<img width="290" height="763" alt="image" src="https://github.com/user-attachments/assets/14f3005e-3241-49c4-827e-9552cf4f7211" />

## 1. Build the firmware

**With Home Assistant (recommended):** [Levoit ESPHome](https://github.com/tuct/levoit-esphome-ha)
→ *Add device* → **Vital 200S** → the original ESP, Seeed XIAO ESP32-C3 or
ESP32-S3. [Step by step](../../docs/installing.md#with-home-assistant-recommended).

**Manually:** the files in this folder, built with the ESPHome CLI or pasted
into the Device Builder. [Step by step](../../docs/installing.md#manually).

| Board | ESPHome CLI | Device Builder / web builder |
|-------|-------------|------------------------------|
| original ESP32-C3-SOLO-1 | `levoit-vital200s.yaml` | `levoit-vital200s-builder.yaml` |
| Seeed XIAO ESP32-C3 | `levoit-vital200s-c3.yaml` | `levoit-vital200s-builder-c3.yaml` |
| Seeed XIAO ESP32-S3 | `levoit-vital200s-s3.yaml` | `levoit-vital200s-builder-s3.yaml` |

```bash
esphome run levoit-vital200s.yaml
```

## 2. Disassembly

1. Remove the front filter cover.
2. Remove the 4 phillips screws.
   * <img width="600" alt="image" src="https://github.com/user-attachments/assets/ed008acd-d4b0-4e55-b0e3-2e4bc2d6aabe" />

3. Pry out the white trim. Slide the top black control panel towards you.
   > I pried out the white trim pieces and then slid the black control panel
   > grille forward. This broke the clips, but it worked.
4. The wires are very short. Try to unplug and unclip them.
   * <img width="420"  alt="image" src="https://github.com/user-attachments/assets/f3fbd137-6c23-4c41-bb4f-2928d6935798" />

### Debug Header Pinout

| Pin | Signal |
|-----|--------|
| 1 | EN (reset) |
| 2 | GND |
| 3 | 3.3V |
| 4 | TX |
| 5 | RX |
| 6 | IO0 |

## 3. Flash the original ESP32

Connect a USB-UART adapter (3.3V TTL) to the [debug header](#debug-header-pinout).
Cross TX and RX:
- Adapter TX → MCU RX
- Adapter RX → MCU TX

Connect **IO0 to GND before powering on** to enter bootloader mode.

Then [back up, flash and, if needed, restore](../../docs/installing.md#3-flash-the-original-esp32):

```bash
esptool read_flash 0 ALL levoit-vital200s-backup.bin
esphome run levoit-vital200s.yaml
```

> Note: The backup can fail if a watchdog protects it. In that case, supply
> external power and try again.

Refer to the [component README](../../components/levoit/README.md) for the UART
pin mapping of each board.

The board photo below shows the wiring:

![Wiring diagram for backing up or flashing the original module: a 3.3 V USB-UART adapter with GND on header GND, 3V3 on header 3.3V, its RX on header TXD and its TX on header RXD; IO0 held and EN tapped against the module shield (GND) by hand](images/wiring-flash.jpg)

## 4. Add your own ESP32 (recommended)
> @bcrook tested this on a Seeed Xiao ESP32-C6 with a Vital 200S-P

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

<img width="600" alt="image" src="https://github.com/user-attachments/assets/b7235e33-998f-4eea-ae13-3d3470a87ece" />

1. Bridge EN and GND on the debug header. This forces the original ESP32 into
   the reset/off state.
2. Connect power to the new ESP32:
   * 5V from the lower debug header to V-BUS on the ESP32. This is the `+5V`
     pin of the MCU's programming header (`+5V`, `GND`, `TDIO`, `TCK`). Its
     `GND` is adjacent to it.
   * Or, 3.3V from the right (ESP32) debug header.
3. Connect a ground cable to the GND pin on the new ESP32.

### RX and TX lines
> This worked for me. Other spots can be better.

> [!WARNING]
> Do not use the lower debug headers. They are 5V.

Each pad has the name of its function on the MCU side, as in the diagrams below.
- **MCU RX** is the pad adjacent to R18: the green (upper) pad in the photo, the
  left pad in the diagrams. Solder it to **TX** on the new ESP32.
- **MCU TX** is the other pad: the yellow (lower) pad in the photo, the right
  pad in the diagrams. Solder it to **RX** on the new ESP32.

> [!CAUTION]
> Do not connect TX to TX. The TX of the new ESP32 goes to MCU RX, and its RX
> goes to MCU TX. If you connect them the other way, the ESP32 receives no
> status from the MCU.

> [!NOTE]
> On one Vital 200S-P (LAP-V201S-WUS), the two pads are the other way around:
> MCU TX is the pad adjacent to R18. If the ESP32 receives no status from the
> MCU, swap the two wires. Refer to
> [discussion #245](https://github.com/tuct/levoit/discussions/245).


<img width="600" alt="image" src="https://github.com/user-attachments/assets/9d62bf89-923d-42b1-8cf9-a8a2e2b00e47" />

The diagrams below show the wiring on the board for each XIAO config:

![Wiring diagram for a Seeed XIAO ESP32-C3: 3.3 V from header 3.3V to 3V3 or 5 V from +5V on the MCU's programming header to 5V, header GND to GND, right pad (MCU TX) to D3 (RX), D4 (TX) to left pad (MCU RX), and EN to header GND](images/wiring-xiao-c3.jpg)

![Wiring diagram for a Seeed XIAO ESP32-S3: 3.3 V from header 3.3V to 3V3 or 5 V from +5V on the MCU's programming header to 5V, header GND to GND, right pad (MCU TX) to D4 (RX), D5 (TX) to left pad (MCU RX), and EN to header GND](images/wiring-xiao-s3.jpg)

[`tools/wiring_diagrams.py`](../../tools/wiring_diagrams.py) makes the diagrams
from [`wiring.json`](wiring.json). Each diagram names the board revision that it
shows.

The install guide has more on [wiring, parking the original, strapping pins](../../docs/installing.md#4-add-your-own-esp32).

## 5. Assembly

Reverse the disassembly:

1. Plug the short wires back in.
2. Clip the wires.
3. Slide the top black control panel back.
4. Install the 4 phillips screws again.
5. Install the front filter cover again.

Reassemble and enjoy! After you apply power, refer to
[What to check](../../docs/installing.md#5-assembly).
