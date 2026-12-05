# Vital Pet Pro UART captures

The ESP↔MCU link with the stock ESP firmware fitted, both directions, as in
[capturing-uart.md](../../../docs/capturing-uart.md), **115200 8N1** (86–87 µs
per byte in every frame), the Vital frames of
[LEVOIT_UART.md](../../../LEVOIT_UART.md). All captures: one EU unit
(LAP-P501S-WEU), MCU firmware 1.0.01 and Wi-Fi module firmware 1.0.0 as the
app shows them (the MCU's status reports 1.0.1). For each new capture note the
date, the analyzer and its channels, and what the app showed.

| File | What |
|---|---|
| [session1.txt](session1.txt) | The very first power-on from mains, then power pressed once on the panel. 29 frames in 30 s, captured on 2026-12-03; the decode is at the top of the file |
| [session2.txt](session2.txt) | Cleaning started from the app, 12 min, stopped at 665 s (tuct changed the child lock meanwhile); PM2.5 and AQI moving. 343 entries in 741 s, captured on 2026-12-03 |
| [session3.txt](session3.txt) | App: Auto to Manual, speed 1, 2, 3. 24 frames in 10 s, captured on 2026-12-03 |
| [session4.txt](session4.txt) | App: display off, on; mute on, off. 24 frames in 7 s, captured on 2026-12-03 |
| [session5.txt](session5.txt) | App: Manual to Auto, then Auto's quiet, balanced, performance. 24 frames in 15 s, captured on 2026-12-03 |
| [session6.txt](session6.txt) | App: Auto plus, walking, pet meal time, away, sleeping. Nothing reaches the MCU; two records, 8 and 6 frames, captured on 2026-12-03 |
| [session7.txt](session7.txt) | App: power off, on, then Sleep. 24 frames in 20 s, captured on 2026-12-03 |
| [session8.txt](session8.txt) | App: display off, on, the display-off timer changed twice. 30 entries in 15 s, two damaged by the analyzer, captured on 2026-12-03 |
| [session9.txt](session9.txt) | App: child lock on, auto lock (1 min) on, off, child lock off. 20 frames in 15 s, captured on 2026-12-03 |
| [session10.txt](session10.txt) | TVOC from 1 to 500 as the app showed it. 45 frames in 84 s, captured on 2026-12-03 |
| [session11.txt](session11.txt) | App: timer 30 min set and stopped, 1 min run out: the ESP keeps the timer and sends power off. 44 frames in 76 s, captured on 2026-12-03 |
| [session12.txt](session12.txt) | App: display schedule end 20:30 (display off), then 22:15 (on): the ESP runs the schedule. 30 entries in 20 s, two failing, captured on 2026-12-03 |
| [session13.txt](session13.txt) | App: display setting "indefinitely". 8 frames in 2 s, captured on 2026-12-03 |
| [session14.txt](session14.txt) | App: cleaning run to its end, 720 s countdown, no interruption. 328 entries in 721 s, one damaged by the analyzer, captured on 2026-12-04 |
| [session15.txt](session15.txt) | Panel keys: off, on, speed, Auto, self clean started on the unit. 48 frames in 55 s, captured on 2026-12-04 |
| [session16.txt](session16.txt) | App: that self clean paused. 10 frames in 5 s, captured on 2026-12-04 |
| [session17.txt](session17.txt) | App: the paused clean restarted, then paused by a speed change. 26 frames in 15 s, captured on 2026-12-04 |
| [session18.txt](session18.txt) | Panel: child lock on, off with the LOCK key. 18 frames in 20 s, captured on 2026-12-04 |
| [session19.txt](session19.txt) | Panel: display on, off. 18 frames in 15 s, captured on 2026-12-04 |
| [session20.txt](session20.txt) | Panel: filter reset; the MCU sends `02 05 55 {03 01 00}`. 12 frames in 13 s, captured on 2026-12-04 |
| [session21.txt](session21.txt) | App: self clean started again after the pause mark cleared: a fresh 720 s run. 32 frames in 46 s, captured on 2026-12-04 |
| [session22.txt](session22.txt) | App: self clean paused after about 4 min and restarted at once: it resumes, 510 s left becomes a 541 s run. 21 frames in 15 s, captured on 2026-12-04 |
| [session23.txt](session23.txt) | App: filter reset, ESP → MCU `02 05 55 {03 00}`. 16 frames in 30 s, captured on 2026-12-04 |
| [session24.txt](session24.txt) | Wi-Fi reset by a long press: MCU → ESP `02 42 51`, Wi-Fi LED slow blink, fast blink, on. 101 entries in 227 s, three damaged by the analyzer, captured on 2026-12-04 |
| [session25.txt](session25.txt) | Pairing (power held 5 s, app) on 2026-12-03, and the stock ESP's settings burst after it, with the timer command `02 19 50`. 78 entries in 104 s |
| `session1.tsv` to `session25.tsv`, `session6b.tsv` | Their Logic 2 data tables |

Every frame in the text files passes the length and checksum checks in
[LEVOIT_UART.md](../../../LEVOIT_UART.md), except the entries marked `BAD`
(sessions 2, 8 and 12): mostly frames the analyzer lost sync on, and one ESP
ACK with a checksum one off (session12). Sessions 14 and 24 have more lost by
the analyzer.

Captures to take, one action per section:

| Capture | Why |
|---|---|
| Boot from mains | The baud rate, the handshake and the first status ([session1](session1.txt)) |
| Power on, then off (app and panel) | The basic command pair ([session7](session7.txt): app; [session1](session1.txt): panel on) |
| Each fan speed (app and the `SPEED` key) | The speed values ([session3](session3.txt): app 1–3; 1–3 is all there is, tuct) |
| Auto, Sleep (app) | The mode values; the panel has no Pet or Sleep key ([session3](session3.txt): Manual = 00; [session5](session5.txt): Auto quiet 08, balanced 09, performance 0A; [session7](session7.txt): Sleep 01. No Pet mode on the MCU, only in the app, tuct) |
| Display, mute, child lock (`LOCK`), light detection if the app has it | One command each ([session4](session4.txt): display, mute) |
| The app setting behind 08:00 and 22:00 | What `02 19 55` and status tags 35–37 are ([session8](session8.txt), [session12](session12.txt), [session13](session13.txt): the display mode `35`, 01 always on, 02 scheduled; start `36`, end `37` in seconds of the day; the ESP switches the display) |
| Timer: set, cleared, one running out | Where the timer runs ([session11](session11.txt): on the ESP, power off at the end) |
| Filter reset, and the filter life the app shows | The filter fields ([session20](session20.txt): panel reset, MCU → ESP `02 05 55 {03 01 00}`; the life is on the ESP, pushed as `02 05 55 {02 01 pct}`; [session23](session23.txt): app reset, ESP → MCU `02 05 55 {03 00}`) |
| Air quality: the app's PM2.5, TVOC and AQI with a time, while they change | The sensor fields ([session10](session10.txt): TVOC is tag `34`, its level `31`) |
| Cleaning from the app, run to its end; the tray | The cleaning tags ([session2](session2.txt): interrupted at 665 s; [session14](session14.txt): run to the end; [session16](session16.txt): paused, `02 07 55 {01 01 02}`; [session17](session17.txt): resumed, paused by a speed command) |
| Child lock on and off, app and panel | Tag `0E` ([session9](session9.txt): app, the Vital command; [session18](session18.txt): the LOCK key) |
| Each panel key | Whether the MCU pushes status on a press ([session15](session15.txt): power, speed, Auto, self clean (the last press, tuct); a status frame per press, no event frame. [session18](session18.txt): LOCK; [session19](session19.txt): display; [session20](session20.txt): filter reset. The key printed `PET` on the board is Auto, tuct) |
| App: auto clean off, a daily time, by filter use, its time and % changed | Whether anything reaches the MCU; none of the 25 sessions has it, so the component runs auto clean on the ESP ([PROTOCOL.md](../PROTOCOL.md#auto-clean)) |
