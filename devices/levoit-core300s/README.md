[← Back](../../README.md)

# Levoit Core 300S - Custom Firmware (ESPHome)

This page shows how to put ESPHome on the Core 300S with the `levoit`
component. Home Assistant then has every stock function, without the cloud.
This model is supported. The recommended route is to add your own ESP32. You
can also flash the original ESP32. The [install guide](../../docs/installing.md)
has the steps that are the same for all devices. This page has the steps that
are particular to the Core 300S.

## Quick Facts

| Item | Value |
|------|-------|
| Model | Core 300S |
| Tested MCU FW | 2.0.7, 2.0.11 |
| ESP Module | ESP32-SOLO-1C |
| MCU | SinOne SC95F8616P, LQFP-48: a 1T 8051 core with 64 KB flash (U1, marking in `images/pcb_front.jpg`) |
| Board | CORE300S Ctrl Board V1.4.1 |
| Fan Speeds | 3 |
| CADR (spec) | 214 m³/h |
| Noise | 24–50 dB |
| Room Size | 9–50 m² (97–538 ft²) |
| ESPHome | 2026.6.0+ |
| PM Sensor | PM2008MS |

## Features

| Feature | Type | Notes |
|---------|------|-------|
| Fan | fan | 3 speeds, presets: Manual / Auto / Sleep |
| Auto Mode | select | Default / Quiet / Room Size |
| Auto Mode Room Size | number | 9–50 m² |
| Display | switch | Toggle LED display |
| Child Lock | switch | |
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

<img src="./images/UpdatedUiInHa.png" width="600" alt="Updated UI in Home Assistant">

<img src="./images/fan.png" width="600" alt="Core 300S Fan">

## Routes onto the device

