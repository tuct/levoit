[← Back](../../README.md)

# Levoit Core 400S - Custom Firmware (ESPHome)

This project started from community projects ([acvigue](https://github.com/acvigue/esphome-levoit-air-purifier), [mulcmu](https://github.com/mulcmu/esphome-levoit-core300s)). It became a generic Levoit ESPHome component for Core/Vital models.

This page shows how to put ESPHome on the Core 400S. The `levoit` component
connects the unit to Home Assistant without the cloud. This model is
supported. The recommended route is to add your own ESP32. You can also flash
the original ESP32. The [install guide](../../docs/installing.md) has the steps
that are the same for all devices. This page has the steps that are particular
to the Core 400S.

## Quick Facts

| Item | Value |
|------|-------|
| Model | Core 400S |
| Tested MCU FW | 3.0.0, 2.0.18 |
| ESP Module | ESP32-SOLO-1C (ESP32-S0WD rev v1.0, single core, 4 MB flash) |
| MCU | SinOne SC95F8616P, LQFP-48: a 1T 8051 core with 64 KB flash (U2 on the CORE400S Ctrl V1.2, marking in `images/pcp_front.jpg`; the `Core400S_C_V2.2P2.2SP3` board is not photographed) |
| Board | CORE400S Ctrl V1.2, `Core400S_C_V2.2P2.2SP3` |
| Fan Speeds | 4 |
| CADR (spec) | 442 m³/h |
| Noise | 24–52 dB |
| Room Size | 9–38 m² (97–409 ft²) |
| ESPHome | 2026.6.0+ |
| PM Sensor | PM2008MS |

## Features

| Feature | Type | Notes |
|---------|------|-------|
| Fan | fan | 4 speeds, presets: Manual / Auto / Sleep |
| Fan Operating Mode | select | Manual / Sleep / Auto |
| Auto Mode | select | Default / Quiet / Room Size |
| Auto Mode Room Size | number | 9–38 m² |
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

<img src="./images/ha.png" width="600" alt="ha">

## Confirmed board revisions

The same config works across revisions. So far, no revision needed changes.

| Board silkscreen | MCU FW | Notes |
|------------------|--------|-------|
| `CORE400S Ctrl V1.2` | 3.0.0 | The original revision this guide was written against |
| `Core400S_C_V2.2P2.2SP3` | 2.0.18 | Reported in [#79](https://github.com/tuct/levoit/issues/79). `devices/levoit-core400s/levoit-core400s.yaml` unchanged in substance (esp32dev, esp-idf, `CONFIG_FREERTOS_UNICORE: y`, UART RX `GPIO16` / TX `GPIO17` at 115200). Component at `ac0cffa`, ESPHome 2026.9.1. MCU frames decode immediately (ptype `B040`, model 3). PM2.5, AQI, filter life and the Error sensor all populate |

If your revision is not in the list, a short report is welcome. Include these
items:

- the board silkscreen
- the module marking
- the MCU FW from the **MCU Version** text sensor
- if anything needed changes

### Known quirk: Auto Mode Room Size below its minimum

**Auto Mode Room Size** can show a value below the configured `min_value` of 9.
[#79](https://github.com/tuct/levoit/issues/79) reports `6` on FW 2.0.18. The
number shows the value that the MCU holds now. The MCU appears to park it at a
placeholder when auto mode is not set to Room Size. For this reason, the
separate **Auto Mode Room Size Preset** number exists. It remembers your
intended target. When you select Room Size, the preset restores that target.
Thus the value does not come from what Default or Quiet left behind.

This is not yet investigated, so treat the placeholder explanation as
unconfirmed. Set Room Size one time, and the value should then follow what you
asked for.

## Routes onto the device

There are three routes to put ESPHome on this unit. The two soldering routes
use **different serial pads**. Select one route before you solder.

| Route | Teardown | Serial pads | Original firmware |
|-------|----------|-------------|-------------------|
| [Add your own ESP32](#4-add-your-own-esp32-recommended) | full | `RX` / `TX` test pads near the original ESP32: the link between the ESP32 and the MCU | Kept. The original module is only disabled (`EN` to GND) |
| [Flash the original ESP32](#3-flash-the-original-esp32) | full + soldering | [J1 debug header](#j1-debug-header-pinout) pins 1 (`TX`) and 2 (`RX`): the ESP32's own UART0 | Overwritten. Make a backup first |
| [Over the air](#flash-over-the-air--no-disassembly-third-party) | **none** | — | Overwritten (third-party proof of concept that hijacks the stock OTA over the LAN) |

The two soldering routes are below. The over-the-air route is at the
[end of this guide](#flash-over-the-air--no-disassembly-third-party).

> **Do not flash through the `RX` / `TX` test pads.** These pads are the
> ESP32-to-MCU link. Thus esptool cannot reach the bootloader through them
> (`No serial data received`, `Invalid head of packet (0xFF)`). A lifted `RX`
> pad also breaks the MCU's replies to ESPHome later. Commands still work, but
> no frame ever arrives, and `MCU Version` stays unknown. Do not pull the
> flashing wires off. Remove them with heat. This happened on a Core 200S-P.
> Refer to that guide.

## 1. Build the firmware

**With Home Assistant (recommended):** [Levoit ESPHome](https://github.com/tuct/levoit-esphome-ha)
→ *Add device* → **Core 400S** → the original ESP, Seeed XIAO ESP32-C3 or
ESP32-S3. [Step by step](../../docs/installing.md#with-home-assistant-recommended).

**Manually:** Use the files in this folder. Build them with the ESPHome CLI or
paste them into the Device Builder. [Step by step](../../docs/installing.md#manually).

| Board | ESPHome CLI | Device Builder / web builder |
|-------|-------------|------------------------------|
| original ESP32-SOLO-1C | `levoit-core400s.yaml` | `levoit-core400s-builder.yaml` |
| Seeed XIAO ESP32-C3 | `levoit-core400s-c3.yaml` | `levoit-core400s-builder-c3.yaml` |
| Seeed XIAO ESP32-S3 | `levoit-core400s-s3.yaml` | `levoit-core400s-builder-s3.yaml` |

```bash
esphome run levoit-core400s.yaml
```

## 2. Disassembly

The procedure is very similar to the Core 300S. But after you remove the filter
and the filter housing, you must unclip the PCB from the carry holes.

1. Turn the unit upside down.
2. Remove the base cover and the filter to expose 8 screws (4 have washers).
3. Remove all 8 screws. Do not overtighten them when you reassemble the unit, because they are soft metal.
4. Push a pry tool between the tabs to separate the base and the top sleeve.
5. Disconnect the logic board. Use a screwdriver or a kitchen knife from the side.
6. Remove the fan unit to access the logic board.

I had to use extended wires for reassembly. I did not find another way.

<img src="./images/teardown_1.jpg" width="420" alt="ha">

<img src="./images/teardown_11.jpg" width="420" alt="ha">

<img src="./images/teardown_2.jpg" width="420" alt="ha">

<img src="./images/teardonw_3.jpg" width="420" alt="ha">

<img src="./images/teardown_33.jpg" width="420" alt="ha">

### Opening it without extension wires

There are two community methods that avoid extending the stock cables. Both
are from [discussion #33](https://github.com/tuct/levoit/discussions/33):

**Twist off the top** (kocy33, on a `CORE400S Ctrl V1.2`):

1. Remove the 6 screws in the filter compartment, as above. Without them the top
   does not come off.
2. Push approximately 11 plastic picks (for example, iFixit picks) in around the
   top to release the clips.
3. Twist the black top part **counterclockwise**.
4. Lift the top part.
5. With the top off, disconnect the cables.
6. Work on the board in comfort.
7. Reassemble the unit. You do not have to extend anything.

<img src="./images/v12-kocy33-1-twist-off.jpg" width="32%" alt="Picks around the top, twist it counterclockwise"> <img src="./images/v12-kocy33-2-top-off.jpg" width="32%" alt="The top lifted off after twisting"> <img src="./images/v12-kocy33-3-clips.jpg" width="20%" alt="Where the clips are">

**Reach in through the handle** (EdenNelson):

1. Split the unit in the middle, as described above.
2. Connect and disconnect the connectors through the handle opening. Use long
   (12-inch) cooking tweezers or hemostats.

You can solder a JST-PH 2.0 mm 6-pin connector onto the board for the flash
cable. Then you can connect the flash cable again later, without taking
everything apart. Use this to flash the stock firmware or ESPHome again.

## 3. Flash the original ESP32

### J1 Debug Header Pinout

| Pin | Signal |
|-----|--------|
| 1 | TX |
| 2 | RX |
| 3 | GND |
| 4 | 3.3V |
| 5 | IO0 |
| 6 | EN |

### Prerequisites

Connect a USB-UART converter (3.3V TTL) to the **J1 debug header**:

1. Connect converter RX to J1 pin 1 (`TX`).
2. Connect converter TX to pin 2 (`RX`).
3. Connect GND to pin 3.
4. Connect 3.3 V to pin 4.

J1's `TX` / `RX` are the ESP32's own UART0. The `RX` / `TX` test pads near the
module are the MCU link. They do not work for flashing. Refer to
[Routes onto the device](#routes-onto-the-device). If you cannot use J1, use
the module's own TXD0 / RXD0 / IO0 / +3V3 / GND pins. They have the same
signals.

To enter bootloader mode, connect **IO0 (J1 pin 5) to GND before you power
on**. Leave `EN` (pin 6) unconnected. If you pull it to GND, the ESP32 stays
off.

### Backup Existing Firmware

```bash
esptool read_flash 0 ALL levoit-core400s-backup.bin
```

> Note: The backup can fail if watchdog-protected. Try it when the PCB has
> external power.
>
> **Keep the baud rate low.** A report says that a full-flash read at
> `-b 460800` failed partway through over jumper wires. A read at plain 115200
> completed, and two identical reads confirmed it. Before you rely on a backup,
> read the flash two times and compare the files.

You can flash the board with the logic board **out of the unit**, with power
from the 3.3 V on J1. The fan MCU runs from this power on the bench. Thus the
sensors start, and you can confirm the UART link before you reassemble the
unit.

Then [flash and, if needed, restore](../../docs/installing.md#3-flash-the-original-esp32):

```bash
esphome run levoit-core400s.yaml
```

Refer to the [component README](../../components/levoit/README.md) for the UART
pin mapping of each board.

The board photo shows the wiring:

![Wiring diagram for backing up or flashing the original module: a 3.3 V USB-UART adapter with GND on J1 pin 3, 3V3 on J1 pin 4, its RX on J1 pin 1 (TX) and its TX on J1 pin 2 (RX); IO0 held and EN tapped against the module shield (GND) by hand](images/wiring-flash.jpg)

## 4. Add your own ESP32 (recommended)

When you replace the original ESP32, the original firmware stays intact. You
can easily switch back. This route uses the `RX` / `TX` test pads near the original ESP32 (the
ESP32-to-MCU link), not J1.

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

**Wiring:** Use 4 wires: `+3.3V`, `GND`, `RX`, `TX`.

> The RX/TX pads are **not** on the pin header. Use the test pads near the original ESP32 on the board.
> Pull the `EN` pin of the original ESP32 to GND to disable it.
> The pin header has one EN pin and one GND pin. Use a multimeter to find them.
> I am not sure which pin is RX and which is TX. If you have them the wrong way round, swap them.

<img src="./images/pcp_front.jpg" width="420" alt="ha">

#### On the `CORE400S Ctrl V1.2`

kocy33 found the pads and wired a Seeed XIAO ESP32-C3 on this revision
([discussion #33](https://github.com/tuct/levoit/discussions/33)):

| What | Where |
|------|-------|
| MCU link | test pads **TP33** (marked RX) and **TP29** (marked TX), adjacent to Q1 / Q2 / R23 / R25. If the MCU does not answer, swap `rx_pin` / `tx_pin` |
| 5 V for the new ESP | the **5V** pin of header **J4** (J4 pin labels: TX, RX, GND, 5V). kocy33 powered the C3 from it |

<img src="./images/v12-kocy33-4-rx-tx-pads.jpg" width="49%" alt="RX on TP33 (teal wire), TX on TP29 (yellow wire)"> <img src="./images/v12-kocy33-5-j4-5v.jpg" width="49%" alt="Header J4 with TX, RX, GND and 5V on the Core400S_Ctrl_V1.2">

<img src="./images/v12-kocy33-6-wired.jpg" width="49%" alt="The new ESP wired in, inside the unit"> <img src="./images/v12-kocy33-7-board.jpg" width="40%" alt="The CORE400S Ctrl V1.2 board">

The diagrams show the wiring on the board for each XIAO config:

![Wiring diagram for a Seeed XIAO ESP32-C3: 5 V from J4 5V to 5V, J4 GND to GND, TP33 (MCU TX) to D3 (RX), D2 (TX) to TP29 (MCU RX), and EN to J1 pin 3 (GND)](images/wiring-xiao-c3.jpg)

![Wiring diagram for a Seeed XIAO ESP32-S3: 5 V from J4 5V to 5V, J4 GND to GND, TP33 (MCU TX) to D4 (RX), D3 (TX) to TP29 (MCU RX), and EN to J1 pin 3 (GND)](images/wiring-xiao-s3.jpg)

[`tools/wiring_diagrams.py`](../../tools/wiring_diagrams.py) makes the
diagrams from [`wiring.json`](wiring.json). Each diagram names the board
revision that it shows.

Refer to [Wiring, parking the original, strapping pins](../../docs/installing.md#4-add-your-own-esp32)
in the install guide.

## 5. Assembly

The author needed extended wires to reassemble the unit. With the
[twist-off method](#opening-it-without-extension-wires), you can reassemble
without extending anything.

1. Install the fan unit again.
2. Clip the PCB back into the carry holes.
3. Connect the logic board again.
4. Put the top sleeve back onto the base.
5. Install the 8 screws again (the 4 with washers in their original positions).
   Do not overtighten them, because they are soft metal.
6. Install the filter and the base cover.

When the unit has power again, refer to
[What to check](../../docs/installing.md#5-assembly).

## Other routes

### Flash Over the Air — No Disassembly (third-party)

The no-soldering method in the Core 300S guide also works on the Core 400S.
[**nico202/levoit-core300s-ota-wifi-flash**](https://github.com/nico202/levoit-core300s-ota-wifi-flash)
puts ESPHome onto the **original ESP32 without opening the unit**. It
redirects the device's own firmware download over the LAN. Refer to the
[Core 300S guide](../levoit-core300s/README.md#flash-over-the-air--no-disassembly-third-party)
for the full walkthrough and the [protocol notes](https://github.com/nico202/levoit-core300s-ota-wifi-flash/blob/main/docs/protocol.md).
The original ESP32 has **no Secure Boot**. Thus the device accepts any ESPHome
image wrapped in VeSync's 128-byte OTA header.

[@iNDi](https://github.com/tuct/levoit/issues/76) confirmed it on a
**Core 400S** with one change. On the firmware of that unit, the **region field
is at header offset 76, not 77** (adjust `make_ota.py`). The announced version
must still match exactly.

> **A third-party proof of concept, not tested by this project, and not part of
> it.** Use it only on your own hardware, at your own risk. Redirecting network
> traffic that you do not own can be illegal where you live. After a failed
> flash, you can need the soldered route to recover the unit.

After ESPHome runs, the device is ordinary. `esphome run` / `upload` work over
Wi-Fi. The [Levoit ESPHome Home Assistant integration](https://github.com/tuct/levoit-esphome-ha)
keeps it updated over the air. You never need the cloud trick again.
