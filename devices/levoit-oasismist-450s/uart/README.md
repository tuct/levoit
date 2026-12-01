# OasisMist 450S UART captures

Captured on 2026-11-30 on one EU unit (LUH-O451S-WEU) with the stock ESP
firmware and the stock MCU firmware 1.0.21 (as the app reports it). A Saleae
Logic 8 at 2 MS/s recorded the ESP↔MCU link: D0 on the MCU's TX, D1 on the
ESP's TX, **9600 8N1**. The room humidity was 48–49 %.

| File | What |
|---|---|
| [session1.txt](session1.txt) | App commands: power, Manual mist 1–9, warm 1–3, Auto and its target, night light, auto-off, display, timer. 115 frames in 200 s |
| [session2.txt](session2.txt) | Boot from mains, app Manual and off, the four panel buttons, tank removed and refitted. 51 frames in 172 s |
| [session3.txt](session3.txt) | Empty tank fitted: panel power on twice, water shortage, the MCU switches off. 5 frames in 45 s, captured on 2026-12-01 |
| [session4.txt](session4.txt) | Tank refilled, panel power on until it mists. 6 frames in 37 s, captured on 2026-12-01 |
| [session5.txt](session5.txt) | App: Auto at an 80 % target, then targets 67, 60 and 40 % in Auto. 19 frames in 35 s, captured on 2026-12-01 |
| [session6.txt](session6.txt) | App timer 1 min until the unit switches off. 4 frames in 87 s, captured on 2026-12-01 |
| [session7.txt](session7.txt) | Auto at 46 % until the target is reached, then target 50 %. 8 frames in 254 s, captured on 2026-12-01 |
| [session8.txt](session8.txt) | In Auto: auto-off on and off, warm 2; Auto selected again after each. 42 frames in 52 s, captured on 2026-12-01 |
| [session9.txt](session9.txt) | Auto at its 46 % target: auto-off on (stopped), off (mists again), on (stopped). 14 frames in 238 s, captured on 2026-12-01 |
| [saleae/](saleae/) | The Logic 2 sessions the text files were decoded from |

Every frame in the text files passes the length and checksum checks in
[LEVOIT_UART.md](../../../LEVOIT_UART.md); each file has one section per
action.

Framing is the usual Levoit `A5` frame with `cmd[0] = 01`, as on the EU
[LV600S](../../levoit-lv600s/PROTOCOL.md). Each app command is answered by an
empty same-opcode reply (type `12`), then by an unsolicited `01 11 41` status
(type `02`) about 110 ms later. The ESP does not acknowledge those status
frames. The MCU also pushes the status unchanged about every 61 s (session7,
session9). The stock ESP never polls periodically; its only polls are a
`01 10 41` at boot and after each target change, answered with the same
status layout as type `12`.

## Status `01 11 41`, 28 bytes

