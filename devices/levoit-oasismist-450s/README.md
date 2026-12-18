[← Back](../../README.md)

# Levoit OasisMist 450S / LUH-O451S-WEU

Local ESPHome support for the OasisMist 450S warm/cool-mist humidifier, as
`model: OASISMIST450S` on the [`levoit`](../../components/levoit/README.md)
component. **Tested on hardware with an added Seeed XIAO ESP32-C3**. The
XIAO ESP32-S3 config and the original ESP are untested. The
[install guide](../../docs/installing.md) has the steps that all devices share.
This page has the information that is particular to the 450S.

## Quick Facts

| Item | Value |
|------|-------|
| Model | OasisMist 450S, EU `LUH-O451S-WEU` |
| Board | `CB-LV450S V1.5` ([Figure 6](#figure-6--control-board-panel-side)): the LV450S family |
| Captured MCU FW | 1.0.21 |
| Module | ESP32-SOLO-1C (ESP32-S0WD rev 1.1), single core, 4 MB |
| MCU UART | GPIO17 TX → MCU RX, GPIO16 RX ← MCU TX, **9600 8N1**, as on the [LV600S](../levoit-lv600s/README.md) |
| Component | `levoit` with `model: OASISMIST450S` |

## Features

One fan entity controls power, mist level 1–9 and the presets Manual and Auto.
The unit has no sleep mode. The other controls are an RGB night light, target
humidity 40–80 %, warm mist 0–3, display, auto-off and a timer. The sensors
show humidity, temperature, the running mist level, tank removed, water tank
empty, humidifying and target reached.

- **Auto** sends the current target with it. In Auto, the MCU selects the mist
  level itself. Selecting Auto resets warm mist to 0. You can set warm mist
  again in Auto.
- **Auto off**: an Auto setting, as in the app. When it is on, Auto stops
  misting when the humidity reaches the target, but the unit stays on. *Target
  Reached* then turns on, as the app shows "Target reached". It stays on until
  the humidity drops or you raise the target. When auto-off is off, the unit
  continues to mist at the target. Outside Auto, the component sends nothing
  and the switch goes back. The MCU does not report the setting. The switch
  shows the last value that the component sent. The switch turns on by itself
  when *Target Reached* turns on.
- **Timer**: the MCU does not keep a timer. Like the stock firmware, the
  component counts down and sends power off at the end. When you switch the
  unit off, the timer clears.
- **Empty tank**: the MCU reports a water shortage. Approximately 9 s later, it
  switches the unit off itself. After a refill, the first start reports a short
  shortage before the unit mists.
- **Cleaning reminder**: when *Cleaning Reminder* is on, *Cleaning Due* turns
  on *Cleaning Interval* days (7 by default) after the last push of *Cleaning
  Done*. This occurs only if the tank had water the last time the unit ran. The
  reminder runs on the ESP with the Home Assistant clock. Thus the time also
  counts when the ESP is off.
- **Status**: the MCU sends it on a change and approximately one time each
  minute. The component asks for it one time at boot and after each target
  change, as the stock firmware does.

## Verification

The decode comes from [UART captures](uart/) of one EU `LUH-O451S-WEU` with
the stock ESP firmware and MCU 1.0.21. Every command that the component sends
is a command that the stock firmware sent in those captures. The host tests
check each command byte for byte. The firmware compiles on the minimum and the
newest ESPHome. The board points in [PROTOCOL.md](PROTOCOL.md#board-points)
are measurements on the unit. The stock firmware was read back twice from the
unit over UART0. ESPHome runs on the unit with an added Seeed XIAO ESP32-C3.
ESPHome is not flashed to the original module yet.

## 1. Build the firmware

**With Home Assistant (recommended):** [Levoit ESPHome](https://github.com/tuct/levoit-esphome-ha)
→ *Add device* → **OasisMist 450S** → the original ESP, a Seeed XIAO ESP32-C3 or
ESP32-S3, or your own ESP with its board and pins.
[Step by step](../../docs/installing.md#with-home-assistant-recommended).

**Manually:** build the files in this folder with the ESPHome CLI, or paste
them into the Device Builder. [Step by step](../../docs/installing.md#manually).

| File | Use |
|------|-----|
| [`levoit-oasismist-450s.yaml`](levoit-oasismist-450s.yaml), [`…-builder.yaml`](levoit-oasismist-450s-builder.yaml) | The original ESP32-SOLO-1C, GPIO16/17 |
| [`levoit-oasismist-450s-c3.yaml`](levoit-oasismist-450s-c3.yaml), [`…-builder-c3.yaml`](levoit-oasismist-450s-builder-c3.yaml) | An [added](#4-add-your-own-esp32-recommended) Seeed XIAO ESP32-C3: D3 (GPIO5) ← MCU TX, D4 (GPIO6) → MCU RX |
| [`levoit-oasismist-450s-s3.yaml`](levoit-oasismist-450s-s3.yaml), [`…-builder-s3.yaml`](levoit-oasismist-450s-builder-s3.yaml) | An added Seeed XIAO ESP32-S3: D4 (GPIO5) ← MCU TX, D5 (GPIO6) → MCU RX |
| `…_dev.yaml` | The same three, built from this checkout's component |
| [`common.yaml`](common.yaml) | `levoit:` with `model: OASISMIST450S`, its entities and the cleaning reminder |
| `network.yaml` | Logger, API, OTA and Wi-Fi |
| `secrets-example.yaml` | Copy to `secrets.yaml` and fill in |

The `-builder` files are self-contained for the Device Builder. They pull the
component from the `stable` channel.
[`make-builder-yaml.ps1`](../make-builder-yaml.ps1) generates them, so edit the others.

## 2. Disassembly

The housing is easy to open: a few screws, the front cover and two clips that
hold the control board.

1. Unplug the mains cord.
2. Empty the appliance.
3. Dry the appliance.
4. On the underside, lift off the two **front** rubber feet (Figures 1 and 2).
   They are at the end away from the cord.
5. Remove the screw under each foot.
6. Take out the water tank.
7. Behind the tank, remove the four screws (Figure 3). The lower right screw
   sits deep in its hole and is hard to see in the photo.
8. Carefully pull the top of the front cover outward, away from the tank bay
   (Figure 4).
9. Lift the front cover up and remove it.
10. Release the two clips that hold the control board in the front cover. One
    clip is on the left and one is on the right.
11. Take the control board out.

The control board has the ESP32-SOLO-1C on one side (Figure 5). The display,
buttons and connectors are on the other side (Figure 6).

### Figure 1 — Underside, front feet

<img src="images/01-rating-label.jpg" width="420" alt="Underside of the unit with the two front feet circled, the screws to remove are under them; the serial number and QR code on the rating label are blurred">

### Figure 2 — Rubber foot

<img src="images/02-foot-screws.jpg" width="420" alt="A rubber foot being lifted with a small screwdriver">

### Figure 3 — Tank bay, four screws

<img src="images/08-tank-bay-screws.jpg" width="420" alt="The tank bay with the tank removed, its four screws circled">

### Figure 4 — Front cover, top pulled out

<img src="images/09-front-cover.jpg" width="420" alt="The front cover seen from the side, its top pulled outward from the base, the tank bay beside it">

### Figure 5 — Control board, module side

<img src="images/03-board-esp32-side.jpg" width="420" alt="Control board with the ESP32-SOLO module at the lower right and the RGB night-light LED at the left">

### Figure 6 — Control board, panel side

<img src="images/04-board-panel-side.jpg" width="420" alt="Panel side of the control board, marked CB-LV450S V1.5, with the display, buttons and connectors">

## 3. Flash the original ESP32

UART0 is on two round test pads adjacent to the module. IO0 and EN have pads of
their own (Figure 7).

1. Unplug the unit from mains.
2. Use a 3.3 V adapter.
3. Connect the adapter TX to the **RXD0** pad.
4. Connect the adapter RX to the **TXD0** pad.
5. Connect GND to `JR3` or the module shield.
6. Connect 3.3 V to `JR6`.
7. To enter the ROM bootloader, hold the **IO0** pad to GND.
8. Pulse the **EN** pad to GND.

The boot message on UART0 then reads `boot:0x3 (DOWNLOAD_BOOT…) waiting for download`
instead of `boot:0x13 (SPI_FAST_FLASH_BOOT)`. Figure 8 shows the wiring that
read the stock firmware. When the adapter supplied power to the board, the
adapter dropped off USB on some EN pulses. An external 3.3 V or 5 V supply
(`JR6` or `JR2`) prevents that before writing. Refer to the
[install guide](../../docs/installing.md#3-flash-the-original-esp32) for the
generic procedure.

The wiring at a glance: the adapter is on `JR3`, `JR6` and the UART0 pads. You
touch IO0 and EN to the module shield by hand.

![Wiring diagram on the module-side photo: a 3.3 V USB-UART adapter with GND on JR3, 3V3 on JR6, its RX on the TXD0 pad and its TX on the RXD0 pad; IO0 held and EN tapped against the module shield](images/wiring-flash.jpg)

### Figure 7 — Solder points, module side

<img src="images/06-module-side-points.jpg" width="420" alt="Module side of the control board with the GND, 5 V and 3.3 V jumpers, the regulator pins, the EN, IO0, TXD0 and RXD0 pads, the module shield and the MCU link taps labelled">

### Figure 8 — Flash wiring

<img src="images/07-flash-wiring.jpg" width="420" alt="Control board turned 180 degrees with the USB-UART adapter on the TXD0 and RXD0 pads, IO0 and EN wires on their pads and 3.3 V and GND on JR6 and JR3">

### Back up the stock firmware

On this unit, the read of the full 4 MB flash took approximately two minutes:

```
esptool --chip esp32 --port COMx --baud 460800 --before no-reset --after no-reset read-flash 0 ALL stock.bin
```

1. Read the flash two times.
2. Compare the two files.

Between two reads, with the stock firmware booting in between, only the `nvs`
partition (0x9000–0xD000) was different. The bootloader, partition table and
both app slots were identical. Keep the files in `stock-firmware/` here, which
git ignores.

Do not commit or share the backup files. They hold the Wi-Fi credentials and
the cloud keys of the unit.

To restore the stock firmware, write the backup back with
`write-flash 0 stock.bin`.

## 4. Add your own ESP32 (recommended)

Configs: [`levoit-oasismist-450s-c3.yaml`](levoit-oasismist-450s-c3.yaml) (Seeed
XIAO ESP32-C3) and [`levoit-oasismist-450s-s3.yaml`](levoit-oasismist-450s-s3.yaml)
(Seeed XIAO ESP32-S3). For another ESP, use the *own ESP* choice in Add device.
**Tested with the XIAO ESP32-C3**. The S3 config is untested. The points below
are measurements ([PROTOCOL.md](PROTOCOL.md#board-points), Figure 7). The photos
show one unit with the wiring for a Seeed XIAO.

The table shows each board from the top. Under it are the pins that the configs
for this model use, seen from below. RX (from the MCU's TX) is green. TX (to
the MCU's RX) is purple.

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

| Signal | Board point | Wire in Figure 9 |
|--------|-------------|------------------|
| 3.3 V | `JR6` | red |
| GND | `JR3` | black |
| ESP TX → MCU RX | the GPIO17 tap of the original | yellow |
| MCU TX → ESP RX | the GPIO16 tap of the original | blue |
| Park the original | `EN` pad → GND: the round test pad below `JR3` | — |

The same on the board, for each XIAO config:

![Wiring diagram for a Seeed XIAO ESP32-C3: JR6 3.3 V to 3V3 (or JR2 5 V to 5V), JR3 to GND, the GPIO16 tap to D3 (RX), D4 (TX) to the GPIO17 tap, and EN to the GND test pad below JR3](images/wiring-xiao-c3.jpg)

![Wiring diagram for a Seeed XIAO ESP32-S3: JR6 3.3 V to 3V3 (or JR2 5 V to 5V), JR3 to GND, the GPIO16 tap to D4 (RX), D5 (TX) to the GPIO17 tap, and EN to the GND test pad below JR3](images/wiring-xiao-s3.jpg)

[`tools/wiring_diagrams.py`](../../tools/wiring_diagrams.py) makes the diagrams
from [`wiring.json`](wiring.json) and the measured points.

- Hold the original module in reset: connect its **EN** pad to GND.
- Supply the added ESP from `JR6` (3.3 V) into its 3V3 pin. The 3.3 V rail
  supplies the original module. Thus an ESP that replaces it stays within what
  the board already supplies. It is not known how much more the 5 V rail
  (`JR2`) can supply. Do not connect the USB of the ESP when `JR6` supplies it.
- The four wires leave the housing at the bottom (Figure 9). You can push a
  XIAO ESP32-C3 or ESP32-S3 into the opening at the front corner of the base.
  This also works with its external antenna (Figures 10 and 11). You can also
  mount a board correctly instead of only pushing it in, or fit a bigger board. For this,
  remove all six screws on the underside and open the base from below. This
  gives more room to work (Figure 12). Keep the unit unplugged when the base is
  open, because the base holds the heater and the mains-side wiring.

Refer to the [install guide](../../docs/installing.md#4-add-your-own-esp32) for the generic steps.

### Figure 9 — Wires for an added ESP

<img src="images/11-external-wires.jpg" width="420" alt="The panel side of the control board on the unit, with red, black, yellow and blue wires leaving the base, labelled 3.3 V, GND, ESP TX to MCU RX and MCU TX to ESP RX">

### Figure 10 — XIAO pushed into the base

<img src="images/13-xiao-pushed-in.jpg" width="420" alt="A Seeed XIAO with its external antenna pushed into the opening at the front corner of the base">

### Figure 11 — XIAO in the base, close up

<img src="images/14-xiao-in-base.jpg" width="420" alt="Close-up of the XIAO inside the opening of the base, its antenna cable running out">

### Figure 12 — Base opened from below

<img src="images/15-base-open.jpg" width="420" alt="The base opened from below with all six screws out, showing the heater block and its wiring, no ESP fitted">

## 5. Assembly

1. Tape the added wires to the back of the control board with electrical
   tape. This keeps them clear of the screw posts.
2. Put the board in the front cover (Figure 13).
3. Push the board in until the clips on the left and right hold it.
4. Make sure that the board does not pinch the wires against its mounting
   posts (Figure 14).
5. Slide the front cover back on from the top, the reverse of the removal.
6. Install the screws on the underside and the four screws behind the tank.
7. Install the feet and the tank.

Reconnect mains only when the housing is closed.
Refer to [What to check](../../docs/installing.md#5-assembly) when the unit has power.

### Figure 13 — Control board in the front cover

<img src="images/10-reassembly.jpg" width="420" alt="The front cover lying open with the control board placed in it, the base with the tank bay below">

### Figure 14 — Wires behind the board, clear of the post

<img src="images/12-wires-behind-board.jpg" width="420" alt="Wires running behind the control board past a mounting post, not trapped under it">

## Hardware & protocol notes

[Board points, stock firmware, status layout, commands and what each capture
showed](PROTOCOL.md). The captures themselves: [uart/](uart/).

Not covered yet:

- Writing ESPHome to the original module. The UART0 wiring only read the
  stock firmware. Nothing is written to the module yet.
- With auto-off on, if Auto resumes by itself after the humidity drops well
  below the target.

## Credits

Captures, measurements and photos: tuct.
