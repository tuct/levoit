[← Back](../../README.md)

# Levoit NeoClassic 650S

Local ESPHome support for the NeoClassic 650S ultrasonic humidifier, as
`model: NEOCLASSIC650S` on the [`levoit`](../../components/levoit/README.md#neoclassic-650s-humidifier)
component. It runs on the original modules of two LUH-N651S-WUS. The
[install guide](../../docs/installing.md) has the steps that all devices share.
This page has the information that is particular to the NeoClassic 650S.

## Quick Facts

| Item | Value |
|------|-------|
| Model | LUH-N651S-WUS, FCC ID [`2AB22-LUHN651S`](https://fccid.io/2AB22-LUHN651S) |
| Tank | 6.2 L (1.64 gal) |
| Board | `NYD-450S&650S`, so the NeoClassic 450S probably has the same one ([Figure 1](#figure-1--control-board-front)) |
| Captured MCU FW | 1.0.05, with this component on the module, not with the stock ESP |
| Module | ESP32-C3-SOLO-1 on a small board of its own ([Figure 3](#figure-3--wi-fi-board)) |
| MCU UART | Module pin 27 (IO18) RX ← MCU TX, pin 28 (IO19) TX → MCU RX, **115200 8N1** |
| Component | `levoit` with `model: NEOCLASSIC650S` |

## Features

One fan entity controls power, mist level 1–5 and the presets Manual, Sleep and
Auto. The other controls are target humidity 20–90 %, the Auto preference
(Smart, Turbo, Moderate, Gentle), a night light with brightness and colour
temperature, display, timer and the reset of the cleaning reminder. The sensors
show humidity, temperature, the running mist level, tank removed, tank empty,
humidifying, target reached, fault, the cleaning progress, and the model with
the ESP and MCU versions.

- **Target humidity** works in Auto and Sleep, with the unit on.
- **No water or tank**: mode and mist level are refused, like in the app. Off
  always works. The MCU stops misting by itself when you lift the tank.
- **Tank sensors** only work while the unit is on.
- **Humidity** reads too high while the unit is off. It is right again after
  approximately 20 s of running.
- **Timer**: the component counts down and switches the unit off. A restart of
  the ESP clears it. The panel shows it.
- **Night light**: the panel button steps through low, high and off. The MCU
  stores only these two brightness values. *Night Light Low* and *High* set
  them. At the first start they take the values the MCU has; *High* is 100 %
  when that is not above *Low*. A brightness from the light entity lasts until
  the light goes off.
- **Scene**: Wake Up brightens the light gradually, Sleep Aid dims it gradually
  and Rhythm pulses it. The MCU does this by itself, and the mist goes on as it is. After *Scene Length*, or when you select Off, the state from
  before comes back. A control from Home Assistant, or a tank without water, also ends the scene.
- **Display**: refused while the unit is off and in Sleep. The fault light and
  the Wi-Fi light still come on when you lift the tank with the display off.
- **Power button**: a 15 s hold resets nothing here.

## Verification

The commands, the status fields and the limits come from the stock ESP firmware
([stock-firmware.md](stock-firmware.md)). **There is no capture of the stock ESP.**
The host tests compare the component's frames with the frames that the stock code
makes. They also replay [the frames of a real MCU](uart/esphome-capture.txt), with
this component as the ESP.

WStameris4 ran it on the original modules of two LUH-N651S-WUS (ESPHome
2026.12.2). The [logs](uart/) are from the first one, with MCU 1.0.05, on
2026-12-31, and show these items:

- Every control from Home Assistant, and every panel button.
- The three scenes, for 1 min or less. The log does not show the light;
  what it does was seen on the unit.
- The tank lifted while it misted.
- A timer that ran out.
- A restart of the ESP while it misted.
- The power button held for 5 s and for 15 s.

On the second unit, on 2027-01-01, every control from Home Assistant, the scenes,
the timer, the stop at the target humidity, a restart while it misted, an update
over Wi-Fi while it misted, and the alarm for the missing tank worked too. Its
panel buttons were not tested one by one, and its MCU version was not read.

Not tried: the tank running dry while it mists, a fault, the cleaning reminder
when it is due, and an added ESP32.

## 1. Build the firmware

**With Home Assistant (recommended):** [Levoit ESPHome](https://github.com/tuct/levoit-esphome-ha)
→ *Add device* → **NeoClassic 650S** → the original ESP32.
[Step by step](../../docs/installing.md#with-home-assistant-recommended).

**Manually:** build the files in this folder with the ESPHome CLI, or paste the
builder file into the Device Builder. [Step by step](../../docs/installing.md#manually).

| File | Use |
|------|-----|
| [`levoit-neoclassic-650s.yaml`](levoit-neoclassic-650s.yaml), [`…-builder.yaml`](levoit-neoclassic-650s-builder.yaml) | The original ESP32-C3-SOLO-1, GPIO18/19 |
| [`levoit-neoclassic-650s_dev.yaml`](levoit-neoclassic-650s_dev.yaml) | The same, built from this checkout's component |
| [`common.yaml`](common.yaml) | `levoit:` with `model: NEOCLASSIC650S` and its entities |
| `network.yaml` | Logger, API, OTA and Wi-Fi |
| `secrets-example.yaml` | Copy to `secrets.yaml` and fill in |

The `-builder` file is self-contained for the Device Builder. It pulls the
component from the `stable` channel.
[`make-builder-yaml.ps1`](../make-builder-yaml.ps1) generates it, so edit the others.

The stock firmware switches the unit off before it updates itself. To do the
same, add this to the `ota:` entry:

```yaml
    on_begin:
      - fan.turn_off: mist
```

## 2. Disassembly

> ⚠️ **Unplug the mains cord first.** The mains power supply is a board of its
> own in the base. Never connect a computer while the unit is plugged in.

1. Take off the tank and empty the water from the base.
2. Remove the 5 screws in the bottom of the base. Two of them are under rubber
   feet (blue rings). The feet come out easily and go back in afterwards.

   <img src="images/07-bottom-screws.jpg" width="420" alt="The bottom of the base with the 5 screws ringed: three in open holes in yellow, two under rubber feet in blue">

3. Remove the 2 screws that hold the front display assembly (ringed here):

   <img src="images/05-inside-base.jpg" width="420" alt="The base from below without its bottom: the control board at the top with the two screws of the display assembly ringed, and the mains supply, the fan and the mist generator in the base">

4. Remove the 2 screws that hold the display and buttons to the control board
   (ringed here; the board is in Figures 1 and 2):

   <img src="images/06-display-screws.jpg" width="420" alt="The back of the control board with the two screws that hold the display and buttons ringed">

### Figure 1 — Control board, front

<img src="images/01-control-board-front.jpg" width="420" alt="The control board: the display, four touch springs, the connectors, and the green Wi-Fi board at the bottom right; the code on the module is masked">

### Figure 2 — Control board, back

<img src="images/02-control-board-back.jpg" width="420" alt="The back of the control board with the 28-pin MCU, which has no visible marking">

### Figure 3 — Wi-Fi board

<img src="images/03-wifi-board.jpg" width="420" alt="The Wi-Fi board with the ESP32-C3-SOLO-1; the code on the module is masked">

## 3. Flash the original ESP32

### Figure 4 — Points on the Wi-Fi board

![The Wi-Fi board with its points numbered: flashing holes 1 IO0 (GPIO9), 2 RXD0, 3 TXD0, 4 GND, 5 EN, 6 and 7 3V3; pins to the main board A TX (GPIO19), B RX (GPIO18), C GND, D 3V3](images/04-wifi-board-pinout.jpg)

The same holes, connected to a USB-UART adapter:

![Back up or flash the original ESP32: a 3.3 V USB-UART adapter with its TX on hole 2 (RXD0), RX on hole 3 (TXD0), GND on hole 4 and 3V3 on hole 6; IO0 (hole 1) is held against the module shield while the adapter is connected to USB](images/wiring-flash.jpg)

1. Scrape the epoxy off the flashing holes that you use. It covers the contacts
   and insulates them.
2. Connect a 3.3 V USB-UART adapter: its TX on 2, its RX on 3, GND on 4, 3.3 V
   on 6. Do not touch the four soldered pins adjacent to the holes.
3. Hold 1 to GND while you power the board. Then release it.
4. Back up the stock firmware first, into `stock-firmware/` here, which git
   ignores. Do not commit or share it. It holds the Wi-Fi credentials and the
   cloud keys of the unit.
5. Flash, then remove all wires before you plug the unit in.

There is no reset line, so use `--before no-reset --after no-reset` with
esptool. If the adapter drops off USB, its 3.3 V output is too weak: that
happened once here. Use a separate 3.3 V supply with the grounds joined.

## 4. Add your own ESP32

> ⚠️ **Nobody has tried this on the NeoClassic 650S.** The diagrams come from the
> points in [Figure 4](#figure-4--points-on-the-wi-fi-board). The levels on the
> UART lines are not measured. Measure pin B (MCU TX) against GND first. Do not
> connect it directly if it is above 3.6 V, because this damages the ESP32.

The original module stays on the board, with EN (hole 5) connected to GND. EN is
known from the board label only. Supply the added ESP32 from hole 6 (3.3 V).

| Signal | Point | XIAO ESP32-C3 | XIAO ESP32-S3 |
|--------|-------|---------------|---------------|
| 3.3 V | Hole 6 | 3V3 | 3V3 |
| GND | Hole 4 | GND | GND |
| MCU TX | Pin B | D3 (`rx_pin: GPIO5`) | D4 (`rx_pin: GPIO5`) |
| MCU RX | Pin A | D2 (`tx_pin: GPIO4`) | D3 (`tx_pin: GPIO4`) |

![Add a Seeed XIAO ESP32-C3: hole 6 to 3V3, hole 4 to GND, pin B (MCU TX) to D3, D2 to pin A (MCU RX), and EN (hole 5) to GND](images/wiring-xiao-c3.jpg)

![Add a Seeed XIAO ESP32-S3: hole 6 to 3V3, hole 4 to GND, pin B (MCU TX) to D4, D3 to pin A (MCU RX), and EN (hole 5) to GND](images/wiring-xiao-s3.jpg)

## 5. Assembly

Reverse the disassembly: display, front assembly, bottom screws, rubber feet.
Reconnect mains only when the housing is closed.
Refer to [What to check](../../docs/installing.md#5-assembly) when the unit has power.

## Hardware & protocol notes

[Commands, status fields and the frames of the stock code](PROTOCOL.md),
[the stock firmware](stock-firmware.md), and [the captures](uart/).

## Credits

- Firmware analysis, photos, captures and the hardware run: WStameris4.
- The first look at the boards and the Wi-Fi module, before the unit was open: the
  internal photos in the [FCC filing](https://fccid.io/2AB22-LUHN651S). The photos
  on this page are of the two units.
- The names of the Auto preferences:
  [pyvesync PR 538](https://github.com/webdjoe/pyvesync/pull/538).
