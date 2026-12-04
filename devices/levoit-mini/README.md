[← Back](../../README.md)

# Levoit Mini - Custom PCB & ESPHome Firmware

Custom PCB, 3D-printed parts, and ESPHome-based firmware to add smart home integration to the Levoit Mini Air Purifier without destroying the original device.

A hardware hack: the original PCB is unplugged and a custom PCB with a XIAO
ESP32-S3 takes its place. The steps shared by all devices are in the
[install guide](../../docs/installing.md); this page has what is particular to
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

* **Non-Destructive Modification** – Fully reversible; original PCB is completely bypassed, not removed
* **Home Assistant Integration** – Native fan integration with multiple speed presets
  * 3 speeds: 33%, 66%, 100%
  * Manual, Sleep (25% speed), and Auto (requires PM2.5 sensor for AQI feedback)
  * Configurable filter lifetime (1-12 months based on usage/pollution)
* **Performance Monitoring**
  * Real-time fan speed and CFM (cubic feet per minute)
  * Average CFM calculation
  * Filter replacement reminders
* **Compact & Custom** – Custom PCB with built-in components; 3D-printed enclosure parts for seamless integration

<img src="./photos/ha_one.png" width="49%" alt="Home Assistant Dashboard - Controls">
<img src="./photos/ha_two.png" width="49%" alt="Home Assistant Dashboard - Diagnostics">

## Usage Instructions

Click Button One time, for at least 1/4s to turn on and cycle speeds.

Double click Button quickly, to turn on and cycle preset modes (Manual, Auto, Sleep).

Long Press Button, 2.5s+ to turn off the device.

Filter can be resetted via HomeAssistant integration

## 1. Build the firmware

**With [Home Assistant](../../docs/installing.md#with-home-assistant-recommended):** No Home Assistant template yet: build it manually.

**Manually:** the file in this folder, built with the ESPHome CLI or pasted
into the Device Builder. [Step by step](../../docs/installing.md#manually).

| Board | ESPHome CLI / Device Builder |
|-------|------------------------------|
| Seeed XIAO ESP32-S3 on the custom PCB | `mista-levoit-mini.yaml` |

## 2. Disassembly

* Remove the Air Filter
* Remove the 4 Screws 

  <img src="./photos/da_01.jpg" width="420" alt="a">
* User a long Screwdriver or similar item to carfully lift the top, by pushing inwards and down, after the first one or two are open, continue from the outside 

  <img src="./photos/da_02.jpg" width="420" alt="a">
* Unplug the original PCB 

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

The schematic's module symbol (U2) is EasyEDA's *XIAO ESP32C3* part. Fit a
**XIAO ESP32-S3**, as in the BOM: both XIAO boards have the same footprint and
D-pin positions, and `mista-levoit-mini.yaml` is written for the S3's GPIOs.
The nets by D-pin:

| XIAO pin | Net | ESP32-S3 GPIO in the YAML |
|----------|-----|---------------------------|
| D4 | SPEED (fan speed pulses, via the level shifter) | GPIO5 |
| D5 | PWM (fan speed, via the level shifter) | GPIO6 |
| D7 | BTN | GPIO44 |
| D8 | SDA (display) | GPIO7 |
| D9 | SCK (display) | GPIO8 |

A XIAO ESP32-C3 fits the board too, but the YAML would need the C3's GPIO
numbers for those pins; this folder has no config for it.

#### PCB Assembly 
I used poor man's smd soldering, but using pin header will also work - 
Add some solder to the bad with holes and then place the part on top and add solder to the top hole until it melts down, start with two opposite corners. Ensure connection is fine with Multimeter.

### 3D Printed Parts

Models: [`3dparts/`](./3dparts/).

**Button & LCD Assembly**

* Wire the LCD and button together using JST-XH connectors as shown in schematics
* Insert the button into the button holder and slide into place; secure with hot glue or super glue
* Glue the LCD into its mounting bracket using hot glue—**recommend powering on during gluing** to verify correct positioning

## 5. Assembly

* Insert the replacement top housing (larger custom-printed part) and connect the new PCB to the device's internal connectors:
  <img src="./photos/da_05.jpg" width="420" alt="PCB installed in device">

* Cross-reference the original connector positions and replicate the same connections:
  <img src="./photos/da_04.jpg" width="420" alt="Original connector reference">

* Connect the LCD and button assembly to the main PCB

* Position the button/LCD module into the device: the button should face the Levoit logo; slight twisting motion helps snap it into place

* **Verification:** Device should respond to button presses and LCD should display correctly

## Leftover Original Parts

<img src="./photos/leftovers.jpg" width="420" alt="Original components not needed">

The original ESP32 and peripheral components from the factory PCB are no longer needed.
