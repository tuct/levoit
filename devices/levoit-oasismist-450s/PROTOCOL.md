[← Back](./README.md)

# Levoit OasisMist 450S — hardware and protocol notes

How the OasisMist 450S works inside. This text moved here from the
[README](./README.md). The README keeps what you need to install it. Everything
below was measured on, or captured from, one EU `LUH-O451S-WEU` with the stock
ESP firmware and MCU 1.0.21. The captures are in [uart/](uart/).

## Hardware

### Board points

Measured on the unit, by continuity with the power off and by voltage with it
on, or used to read the stock firmware. For the positions, refer to
[Figure 7](README.md#figure-7--solder-points-module-side) of the README.

| Point | Signal |
|---|---|
| `JR3` | GND |
| `JR2` | 5 V |
| `JR6` | 3.3 V |
| U2 (`BR1117C`): pin nearest the module, middle pin, far pin, tab | GND, 3.3 V, 5 V (regulator input), GND |
| Module shield | GND |
| Pads below the module's `EN` pin | EN: to GND holds the original module in reset. A pulse resets it |
| Pad below-right of the module's last right-hand pin | IO0: to GND at reset to start the ROM bootloader |
| The two round pads right of the module's top-right corner, upper and lower | TXD0 (to an adapter's RX) and RXD0 (from its TX), the ESP's UART0 |
| Blue analyzer wire (channel 0) | MCU TX → ESP RX, GPIO16; idles at 3.3 V |
| Yellow analyzer wire (channel 1) | ESP TX, GPIO17 → MCU RX; idles at 3.3 V |

The U2 tab reads GND, unlike the usual 1117 pinout where the tab is the
output. The 3.3 V rail powers the original module. An ESP that replaces it
stays within what the board already supplies (with the original held in reset
with `EN` to GND). How much more the 5 V rail can deliver is not known. The
panel side's blue connector brings `+12V` and `GND` onto the board. The panel
side also has printed test points `GND`, `EN`, `VDD` and `RXD`, `TXD`, with
their pads on the module side. None carries IO0, and they were not used.

### Stock firmware

ESP32-S0WD rev 1.1, 4 MB flash, ESP-IDF bootloader. The partition table, as
the bootloader prints it on UART0 at 115200 baud:

- `nvs` 0x9000
- `otadata` 0xD000
- `phy_init` 0xF000
- `ota_0` 0x10000 and `ota_1` 0x190000 (1.5 MB each)
- `usercfg` 0x310000
- `fac_data` 0x330000
- `storage` 0x340000
- `historydata` 0x360000
- `log` 0x380000.

The firmware logs its UART calls by name, one for each command below (for
example `humidifier_uart_set_auto_mode`, `…_set_auto_stop`,
`…_set_rgb_light_color`). The bytes after the target in the Auto command are
not stored in the firmware. Read as a little-endian word, the target and the
next three bytes give `0x3FFE04TT`. This is an address in the ESP32's data RAM.
So the bytes after the target are most likely uninitialised stack bytes. Not
proven by disassembly.

### Capture setup

![Board mounted on the unit with logic analyzer leads on the MCU link](images/05-capture-setup.jpg)

A Saleae Logic 8 at 2 MS/s on the ESP↔MCU link: D0 on the MCU's TX, D1 on the
ESP's TX, 9600 8N1.

## Protocol

Framing is the usual Levoit `A5` frame with `cmd[0] = 01`, as on the EU
[LV600S](../levoit-lv600s/PROTOCOL.md). The MCU answers each command with an
empty same-opcode reply (type `12`). Then, approximately 110 ms later, it sends
an unsolicited `01 11 41` status (type `02`). The ESP does not acknowledge
those status frames. The MCU also pushes the status unchanged approximately
every 61 s (session7, session9). The stock ESP never polls periodically. It
sends a `01 10 41` poll only at boot and after each target change. The MCU
answers that poll with the same status layout as type `12`.

### Status `01 11 41`, 28 bytes

