[← Back](../../README.md)

# Levoit LV-PUR 131S - Custom Firmware (ESPHome)

This model is discontinued. It is known for reliability problems (sudden shutdown syndrome). This project upgrades the original hardware with modern components and keeps the same form factor.

The original PM1003 sensor was unreliable. For better performance, spare PM5003 sensors replace it. The legacy PM1003 code stays in the files as a commented reference.

This is a hardware hack. You remove the original ESP12F (or cut its power) and connect a XIAO
ESP32-C3 to the board in its place. The [install guide](../../docs/installing.md) has the
steps that are the same for all devices. This page has the steps that are particular to
the LV-PUR 131S.

## Quick Facts

| Item | Value |
|------|-------|
| Model | LV-PUR 131S (discontinued) |
| MCU | Original ESP12F → [Seeed XIAO ESP32-C3](https://www.seeedstudio.com/Seeed-XIAO-ESP32C3-p-5431.html?sensecap_affiliate=3gGMlPv&referring_service=link) |
| Sensor | Original PM1003 → PM5003 (significantly improved air quality detection) |

### Required Parts

- Broken or working Levoit LV-PUR131S
- [Seeed XIAO ESP32-C3](https://www.seeedstudio.com/Seeed-XIAO-ESP32C3-p-5431.html?sensecap_affiliate=3gGMlPv&referring_service=link)
- PM5003 particle sensor
- Wires and some connectors

<a href="https://www.seeedstudio.com/Seeed-XIAO-ESP32C3-p-5431.html?sensecap_affiliate=3gGMlPv&referring_service=link"><img src="../../docs/images/xiao/xiao-esp32c3.jpg" width="150" alt="Seeed XIAO ESP32-C3, top"></a>

### Required Tools

- Soldering Iron

## Features

* **Home Assistant Integration** (no cloud necessary)
  * Full fan support: 3 manual speeds, plus Auto and Sleep modes
  * Filter lifetime tracking from the actual runtime and usage
  * Display on/off control and brightness
  * Reset filter button (hold for 5s until the beep, or trigger it from HA)
  * Timer support (30 minutes to 12 hours)

* **Unique Features**
  * Hidden Doom! easter egg (hold the Sleep button for 4 seconds)
  * Configurable sound feedback (buttons only, not the remote control)
  * Improved PM2.5 sensor (PM5003, in place of the original PM1003)

<img src="./images/home_assistant.png" width="49%" alt="Home Assistant Dashboard">
<img src="./images/home_assistant_2.png" width="49%" alt="Home Assistant Dashboard (continued)">

[Link to Video](https://www.youtube.com/watch?v=NGHwQ--Szvg)

<a href="https://www.youtube.com/watch?v=NGHwQ--Szvg"><img src="./images/video.png" width="420" alt="Link to Video"></a>

## Reliability Issues - "Sudden Death" Syndrome

This model had manufacturing defects. These defects caused premature failures. Resources:

* [Reddit Discussion - Manufacturing Defect](https://www.reddit.com/r/AirPurifiers/comments/1idc5nu/levoit_air_purifiers_manufacturing_defect/)
* [YouTube - Diagnosis and Repair](https://www.youtube.com/watch?v=-IfPcGs717E)
* [YouTube - Component-Level Analysis](https://www.youtube.com/watch?v=RJjbAqp-lw4)

**Root Cause:** Overvoltage transients reach the MCU/PCB. Typically, they damage the voltage regulation diode and the main microcontroller.

**Experience:** The original ESP12F in this device was fully damaged. The diode also had damage. A replacement unit from the warranty made it possible to reverse engineer the device and develop this custom ESPHome firmware.

## 1. Build the firmware

**With [Home Assistant](../../docs/installing.md#with-home-assistant-recommended):** There is no Home Assistant template yet. Build the firmware manually.

**Manually:** Use the files in this folder. Build them with the ESPHome CLI, or paste them
into the Device Builder. [Step by step](../../docs/installing.md#manually).
You need ESPHome 2026.01 or later.

| Board | ESPHome CLI / Device Builder |
|-------|------------------------------|
| Seeed XIAO ESP32-C3 | `levoit-lv131s-c3.yaml` |
| ESP32 dev board (`az-delivery-devkit-v4`) | `levoit-lv131s.yaml`. Its first line says that it needs a custom ESPHome version (500Khz for SPI). |

## 2. Disassembly

[Video - Start to 1:40](https://www.youtube.com/watch?v=RJjbAqp-lw4)

1. Remove all screws on the outside (white plastic): 3 on the bottom, 2 on the top (left and right). Use a long screwdriver for the top screws!
2. Remove the filter.
3. Remove all screws. One screw has a triangle shape!
4. Carefully open the front from the bottom.

My power supplies still work. If necessary, use a 24V DC supply (for example, a Meanwell LRS 50-24) and a 24V to 5V buck converter.
<img src="./images/power_board.jpg" width="420" alt="new sensor">

5. Disconnect the switch that checks if the back is open.
6. Disconnect the cable to the MCU.
7. Remove all screws that hold the fan base.
8. Remove the fan base from the bottom.
9. Disconnect the sensor.
10. Remove the screws of the sensor.
11. To remove the PCB (optional!?):
    1. Remove the first screw. This screw is easy to remove.
    2. I used pliers for the other 2 screws. Otherwise, I must remove the top panel. I did not find a way to do this without damage.

## 3. Modify the PCB

Possibly, you can do this without removing the PCB! I did not try it, but there seems to be enough room!
Soldering is a bit difficult. The board seems to have a protective film.
<img src="./images/board_wired.jpg" width="420" alt="pcb siwith wiresde">

1. Remove the old MCU. If you do not remove it, at least cut its power and GND.
2. Disconnect the old sensor from the case.
3. Connect the PM5003. I used power and GND from the old sensor. I added 2 wires for the UART of the PM5003. With this, you can still use the reset button!
   <img src="./images/new_sensor_1.jpg" width="32%" alt="new sensor">
   <img src="./images/new_sensor_2.jpg" width="32%" alt="new sensor">
   <img src="./images/new_sensor_3.jpg" width="32%" alt="new sensor">
   <img src="./images/new_sensor_4.jpg" width="32%" alt="new sensor">
   <img src="./images/PMS5003-PINOUT.jpg" width="32%" alt="pm5003 pinout">
4. Solder the wires for the new MCU.
   <img src="./images/board_wired2.jpg" width="420" alt="PCB with wires attached">
   Note: If you use the PM5003 sensor, the D5 resistor is not necessary.
5. Flash the firmware. Use the configuration from [section 1](#1-build-the-firmware).

The [hardware notes](./PROTOCOL.md#hardware) show which GPIO of the original ESP12F drives the display,
the buttons, the sensor, the fan and the beeper.

## 5. Assembly

1. Connect the new MCU to the PCB.
2. Attach the MCU with hot glue:
   <img src="./images/pcb_hacked_mounted.jpg" width="49%" alt="MCU mounted on PCB">
   <img src="./images/pcb_hacked_mounted_2.jpg" width="49%" alt="MCU detail view">

3. Put the cables in the correct position: the bottom cable on the right side, the sensor cables at the top.
   <img src="./images/assembly_0.jpg" width="420" alt="Cable routing">

4. Carefully put in the fan unit.
5. Make sure that the fan unit is fully at the top and that no cables are pinched.
   <img src="./images/assembly_1.jpg" width="420" alt="Fan assembly step 1">

6. Connect the MCU back to the power board.
7. Check the power connections.
   <img src="./images/assembly_2.jpg" width="420" alt="Final power connections">

8. Close the rear lid.
9. Install all fasteners.
   <img src="./images/assembly_3.jpg" width="420" alt="Lid reassembly">

**Done!** Your upgraded LV-PUR 131S is ready for use.
[What to check](../../docs/installing.md#5-assembly) after you power on the device.

## Hardware & protocol notes

[PROTOCOL.md](./PROTOCOL.md) describes the original board (ESP12F pin use, TM1628 display driver,
button serial line, PM1003, fan PWM, beeper) and the display byte map.
