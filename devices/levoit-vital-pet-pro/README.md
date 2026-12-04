[← Back](../../README.md)

# Levoit Vital Pet Pro

> ✅ **Tested on hardware** (2026-12-04): `model: VITALPETPRO` on the
> [`levoit`](../../components/levoit/README.md#vital-pet-pro) component,
> decoded from [25 UART captures](uart/README.md) of one EU unit
> (LAP-P501S-WEU), runs on that unit both on its own ESP32-C3 module and on an
> added Seeed XIAO ESP32-C3. The steps shared
> by all devices are in the [install guide](../../docs/installing.md); this
> page has what is particular to the Vital Pet Pro.

## Quick Facts

| Item | Value |
|------|-------|
| Model | Vital Pet Pro, EU `LAP-P501S-WEU`: 24 V⎓2 A from the supplied power supply, 39 W ([Figure 1](#figure-1--rating-label)). US FCC ID [`2AB22-LAPP501S`](https://fccid.io/2AB22-LAPP501S) |
| Board | `VK-6159AW-MAIN_V1.6`, `HT-PCB-500043-B2414A-C-V05`; sticker `VK-6159BW` `EU` ([Figure 7](#figure-7--main-board-front)) |
| Firmware | The app shows 1.0.01 and 1.0.0: MCU 1.0.01 (its status reports 1.0.1), Wi-Fi module 1.0.0. The board sticker has the same, `U5:1.0.01` (MCU) and `U8:1.0.00` (module) |
| Module | ESP32-C3-SOLO-1 (U8), soldered on the main board, with the MCU next to it ([Figure 10](#figure-10--module)) |
| MCU | U5, a QFP; the marking is not legible under the coating ([Figure 14](#figure-14--main-board-back-mcu)) |
| MCU UART | **115200 8N1**, the Vital TLV frames of [LEVOIT_UART.md](../../LEVOIT_UART.md) with tags of its own ([session1](uart/session1.txt)); 3.3 V logic on both lines ([PROTOCOL.md](PROTOCOL.md#uart-levels)), on module pins 27 (`IO18`, ESP RX ← MCU TX) and 28 (`IO19`, ESP TX → MCU RX), as on the Vital 100S / 200S ([Figure 11](#figure-11--module-traced)) |
| Captured MCU FW | 1.0.1 (status tag `01`) |
| CADR (spec) | 148 CFM (~251 m³/h); Levoit lists 229 sq ft at 4.8 air changes an hour |
| Component | `levoit` with `model: VITALPETPRO` |

## Features

From the panel's keys and LEDs ([Figure 7](#figure-7--main-board-front)):
keys silkscreened `POWER`, `SPEED`, `PET` and `LOCK`; the one marked `PET` is
the Auto key, and Pet mode is only in the app (tuct); LEDs for `wifi`, `FILTER`, `LOCK` and
three speed LEDs (D6–D8); two RGB LEDs (D11, D12) and a buzzer. The board also
has labelled pads for a dust sensor, a fan motor with a speed signal (`M-FG`),
four outputs `O1`–`O4` on +24 V, a cover input and an LED strip
([PROTOCOL.md](PROTOCOL.md#board-points)). What each does is not tested.

The app shows PM2.5, TVOC and an air quality in four steps (very good, good,
moderate, bad), and starts a cleaning run (12 minutes in
[session2](uart/session2.txt)).

## Verification

| Check | State |
|-------|-------|
| Board photos | one EU unit, 2026-12-03 |
| UART captures | 25 sessions, 2026-12-03 and 04: every app and panel function ([uart/](uart/README.md)) |
| MCU link pins | module pins 27 / 28 (`IO18` / `IO19`), traced in [Figure 11](#figure-11--module-traced) and matched to the analyzer's channels; 3.3 V |
| Component model | `VITALPETPRO`: host tests against the captured frames, compiles on ESPHome 2026.6.0 and 2026.11.0 |
| Stock backup | read over `J10`, 2026-12-04: no flash encryption, no secure boot ([step 3](#3-flash-the-original-esp32)) |
| Hardware test | one EU unit, 2026-12-04: on the stock module and on an added XIAO ESP32-C3 |

## 1. Build the firmware

**Manually:** the files in this folder, built with the ESPHome CLI or pasted
into the Device Builder. [Step by step](../../docs/installing.md#manually).
The model is not in a component release yet: until it is, build from the
`main` channel or this checkout (`_dev` files).

| File | Use |
|------|-----|
| [`levoit-vital-pet-pro.yaml`](levoit-vital-pet-pro.yaml), [`…-builder.yaml`](levoit-vital-pet-pro-builder.yaml) | The original ESP32-C3-SOLO-1 module: GPIO18 ← MCU TX, GPIO19 → MCU RX |
| [`levoit-vital-pet-pro-c3.yaml`](levoit-vital-pet-pro-c3.yaml), [`…-builder-c3.yaml`](levoit-vital-pet-pro-builder-c3.yaml) | An [added](#4-add-your-own-esp32-recommended) Seeed XIAO ESP32-C3: D3 (GPIO5) ← MCU TX, D2 (GPIO4) → MCU RX |
| [`levoit-vital-pet-pro-s3.yaml`](levoit-vital-pet-pro-s3.yaml), [`…-builder-s3.yaml`](levoit-vital-pet-pro-builder-s3.yaml) | An added Seeed XIAO ESP32-S3: D4 (GPIO5) ← MCU TX, D3 (GPIO4) → MCU RX |
| `…_dev.yaml`, `…-c3_dev.yaml`, `…-s3_dev.yaml` | The same configs, built from this checkout's component |
| [`common.yaml`](common.yaml) | `levoit:` with `model: VITALPETPRO` and its entities |
| `network.yaml` | Logger, API, OTA and Wi-Fi |
| `secrets-example.yaml` | Copy to `secrets.yaml` and fill in |

The `-builder` files are self-contained for the Device
Builder and pull the component from the `stable` channel; they are generated
by [`make-builder-yaml.ps1`](../make-builder-yaml.ps1), edit the others.

What the component offers on this unit: the fan with Manual speed 1–3 and
Manual / Sleep / Auto, Auto's Quiet / Balanced / Performance, display, mute,
child lock, self clean with its time left, PM2.5, AQI, TVOC, the timer and the
filter life ([component README](../../components/levoit/README.md#vital-pet-pro)).
Pet mode, the app's Auto plus scenes, the display schedule and the auto lock
are kept by the stock ESP or the cloud, not the MCU, and are not offered.

## 2. Disassembly

> ⚠️ Unplug the power supply first.

The unit is hard to open.

1. Turn the unit over and remove the 5 screws of the bottom: 4 large ones
   and 1 smaller one.

   ![The underside of the unit with the five bottom screws circled: four large ones near the corners and a smaller one at the front edge](images/17-bottom-screws.jpg)

2. Lift the bottom off carefully: the motor cable and the power plug are
   still connected to it. Unplug both.

   ![The bottom lifted off, with the geared motor inside and the two plugs circled where the cables meet the housing](images/18-base-cables.jpg)

3. From the back, remove the 5 screws circled below.

   ![The back of the unit with the filter out: two screws in the top corners and three near the fan circled](images/19-back-screws.jpg)

   Leave the 3 screws in the upper rail in for now; they come out later.

   ![The upper rail of the back with three screws crossed out](images/20-back-screws-keep.jpg)

4. Now the hard part. Start at the bottom left: with quite some force, pull
   the white shell away from the black inner housing.

   ![The unit lying on its back, bottom left corner: arrows show the black inner housing pushed in and the white shell pulled out](images/21-open-bottom-left.jpg)

5. Do the same on the right side and pull the shell off. On top, help the
   clips circled below.

   ![The white shell off the black inner housing, with the top still on the housing: a clip on the top and its catch inside the shell circled](images/22-shell-off.jpg)

   ![The clips seen through the top grille](images/23-top-clips.jpg)

6. Remove the 3 screws in the upper rail that you left in at step 3.

   ![The upper rail of the inner housing with its three screws circled](images/24-rail-screws.jpg)

7. Lift the top carefully: the main board sits in it and its cables still
   run down into the housing. Unplug them.

   ![The top lifted off the inner housing, the main board underneath with several cables still plugged in](images/25-top-cables.jpg)

8. The main board is now open to reach, in the top: the module, J10 and the
   UART pads of [section 3](#3-flash-the-original-esp32).

   ![The top held open, the main board inside it with its cable harness, the black inner housing below](images/26-board-in-top.jpg)

The figures below show the parts once apart.

### Figure 1 — Rating label

![The rating label: Levoit Vital Pet Pro Air Purifier, model LAP-P501S-WEU, 24 V 2 A, 39 W; the batch number is pixelated](images/01-rating-label.jpg)

### Figure 2 — Board in the housing

![The main board in the top of the unit with the shell partly off, cables to it from below](images/02-board-in-housing.jpg)

### Figure 3 — Front shell, inside

![The inside of the white front shell with the key panel along one edge and the sensor window](images/03-front-shell-inside.jpg)

### Figure 4 — Inner housing

![The black inner housing from the side](images/04-inner-housing.jpg)

### Figure 5 — Base with the geared motor

![The white base, opened, with a small motor and gear on a black frame and its cable](images/05-base-motor.jpg)

### Figure 6 — Sensor module

![The black inner housing standing up, with a sensor module mounted on its back and the cable harness running up to the board](images/06-sensor-module.jpg)

### Figure 7 — Main board, front

![The front of the main board: keys POWER, SPEED, PET and LOCK, their LEDs, the J10 header, the J9 header and the pads for the dust sensor, the motor and O1 to O4](images/07-main-board-front.jpg)

### Figure 8 — J10 header

![The top of the main board's front: header J10 marked EN, GND, 3.3V, TXD, RXD, IO0, and pads GND, DIN, VDD](images/08-j10-header.jpg)

### Figure 9 — Main board, front, lower end

![The lower end of the main board's front: the version sticker, header J9 marked CLK/RX, DIO/TX, GND, +5V, the LOCK key and the dust sensor pads](images/09-main-board-front-lower.jpg)

## 3. Flash the original ESP32

ESPHome runs on the stock module (tuct, 2026-12-04), written over `J10` after
the backup below. The config is
[`levoit-vital-pet-pro.yaml`](levoit-vital-pet-pro.yaml): the MCU link on
module pins 27 (`IO18`, ESP RX) and 28 (`IO19`, ESP TX), the same module and
pins as the [Vital 100S](../levoit-vital100s/README.md) and
[Vital 200S](../levoit-vital200s/README.md). GPIO18 / GPIO19 are the C3's USB
pins, so ESPHome warns that USB-Serial-JTAG uses them; that is expected.

`J10` on the front is marked `EN`, `GND`, `3.3V`, `TXD`, `RXD`,
`IO0` ([Figure 8](#figure-8--j10-header)), the same signals as the Vital
200S's [debug header](../levoit-vital200s/README.md#debug-header-pinout), and
it reaches the module: a 3.3 V USB-UART adapter on `TXD` / `RXD` / `GND`, with
`IO0` held to GND while `EN` is tapped, brings up the ROM loader, and
`esptool read-flash 0 ALL` reads the 4 MB in about two minutes at 460800 baud
(tuct, 2026-12-04). What the backup shows:

| Item | Value |
|------|-------|
| Chip | ESP32-C3 (QFN32) rev v0.4, 4 MB embedded flash (XMC), 40 MHz crystal |
| Flash | DIO at 80 MHz, 4 MB, in the bootloader's and the app's image header |
| Flash encryption | disabled (`esptool get-security-info`, `SPI_BOOT_CRYPT_CNT` 0); the partition table and both image headers read in plain text |
| Secure boot | disabled (`get-security-info`; no key blocks in use), and the bootloader has no signature block |
| Partitions | `nvs`, `otadata`, `phy_init`, `ota_0` and `ota_1` (0x180000 each), `usercfg`, `fac_data`, `storage`, `historydata`, `log` |
| App | in `ota_0` (`ota_1` empty), built 2026-03-11, version string `1.0.00`; it names the model `LAP-P501S-AUKR` |

Both images pass their checksum and SHA-256 (`esptool image-info`), and
`esptool verify-flash` matches the backup against the chip. Back up
the stock firmware before writing anything; the backup holds the Wi-Fi
credentials and the unit's cloud keys, and `stock-firmware/` and `*.bin` are
ignored by git here.

To write ESPHome, erase the whole flash with it: ESPHome puts `otadata` at
0x9000, where the stock firmware keeps its NVS.

```
esptool --chip esp32c3 write-flash --erase-all 0x0 levoit-vital-pet-pro.factory.bin
```

Updates after that go over the air.

![Wiring diagram for backing up or flashing the original module over J10, seen from the front where its pins are labelled: a 3.3 V USB-UART adapter with GND on J10 GND, 3V3 on J10 3.3V, its RX on J10 TXD and its TX on J10 RXD; IO0 held and EN tapped against J10 GND by hand](images/wiring-flash.jpg)

### Figure 10 — Module

![The ESP32-C3-SOLO-1 on the back of the main board, the row of J10 holes above it with R94 and R95 below them, and Q6 with R45 to R50 and DD3](images/10-module.jpg)

### Figure 11 — Module, traced

![The same view with lines drawn in by tuct from two module pins at the top edge up through vias to the resistors near Q6](images/11-module-traced.jpg)

The lines in Figure 11 mark the MCU link, from two pads near Q6 to the
module's top row. tuct's analyzer probes sat on these pads for the captures,
both 3.3 V ([PROTOCOL.md](PROTOCOL.md#uart-levels)):

| Pad | Analyzer | Signal | Module pin |
|-----|----------|--------|------------|
| above C38 | channel 0 | MCU TX → ESP RX | 27, `IO18` |
| next to it, by the C of `C38` | channel 1 | ESP TX → MCU RX | 28, `IO19` |

Channel 0 carries the MCU's `02 00 55` status and channel 1 the ESP's ACKs
([Figure 16](PROTOCOL.md#uart-levels)). The module has the ESP32-WROOM
footprint with the antenna to the left here, so its top row runs from pin 38
on the left to pin 25 on the right; the traces end on the 11th and 12th pads
from the left, pins 28 and 27. That is the pairing of the Vital 100S (TP64 is
pin 27, the MCU's TX; TP57 pin 28, its RX), the Vital 200S and the Eleva 300X.

The stock firmware agrees. Its UART settings in the app (`ota_0`) are
115200 followed by 18 and 19. That is the order of its own log line
`idx:%d, rx_pin:%d, tx_pin:%d, rate:%d`, which puts RX on GPIO18 and TX on
GPIO19; the Eleva's app passes the same `rx = 18`, `tx = 19` to
`uart_set_pin()`.

## 4. Add your own ESP32 (recommended)

Runs on a Seeed XIAO ESP32-C3 (tuct, 2026-12-04). The connections, as on the
other Vital models:

| Connection | Notes |
|-----------|-------|
| XIAO D3 (GPIO5, RX) ← MCU TX | the pad above C38, module pin 27 ([Figure 11](#figure-11--module-traced)) |
| XIAO D2 (GPIO4, TX) → MCU RX | the pad by the C of `C38`, module pin 28 |
| 3.3 V and GND | `J10` `3.3V` and `GND` |
| Original module EN → GND | `J10` `EN` to `GND`: holds the stock ESP in reset |

On a XIAO ESP32-S3 the same lines go to D4 (GPIO5, RX) and D3 (GPIO4, TX).
Both lines are 3.3 V ([PROTOCOL.md](PROTOCOL.md#uart-levels)), so no divider is
needed. The diagrams take 3.3 V, GND and EN from `J10` as its silkscreen on
the front names them ([Figure 8](#figure-8--j10-header)); the holes are the
row above the module on the back.

![Wiring diagram for a Seeed XIAO ESP32-C3: J10 3.3V to 3V3, J10 GND to GND, the pad above C38 (MCU TX) to D3 (RX), D2 (TX) to the pad by the C of C38 (MCU RX), and J10 EN to J10 GND](images/wiring-xiao-c3.jpg)

![Wiring diagram for a Seeed XIAO ESP32-S3: J10 3.3V to 3V3, J10 GND to GND, the pad above C38 (MCU TX) to D4 (RX), D3 (TX) to the pad by the C of C38 (MCU RX), and J10 EN to J10 GND](images/wiring-xiao-s3.jpg)

### Figure 12 — Main board, back, module side

![The back of the main board below the module: regulator U7, capacitor EC5, transistors Q7 and Q8 and a 4-pin connector](images/12-main-board-back-module-side.jpg)

### Figure 13 — Main board, back, supply

![The back of the main board: inductor L1 marked 330, regulator U1, capacitors EC1 to EC3 and a 5-pin connector](images/13-main-board-back-supply.jpg)

### Figure 14 — Main board, back, MCU

![The back of the main board: the MCU U5, a QFP under coating, U6, the filter LF1 and transistor Q2](images/14-main-board-back-mcu.jpg)

### Figure 15 — Main board, back, connectors

![The lower end of the main board's back: the main motor connector, J3, the 16-pin chip U2, the +24V input connector and transistor Q3](images/15-main-board-back-connectors.jpg)

## 5. Assembly

Reverse the disassembly. Slide the white shell back onto the inner housing
carefully, as below.

![The unit on its back with the white shell slid partly back onto the black inner housing](images/27-shell-slide-in.jpg)

![Close-up of the corner by the handle: the shell's edge going on over the housing](images/28-shell-corner.jpg)

![The same corner from outside, the shell nearly in place along the handle](images/29-shell-seated.jpg)

Then press on the left and the right side until the shell clicks back into
place.

## Hardware & protocol notes

Board points and what is known of the protocol: [PROTOCOL.md](PROTOCOL.md).
Captures and the ones still to take: [uart/](uart/README.md).

## Credits

- Photos and the unit: tuct.