Offsets count from byte 10, the first byte after the reserved byte. Offsets
1–15 are the [LV600S offsets](../levoit-lv600s/PROTOCOL.md#status) 0–14 moved
by one byte. From offset 16 the layout is different.

| Offset | Seen | Reading |
|---|---|---|
| 0 | `01` | constant |
| 1..3 | `15 00 01` | MCU version 1.0.21: patch, minor, major, as on the LV600S; matches the app |
| 4 | `00` / `01` | power |
| 5 | `00` / `01` | tank removed (1); power stays on |
| 6 | `00` / `01` | water shortage (1) with an empty tank fitted; clears when the MCU switches off |
| 7 | `64` / `00` | display |
| 8 | `01` / `00` | 1 when off, when the tank is out and with an empty tank: no mist. LV600S fog state |
| 9 | `28`, `3C`, `50` | target humidity 40 / 60 / 80 % |
| 10 | `30` → `31` | humidity 48 → 49 %; 0 in the first two reports after boot |
| 11 | `18` | temperature, 24 °C; approximately the room temperature (the unit does not display one) |
| 12 | `00` / `01` | mode: 0 Auto, 1 Manual |
| 13 | `01`..`09` | mist level setting; in Auto the MCU sets it: 1 at a 40 % target with 48 % humidity, 5 at 40 % with 30 %, 9 at 60–80 % |
| 14 | `00`..`03` | warm level. It can be set in Auto. It goes to 0 each time Auto is selected |
| 15 | `00` | constant |
| 16 | `00` / `01` | night light on |
| 17 | `01` | constant |
| 18..20 | `F7 00 D4` … | night light R, G, B; brightness scales all three |
| 21 | `00` | constant |
| 22 | `00` / `01` | auto-off stop: 1 in Auto with auto-off on, when humidity reaches the target. Then misting stops (offset 8 = 1), power stays on, and the app shows "Target reached". With auto-off off it stays 0, and the unit keeps misting at the target (session9; also session1, session6, session7) |
| 23 | `00` off, `01`..`09` | running mist level |
| 24..27 | `00` | constant |

### Commands (ESP → MCU)

Payload starts after the reserved byte.

| Command | Payload | Action |
|---|---|---|
| `01 00 A0` | `00` / `01` | power off / on |
| `01 60 A2` | `00 01 0N` | Manual, mist level N (1–9) |
| `01 12 41` | `0N 00 00 00 00` | warm level N (1–3 sent) |
| `01 80 40` | `TT 04 FE 3F 54 04` | Auto at target TT %. The other five bytes are fixed. They are the same in all five commands (session1, 5, 8). These cover targets 50, 60 and 80 %, auto-off on and off, warm 0 and 2, and two days. Selecting Auto resets warm to 0 |
| `01 E8 A2` | `00 TT` | target humidity TT % (40, 60, 67, 80 sent). In Auto it keeps Auto. The stock ESP firmware logs "manual mode cannot set target humidity!", so the app's target likely applies in Auto only |
| `01 10 41` | — | status poll |
| `01 C2 40` | `on 01 R G B` | night light on/off, colour and brightness |
| `01 E5 A5` | `00` / `01` | auto-off off / on, an Auto setting in the app. With it on, Auto stops misting at the target and sets offset 22. It takes effect immediately (session9). No status byte reports the setting itself |
| `01 05 A1` | `00` / `64` | display off / on |
| `01 29 A1` | `P on on off off 00` | Wi-Fi LED: status, on and off time in ms (LE16), count. Boot sent `00` 75/75, `00` 125/125, then `01` 125/125. The stock ESP sends `01` 0/0 before Manual, before Auto and after display on |

### Boot and panel

- **Boot.** The stock ESP sends Wi-Fi LED patterns and one `01 10 41` poll,
  nothing else. The MCU kept Auto, the 80 % target, the display setting and the
  night light colour through the loss of mains.
- **Panel buttons.** The MCU handles the panel buttons. It reports each press
  in an unsolicited `01 11 41`:
  - mist cycles 1 → 5 → 9 (offset 13);
  - auto toggles between Auto and Manual 1 (offset 12);
  - light cycles three colours, `CE 70 CC`, `32 FF 03`, `43 87 ED`, then off
    (offsets 16–20); off keeps the last colour;
  - warm cycles 1 → 2 → 3 → 0 (offset 14).
- **Tank.** Lifting the tank set offsets 5 and 8 to 1, and the running mist
  level stayed 9. Refitting it cleared both 7.7 s later.
- **Empty tank.** With an empty tank fitted, a power-on from the panel gave
  offset 6 = 1 (the panel blinks red). The unit then switched itself off
  9.25 s later, with no command from the ESP. Offset 6 went back to 0 with
  power. Both attempts behaved the same.
- **Refill.** After the refill, the tank stayed seated and was not touched
  again. After a power-on from the panel, offset 8 stayed 1 (no mist). Offset
  6 went to 1 after 6.85 s. Both went to 0 another 5.9 s later, when the unit
  started misting. The MCU raises a short water shortage on this start by
  itself. A decoder should not treat it as a fault. Seen on one start.
- **Timer.** Setting 30 min, 60 min and cancelling it in the app sent nothing
  to the MCU. A 1-minute timer ended with the stock ESP sending a plain power
  off (`01 00 A0` `00`, session6), so the stock ESP runs the timer.

### Not captured

- If the MCU accepts the LV600S timer command `01 64 A2`.
- Warm 0 sent from the app.
- With auto-off on, if Auto resumes by itself after the humidity has dropped
  well below the target.
- The unit has no sleep mode.