Offsets count from byte 10, the first byte after the reserved byte. Offsets
1–15 are the [LV600S offsets](../../levoit-lv600s/PROTOCOL.md#status) 0–14
moved by one byte; from offset 16 the layout differs.

| Offset | Seen | Reading |
|---|---|---|
| 0 | `01` | constant |
| 1..3 | `15 00 01` | MCU version 1.0.21: patch, minor, major, as on the LV600S; matches the app |
| 4 | `00` / `01` | power |
| 5 | `00` / `01` | tank removed (1); power stays on |
| 6 | `00` / `01` | water shortage (1) with an empty tank fitted; clears when the MCU switches off |
| 7 | `64` / `00` | display |
| 8 | `01` / `00` | 1 while off, while the tank is out and with an empty tank: no mist; LV600S fog state |
| 9 | `28`, `3C`, `50` | target humidity 40 / 60 / 80 % |
| 10 | `30` → `31` | humidity 48 → 49 %; 0 in the first two reports after boot |
| 11 | `18` | temperature, 24 °C; roughly the room temperature (the unit does not display one) |
| 12 | `00` / `01` | mode: 0 Auto, 1 Manual |
| 13 | `01`..`09` | mist level setting; in Auto the MCU sets it: 1 at a 40 % target with 48 % humidity, 5 at 40 % with 30 %, 9 at 60–80 % |
| 14 | `00`..`03` | warm level; can be set in Auto, and goes to 0 whenever Auto is selected |
| 15 | `00` | constant |
| 16 | `00` / `01` | night light on |
| 17 | `01` | constant |
| 18..20 | `F7 00 D4` … | night light R, G, B; brightness scales all three |
| 21 | `00` | constant |
| 22 | `00` / `01` | auto-off stop: 1 in Auto with auto-off on once humidity reaches the target; misting stops (offset 8 = 1) and power stays on, and the app shows "Target reached". With auto-off off it stays 0 and the unit keeps misting at the target (session9; also session1, session6, session7) |
| 23 | `00` off, `01`..`09` | running mist level |
| 24..27 | `00` | constant |

## Commands seen (ESP → MCU)

Payload starts after the reserved byte.

| Command | Payload | Action |
|---|---|---|
| `01 00 A0` | `00` / `01` | power off / on |
| `01 60 A2` | `00 01 0N` | Manual, mist level N (1–9) |
| `01 12 41` | `0N 00 00 00 00` | warm level N (1–3 sent) |
| `01 80 40` | `TT 04 FE 3F 54 04` | Auto at target TT %. The other five bytes are fixed: the same in all five commands, at targets 50, 60 and 80 %, auto-off on and off, warm 0 and 2, on two days (session1, 5, 8). Selecting Auto resets warm to 0 |
| `01 E8 A2` | `00 TT` | target humidity TT % (40, 60, 67, 80 sent); in Auto it keeps Auto |
| `01 10 41` | — | status poll |
| `01 C2 40` | `on 01 R G B` | night light on/off, colour and brightness |
| `01 E5 A5` | `00` / `01` | auto-off off / on, an Auto setting in the app: with it on, Auto stops misting at the target and sets offset 22. It takes effect at once (session9); no status byte reports the setting itself |
| `01 05 A1` | `00` / `64` | display off / on |
| `01 29 A1` | `P on on off off 00` | Wi-Fi LED: pattern byte, on and off time in ms (LE16). Boot sent `00` 75/75, `00` 125/125, then `01` 125/125; `01` 0/0 is sent before Manual, before Auto and after display on |

## Boot and panel

- **Boot.** The stock ESP sends Wi-Fi LED patterns and one `01 10 41` poll,
  nothing else. The MCU kept Auto, the 80 % target, the display setting and
  the night light colour through the loss of mains.
- **Panel buttons** are handled by the MCU, which reports each press in an
  unsolicited `01 11 41`:
  - mist cycles 1 → 5 → 9 (offset 13);
  - auto toggles between Auto and Manual 1 (offset 12);
  - light cycles three colours, `CE 70 CC`, `32 FF 03`, `43 87 ED`, then off
    (offsets 16–20); off keeps the last colour;
  - warm cycles 1 → 2 → 3 → 0 (offset 14).
- **Tank.** Lifting the tank set offsets 5 and 8 to 1 and the running mist
  level stayed 9; refitting it cleared both 7.7 s later.
- **Empty tank.** Powered on from the panel with an empty tank fitted, the
  unit reported offset 6 = 1 (the panel blinks red), then switched itself off
  9.25 s later with no command from the ESP; offset 6 went back to 0 with
  power. Both attempts behaved the same.
- **Refill.** After refilling and powering on from the panel, with the tank
  seated and not touched again, offset 8 stayed 1 (no mist), offset 6 went
  to 1 after 6.85 s, and both went to 0 another 5.9 s later as the unit
  started misting. The MCU raises a short water shortage on this start by
  itself; a decoder should not treat it as a fault. Seen on one start.

## Not in these captures

- **Timer.** Setting 30 min, 60 min and cancelling it in the app sent nothing
  to the MCU. A 1-minute timer ended with the stock ESP sending a plain power
  off (`01 00 A0` `00`, session6), so the stock ESP runs the timer. Whether
  the MCU accepts the LV600S timer command `01 64 A2` is untested.
- Warm 0 sent from the app.
- The unit has no sleep mode.
