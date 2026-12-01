[← Back](../../README.md)

# Levoit OasisMist 450S / LUH-O451S-WEU

Local ESPHome support for the OasisMist 450S warm/cool-mist humidifier, as
`model: OASISMIST450S` on the [`levoit`](../../components/levoit/README.md)
component. **Compiles, not tested on hardware.** The steps shared by all
devices are in the [install guide](../../docs/installing.md); this page has
what is particular to the 450S.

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

One fan entity for power, mist level 1–9 and the presets Manual and Auto (the
unit has no sleep mode); an RGB night light; target humidity 40–80 %; warm
mist 0–3; display; auto-off; a timer; humidity, temperature, the running mist
level, tank removed, water tank empty, humidifying and target reached.

- **Auto** sends the current target with it. In Auto the MCU picks the mist
  level itself. Selecting Auto resets warm mist to 0; warm can be set again
  while in Auto.
- **Auto off**: an Auto setting, as in the app. With it on, Auto stops misting
  once the humidity reaches the target, with the unit still on: *Target
  Reached* turns on, as the app shows "Target reached", until the humidity
  drops or the target is raised. With it off, the unit keeps misting at the
  target. Outside Auto the component sends nothing and the switch goes back.
  The MCU does not report the setting; the switch shows what was last sent,
  and turns on by itself when *Target Reached* does.
- **Timer**: the MCU keeps none. Like the stock ESP, the component counts down
  and sends power off at the end; switching the unit off clears it.
- **Empty tank**: the MCU reports a water shortage and switches the unit off
  itself about 9 s later. After a refill the first start reports a short
  shortage before it mists.
- **Cleaning reminder** ([cleaning-reminder.yaml](cleaning-reminder.yaml)):
  with *Cleaning Reminder* on, *Cleaning Due* turns on a week after *Cleaning
  Done* was last pressed, if the tank had water the last time the unit ran. It
  runs on the ESP with Home Assistant's clock, so the week also counts while
  the ESP is off; the interval is the `cleaning_interval_days` substitution.
- **Status**: the MCU pushes it on a change and about once a minute. The
  component asks once at boot and after each target change, as the stock ESP
  does.

## Verification

