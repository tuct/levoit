# Superior 6000S UART captures

Captured by jasongill on 2026-11-27: stock ESP32-C3 module, MCU **1.0.9**,
RX GPIO18 / TX GPIO19, 115200 8N1. Firmware: ESPHome **2026.10.2**,
customized component based on `72c0201`, with the control fixes ported in
#176. The rebased PR firmware was not flashed for this capture.

ESPHome UART debugging recorded both directions over the native API:
`direction: BOTH`, `dummy_receiver: false`, `after.bytes: 64`,
`after.timeout: 20ms`; logger DEBUG, 1024-byte transmit buffer, serial logging
disabled. UART chunks were joined into complete frames without changing bytes.
Times are UTC receipt times of the first chunk, not wire timings. Repeated
frames and acknowledgements are retained. Every included frame passes the
length and checksum checks in [LEVOIT_UART.md](../../../LEVOIT_UART.md).
The ESP's 10-byte ACKs use byte 4 = FF; it is not a length high byte here.

The humidity automation was paused; commands came from Home Assistant.
No panel, cover or refill tests were performed. States below are MCU reports,
not independent physical observations.

| File | Actions and reported result |
|---|---|
| [power.txt](power.txt) | Off, on at Manual 1, off; tag 00 stays 1, tag 02 changes 0/1/0, tag 07 (humidifying) follows |
| [mode_speed.txt](mode_speed.txt) | Manual 5 → Auto → Manual 1; TX `02 32 55` precedes `02 33 55`; status tags 0B/0C finish at 1/1 |
| [drying.txt](drying.txt) | Enable auto-dry, request off: tag 02 stays 1, tag 07 becomes 0, tag 14 byte 3 becomes 1; disable auto-dry and request off: power 0, dry flag 2 |

The mode capture demonstrates the corrected ordering; it does not reproduce
the old speed-before-mode failure. Tag 14 is a five-byte composite value;
its complete bytes must remain available to the decoder.

## Dry controls follow-up

[dry_controls.txt](dry_controls.txt) uses LEH-S602S-WUS / MCU **1.0.9**,
ESPHome 2026.10.2, PR `762aac8` (section 01), then the review fixes (03–07).
Same UART pins and framing; DEBUG logger, default 150-byte chunk limit,
10 ms timeout. Commands came from HA with both auto-dry switches off.

`02 46 55 / 02 01 02` starts High drying from Manual: tag 07 becomes 0,
tag 14 reports `07 07 00 01 02` (1,799 s, active, High). Low similarly
reports `1F 1C 00 01 01` (7,199 s). Changing the level during drying sends
the same command and restarts that level's countdown. An inactive Low
selection survives an MCU High report (03), then starts Low drying (04).
These are MCU reports, not physical observations or stock-app traffic.

Models affected by #176: `SUPERIOR6000S`; hardware evidence is limited to
LEH-S602S-WUS / MCU 1.0.9. The tag 00 fallback has synthetic tests only;
no other MCU version, full drying cycle, or Humidity-mode transition was tested.

## Status acknowledgements

[status_acks.txt](status_acks.txt) compares the old ACK with the protocol-byte
fix on LEH-S602S-WUS / MCU 1.0.9. Capture settings match the Dry follow-up.
The old exchange repeats status sequence 6C and gets `52 ... 35` replies.
Changing only ACK protocol `01` to `02` gives 15 status pushes with
15 distinct sequences, each received once, and no type-52 replies in the
recorded window. Power on/off, High Dry countdown and return to Manual/off
were checked through MCU reports. No sequence-counter or reserved-byte
change was needed: ACKs still use the ESP counter and byte 4 = FF.

## MCU 1.0.5 protocol sheet

