# NeoClassic 650S (LUH-N651S): ESP to MCU protocol

Read from the stock ESP firmware of a LUH-N651S-WUS ([stock-firmware.md](stock-firmware.md)). Function names are
Levoit's own, from its log texts. The frames at the end were produced by the firmware's own functions in an emulator.
There is no capture of the stock ESP. Nothing here is taken from another model.

**Seen on a unit** (MCU 1.0.05) with this component on the original module: every command below except the scenes and
the factory ones, all panel buttons, and the tank. [esphome-capture.txt](uart/esphome-capture.txt) has the raw frames in
both directions, and the times below are from it. [esphome-session.txt](uart/esphome-session.txt) is the log of the first
evening, without the MCU's bytes.

- The MCU sends a status every 5 s, and on a change. Without an ACK it sends the same frame again after 0.25 s (26.87).
- The panel steps Low, Medium, High = levels 1, 3, 5 (253.48).
- At 43 % with a 60 % target, Smart and Turbo ran at level 5, Moderate at 3, Gentle at 1 (42.02).
- With the target below the reading, Auto dropped to level 1 at once and stopped misting 15 s later (99.58).
- Sleep runs at level 1. The panel goes dark 3 s later with its setting still on. A tap wakes it, a second one goes back
  to the mode before (281.57).
- With the display setting off, switching on or a new target that starts the mist lights the panel. At 244.38 it went dark
  by itself after 3 s. A tap on the dark panel turns the setting on (250.83).
- Switched on without a tank, the MCU reported misting and stopped by itself within 0.2 s (session log).
- Lifting the tank while it misted stopped it, and putting it back started it again. Only tags 03 and 07 change: 04 and
  the error bits in 2B stay 0 (311.11).
- Tags 03 and 04 read 0 while the unit is off, whatever the tank does (session log).
- While off, the humidity reading climbed to 56 %. It fell to 33 % within 20 s of running (session log).
- Switching off takes the night light with it. Night light levels sent with 550B and on = 0 are kept. Switching the light
  off puts the level in use back to low.
- Power held: 5142 with 02 at 5 s. Then 5142 with 03 in the short hold (340.63), or 5143 with 00 at 15 s and no 03 after
  it (419.75). Without the 5141 of the stock ESP, the target was kept.

Not seen: the tank running dry while misting, and any fault.

## Link and frame

115200 baud, ESP RX GPIO18, ESP TX GPIO19, 8N1. `A5 ctl seq lenL lenH chk`, then the payload.

- ctl: `22` command, `12` ACK, `52` ACK with an error. An ACK carries the sequence number of what it answers
- chk: the whole frame, chk included, adds up to `FF`
- payload: `02`, opcode low, opcode high, result code, then tag-length-value fields, low byte first
- The stock ESP sends one command at a time. Without an ACK it repeats after 2 s, three times, then gives up
- It ACKs every message from the MCU; unknown opcodes with code `16`, a wrong first byte with `1F`

## Commands (ESP to MCU)

| Opcode | Function | Fields |
|---|---|---|
| 5000 | Power | 1 = on/off |
| 500F | Display | 1 = on/off. The Wi-Fi light command follows after "on" |
| 5018 | Wi-Fi light | 1 = 0 off, 1 on, 2 blink; 2 = on ms; 3 = off ms; 4 = count (0 = forever) |
| 5019 | Timer | 1 = seconds (32 bit). Once when set, 0 when it ends, is cancelled or replaced. The ESP counts and switches off |
| 5531 | Ask for status | none; the status is in the ACK. Sent at start-up and after a target change |
| 5532 | Mode | 1 = mode; optional 2 = level (only used by schedules) |
| 5533 | Mist level | 1 = 1 to 5. The app's level is refused in Sleep and Auto |
| 5536 | Target humidity | 1 = 20 to 90, nothing sent outside that. Refused in Manual and while off |
| 5537 | Auto preference | 1 = 3 to 7. Refused while off; the mode stays as it is |
| 550B | Night light | 1 = on/off; 5 = level in use (1 low, 2 high); 6 = low brightness; 7 = high brightness; 2 = brightness of the level in use; 3 = colour temperature, 1700 to 5500 K. Brightness 1 to 100 |
| 550D | Night light switch | 1 = on/off |
| 5560 / 5561 / 5566 | Scenes | not used here |
| 5565 | Reset cleaning reminder | 0 = 0 |
| 5104 / 5105 / 5141 | Factory test, MCU reboot | do not use |

