# Classic 300S UART captures

The ESP↔MCU link with the stock ESP firmware fitted, both directions,
**9600 8N1**, as in [capturing-uart.md](../../../docs/capturing-uart.md). All captures: one EU unit, MCU firmware 1.0.25 and Wi-Fi module firmware 3.0.0 as the app reports them.
For each new capture note the date, the unit's model number, the MCU firmware
version from the app, the analyzer and its channels, and the room humidity.

| File | What |
|---|---|
| [session1.txt](session1.txt) | The very first start-up: Wi-Fi LED, the ESP's status query and the MCU's first status frames. 10 frames in 1.4 s, captured on 2026-12-02 |
| [session1.tsv](session1.tsv) | The Logic 2 data table session1.txt was decoded from |
| [session2.txt](session2.txt) | Start-up, power held 5 s to pair, VeSync sign-up and Wi-Fi in the app. 21 frames in 47 s, captured on 2026-12-02 |
| [session3.txt](session3.txt) | Empty tank: app power on, the MCU switches off; power on again, water added, the MCU switches off; panel power on, misting. 11 frames in 83 s, captured on 2026-12-02 |
| [session4.txt](session4.txt) | App Manual, mist 1 to 9. 27 frames in 11 s, captured on 2026-12-02 |
| [session5.txt](session5.txt) | App Manual to Auto at a 45 % target (mist stops), target 66 % (mist starts), auto-off off and on. 26 frames in 62 s, captured on 2026-12-02 |
| [session6.txt](session6.txt) | App display off, on, off. 14 frames in 5 s, captured on 2026-12-02 |
| [session7.txt](session7.txt) | App Auto to Sleep at 66 %, target 50 % (mist stops), auto-off off (mists at level 1) and on (stops). 22 frames in 56 s, captured on 2026-12-02 |
| [session8.txt](session8.txt) | App night light 50 %, 100 %, off, then power off. 12 frames in 8 s, captured on 2026-12-02 |
| [session9.txt](session9.txt) | App timer: set, cleared, set again; the ESP only switches the timer indicator. 24 frames in 78 s, captured on 2026-12-02 |
| [session10.txt](session10.txt) | Warming the room to move byte 21 (tried): it stays at 24. 4 frames in 21 s, captured on 2026-12-02 |
| [session11.txt](session11.txt) | Tank taken out while misting in Manual 5, then put back. 2 frames in 4 s, captured on 2026-12-02 |
| [session12.txt](session12.txt) | App timer 1 min while misting: indicator on, 60 s later power off and indicator off. 8 frames in 60 s, captured on 2026-12-02 |
| [session13.txt](session13.txt) | Panel buttons: night light, mode, mist level, power. 16 status frames in 25 s, nothing from the ESP, captured on 2026-12-02 |
| [session14.txt](session14.txt) | Power held 15 s (reset): the 5 s and 15 s events, the ESP restores the MCU's defaults and restarts. 24 frames in 25 s, captured on 2026-12-02 |
| `session2.tsv` to `session14.tsv` | Their Logic 2 data tables |

Every frame in the text files passes the length and checksum checks in
[LEVOIT_UART.md](../../../LEVOIT_UART.md).

Captures to take, one action per section:

| Capture | Why |
|---|---|
| Boot from mains | The handshake and the first status ([session1](session1.txt)) |
| Power on, then off (app and panel) | The basic command pair |
| Each mist level, each mode (app) | The level and mode values ([session4](session4.txt): Manual 1–9; [session5](session5.txt): Auto; [session7](session7.txt): Sleep) |
| Target humidity changes, in Auto | The target command and where Auto keeps it ([session5](session5.txt)) |
| Night light, display, auto-off, timer (app) | One command each (auto-off: [session5](session5.txt); display: [session6](session6.txt); night light: [session8](session8.txt); timer: [session9](session9.txt), one running out: [session12](session12.txt)) |
| Each panel button | Whether the MCU pushes status on a press ([session13](session13.txt): a status frame per press, no event frame) |
| Tank removed and refitted; empty tank; refill | The tank and water flags ([session3](session3.txt): the empty tank and the refill; [session11](session11.txt): the tank removed while misting) |
| A few idle minutes | Whether status is pushed or polled, and how often |

The Logic 2 sessions themselves were not saved; the `.tsv` files are the source.