[protocol_sheet_1.0.5.txt](protocol_sheet_1.0.5.txt) is Jyers' spreadsheet
from [#10](https://github.com/tuct/levoit/issues/10#issuecomment-4043424907)
([xlsx](https://github.com/user-attachments/files/25954385/Levoit.6000s.UART.Protocol.1.xlsx)),
March 2026: a second ESP32 in the unit listened to the stock ESP32-C3 and the
MCU, which reports **1.0.5** in tag 01. Commands came from the stock VeSync
app and the panel, so this is the only stock-firmware traffic in this folder.
Each line names the sheet cell it came from; the bytes are unchanged, and all
108 frames pass the length and checksum checks. The sheet has no times, and
its rows are not one session.

| Sections | What to check |
|---|---|
| c00–c27 | Every app command with the MCU's ACK. Auto sends `02 32 55 / 01 01 04`, then `02 37 55 / 01 01 <1 Home, 2 Away>`; Humidity sends mode 3, then `02 37 55 / 02 01 <1 Smart, 2 Fan>`. Timer is `02 19 50 / 01 04 <seconds LE32>`, 0 stops it |
| c28–c30 | Panel timer: the MCU sends `02 1B 50` with tag 01 (total) and tag 02 (remaining), seconds LE32. The stock ESP ACKs with the MCU's sequence and byte 4 = 00 |
| s00–s02 | Manual 1, 5, 9: tags 0C (running) and 15 (manual setting) follow |
| s03–s08 | Tag 1E is tenths of a degree (`B2 00` = 17.8 °C); 09 humidity, 08 target |
| s10–s12 | Auto: tag 13 is 2 for Away (target 55) and 1 for Home (target 60). In s12 the running speed and tag 07 drop to 0 |
| s13–s15 | Sleep (mode 2); filter tag 17 goes 99 → 100. Tag 05 `01 00`: display setting on, screen dark |
| s16–s22 | Drying: tag 14 = seconds LE16, byte 2, active (1) / inactive (2), level (1 Low, 2 High); High starts at about 1,800 s and Low at 7,199 s |
| s24–s26 | Display off (tag 05 `00 00`), lock on (tag 18) |
| s27–s31 | Humidity mode: tag 21 Smart (1) / Fan (2) |
| s32 | After a full cycle tag 14 reads `20 1C 00 02 02`: 7,200 s, inactive, High |
| s33–s35 | Off (tag 02 = 0, tag 00 stays 1), tank empty (04), cover lifted (03) |
| s36–s37 | Timer running: no status tag changes with it |

Compared with MCU 1.0.9 above: the status length is `5A` instead of `5D` (no
tag 2C). Tag 14 byte 2 is 0 in every 1.0.5 frame, and no status follows the
auto-dry commands c17–c20. Tags 06, 11, 16, 1F, 20 and 27 never change here.
s15 repeats s14 byte for byte, as in the sheet.

## MCU 2.0.11 capture (LEH-S601S-WCA)

[capture_2.0.11.txt](capture_2.0.11.txt) was captured on 2026-12-16 on an
LEH-S601S-WCA with stock ESP32-C3-SOLO-1 (rev 0.4), MCU **2.0.11**, RX GPIO18 /
TX GPIO19, 115200 8N1, running ESPHome 2026.11.3 with Home Assistant commands
(not stock-app traffic). All 69 frames pass the length and checksum checks in
[LEVOIT_UART.md](../../../LEVOIT_UART.md); timestamps are UTC log-receipt times.

| Sections | What to check |
|---|---|
| 01–02 | Tag `1F` tracks *Auto Dry (Water Empty)*: `02 46 55 / 03 01 00` flips tag `1F` `01 → 00`, and `02 46 55 / 03 01 01` flips it `00 → 01` |
| 03 | Humidity mode (`0B` = 3): `02 36 55` target updates (`50 → 51 → 52 → 35`) read back in tag `08` |
| 04 | Humidity subtype (`02 37 55 / 02 01 <1|2>`): tag `21` follows Smart (1) / Fan (2); in Smart mode above the 35 % target, running speed (`0C`) drops `5 → 1 → 0` and tag `07` becomes `0`, while Fan mode raises `0C` back to `5` |

Compared with MCU 1.0.9 (`5D`), the MCU 2.0.11 status payload length is `6F`
(107 bytes), adding tags `19` (3 bytes), `1B` (1 byte), `1C` (3 bytes), and
`1D` (3 bytes) between `18` and `1E`. Existing tags decode identically.
