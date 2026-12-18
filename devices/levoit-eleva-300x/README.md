[← Back](../../README.md)

# Levoit Eleva 300X - Custom Firmware (ESPHome)

This page is for ESPHome on the Eleva 300X, with the `levoit` component and
`model: ELEVA300X`. This is work in progress. The recommended route is to add
your own ESP32. This route runs on hardware. Flashing the original ESP32-C3 is
untested. The steps for all devices are in the
[install guide](../../docs/installing.md). This page gives the steps that are
particular to the Eleva 300X.

> **Runs on hardware with a replacement Seeed XIAO ESP32-C3** (2026-11-23): fan
> speed and PM / AQI are confirmed. The other features are not checked yet. The
> config for the original ESP32-C3-SOLO-1 module is still untested.

## Quick Facts

| Item | Value |
|------|-------|
| Model | Eleva 300X (EU: LAP-C341S-WEU, US: LAP-C341S-WUSZ). US FCC ID [`2AB22-LAPC341S`](https://fccid.io/2AB22-LAPC341S) |
| Released | August 2026 |
| Tested MCU FW | 1.0.06 as shipped (WiFi FW 1.0.07, VeSync SDK v1.3.1, ESP-IDF dc489539); updated through VeSync to WiFi FW 1.0.08 + new MCU FW on 2026-11-20 |
| Internal name | Salute 300 (EU, Amazon), label 1321-B2516B-C |
| ESP Module | ESP32-C3 (QFN32, rev v0.4), 4 MB embedded flash (XMC), single core |
| MCU | Arm Cortex-M0+, 44-pin QFP; the marking is not legible in the photos; the core comes from the [MCU update image](./PROTOCOL.md#mcu-firmware-image) |
| Board | PCB A: main board (MCU + ESP) / PCB B: HT-PCB-1321-B2516A-C-V04 (display) |
| PM Sensor | Cubic PM2008MZ (laser, PM1.0 / PM2.5 / PM10) |
| Fan Speeds | 4 (1–3 + Turbo) |
| Modes | Manual, Auto |
| CADR (spec) | 161 CFM smoke / dust / PM2.5, 172 CFM pollen (~273 m³/h) |
| Noise (spec) | 20–50 dB |
| Room Size | up to 250 ft² (~23 m²) at 4.8 ACH |
| Power | up to 25.5 W, 100–240 V 50/60 Hz |
| Dimensions | 23.8 × 23.8 × 38.3 cm (9.4 × 9.4 × 15.1 in), 4.5 kg (9.9 lb) |
| ESPHome | ✅ Seeed XIAO ESP32-C3 replacement working (RX GPIO5 = D3 / TX GPIO4 = D2); original module untested |

## Features

The firmware implements everything in the tables of the
[UART protocol notes](./PROTOCOL.md#uart-protocol-wip). Filter reset: the `reset_filter_stats` button sends `03 00` + `04 01 00`, the same as the stock app. A panel reset resets the ESP-side filter estimate. At boot, ESPHome sends `04 01 00` (not genuine), the same as a stock boot with an unlinked filter. ESPHome cannot verify a filter, and the flag has no visible effect. The quiet period with trigger = timer needs `time_id` on the `levoit:` block, so that the MCU receives the local time. The configs use Home Assistant time.

### Stock Features (from manufacturer / reviews)

Firmware support for these features is still to be decided, after the UART protocol is known.

| Feature | Notes |
|---------|-------|
| Fan | 4 speeds: 1–3 + Turbo (reviews also mention a Sleep mode) |
| Auto Mode | The PM sensor controls it. You can configure it in the app |
| Dynamic Manual | Manual speed that jumps to Turbo when the sensor detects pollution, then returns |
| Air quality display | Onboard screen with PM1, PM2.5, PM10 and an AQI score; LED ring color by air quality |
| Display off | Works at any fan speed, including Turbo |
| Screen lock | Touch panel lock (probably the child lock) |
| Filters | HEPA main filter (~24 months) + separate replaceable carbon filter (6–12 months depending on type) |
| Filter tracking | Separate life tracking / reminders for main and carbon filter (stock: VeSync app) |

Carbon filter options: Essential (90 g, ~6 months), Pet (200 g), Smoke & Cooking (240 g), Premium (260 g, ~12 months).

## Measured Values (HouseFresh)

| Speed | Noise @ 3 ft | Power |
|-------|-------------|-------|
| Standby | – | 0.65 W |
| Sleep | 35.8 dBA | 1.85 W |
| 1 | 36.8 dBA | 5.33 W |
| 2 | 39.8 dBA | 6.91 W |
| 3 | 44.9 dBA | 10.03 W |
| Turbo | 55.4 dBA | 23.91 W |

Measured CADR: 165 CFM (PM1) at Turbo, 115 CFM (PM1) below 45 dBA.

## 1. Build the firmware

**With Home Assistant (recommended):** [Levoit ESPHome](https://github.com/tuct/levoit-esphome-ha)
→ *Add device* → **Eleva 300X** → the original ESP, Seeed XIAO ESP32-C3 or
ESP32-S3. [Step by step](../../docs/installing.md#with-home-assistant-recommended).

**Manually:** build the files in this folder with the ESPHome CLI, or paste
them into the Device Builder. [Step by step](../../docs/installing.md#manually).

| Board | ESPHome CLI | Local component | Device Builder / web builder | Status |
|-------|-------------|-----------------|------------------------------|--------|
| original ESP32-C3-SOLO-1 | [`levoit-eleva-300x.yaml`](levoit-eleva-300x.yaml) | [`levoit-eleva-300x_dev.yaml`](levoit-eleva-300x_dev.yaml) | [`levoit-eleva-300x-builder.yaml`](levoit-eleva-300x-builder.yaml) | untested |
| Seeed XIAO ESP32-C3 | [`levoit-eleva-300x-c3.yaml`](levoit-eleva-300x-c3.yaml) | [`levoit-eleva-300x-c3_dev.yaml`](levoit-eleva-300x-c3_dev.yaml) | [`levoit-eleva-300x-builder-c3.yaml`](levoit-eleva-300x-builder-c3.yaml) | **works on hardware** (fan speed, PM / AQI) |
| Seeed XIAO ESP32-S3 | [`levoit-eleva-300x-s3.yaml`](levoit-eleva-300x-s3.yaml) | [`levoit-eleva-300x-s3_dev.yaml`](levoit-eleva-300x-s3_dev.yaml) | [`levoit-eleva-300x-builder-s3.yaml`](levoit-eleva-300x-builder-s3.yaml) | untested |

The ESPHome CLI files pull the component from GitHub. The `_dev` files build
against the local component of this repo. On the original ESP32-C3 module, the
logger stays on J3 (UART0).

## 2. Disassembly

Put the unit with the hexagon grille side up. This side has the outer grille, a
middle ring and the round centre cover.

<img src="images/disassembly-0-start.jpg" width="400" alt="Eleva 300X before disassembly: outer grille, middle ring and centre cover">

1. **Remove the middle ring:** turn it **counter-clockwise**, with some force.
   Then lift it off. The ring sits on four bayonet hooks. When you refit it,
   align the hooks and turn the ring clockwise.

   <img src="images/disassembly-1-ring.jpg" width="400" alt="Eleva 300X: turning the middle ring counter-clockwise to remove it">

   <img src="images/disassembly-1-ring-removed.jpg" width="420" alt="The Eleva 300X middle ring, removed, with its four bayonet hooks">

2. **Unclip the centre cover:** clips hold the cover. The clips sit in notches
   in the grille, adjacent to the edge of the cover (circled below). At each
   notch, do these steps:
   1. Push a flat screwdriver into the notch.
   2. Lever **up**, carefully but with some force, until the clip **clicks** free.
   3. Keep the clip open. An opening pick wedged under the cover works for this.
   4. Move on to the next notch.

   <img src="images/disassembly-2-latch.jpg" width="420" alt="Eleva 300X: one of the clip notches, circled in red, where the screwdriver goes in">

   <img src="images/disassembly-2-screwdriver.jpg" width="420" alt="Eleva 300X: screwdriver in a notch at the centre cover's edge, levering up">

   <img src="images/disassembly-2-picks.jpg" width="420" alt="Eleva 300X: opening picks keep the released clips open while the screwdriver works on the next one">

   A released clip, with the cover lifted:

   <img src="images/disassembly-2-clip.jpg" width="420" alt="Eleva 300X: the centre cover lifted, one of its clips released from the grille">

3. **Lift the cover off:** when all clips are free, the centre cover comes up.
   The main board is underneath it. Its cables keep the board
   connected to the base, so lift it gently. Put it to one side. The pins for
   the ESP are [below](#pcb-a--main-board).

   <img src="images/disassembly-3-open.jpg" width="400" alt="Eleva 300X opened: the main board under the lifted centre cover, still cabled to the base">

### PCB A — main board

The photo shows the pins for a replacement ESP (here a Seeed XIAO ESP32-C3). The MCU link is on two pads at the original module. Power and EN are on the J3 header (pin 1 is EN):

<img src="images/xiao-c3-pins.jpg" width="420" alt="Eleva 300X main board pins for a XIAO ESP32-C3: MCU TX to XIAO D3 and MCU RX from XIAO D2 at the stock module, J3 EN, GND, +3V3, TXD0, RXD0 and IO0">

The full board photo and the part list are in the
[hardware notes](./PROTOCOL.md#pcb-a--main-board).

### ESP ↔ MCU UART pins

The UART runs at 115200 8N1 on module pins 27 / 28 of the **ESP32-C3-SOLO-1** (FCC ID 2AC7Z-ESPC3SOLO). A logic analyzer on the pads measured this.
For their location on the board, refer to the [labelled pins](#pcb-a--main-board) under PCB A.

| Signal | Module pin | ESP32-C3-SOLO-1 pin name | ESPHome pin | Saleae |
|--------|-----------|---------------------------|-------------|--------|
| MCU TX → ESP RX | 27 | IO18 | `rx_pin: GPIO18` | ch 0 |
| ESP TX → MCU RX | 28 | IO19 | `tx_pin: GPIO19` | ch 1 |

The module and pins are the same as on the [Vital 100S](../levoit-vital100s) and [Vital 200S](../levoit-vital200s). Both are tested on the original module. Flash: DIO at 80 MHz, 4 MB. The image header of the stock firmware (bootloader and app, both dumps) sets these values.

Do not use the classic **ESP32-SOLO-1** datasheet. It has the same footprint, but on it, pins 27 / 28 are IO16 / IO17. On the C3, GPIO16 / GPIO17 are internal flash pins, and ESPHome refuses them. GPIO18 / GPIO19 are the USB pins of the C3, so ESPHome warns that USB-Serial-JTAG uses them. This warning is expected: the log runs on UART0.

The stock app agrees. `vesync_uart_init` passes `tx = 19, rx = 18` (and 115200) to `uart_set_pin()`. Both dumped builds do this (May 2026 in `ota_0`, Wi-Fi 1.0.08 from Jul 2026 in `ota_1`).

## 3. Flash the original ESP32

Untested on this model. Secure Boot and flash encryption are **disabled**, so you can back up and restore the stock firmware.

Before flashing:

1. Back up the stock flash (`esptool --chip esp32c3 read-flash 0 ALL backup.bin`). Hold IO0 low during reset.
2. Flash through J3 (TXD0 / RXD0 / IO0). The configs already use the MCU pins `rx_pin: GPIO18` / `tx_pin: GPIO19` (refer to [ESP ↔ MCU UART pins](#esp--mcu-uart-pins)).

The generic procedure (bootloader, flashing, restore) is in the
[install guide](../../docs/installing.md#3-flash-the-original-esp32).

The board photo shows the wiring:

![Wiring diagram for backing up or flashing the original module: a 3.3 V USB-UART adapter with GND on J3 GND, 3V3 on J3 +3V3, its RX on TXD0 and its TX on RXD0; IO0 held and EN tapped against the module shield (GND) by hand](images/wiring-flash.jpg)

## 4. Add your own ESP32 (recommended)

**Recommended modules:**
- [Seeed XIAO ESP32-S3](https://www.seeedstudio.com/XIAO-ESP32S3-p-5627.html?sensecap_affiliate=3gGMlPv&referring_service=link)
- [Seeed XIAO ESP32-C3](https://www.seeedstudio.com/Seeed-XIAO-ESP32C3-p-5431.html?sensecap_affiliate=3gGMlPv&referring_service=link)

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

| Board | ESP RX ← MCU TX (module pin 27) | ESP TX → MCU RX (module pin 28) | Status |
|-------|---------------------------------|---------------------------------|--------|
| Seeed XIAO ESP32-C3 | GPIO5 = pad D3 | GPIO4 = pad D2 | **works on hardware** (fan speed, PM / AQI); refer to the photo below |
| Seeed XIAO ESP32-S3 | GPIO5 = pad D4 | GPIO4 = pad D3 | untested |

For either board, hold the EN of the original module low.

The photo shows the working XIAO ESP32-C3 install. The two MCU link wires are soldered to the pins of the original module. The USB-UART on J3 and the logic analyzer on the right were for reverse engineering and flashing. The XIAO does not need them:

<img src="images/xiao-c3-mcu-link.jpg" width="420" alt="XIAO ESP32-C3 on the Eleva 300X MCU link: green wire to XIAO D3 (GPIO5, RX), blue wire to XIAO D2 (GPIO4, TX)">

The next photo shows the XIAO end, fitted in the base. The cable from the board's connector goes to **D2 (blue, GPIO4, TX)** and **D3 (yellow, GPIO5, RX)**. Red / black are for power. The wire colours change at the connector, so use the pads, not the colours. A dupont jumper on this unit holds the EN of the original module to GND, so the original ESP32-C3 stays off the link:

<img src="images/xiao-c3-wiring.jpg" width="420" alt="XIAO ESP32-C3 in the Eleva 300X base: blue wire on D2 (GPIO4, TX), yellow wire on D3 (GPIO5, RX)">

For the locations on the main board, refer to the [labelled pins](#pcb-a--main-board) under PCB A. The MCU link is on two pads at the original module. Power and EN are on J3.

The next photo shows the board end, back on the unit. The four-wire cable from the XIAO (top left) plugs into a small connector. The wires of this connector are soldered to the board. A dupont jumper holds the EN of the original module to GND:

<img src="images/xiao-c3-pcb.jpg" width="420" alt="Eleva 300X main board with the XIAO ESP32-C3 cable connected and the stock module&#x27;s EN held to GND by a dupont jumper">

The wiring on the board, for each XIAO config:

![Wiring diagram for a Seeed XIAO ESP32-C3: 3.3 V from J3 +3V3 to 3V3, J3 GND to GND, MCU TX (module pin 27) to D3 (RX), D2 (TX) to TP88, MCU RX (module pin 28), and EN to J3 GND](images/wiring-xiao-c3.jpg)

![Wiring diagram for a Seeed XIAO ESP32-S3: 3.3 V from J3 +3V3 to 3V3, J3 GND to GND, MCU TX (module pin 27) to D4 (RX), D3 (TX) to TP88, MCU RX (module pin 28), and EN to J3 GND](images/wiring-xiao-s3.jpg)

[`tools/wiring_diagrams.py`](../../tools/wiring_diagrams.py) makes the diagrams
from [`wiring.json`](wiring.json). Each diagram names the board revision that it is drawn on.

The install guide has more on [wiring, parking the original, strapping pins](../../docs/installing.md#4-add-your-own-esp32).

## 5. Assembly

**Where the XIAO goes:**

1. Wrap the XIAO in insulating tape, so that nothing can short.
2. Slide the XIAO into the gap at the side of the base, under the centre cover, as shown below. The cable runs from the board's connector down into the side:

<img src="images/xiao-c3-taped.jpg" width="420" alt="Eleva 300X: the XIAO ESP32-C3 wrapped in black insulating tape on its cable, ready to slide into the side">

<img src="images/xiao-c3-placement.jpg" width="420" alt="Eleva 300X: the centre cover lifted, the XIAO cable running from the board down into the gap at the side of the base, where the taped XIAO sits">

3. Put the centre cover, with the main board underneath it, back into the
   grille.
4. Refit the clips of the centre cover in the notches.
5. Align the four bayonet hooks of the middle ring.
6. Turn the middle ring clockwise.

Refer to the install guide for [what to check](../../docs/installing.md#5-assembly) when the unit has power.

## Hardware & protocol notes

[PROTOCOL.md](./PROTOCOL.md) has:

- the board descriptions (PCB A part list, PCB B display board)
- the stock flash layout
- the MCU firmware image
- the UART protocol (status, commands, auto-mode configuration `5521`, local
  time `5522`, filter `5505`, timer)

## Notes

- Put UART captures in [uart/](uart/).
- Put teardown / PCB photos in [images/](images/).

## Sources

- [Levoit press release (TNGlobal reprint), Aug 2026](https://technode.global/?p=991105)
- [HouseFresh review](https://housefresh.com/levoit-eleva-300x-review/)
- [RTINGS review](https://www.rtings.com/air-purifier/reviews/levoit/eleva-300x)
