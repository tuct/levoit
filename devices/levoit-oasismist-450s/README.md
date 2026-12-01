[← Back](../../README.md)

# Levoit OasisMist 450S / LUH-O451S-WEU

Local ESPHome support for the OasisMist 450S warm/cool-mist humidifier, as
`model: OASISMIST450S` on the [`levoit`](../../components/levoit/README.md)
component. **Compiles, not tested on hardware.** The decode comes from UART
captures of one EU `LUH-O451S-WEU` with the stock ESP firmware and MCU 1.0.21;
every command the component sends is one the stock ESP sent in
[those captures](uart/). The steps shared by all devices are in the
[install guide](../../docs/installing.md).

## Quick Facts

| Item | Value |
|------|-------|
| Model | OasisMist 450S, EU `LUH-O451S-WEU` |
| Board | `CB-LV450S V1.5` (Figure 4): the LV450S family |
| Captured MCU FW | 1.0.21 |
| Module | ESP32-SOLO, single core (Figure 3) |
| MCU UART | GPIO17 TX → MCU RX, GPIO16 RX ← MCU TX, **9600 8N1**, as on the [LV600S](../levoit-lv600s/README.md) |
| Config | [levoit-oasismist-450s_dev.yaml](levoit-oasismist-450s_dev.yaml) for the original module; the entities are in [common.yaml](common.yaml) |

## Features

One fan entity for power, mist level 1–9 and the presets Manual and Auto (the
unit has no sleep mode); an RGB night light; target humidity 40–80 %; warm
mist 0–3; display; auto-off; a timer; humidity, temperature, the running mist
level, tank removed, water tank empty, humidifying and target reached.

- **Auto** sends the current target with it, plus five bytes that were the
  same in every captured Auto command. In Auto the MCU picks the mist level
  itself. Selecting Auto resets warm mist to 0; warm can be set again while
  in Auto.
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
- **Cleaning reminder** ([cleaning-reminder.yaml](cleaning-reminder.yaml),
  included by the board config): with *Cleaning Reminder* on, *Cleaning Due*
  turns on a week after *Cleaning Done* was last pressed, if the tank had
  water the last time the unit ran. It runs on the ESP with Home Assistant's
  clock, so the week also counts while the ESP is off; the interval is the
  `cleaning_interval_days` substitution.
- **Status**: the MCU pushes it on a change and about once a minute. The
  component asks once at boot and after each target change, as the stock ESP
  does.

## Hardware

Unplug the mains cord before opening the unit, and reconnect it only after the
unit is reassembled.

### Figure 1 — Rating label

![Underside of the unit with the rating label; the serial number and QR code are blurred](images/01-rating-label.jpg)

### Figure 2 — Rubber foot

![A rubber foot being lifted with a small screwdriver](images/02-foot-screws.jpg)

### Figure 3 — Control board, module side

![Control board with the ESP32-SOLO module at the lower right and the RGB night-light LED at the left](images/03-board-esp32-side.jpg)

### Figure 4 — Control board, panel side

![Panel side of the control board, marked CB-LV450S V1.5, with the display, buttons and connectors](images/04-board-panel-side.jpg)

The panel side has printed test points `GND`, `EN`, `VDD` and `RXD`, `TXD`
near the lower edge; their pads are on the module side. They have not been
traced, and none carries IO0; check them by continuity before using them for
flashing.

### Figure 6 — Solder points, module side

![Module side of the control board with the GND, 5 V and 3.3 V jumpers, the regulator pins, the EN, IO0, TXD0 and RXD0 pads, the module shield and the MCU link taps labelled](images/06-module-side-points.jpg)

Measured on the unit, by continuity with the power off and by voltage with
it on, or used to read the stock firmware (Figure 7):

| Point | Signal |
|---|---|
| `JR3` | GND |
| `JR2` | 5 V |
| `JR6` | 3.3 V |
| U2 (`BR1117C`): pin nearest the module, middle pin, far pin, tab | GND, 3.3 V, 5 V (regulator input), GND |
| Module shield | GND |
| Pads below the module's `EN` pin | EN: to GND holds the original module in reset, a pulse resets it |
| Pad below-right of the module's last right-hand pin | IO0: to GND at reset to start the ROM bootloader |
| The two round pads right of the module's top-right corner, upper and lower | TXD0 (to the adapter's RX) and RXD0 (from the adapter's TX), the ESP's UART0 |
| Blue analyzer wire (channel 0) | MCU TX → ESP RX, GPIO16; idles at 3.3 V |
| Yellow analyzer wire (channel 1) | ESP TX, GPIO17 → MCU RX; idles at 3.3 V |

The U2 tab reads GND, unlike the usual 1117 pinout where the tab is the
output. The 3.3 V rail powers the original module, so an ESP that replaces it
(original held in reset with `EN` to GND) stays within what the board already
supplies. The two MCU link points are 3.3 V logic, so a replacement ESP can
connect to them directly. How much more the 5 V rail can deliver is not known. The panel
side's blue connector brings `+12V` and `GND` onto the board.

### Flashing the original module

### Figure 7 — Flash wiring

![Control board turned 180 degrees with the USB-UART adapter on the TXD0 and RXD0 pads, IO0 and EN wires on their pads and 3.3 V and GND on JR6 and JR3](images/07-flash-wiring.jpg)

The stock firmware was read with this wiring and a 3.3 V USB-UART adapter:
adapter TX to the **RXD0** pad, adapter RX to the **TXD0** pad (the module's
UART0, pins 34 and 35), GND to `JR3` or the module shield, and the adapter's
3.3 V to `JR6`, with the unit unplugged from mains. To enter the ROM
bootloader, hold the **IO0** pad to GND and pulse the **EN** pad to GND; the
boot message on UART0 then reads `boot:0x3 (DOWNLOAD_BOOT…) waiting for
download` instead of `boot:0x13 (SPI_FAST_FLASH_BOOT)`. With the adapter
powering the board, the adapter dropped off USB on some EN pulses; an
external 3.3 V or 5 V supply (`JR6` or `JR2`) avoids that before writing.
The printed test points `RXD`, `TXD` on the panel side were not used.

**Back up the stock firmware before the first flash.** On the observed unit
(ESP32-S0WD rev 1.1, 4 MB) this read the whole flash in about two minutes:

```
esptool --chip esp32 --port COMx --baud 460800 --before no-reset --after no-reset read-flash 0 ALL stock.bin
```

Read it twice and compare. Between two reads with the stock firmware booting
in between, only the `nvs` partition (0x9000–0xD000) differed; the bootloader,
partition table and both app slots were identical. Keep the files in
`stock-firmware/` here, which git ignores: they hold the Wi-Fi credentials
and the unit's cloud keys, so never commit or share them. Writing the backup
back with `write-flash 0 stock.bin` restores the stock firmware.

### Figure 5 — Capture setup

![Board mounted on the unit with logic analyzer leads on the MCU link](images/05-capture-setup.jpg)

## Not covered yet

- Writing ESPHome to the original module: the UART0 wiring was used to read
  the stock firmware (Figure 7), nothing has been written yet.
- With auto-off on, whether Auto resumes by itself once the humidity has
  dropped well below the target; see [uart/README.md](uart/README.md).