The decode comes from [UART captures](uart/) of one EU `LUH-O451S-WEU` with
the stock ESP firmware and MCU 1.0.21; every command the component sends is
one the stock ESP sent in those captures, checked byte for byte in the host
tests. The firmware compiles on the minimum and the newest ESPHome. On the
unit, the board points in [PROTOCOL.md](PROTOCOL.md#board-points) were
measured and the stock firmware was read back twice over UART0; ESPHome has
not been flashed yet.

## 1. Build the firmware

**With Home Assistant (recommended):** No Home Assistant template yet: build it manually.

**Manually:** the files in this folder, built with the ESPHome CLI from a
local checkout. [Step by step](../../docs/installing.md#manually).

| File | Use |
|------|-----|
| [`levoit-oasismist-450s_dev.yaml`](levoit-oasismist-450s_dev.yaml) | The original ESP32-SOLO-1C, GPIO16/17; includes `network.yaml`, `common.yaml` and `cleaning-reminder.yaml` |
| [`common.yaml`](common.yaml) | `levoit:` with `model: OASISMIST450S` and its entities; the board file sets `${rx_pin}` and `${tx_pin}` |
| [`cleaning-reminder.yaml`](cleaning-reminder.yaml) | The weekly cleaning reminder; needs Home Assistant's clock |
| `network.yaml` | Logger, API, OTA and Wi-Fi |
| `secrets-example.yaml` | Copy to `secrets.yaml` and fill in |

There are no Device Builder files for this model yet.

## 2. Disassembly

The housing is easy to open: a few screws and the front cover. Unplug the
mains cord first, and empty and dry the appliance before opening it.

1. On the underside, lift off the two **front** rubber feet, at the end away
   from the cord, and remove the screw under each (Figures 1 and 2).
2. Take out the water tank. Behind it, remove the four screws (Figure 3);
   the lower right one sits deep in its hole and hardly shows in the photo.
3. Take off the front cover, carefully: pull its top outward, away from the
   tank bay, then lift it up (Figure 4).

The control board carries the ESP32-SOLO-1C on one side (Figure 5) and the
display, buttons and connectors on the other (Figure 6).

### Figure 1 — Underside, front feet

![Underside of the unit with the two front feet circled, the screws to remove are under them; the serial number and QR code on the rating label are blurred](images/01-rating-label.jpg)

### Figure 2 — Rubber foot

![A rubber foot being lifted with a small screwdriver](images/02-foot-screws.jpg)

### Figure 3 — Tank bay, four screws

![The tank bay with the tank removed, its four screws circled](images/08-tank-bay-screws.jpg)

### Figure 4 — Front cover, top pulled out

![The front cover seen from the side, its top pulled outward from the base, the tank bay beside it](images/09-front-cover.jpg)

### Figure 5 — Control board, module side

![Control board with the ESP32-SOLO module at the lower right and the RGB night-light LED at the left](images/03-board-esp32-side.jpg)

### Figure 6 — Control board, panel side

![Panel side of the control board, marked CB-LV450S V1.5, with the display, buttons and connectors](images/04-board-panel-side.jpg)

## 3. Flash the original ESP32

UART0 is on two round test pads beside the module, with IO0 and EN on pads of
their own (Figure 7): adapter TX to the **RXD0** pad, adapter RX to the
**TXD0** pad, GND to `JR3` or the module shield, and 3.3 V to `JR6`, with the
unit unplugged from mains. Use a 3.3 V adapter. To enter the ROM bootloader,
hold the **IO0** pad to GND and pulse the **EN** pad to GND; the boot message
on UART0 then reads `boot:0x3 (DOWNLOAD_BOOT…) waiting for download` instead
of `boot:0x13 (SPI_FAST_FLASH_BOOT)`. Figure 8 shows the wiring that read the
stock firmware. With the adapter powering the board it dropped off USB on some
EN pulses; an external 3.3 V or 5 V supply (`JR6` or `JR2`) avoids that before
writing. The generic procedure is in the
[install guide](../../docs/installing.md#3-flash-the-original-esp32).

### Figure 7 — Solder points, module side

![Module side of the control board with the GND, 5 V and 3.3 V jumpers, the regulator pins, the EN, IO0, TXD0 and RXD0 pads, the module shield and the MCU link taps labelled](images/06-module-side-points.jpg)

### Figure 8 — Flash wiring

![Control board turned 180 degrees with the USB-UART adapter on the TXD0 and RXD0 pads, IO0 and EN wires on their pads and 3.3 V and GND on JR6 and JR3](images/07-flash-wiring.jpg)

### Back up the stock firmware

On this unit the whole 4 MB flash read in about two minutes:

```
esptool --chip esp32 --port COMx --baud 460800 --before no-reset --after no-reset read-flash 0 ALL stock.bin
```

Read it twice and compare. Between two reads with the stock firmware booting
in between, only the `nvs` partition (0x9000–0xD000) differed; the bootloader,
partition table and both app slots were identical. Keep the files in
`stock-firmware/` here, which git ignores: they hold the Wi-Fi credentials and
the unit's cloud keys, so never commit or share them. Writing the backup back
with `write-flash 0 stock.bin` restores the stock firmware.

## 4. Add your own ESP32 (recommended)

No config for an added ESP32 yet, and **untested on hardware**: the points
below are measured ([PROTOCOL.md](PROTOCOL.md#board-points), Figure 7), and the
photos show one unit wired for a Seeed XIAO.

| Signal | Board point | Wire in Figure 9 |
|--------|-------------|------------------|
| 3.3 V | `JR6` | red |
| GND | `JR3` | black |
| ESP TX → MCU RX | the GPIO17 tap of the original | yellow |
| MCU TX → ESP RX | the GPIO16 tap of the original | blue |
| Park the original | `EN` pad → GND | — |

- Hold the original module in reset by tying its **EN** pad to GND.
- Feed the added ESP from `JR6` (3.3 V) into its 3V3 pin. The 3.3 V rail
  powers the original module, so an ESP that replaces it stays within what
  the board already supplies; how much more the 5 V rail (`JR2`) can deliver
  is not known. Do not plug the ESP's USB in while it is fed from `JR6`.
- The four wires leave the housing at the bottom (Figure 9). A XIAO ESP32-C3
  or ESP32-S3 with its external antenna can be pushed into the opening at the
  front corner of the base (Figures 10 and 11). To mount a board properly
  rather than only push it in, or to fit a bigger one, remove all six screws
  on the underside and open the base from below: that leaves more room to work
  (Figure 12). The base holds the heater and the mains-side
  wiring, so keep the unit unplugged while it is open.

The generic steps are in the [install guide](../../docs/installing.md#4-add-your-own-esp32).

### Figure 9 — Wires for an added ESP

![The panel side of the control board on the unit, with red, black, yellow and blue wires leaving the base, labelled 3.3 V, GND, ESP TX to MCU RX and MCU TX to ESP RX](images/11-external-wires.jpg)

### Figure 10 — XIAO pushed into the base

![A Seeed XIAO with its external antenna pushed into the opening at the front corner of the base](images/13-xiao-pushed-in.jpg)

### Figure 11 — XIAO in the base, close up

![Close-up of the XIAO inside the opening of the base, its antenna cable running out](images/14-xiao-in-base.jpg)

### Figure 12 — Base opened from below

![The base opened from below with all six screws out, showing the heater block and its wiring, no ESP fitted](images/15-base-open.jpg)

## 5. Assembly

1. Place the control board in the front cover (Figure 13). Route the added
   wires so the board does not pinch them against its mounting posts
   (Figure 14).
2. Slide the front cover back on from the top, the reverse of taking it off.
3. Refit the screws on the underside and the four behind the tank, then the
   feet and the tank.

Reconnect mains only with the housing closed.
[What to check](../../docs/installing.md#5-assembly) once it is powered.

### Figure 13 — Control board in the front cover

![The front cover lying open with the control board placed in it, the base with the tank bay below](images/10-reassembly.jpg)

### Figure 14 — Wires behind the board, clear of the post

![Wires running behind the control board past a mounting post, not trapped under it](images/12-wires-behind-board.jpg)

## Hardware & protocol notes

[Board points, stock firmware, status layout, commands and what each capture
showed](PROTOCOL.md). The captures themselves: [uart/](uart/).

Not covered yet:

- Writing ESPHome to the original module: the UART0 wiring was used to read
  the stock firmware, nothing has been written yet.
- With auto-off on, whether Auto resumes by itself once the humidity has
  dropped well below the target.

## Credits

Captures, measurements and photos: tuct.
