[← Back](../../README.md)

# Levoit LV-PUR131 - Custom Firmware (ESPHome)

The LV-PUR131 model is very similar to the [LV-PUR131S](../levoit-lv131s/README.md) (later called the S board / model).
The difference is that the LV-PUR131 does not have the wireless capabilities.
They look identical and have mostly the same components.

This is a hardware hack. You desolder the old UC, and an ESP32 takes its place.
Why does this work? We replace the old UC with one that can do wireless. Also,
Levoit used the same components in this model and in the wireless model. The
[install guide](../../docs/installing.md) has the steps that are the same for all devices.
This page has the steps that are particular to the LV-PUR131.

<img src="./images/whole.jpg" width="420" alt="Whole mod">

## Quick Facts

| Item | Value |
|------|-------|
| Model | LV-PUR131 (no Wi-Fi) |
| MCU | Original On-Bright OB39R08A3U20SP -> ESP32-C3 Super Mini |
| Sensor | Original PM1003 -> PM5003 |

### Required Parts
- Broken or working Levoit LV-PUR131
- Any cheap ESP32 board. A Chinese C3 Super Mini works fine.
- Wires
- 1x 10k ohm resistor
- 1x 4.7k ohm resistor
- PMS5003
- DHT22 (and the parts necessary to make it work, if your module does not have them on board)

### Required Tools
- A tool to cut a trace
- Soldering iron

## Features
- Wi-Fi on a machine that was never supposed to have it.
- A temperature sensor.
- All the features of the S model.

## 1. Build the firmware

**With [Home Assistant](../../docs/installing.md#with-home-assistant-recommended):** There is no Home Assistant template yet. Build the firmware manually.

**Manually:** Use the file in this folder. Build it with the ESPHome CLI, or paste it
into the Device Builder. [Step by step](../../docs/installing.md#manually).

| Board | ESPHome CLI / Device Builder |
|-------|------------------------------|
| ESP32-C3 Super Mini | `levoit-lv131-c3.yaml` |

## 2. Disassembly

Same as the S model: [LV-PUR131S disassembly](../levoit-lv131s/README.md#2-disassembly).

## 3. Modify the PCB

We must make the board behave like the S model, so that the S mod also works here. To do this, we add a voltage divider, cut a trace and desolder the old UC.

This is what the board looks like:
<img src="./images/board.gif" width="420" alt="Board">

This is what the mod schematics look like. They show only the parts that are important for the mod. I did not copy the whole board. The mod parts are in red:
<img src="./images/schematics.png" width="600" alt="Schematics">

This is what example solder points look like:
<img src="./images/solder_points.jpg" width="420" alt="Solder points">

This is what the finished board looks like (sorry for the flux, I had no more IPA):
<img src="./images/mod.png" width="600" alt="Mod">

#### Important?
- A type of glue holds the original UC in place. Possibly, you must apply a small force to move it.
- The PMS5003 position is the same as on the S model. But this position does not seem to be the best. I think that my module has airflow problems.
- I glued the DHT22 to the outside wall of the space between the air quality sensor and the fan. The temperature readings seem correct. The difference to a sensor on a wall in my home is only approximately 0.2C. For this type of sensor, this is more than sufficient. The humidity readings are far from correct. Because of this, I will consider a more precise sensor and try different positions.

### How, why, etc.
The original board works on 5V only. Our ESP32 runs on 3.3V. 5V on its GPIO damages the ESP32. Where 5V can go into our new controller, we must convert it to approximately 3.3V. This is why the voltage divider is necessary. This is also why we cut the trace that pulls up the TM1628 lines to 5V. In its place, we add a 3.3V pullup.

## 5. Assembly

Reverse the disassembly, as on the [LV-PUR131S](../levoit-lv131s/README.md#5-assembly).
For the positions of the PMS5003 and the DHT22, refer to [Important?](#important).
[What to check](../../docs/installing.md#5-assembly) after you power on the device.

## Interesting findings
The main differences between the models are the microcontroller and the voltage it uses. The S board uses an ESP32 and runs on 3.3V. This model uses a microcontroller that works fully on 5V. But the display is the same on both boards. Because of this, this mod can use the Wi-Fi icon. I think that the machine usually does not use this icon at all, but I am not sure. The routing between the boards is also a little different, but not by much.
