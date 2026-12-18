[← Back](../../README.md)

# Levoit Mini - Custom PCB & ESPHome Firmware

Custom PCB, 3D-printed parts and ESPHome-based firmware. They add smart home integration to the Levoit Mini Air Purifier without damage to the original device.

This is a hardware hack. You disconnect the original PCB, and a custom PCB with a XIAO
ESP32-S3 takes its place. The [install guide](../../docs/installing.md) has the steps that are
the same for all devices. This page has the steps that are particular to
the Mini.

<img src="./photos/da_06.jpg" width="420" alt="Levoit Mini Custom Build">

## Quick Facts

| Item | Value |
|------|-------|
| Model | Levoit Mini |
| ESP Module | [Seeed XIAO ESP32-S3](https://www.seeedstudio.com/XIAO-ESP32S3-p-5627.html?sensecap_affiliate=3gGMlPv&referring_service=link), on a custom PCB |
| Display | 0.91 Inch OLED Display I2C SSD1306 |
| Fan Speeds | 3 |
| Parts | [BOM](#bom) |

## Features

* **Non-Destructive Modification** – Fully reversible. The mod bypasses the original PCB completely, but does not remove it.
* **Home Assistant Integration** – Native fan integration with multiple speed presets
  * 3 speeds: 33%, 66%, 100%
  * Manual, Sleep (25% speed) and Auto (needs a PM2.5 sensor for AQI feedback)
  * Configurable filter lifetime (1-12 months, from usage/pollution)
* **Performance Monitoring**
  * Real-time fan speed and CFM (cubic feet per minute)
  * Average CFM calculation
  * Filter replacement reminders
* **Compact & Custom** – Custom PCB with built-in components. 3D-printed enclosure parts for seamless integration.

<img src="./photos/ha_one.png" width="49%" alt="Home Assistant Dashboard - Controls">
<img src="./photos/ha_two.png" width="49%" alt="Home Assistant Dashboard - Diagnostics">

## Usage Instructions

To turn on the device and cycle through the speeds, press the button one time for at least 1/4s.

To turn on the device and cycle through the preset modes (Manual, Auto, Sleep), quickly press the button two times.

To turn off the device, press and hold the button for 2.5s or more.

You can reset the filter through the Home Assistant integration.

## 1. Build the firmware

**With [Home Assistant](../../docs/installing.md#with-home-assistant-recommended):** There is no Home Assistant template yet. Build the firmware manually.

**Manually:** Use the file in this folder. Build it with the ESPHome CLI, or paste it
into the Device Builder. [Step by step](../../docs/installing.md#manually).

| Board | ESPHome CLI / Device Builder |
|-------|------------------------------|
| Seeed XIAO ESP32-S3 on the custom PCB | `mista-levoit-mini.yaml` |

## 2. Disassembly

1. Remove the air filter.
2. Remove the 4 screws.

   <img src="./photos/da_01.jpg" width="420" alt="a">
3. Carefully lift the top with a long screwdriver or a similar tool. Push inwards and down.
4. After the first one or two are open, continue from the outside.

   <img src="./photos/da_02.jpg" width="420" alt="a">
5. Disconnect the original PCB.

   <img src="./photos/da_03.jpg" width="420" alt="a">

## 3. Build the custom PCB

### BOM

* [Seeed XIAO ESP32-S3](https://www.seeedstudio.com/XIAO-ESP32S3-p-5627.html?sensecap_affiliate=3gGMlPv&referring_service=link)
* [LCD - 0.91 Inch OLED Display I2C SSD1306](https://www.amazon.de/-/en/dp/B07BY6QN7Q)
* [Level Shifter](https://www.amazon.de/-/en/4-Channel-Converter-BiDirectional-Raspberry-Microcontroller/dp/B07RY15XMJ) - 3.3 / 5v Bidirectional
* [DC-DC Stepdown Converter]( https://www.amazon.de/-/en/dp/B08K37TS6F?ref_=ppx_hzod_title_dt_b_fed_asin_title_0_0&th=1), MP1584EN 22mm x 17mm x 4mm
* [Button](https://www.amazon.de/RUNCCI-YUN-Momentary-Tactile-12x12x7-3mm-Switches/dp/B0BF51N8CK), 12 mm x 12 mm x 7.3 mm
* Sockets and Connectors
  * JST-XH 2.5, 2pin and 4pin
  * JST-PH 2.0, 2pin and 4pin 
* Wires
* Custom PCB
* 3D Printed parts

<a href="https://www.seeedstudio.com/XIAO-ESP32S3-p-5627.html?sensecap_affiliate=3gGMlPv&referring_service=link"><img src="../../docs/images/xiao/xiao-esp32s3.jpg" width="150" alt="Seeed XIAO ESP32-S3, top"></a>

### Custom PCB

<img src="./photos/pcb.png" width="600" alt="Custom PCB">

Files: [Gerber and schematic](./PCB/), [schematic image](./photos/schematics.png).

The module symbol (U2) in the schematic is the *XIAO ESP32C3* part of EasyEDA. Fit a
**XIAO ESP32-S3**, as in the BOM. Both XIAO boards have the same footprint and
D-pin positions. `mista-levoit-mini.yaml` uses the GPIOs of the S3.
The nets for each D-pin:

| XIAO pin | Net | ESP32-S3 GPIO in the YAML |
|----------|-----|---------------------------|
| D4 | SPEED (fan speed pulses, through the level shifter) | GPIO5 |
| D5 | PWM (fan speed, through the level shifter) | GPIO6 |
| D7 | BTN | GPIO44 |
| D8 | SDA (display) | GPIO7 |
| D9 | SCK (display) | GPIO8 |

A XIAO ESP32-C3 also fits the board. But then the YAML needs the C3 GPIO
numbers for those pins. This folder has no configuration for the C3.

#### PCB Assembly 
I used poor man's SMD soldering, but pin headers also work.

1. Add some solder to the pad with holes.
2. Put the part on top.
3. Add solder to the top hole until the solder melts down. Start with two opposite corners.
4. Use a multimeter to make sure that the connections are good.

### 3D Printed Parts

Models: [`3dparts/`](./3dparts/).

**Button & LCD Assembly**

1. Connect the LCD and the button with JST-XH connectors, as the schematics show.
2. Put the button into the button holder.
3. Slide the button holder into place.
4. Attach it with hot glue or super glue.
5. Glue the LCD into its mounting bracket with hot glue. **We recommend that you power on the device during gluing.** Then you can make sure that the position is correct.

## 5. Assembly

1. Install the replacement top housing (the larger custom-printed part).
2. Connect the new PCB to the internal connectors of the device:
   <img src="./photos/da_05.jpg" width="420" alt="PCB installed in device">

3. Make the same connections as at the original connector positions:
   <img src="./photos/da_04.jpg" width="420" alt="Original connector reference">

4. Connect the LCD and button assembly to the main PCB.

5. Put the button/LCD module into the device. Make sure that the button faces the Levoit logo. A slight twisting motion helps it snap into place.

6. **Verification:** Make sure that the device responds to button presses and that the LCD displays correctly.

## Leftover Original Parts

<img src="./photos/leftovers.jpg" width="420" alt="Original components not needed">

The original ESP32 and the peripheral components from the factory PCB are no longer necessary.