Modes: 1 manual, 2 sleep, 4 autoPro (the app's Auto). 0 is refused as unsupported on this model.
Auto preference, names from pyvesync PR 538: 3 Smart, 5 Turbo, 6 Moderate, 7 Gentle. 4 is accepted but has no name.
A mode or level switches the unit on first. Both are refused without the tank (11606000); Manual, Sleep and the level also
without water (11605000); Manual and Sleep also with a fault code in tag 11.

The stock ESP shows *auto stop* (target reached) when the unit is on, in Sleep or Auto, the tank is in place and it does not mist.

## Who protects the unit

Every send in the stock ESP firmware was traced. Apart from ending a running scene, an empty tank, a lifted tank or an
error makes it send **nothing** to the MCU, and no message is sent on a regular interval. So the MCU stops misting by
itself and does not need the ESP. This is an inference from the ESP side: the MCU's own firmware was not read.

The stock ESP itself refuses: mode and level without water or tank; target in Manual, while off, or without water or
tank; display while off or in Sleep. It switches the unit off before a firmware update. The ESPHome version does the same.
The 15 s reset hold makes the stock ESP erase its settings and send 5141; ESPHome only logs it.

## Messages from the MCU

| Opcode | Meaning | Fields |
|---|---|---|
| 5530 | Status | below |
| 501B | Timer set by the MCU | 1 = total, 2 = remaining, seconds; total 0 = cancelled |
| 5142 | Power button held | 1 = 2 at 5 s, starts Wi-Fi setup; 3 ends it |
| 5143 | Reset hold, 15 s | 1 = 0. The stock ESP factory resets itself. No 5142 with 3 follows |
| 5144 | Factory test | |
| 5562 / 5563 | Scene update / pause | |

## Status fields

| Tag | Meaning |
|---|---|
| 01 | MCU version, 3 bytes, last one first: `05 00 01` = 1.0.05 |
| 02 | Power |
| 03 | 1 = water tank lifted |
| 04 | 1 = out of water |
| 05 | Display setting, then whether the panel shows now. All four combinations occur |
| 06 | Auto stop setting (no command for it exists). Always 1 here |
| 07 | Misting |
| 08 | Target humidity |
| 09 | Humidity |
| 0A | Temperature, whole °C, rounded down |
| 0B | Mode, 32 bit |
| 0C | Mist level it runs at, 1 to 5 |
| 11 | Other fault code, 0 = none |
| 13 | Auto preference |
| 15 | Manual level |
| 1E | Temperature, F x 10, 16 bit |
| 22 | Night light: on, kind (0 steady, 1 wake-up, 2 sleep aid, 3 rhythm), brightness of the low step (also when the high one is in use), unused, colour temperature (HIGH byte first), level, low brightness, high brightness. 6, 8 or 9 bytes |
| 29 | Cleaning reminder. The stock ESP resets it itself once the cloud has it |
| 2A | Cleaning progress, % |
| 2B | Error bits: 01 no water (11605000), 02 dry burning (11601000), 04 device fault (11014000), 08 tank lifted (11606000) |

Which of these the panel shows as E1 and E5 is not known.

## Frames from the stock code (sequence 42)

| Command | Frame |
|---|---|
| setDeviceON | `A5 22 42 07 00 9A 02 00 50 00 01 01 01` |
| setDeviceOFF | `A5 22 42 07 00 9B 02 00 50 00 01 01 00` |
| setDeviceFanLvl1 | `A5 22 42 07 00 62 02 33 55 00 01 01 01` |
| setDeviceFanLvl2 | `A5 22 42 07 00 61 02 33 55 00 01 01 02` |
| setDeviceFanLvl3 | `A5 22 42 07 00 60 02 33 55 00 01 01 03` |
| setDeviceFanLvl4 | `A5 22 42 07 00 5F 02 33 55 00 01 01 04` |
| setDeviceFanLvl5 | `A5 22 42 07 00 5E 02 33 55 00 01 01 05` |
| setFanModeManual | `A5 22 42 07 00 63 02 32 55 00 01 01 01` |
| setFanModeSleep | `A5 22 42 07 00 62 02 32 55 00 01 01 02` |
| setFanModeAuto | `A5 22 42 07 00 60 02 32 55 00 01 01 04` |
| setHumidityTarget 50 | `A5 22 42 07 00 2E 02 36 55 00 01 01 32` |
| setHumidityTarget 90 | `A5 22 42 07 00 06 02 36 55 00 01 01 5A` |
| setAutoPreference 3 | `A5 22 42 07 00 5C 02 37 55 00 01 01 03` |
| setAutoPreference 5 | `A5 22 42 07 00 5A 02 37 55 00 01 01 05` |
| setAutoPreference 6 | `A5 22 42 07 00 59 02 37 55 00 01 01 06` |
| setAutoPreference 7 | `A5 22 42 07 00 58 02 37 55 00 01 01 07` |
| setDisplayOn | `A5 22 42 07 00 8B 02 0F 50 00 01 01 01` |
| setDisplayOff | `A5 22 42 07 00 8C 02 0F 50 00 01 01 00` |
| setNightlightOff | `A5 22 42 07 00 89 02 0D 55 00 01 01 00` |
| setNightlightWhite | `A5 22 42 17 00 F8 02 0B 55 00 01 01 01 05 01 02 06 01 14 07 01 50 02 01 50 03 02 A0 0F` |
| requestHumidifierStatus | `A5 22 42 04 00 6A 02 31 55 00` |
| resetCleanReminder | `A5 22 42 07 00 32 02 65 55 00 00 01 00` |
| timer 3600 | `A5 22 42 0A 00 5E 02 19 50 00 01 04 10 0E 00 00` |
| timer 0 | `A5 22 42 0A 00 7C 02 19 50 00 01 04 00 00 00 00` |
| setWifiLedOn | `A5 22 42 12 00 6F 02 18 50 00 01 01 01 02 02 7D 00 03 02 7D 00 04 01 00` |
| setWifiLedBlinking | `A5 22 42 12 00 7E 02 18 50 00 01 01 02 02 02 F4 01 03 02 F4 01 04 01 00` |
| setWifiLedOff | `A5 22 42 12 00 D4 02 18 50 00 01 01 00 02 02 4B 00 03 02 4B 00 04 01 00` |
