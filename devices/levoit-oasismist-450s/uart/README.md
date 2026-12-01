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

The decode of the status and the commands, and what each capture showed, is
in [PROTOCOL.md](../PROTOCOL.md).
