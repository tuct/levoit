# NeoClassic 650S UART captures

One LUH-N651S-WUS, MCU firmware 1.0.05, on 2026-12-31. The room was at 36 to
48 % humidity.

**There is no capture of the stock ESP firmware.** In both files, the ESP is the
unit's own ESP32-C3-SOLO-1 with this component. The component's log recorded the
frames, not a logic analyzer. Thus these files show what the MCU sends and how
it answers. They do not show what the stock ESP sends: that comes from
[its firmware](../stock-firmware.md).

| File | What |
|---|---|
| [esphome-capture.txt](esphome-capture.txt) | The raw frames in both directions, one section for each action: every control from Home Assistant, the panel buttons, the tank lifted while misting, and the power button held for 5 s and for 15 s. 320 frames in 453 s, from a `VERBOSE` log |
| [esphome-session.txt](esphome-session.txt) | The `DEBUG` log of the first evening, with the scenes at the end: the frames that the component sent, and the entity states. The MCU's own bytes are not in it. *Misting* and *Mist Output* in it are now *Humidifying* and *Mist Level* |

Every frame in `esphome-capture.txt` passes the length and checksum checks. The
host test `test_neoclassic650s_capture` replays it. The log does not show the
ESP's ACKs to the MCU, repeats, and the two timer commands.

Captures to take:

| Capture | Why |
|---|---|
| The stock ESP, both directions: boot, and each control in the app | Compares the decode from the firmware with real traffic |
| The tank running dry while it mists | Tags 04 and 2B |
| A fault | Tags 11 and 2B, and the E1 / E5 on the panel |
