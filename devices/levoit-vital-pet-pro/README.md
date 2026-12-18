[← Back](../../README.md)

# Levoit Vital Pet Pro

> ✅ **Tested on hardware** (2026-12-04): `model: VITALPETPRO` on the
> [`levoit`](../../components/levoit/README.md#vital-pet-pro) component runs
> on one EU unit (LAP-P501S-WEU). The decode comes from
> [25 UART captures](uart/README.md) of that unit. It runs both on the original
> ESP32-C3 module of the unit and on an added Seeed XIAO ESP32-C3. The steps for
> all devices are in the [install guide](../../docs/installing.md). This page
> gives the steps that are particular to the Vital Pet Pro.

## Quick Facts

| Item | Value |
|------|-------|
| Model | Vital Pet Pro, EU `LAP-P501S-WEU`: 24 V⎓2 A from the supplied power supply, 39 W ([Figure 1](PROTOCOL.md#figure-1--rating-label)). US FCC ID [`2AB22-LAPP501S`](https://fccid.io/2AB22-LAPP501S) |
| Board | `VK-6159AW-MAIN_V1.6`, `HT-PCB-500043-B2414A-C-V05`; sticker `VK-6159BW` `EU` ([Figure 7](PROTOCOL.md#figure-7--main-board-front)) |
| Firmware | The app shows 1.0.01 and 1.0.0: MCU 1.0.01 (its status reports 1.0.1), Wi-Fi module 1.0.0. The board sticker has the same, `U5:1.0.01` (MCU) and `U8:1.0.00` (module) |
| Module | ESP32-C3-SOLO-1 (U8), soldered on the main board, with the MCU adjacent to it ([Figure 10](PROTOCOL.md#figure-10--module)) |
| MCU | U5, a QFP; the marking is not legible under the coating ([Figure 14](PROTOCOL.md#figure-14--main-board-back-mcu)) |
| MCU UART | **115200 8N1**, the Vital TLV frames of [LEVOIT_UART.md](../../LEVOIT_UART.md) with tags of its own ([session1](uart/session1.txt)); 3.3 V logic on both lines, on module pins 27 (`IO18`, ESP RX ← MCU TX) and 28 (`IO19`, ESP TX → MCU RX), as on the Vital 100S / 200S ([MCU link](PROTOCOL.md#mcu-link)) |
| Captured MCU FW | 1.0.1 (status tag `01`) |
| CADR (spec) | 148 CFM (~251 m³/h); Levoit lists 229 sq ft at 4.8 air changes an hour |
| Component | `levoit` with `model: VITALPETPRO` |

## Features

The panel has these keys and LEDs ([Figure 7](PROTOCOL.md#figure-7--main-board-front)):

- Keys silkscreened `POWER`, `SPEED`, `PET` and `LOCK`. The key marked `PET` is
  the Auto key. Pet mode is only in the app (tuct).
- LEDs for `wifi`, `FILTER` and `LOCK`, and three speed LEDs (D6–D8).
- Two RGB LEDs (D11, D12) and a buzzer.

The board also has labelled pads ([PROTOCOL.md](PROTOCOL.md#board-points)) for:

- a dust sensor
- a fan motor with a speed signal (`M-FG`)
- four outputs `O1`–`O4` on +24 V
- a cover input
- an LED strip

The function of each pad is not tested.

The app shows PM2.5, TVOC and an air quality in four steps (very good, good,
moderate, bad). The app also starts a cleaning run (12 minutes in
[session2](uart/session2.txt)). The stock auto clean runs on the ESP, and the
auto clean here also runs on the ESP ([auto-clean.yaml](auto-clean.yaml), with
the time from Home Assistant; [PROTOCOL.md](PROTOCOL.md#auto-clean)). It has
three settings:

- off
- every day at a set time
- at that time, when a set % of the filter is used after the last clean

Until the next component release, only the `_dev` configs include it.

## Verification

| Check | State |
|-------|-------|
| Board photos | one EU unit, 2026-12-03 ([PROTOCOL.md](PROTOCOL.md#board-photos)) |
| UART captures | 25 sessions, 2026-12-03 and 04: every app and panel function ([uart/](uart/README.md)) |
| MCU link pins | module pins 27 / 28 (`IO18` / `IO19`), traced on the board and matched to the analyzer's channels; 3.3 V ([MCU link](PROTOCOL.md#mcu-link)) |
| Component model | `VITALPETPRO`: host tests against the captured frames, compiles on ESPHome 2026.6.0 and 2026.11.0 |
| Stock backup | read over `J10`, 2026-12-04: no flash encryption, no secure boot ([stock firmware](PROTOCOL.md#stock-firmware)) |
| Hardware test | one EU unit, 2026-12-04: on the stock module and on an added XIAO ESP32-C3 |

## 1. Build the firmware

**With Home Assistant (recommended):** [Levoit ESPHome](https://github.com/tuct/levoit-esphome-ha)
→ *Add device* → **Vital Pet Pro** → the original ESP, a Seeed XIAO ESP32-C3 or
ESP32-S3.
[Step by step](../../docs/installing.md#with-home-assistant-recommended).

**Manually:** build the files in this folder with the ESPHome CLI, or paste
them into the Device Builder. [Step by step](../../docs/installing.md#manually).

| File | Use |
|------|-----|
| [`levoit-vital-pet-pro.yaml`](levoit-vital-pet-pro.yaml), [`…-builder.yaml`](levoit-vital-pet-pro-builder.yaml) | The original ESP32-C3-SOLO-1 module: GPIO18 ← MCU TX, GPIO19 → MCU RX |
| [`levoit-vital-pet-pro-c3.yaml`](levoit-vital-pet-pro-c3.yaml), [`…-builder-c3.yaml`](levoit-vital-pet-pro-builder-c3.yaml) | An [added](#4-add-your-own-esp32-recommended) Seeed XIAO ESP32-C3: D3 (GPIO5) ← MCU TX, D2 (GPIO4) → MCU RX |
| [`levoit-vital-pet-pro-s3.yaml`](levoit-vital-pet-pro-s3.yaml), [`…-builder-s3.yaml`](levoit-vital-pet-pro-builder-s3.yaml) | An added Seeed XIAO ESP32-S3: D4 (GPIO5) ← MCU TX, D3 (GPIO4) → MCU RX |
| `…_dev.yaml`, `…-c3_dev.yaml`, `…-s3_dev.yaml` | The same configs, built from this checkout's component |
| [`common.yaml`](common.yaml) | `levoit:` with `model: VITALPETPRO` and its entities |
| `network.yaml` | Logger, API, OTA and Wi-Fi |
| `secrets-example.yaml` | Copy to `secrets.yaml` and fill in |

The `-builder` files are self-contained for the Device Builder. They pull the
component from the `stable` channel.
[`make-builder-yaml.ps1`](../make-builder-yaml.ps1) generates them, so edit
the other files.

On this unit, the component offers these functions
([component README](../../components/levoit/README.md#vital-pet-pro)):

- the fan with Manual speed 1–3 and Manual / Sleep / Auto
- the Quiet / Balanced / Performance settings of Auto
- display, mute and child lock
- self clean with its time left
- PM2.5, AQI and TVOC
- the timer and the filter life

The component does not offer these functions. The stock ESP or the cloud keeps
them, not the MCU:

- Pet mode
- the Auto plus scenes of the app
- the display schedule
- the auto lock

## 2. Disassembly

> ⚠️ Unplug the power supply first.

The unit is hard to open.

1. Turn the unit over.
2. Remove the 5 screws of the bottom: 4 large ones and 1 smaller one.

   <img src="images/17-bottom-screws.jpg" width="420" alt="The underside of the unit with the five bottom screws circled: four large ones near the corners and a smaller one at the front edge">

3. Lift the bottom off carefully. The motor cable and the power plug are
   still connected to it.

   <img src="images/18-base-cables.jpg" width="300" alt="The bottom lifted off, with the geared motor inside and the two plugs circled where the cables meet the housing">

4. Disconnect the motor cable and the power plug.
5. From the back, remove the 5 screws circled on the left. Do not remove the 3
   screws in the upper rail yet (crossed out on the right). You remove them
   later.

   <img src="images/19-back-screws.jpg" width="49%" alt="The back of the unit with the filter out: two screws in the top corners and three near the fan circled"> <img src="images/20-back-screws-keep.jpg" width="49%" alt="The upper rail of the back with three screws crossed out">

6. This step is the hard part. Start at the bottom left. Pull the white shell
   away from the black inner housing with much force.

   <img src="images/21-open-bottom-left.jpg" width="300" alt="The unit lying on its back, bottom left corner: arrows show the black inner housing pushed in and the white shell pulled out">

7. Do the same on the right side.
8. Pull the shell off. On the top, help the clips circled below.

   <img src="images/22-shell-off.jpg" width="300" alt="The white shell off the black inner housing, with the top still on the housing: a clip on the top and its catch inside the shell circled"> <img src="images/23-top-clips.jpg" width="400" alt="The clips seen through the top grille">

9. Remove the 3 screws in the upper rail that you left in at step 5.

   <img src="images/24-rail-screws.jpg" width="300" alt="The upper rail of the inner housing with its three screws circled">

10. Lift the top carefully. The main board sits in it, and its cables still
    run down into the housing.

    <img src="images/25-top-cables.jpg" width="420" alt="The top lifted off the inner housing, the main board underneath with several cables still plugged in">

11. Disconnect the cables.

You can now reach the main board in the top. It has the module and `J10` of
[section 3](#3-flash-the-original-esp32), and the UART pads of
[section 4](#4-add-your-own-esp32-recommended).

<img src="images/26-board-in-top.jpg" width="300" alt="The top held open, the main board inside it with its cable harness, the black inner housing below">

For photos of the board and the parts after disassembly, refer to
[PROTOCOL.md](PROTOCOL.md#board-photos).

## 3. Flash the original ESP32

**Works:** ESPHome runs on the original module (tuct, 2026-12-04). The config is
[`levoit-vital-pet-pro.yaml`](levoit-vital-pet-pro.yaml): GPIO18 ← MCU TX and
GPIO19 → MCU RX, as on the [Vital 100S](../levoit-vital100s/README.md) and
[Vital 200S](../levoit-vital200s/README.md). GPIO18 / GPIO19 are the USB pins
of the C3, so ESPHome warns that USB-Serial-JTAG uses them. This warning is
expected.

`J10` is the UART0 and boot header of the module. Its pins have the labels
`EN`, `GND`, `3.3V`, `TXD`, `RXD`, `IO0` on the front. Its holes go through the
board. The module is on the back, under the row of holes.

![Wiring diagram for backing up or flashing the original module over J10, seen from the front where its pins are labelled: a 3.3 V USB-UART adapter with GND on J10 GND, 3V3 on J10 3.3V, its RX on J10 TXD and its TX on J10 RXD; IO0 held and EN tapped against J10 GND by hand](images/wiring-flash.jpg)

1. **Back up the stock firmware** first, into `stock-firmware/` here. Git
   ignores this folder. Do not commit or share the backup. It holds the Wi-Fi
   credentials and the cloud keys of the unit. On tuct's unit, the 4 MB read
   took approximately two minutes at 460800 baud. This unit has no flash
   encryption and no secure boot ([what the backup shows](PROTOCOL.md#stock-firmware)).
2. **Write ESPHome with the whole flash erased.** ESPHome puts `otadata` at
   0x9000. The stock firmware keeps its NVS at this address.

   ```
   esptool --chip esp32c3 write-flash --erase-all 0x0 levoit-vital-pet-pro.factory.bin
   ```

3. After that, do updates over the air.

The generic steps are in the
[install guide](../../docs/installing.md#3-flash-the-original-esp32).

## 4. Add your own ESP32 (recommended)

Configs: [`levoit-vital-pet-pro-c3.yaml`](levoit-vital-pet-pro-c3.yaml) (Seeed
XIAO ESP32-C3) and [`levoit-vital-pet-pro-s3.yaml`](levoit-vital-pet-pro-s3.yaml)
(Seeed XIAO ESP32-S3). **Works with the XIAO ESP32-C3** (tuct, 2026-12-04).
The S3 config is untested.

The table shows each board from the top. Under it are the pins that this
model's configs use, seen from below. RX (from the MCU's TX) is green. TX (to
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

| Signal | Board point |
|--------|-------------|
| 3.3 V | `J10` `3.3V` |
| GND | `J10` `GND` |
| MCU TX → ESP RX | the pad above C38 (module pin 27) |
| ESP TX → MCU RX | the pad by the C of `C38` (module pin 28) |
| Park the original | `J10` `EN` → `J10` `GND` |

Both lines are 3.3 V ([UART levels](PROTOCOL.md#uart-levels)), so you do not
need a divider. The two pads are to the right of the `J10` holes on the back,
adjacent to C38. The diagrams show `J10` from the front, where its pins have
labels.

![Wiring diagram for a Seeed XIAO ESP32-C3: J10 3.3V to 3V3, J10 GND to GND, the pad above C38 (MCU TX) to D3 (RX), D2 (TX) to the pad by the C of C38 (MCU RX), and J10 EN to J10 GND](images/wiring-xiao-c3.jpg)

![Wiring diagram for a Seeed XIAO ESP32-S3: J10 3.3V to 3V3, J10 GND to GND, the pad above C38 (MCU TX) to D4 (RX), D3 (TX) to the pad by the C of C38 (MCU RX), and J10 EN to J10 GND](images/wiring-xiao-s3.jpg)

[`tools/wiring_diagrams.py`](../../tools/wiring_diagrams.py) makes the diagrams
from [`wiring.json`](wiring.json).

1. Connect **EN** to GND on `J10`. This holds the original module in reset.
2. Supply the added ESP from `J10` 3.3V into its 3V3 pin.

Do not connect the USB of the added ESP when `J10` supplies it.

The generic steps are in the [install guide](../../docs/installing.md#4-add-your-own-esp32).

## 5. Assembly

Reverse the disassembly:

1. Slide the white shell back onto the inner housing carefully, as shown below.
2. Press on the left and the right side until the shell clicks back into place.

<img src="images/27-shell-slide-in.jpg" width="40%" alt="The unit on its back with the white shell slid partly back onto the black inner housing"> <img src="images/28-shell-corner.jpg" width="30%" alt="Close-up of the corner by the handle: the shell's edge going on over the housing"> <img src="images/29-shell-seated.jpg" width="25%" alt="The same corner from outside, the shell nearly in place along the handle">

## Hardware & protocol notes

[PROTOCOL.md](PROTOCOL.md) has:

- the board photos and the board points
- the MCU link and the UART levels
- the stock firmware
- the protocol

[uart/](uart/README.md) has the captures and the list of captures still to take.

## Credits

- Captures, measurements, photos, the disassembly and the hardware runs: tuct.