| Route | Teardown | Notes |
|-------|----------|-------|
| [Add your own ESP32](#4-add-your-own-esp32-recommended) | full | Recommended. Keeps the original module intact and reversible |
| [Flash the original ESP32](#3-flash-the-original-esp32) | full + soldering | Smallest parts count, hardest to undo |
| [Over the air](#flash-over-the-air--no-disassembly-third-party) | **none** | Third-party proof of concept. Hijacks the stock OTA over the LAN |

## 1. Build the firmware

**With Home Assistant (recommended):** [Levoit ESPHome](https://github.com/tuct/levoit-esphome-ha)
→ *Add device* → **Core 300S** → the original ESP, Seeed XIAO ESP32-C3 or
ESP32-S3. [Step by step](../../docs/installing.md#with-home-assistant-recommended).

**Manually:** Use the files in this folder. Build them with the ESPHome CLI or
paste them into the Device Builder. [Step by step](../../docs/installing.md#manually).

| Board | ESPHome CLI | Device Builder / web builder |
|-------|-------------|------------------------------|
| original ESP32-SOLO-1C | `levoit-core300s.yaml` | `levoit-core300s-builder.yaml` |
| Seeed XIAO ESP32-C3 | `levoit-core300s-c3.yaml` | `levoit-core300s-builder-c3.yaml` |
| Seeed XIAO ESP32-S3 | `levoit-core300s-s3.yaml` | `levoit-core300s-builder-s3.yaml` |

```bash
esphome run levoit-core300s.yaml
```

## 2. Disassembly

1. Turn the unit upside down.
2. Remove the base cover and the filter to expose 8 screws (4 have washers).
3. Remove all 8 screws. Do not overtighten them when you reassemble the unit, because they are soft metal.
4. Push a pry tool between the tabs to separate the base and the top sleeve.
5. Disconnect the logic board.

<img src="./images/teardown_1.jpg" width="420" alt="Teardown">

<img src="./images/teardown_2.jpg" width="420" alt="Teardown">

<img src="./images/teardown_3.jpg" width="420" alt="Teardown">

<img src="./images/teardown_4.jpg" width="420" alt="Teardown">

## 3. Flash the original ESP32

1. Solder wires to **TXD0, RXD0, IO0, +3V3, GND** near the ESP32 on the logic
   board. On some boards these are through-holes, and soldering is possibly
   not necessary.
2. Connect the wires to a USB-UART converter.
3. To enter bootloader mode, connect **IO0 to GND before you power on**.

<img src="./images/pcb_front.jpg" width="420" alt="PCB">

For flashing, solder only to the pin header. The black and white wires are for
a dump of the ESP-to-MCU communication.

Then [back up, flash and, if needed, restore](../../docs/installing.md#3-flash-the-original-esp32):

```bash
esptool read_flash 0 ALL levoit-core300s-backup.bin
esphome run levoit-core300s.yaml
```

> Note: The backup can fail on some boards. Continue at your own risk.

Refer to the [component README](../../components/levoit/README.md) for the UART
pin mapping of each board.

The board photo shows the wiring:

![Wiring diagram for backing up or flashing the original module: a 3.3 V USB-UART adapter with GND on header GND, 3V3 on header +3V3, its RX on TXD0 and its TX on RXD0; IO0 held and EN tapped against the module shield (GND) by hand](images/wiring-flash.jpg)

## 4. Add your own ESP32 (recommended)

When you replace the original ESP32, you can switch back to the original
firmware without re-flashing. It also makes future updates easier.

**Recommended modules** (compact and reliable):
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

**Wiring:** Use 4 wires: power, `GND`, `RX`, `TX`. For power, use one of these
two supplies:

- 5 V and GND from the `U3` pads to the XIAO's 5V.
- 3.3 V and GND from the pin header to the XIAO's 3V3.

Connect only one supply. Refer to the diagrams below.

> The RX/TX pads are **not** on the pin header. Use the test pads near the original ESP32 on the board.
> Pull the `EN` pin of the original ESP32 to GND to disable it.

<img src="./images/custom_esp_wire.jpg" width="420" alt="Custom ESP wires">

**Power:** I connected to 5V, because I had problems on the 3.3v with my Seeed
XIAO S3. It rebooted with brownout (power problems). I think that my EN to GND
connection was possibly not stable. I still decided to use 5V.

The diagrams show the wiring on the board for each XIAO config:

![Wiring diagram for a Seeed XIAO ESP32-C3: 5 V from U3 +5 V to 5V or 3.3 V from header +3V3 to 3V3, GND by U3 to GND, TP10, RX pad (MCU TX) to D3 (RX), D2 (TX) to TP33, TX pad (MCU RX), and EN to header GND](images/wiring-xiao-c3.jpg)

![Wiring diagram for a Seeed XIAO ESP32-S3: 5 V from U3 +5 V to 5V or 3.3 V from header +3V3 to 3V3, GND by U3 to GND, TP10, RX pad (MCU TX) to D4 (RX), D3 (TX) to TP33, TX pad (MCU RX), and EN to header GND](images/wiring-xiao-s3.jpg)

[`tools/wiring_diagrams.py`](../../tools/wiring_diagrams.py) makes the
diagrams from [`wiring.json`](wiring.json). Each diagram names the board
revision that it shows.

Refer to [Wiring, parking the original, strapping pins](../../docs/installing.md#4-add-your-own-esp32)
in the install guide.

## 5. Assembly

**Placement of new ESP:** The small Seeed XIAO boards fit into the small
existing space. Isolate and solder the connections.

<img src="./images/custom_esp_placement.jpg" width="420" alt="Custom ESP wires">

1. Connect the logic board again.
2. Put the top sleeve back onto the base.
3. Install the 8 screws again (the 4 with washers in their original positions).
   Do not overtighten them, because they are soft metal.
4. Install the filter and the base cover.

When the unit has power again, refer to
[What to check](../../docs/installing.md#5-assembly).

## Other routes

### Flash Over the Air — No Disassembly (third-party)

[**nico202/levoit-core300s-ota-wifi-flash**](https://github.com/nico202/levoit-core300s-ota-wifi-flash)
puts ESPHome onto the **original ESP32 without opening the unit or soldering
anything**. It hijacks the device's own firmware update. It is the only route
documented for this model that needs no teardown at all.

It is a **proof of concept by a third party**. This project has not tested it.
It worked on a Core 300S EU with stock `mainFw` 1.1.08, upgraded to 2.0.00.

#### Why it works

* The VeSync cloud tells the purifier to fetch an update. The purifier then
  makes a **plain HTTP GET** for the firmware.
* A VeSync OTA file is a **128-byte header** (MD5, name, version, region)
  followed by a raw ESP32 application image.
* There is **no firmware signature and Secure Boot is disabled**. Thus the
  device accepts an image wrapped in that container.

#### How it goes

1. Build an ESPHome image.
2. Wrap the image in the VeSync OTA container.
3. Serve it from a Linux box on the same subnet as the purifier.
4. Redirect the device's HTTP firmware fetch to that server.
5. Block the device's HTTPS to the vendor's firmware host, so that it cannot
   download the genuine binary. The device stays connected to the real cloud
   all the time.
6. Trigger an update from the VeSync app or API. The purifier reboots into the
   ESPHome fallback access point.
7. Enter the Wi-Fi credentials. From then on, updates are ordinary ESPHome OTA.

#### What you need

* A Linux machine with root on the same network. A Raspberry Pi is suggested.
* Python 3, `iptables`, and `scapy` or `dsniff`/`arpspoof`
* ESPHome, through pip or Docker
* A VeSync account with the device added
* Optional: `pyvesync`, for CLI cloud queries

The same method works on the **Core 400S**
([@iNDi](https://github.com/tuct/levoit/issues/76) confirmed this). Refer to the
[Core 400S guide](../levoit-core400s/README.md#flash-over-the-air--no-disassembly-third-party).

#### Caveats

* **The version string in the header must match exactly** what the cloud
  announces. If not, the device stops partway through the update.
* **The header layout can vary by model and firmware.** The region field is at
  offset 77 here. On a Core 400S, [@iNDi](https://github.com/tuct/levoit/issues/76)
  found it at **offset 76**. Compare with your own OTA capture.
* **Do this only to your own hardware.** Intercepting network traffic that you
  do not own can be illegal where you live.
* It can void your warranty. The author gives no warranty of their own.
* It is a proof of concept. If it fails during the flash, use the soldered
  routes above to recover.

The tool has an MIT license. Credits: acvigue, mulcmu, tuct, epicRE, and the
pyvesync and ESPHome communities.

**Not part of this project**, and not built into it. It is a third-party tool
that you run yourself, at your own risk. After you flash ESPHome, the device is
ordinary. `esphome run` / `upload` work over Wi-Fi. The
[Levoit ESPHome Home Assistant integration](https://github.com/tuct/levoit-esphome-ha)
keeps it updated over the air.

## Related — the non-smart Core 300 variants

This guide covers the **Core 300S**. It is the Wi-Fi model with an ESP32 and a
control MCU on a UART link. The plain **Core 300** and **Core 300-P** have no
Wi-Fi and no MCU link. Thus the `levoit` component does not apply to them. You
must replace their controller instead:

| Variant | Route | Link |
|---------|-------|------|
| Core 300-P | Ready-made ESP32-C6 replacement controller with ESPHome. Uses the stock fan controller and power supply again. Adds 4-speed fan control, 14 WS2815B RGB LEDs and 3 spare GPIOs for air-quality or VOC add-ons. **Before you order, check the Intertek model number on the back (5014566 vs 5030453).** With the wrong variant, you can have to solder the cable connections again. | [Silo City Labs ↗](https://shop.silocitylabs.com/products/core300-p) |
| Core 300 | DIY: an ESP32 wired directly to the fan-speed lines. It shows them as 3 interlocked GPIO switches. No MCU, no UART, no sensors. | [Reddit write-up ↗](https://www.reddit.com/r/homeassistant/comments/1rqz9gq/turned_a_broken_dumb_air_purifier_into_a_smart/) |
