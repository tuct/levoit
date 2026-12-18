[← Back](../../README.md)
# Philips / MUJI 600-series Air Purifier — AC0650 / AC0651

This is a MUJI-branded, **Philips/Versuni-manufactured** air purifier. An ESPHome
[`philips`](../../components/philips) external component controls it over the MCU↔module UART.
The `model:` option supports two variants. Both variants use the identical
`FE FF` protocol:

- **AC0650/10** — base: fan + filters, no air-quality sensor.
- **AC0651/10** — adds a **PM1003 PM2.5 sensor**, allergen/AQI index, an **Auto**
  fan preset, and "standby sensor monitoring".

<img src="./images/overview.jpg" width="420" alt="Air purifier overview">

Supported. The original module is locked, so the route is to add your own ESP32
([step 4](#4-add-your-own-esp32-recommended)). The [install guide](../../docs/installing.md)
gives the steps that are the same for all devices. This page gives the steps that
are particular to the 600 series.

## Quick Facts

| Item | Value |
|------|-------|
| Models | AC0650/10, AC0651/10 |
| Brand | MUJI (Philips/Versuni OEM) |
| Tested MCU FW | 0.1.9 / 0.2.1|
| Original ESP module | ESP32-C3-WROOM-02U (secure boot — locked) |
| Replacement module | [Seeed XIAO ESP32-C3](https://www.seeedstudio.com/Seeed-XIAO-ESP32C3-p-5431.html?sensecap_affiliate=3gGMlPv&referring_service=link) or [Seeed XIAO ESP32-S3](https://www.seeedstudio.com/XIAO-ESP32S3-p-5627.html?sensecap_affiliate=3gGMlPv&referring_service=link) (or any ESP32-C3 or ESP32-S3) |
| MCU link | UART, 115200 8N1, `FE FF` protocol |
| Fan speeds | 3 (Sleep / Medium / Turbo) + Auto on 651 |
| PM sensor | PM1003 (AC0651 only) |
| ESPHome | 2026.6.0+ |

## Features

The [`philips`](../../components/philips) component gives these entities
(refer to [`common.yaml`](./common.yaml) and the per-model yamls):

| Feature | Type | Models | Notes |
|---------|------|--------|-------|
| Fan | `fan` | both | on/off = power; speeds 1=Sleep, 2=Medium, 3=Turbo; **Auto** preset on 651 |
| Pre-filter | `sensor` | both | `filter_clean` — % remaining |
| HEPA Filter | `sensor` | both | `filter_lifetime` — % remaining |
| Reset Pre-filter | `button` | both | resets the pre-filter counter |
| Reset HEPA Filter | `button` | both | resets the HEPA counter |
| MCU Version | `text_sensor` | both | MCU firmware version string |
| PM2.5 | `sensor` | 651 | µg/m³ (PM1003 sensor) |
| Allergen Index | `sensor` | 651 | 1–12 (tracks PM2.5) |
| Standby Sensor Monitoring | `switch` | 651 | keep the PM sensor running in standby |

## 1. Build the firmware

**With Home Assistant (recommended):** [Levoit ESPHome](https://github.com/tuct/levoit-esphome-ha)
→ *Add device* → **Philips 600 series** (AC0650) → ESP32-C3 or Seeed XIAO
ESP32-S3. There is no Home Assistant template for the AC0651 yet. Build it manually.
[Step by step](../../docs/installing.md#with-home-assistant-recommended).

**Manually:** use the files in this folder. Build them with the ESPHome CLI, or paste
them into the Device Builder. [Step by step](../../docs/installing.md#manually).

| Model | Board | ESPHome CLI | Device Builder / web builder |
|-------|-------|-------------|------------------------------|
| AC0650 | ESP32-C3 | [`philips-ac0650.yaml`](./philips-ac0650.yaml) (`model: AC0650`, choose your ESP32 model) | [`philips-ac0650-builder.yaml`](./philips-ac0650-builder.yaml) |
| AC0650 | Seeed XIAO ESP32-S3 | [`philips-ac0650-s3.yaml`](./philips-ac0650-s3.yaml) | [`philips-ac0650-builder-s3.yaml`](./philips-ac0650-builder-s3.yaml) |
| AC0650 | Seeed XIAO ESP32-C3, local component + verbose logging | [`philips-ac0650-c3_dev.yaml`](./philips-ac0650-c3_dev.yaml) | — |
| AC0650 | ESP32-C3, verbose logging | [`philips-ac0650_dev.yaml`](./philips-ac0650_dev.yaml) | — |
| AC0651 | Seeed XIAO ESP32-C3 | [`philips-ac0651-c3_dev.yaml`](./philips-ac0651-c3_dev.yaml) (`model: AC0651` — adds PM2.5, allergen index, Auto preset, standby sensor) | — |

The builder file has all of the configuration inlined. It loads the component from GitHub.

With a **Seeed XIAO ESP32-S3** instead of a C3, use the same pads as on the XIAO C3
(D7 = MCU TX, D6 = MCU RX). Thus, the wiring is the same. On the S3, these pads
are GPIO44 / GPIO43. This is untested.

Both configs include [`common.yaml`](./common.yaml) for the shared entities. The
`model:` option turns the 651-only datapoints on or off. The rest of the config is
identical for the two variants.

The secrets template in this folder is
[`secrets copy.yaml`](./secrets%20copy.yaml). It holds your Wi-Fi settings and the
ESPHome `api_key` / `ota_password` / `wifi_ap_password`.

**Check the UART pins.** Make sure that the pins in the chosen yaml match your wiring
(`rx_pin`/`tx_pin` substitutions — default `GPIO20`/`GPIO21` for the XIAO C3).

**Flash over USB the first time.** The C3 logs over its native USB serial, so
the MCU UART pins stay free:

```bash
esphome run philips-ac0651-c3_dev.yaml
```

After the first flash, the subsequent updates go over Wi-Fi with OTA.

## 2. Disassembly

> ⚠️ **Unplug the unit first.** You need only a Phillips screwdriver. The AC0650
> and AC0651 have the same chassis and PCB. The 651 has extra components
> populated. Thus, these steps apply to both.

**1. Open the bottom.** Remove the 3 screws on the base. Then lift off the gray
cover and the black cable protector.

<img src="./images/disasembly_01.jpg" width="49%" alt="Bottom screws">
<img src="./images/disasembly_02.jpg" width="49%" alt="Gray cover and cable protector removed">

**2. Free the inner assembly.** Remove the next 3 screws. Carefully slide the
internal assembly out of the housing.

<img src="./images/disasembly_03.jpg" width="49%" alt="Inner screws">
<img src="./images/disasembly_04.jpg" width="49%" alt="Inner assembly slid out">

**3. Reach the PCB.** Remove the top cap to expose the control PCB.

<img src="./images/disasembly_05.jpg" width="49%" alt="Top cap removed">
<img src="./images/disasembly_06.jpg" width="49%" alt="Control PCB exposed">

**4. Remove the PCB.** Remove the remaining 3 screws that hold the PCB. You can then
solder the wires for the new ESP32.

<img src="./images/add_wires.jpg" width="420" alt="PCB removed, ready to add wires">

## 3. Flash the original ESP32

> 🔒 The original ESP32-C3 module has **secure boot enabled & enforced**, so you
> cannot reflash it. Wire your own ESP32-C3 or ESP32-S3 to the MCU UART instead (refer to
> [step 4](#4-add-your-own-esp32-recommended)). [PROTOCOL.md](./PROTOCOL.md#hardware)
> has the boot log that shows it.

## 4. Add your own ESP32 (recommended)

The original ESP32-C3 has secure boot enabled and enforced. Thus, you cannot flash
custom firmware onto it. The only option is to **add your own ESP32-C3** on the MCU
UART and park the original module.

**Recommended modules:**
- [Seeed XIAO ESP32-S3](https://www.seeedstudio.com/XIAO-ESP32S3-p-5627.html?sensecap_affiliate=3gGMlPv&referring_service=link)
- [Seeed XIAO ESP32-C3](https://www.seeedstudio.com/Seeed-XIAO-ESP32C3-p-5431.html?sensecap_affiliate=3gGMlPv&referring_service=link)

The table shows each board from the top. Under each board, a view from below shows
the pins that this model's configs use. RX (from the MCU's TX) is green. TX (to
the MCU's RX) is purple.

<table>
<tr><th><a href="https://www.seeedstudio.com/XIAO-ESP32S3-p-5627.html?sensecap_affiliate=3gGMlPv&referring_service=link">Seeed XIAO ESP32-S3</a></th><th><a href="https://www.seeedstudio.com/Seeed-XIAO-ESP32C3-p-5431.html?sensecap_affiliate=3gGMlPv&referring_service=link">Seeed XIAO ESP32-C3</a></th></tr>
<tr>
<td align="center"><a href="https://www.seeedstudio.com/XIAO-ESP32S3-p-5627.html?sensecap_affiliate=3gGMlPv&referring_service=link"><img src="../../docs/images/xiao/xiao-esp32s3.jpg" width="150" alt="Seeed XIAO ESP32-S3, top"></a></td>
<td align="center"><a href="https://www.seeedstudio.com/Seeed-XIAO-ESP32C3-p-5431.html?sensecap_affiliate=3gGMlPv&referring_service=link"><img src="../../docs/images/xiao/xiao-esp32c3.jpg" width="150" alt="Seeed XIAO ESP32-C3, top"></a></td>
</tr>
<tr>
<td align="center"><img src="../../docs/images/xiao/xiao-esp32s3-pins-rx44-tx43.jpg" width="300" alt="XIAO ESP32-S3 pins from below: D7 (GPIO44) RX, D6 (GPIO43) TX"></td>
<td align="center"><img src="../../docs/images/xiao/xiao-esp32c3-pins-rx20-tx21.jpg" width="300" alt="XIAO ESP32-C3 pins from below: D7 (GPIO20) RX, D6 (GPIO21) TX"></td>
</tr>
</table>

**Wiring:** use 4 wires: `+5V`, `GND`, `RX`, `TX`. The C3 example configs use
`GPIO20` = RX (MCU TX → ESP RX) and `GPIO21` = TX (ESP TX → MCU RX).
The S3 example config uses `GPIO44` = RX (MCU TX → ESP RX) and
`GPIO43` = TX (ESP TX → MCU RX). On the Seeed XIAO ESP32-S3, GPIO44 is D7 and GPIO43 is D6.

> The RX/TX pads are **not** on the pin header. Use the test pads near the original ESP32 on the board.
> Pull the `EN` pin of the original ESP32 to GND. This disables the original ESP32, so it stops driving the bus.

The SIP4 header is the ESP debug console, not the MCU link. Refer to
[Serial interfaces](./PROTOCOL.md#serial-interfaces).

### Wiring the replacement ESP32

Solder 4 wires to the PCB test pads: **`+5V`, `GND`, `RX`, `TX`**. The RX/TX pads
are **not** on the pin header. Use the test pads near the original ESP32.

These diagrams show the wiring on the board for each XIAO config:

![Wiring diagram for a Seeed XIAO ESP32-C3: 5 V from +5V pad to 5V, GND pad to GND, RX pad (MCU TX) to D7 (RX), D6 (TX) to TX pad (MCU RX), and EN to SIP4 GND](images/wiring-xiao-c3.jpg)

![Wiring diagram for a Seeed XIAO ESP32-S3: 5 V from +5V pad to 5V, GND pad to GND, RX pad (MCU TX) to D7 (RX), D6 (TX) to TX pad (MCU RX), and EN to SIP4 GND](images/wiring-xiao-s3.jpg)

[`tools/wiring_diagrams.py`](../../tools/wiring_diagrams.py) makes the diagrams
from [`wiring.json`](wiring.json). Each diagram names the board revision that it shows.

#### AC0650
<img src="./images/ac0650_wiring.jpg" width="49%" alt="AC0650 PCB — all relevant pins">
<img src="./images/ac0650_pcb_closer.jpg" width="49%" alt="AC0650 PCB - Close up">

#### AC0651
<img src="./images/ac651_pcb_all_pins.jpg" width="49%" alt="AC0651 PCB — all relevant pins">
<img src="./images/uart_pins.jpg" width="49%" alt="UART pads (RX / TX)">

**Park the original module.** Pull the original ESP32's `EN` pin to `GND`. This stops it
from driving the UART bus. If it continues to drive the bus, it collides with your new module.
The [component notes](./PROTOCOL.md#esphome-component) hold it low through a ~10k to GND.

#### AC0650
<img src="./images/ac0650_pcb_uart_en_to_gnd.jpg" width="49%" alt="AC0650 Connect EN to GND">
<img src="./images/ac0650_wiring_closer.jpg" width="49%" alt="AC0650 PCB - Close up tagged">

#### AC0651
<img src="./images/pcb_uart_en_to_gnd.jpg" width="49%" alt="AC0651 Connect EN to GND">
<img src="./images/en_pin.jpg" width="49%" alt="AC0651 EN pin location">

For more information, refer to
[Wiring, parking the original, strapping pins](../../docs/installing.md#4-add-your-own-esp32)
in the install guide.

## 5. Assembly

The photos show the finished install. The new ESP32-C3 is wired in, together with the parked original module:

<img src="./images/ac0650_full_wiring.jpg" width="32%" alt="AC0650 final wiring">
<img src="./images/ac650_hacked_inside.jpg" width="32%" alt="AC0650 with new ESP installed">
<img src="./images/ac651_hacked_inside.jpg" width="32%" alt="AC0651 with new ESP installed">

Then do the disassembly steps in reverse:

1. Refit the PCB with its 3 screws.
2. Refit the top cap.
3. Slide the internal assembly back into the housing.
4. Refit the 3 screws of the internal assembly.
5. Put back the black cable protector and the gray cover.
6. Refit the 3 screws on the base.

Refer to [What to check](../../docs/installing.md#5-assembly) after you connect power.

> **Tip:** set `logger: level: VERBOSE` to watch the raw `FE FF` UART frames
> (`TX ->` / `RX <-`) when you bring the link up. This helps you confirm that the MCU
> answers before any entities appear in Home Assistant.

### Troubleshooting the UART link

- **Nothing at all (no RX, no TX working)?** Swap `rx_pin` and `tx_pin`. It is
  easy to swap them by mistake, and crossed RX/TX is the most common cause.
- **You can read the MCU but writes/commands do not take effect?** Most likely, the
  original module's `EN` pin is not actually pulled to `GND`. Thus, the module still
  drives the bus and collides with your SETs. Recheck the `EN → GND`
  connection (refer to [Wiring the replacement ESP32](#wiring-the-replacement-esp32)).

## Hardware & protocol notes

[PROTOCOL.md](./PROTOCOL.md) has these notes:

- Device identity
- The original module and its secure boot
- The two serial interfaces
- The `FE FF` frame format
- The datapoint map
- The boot handshake
