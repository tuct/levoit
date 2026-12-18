# LV600S protocol notes

Observed hardware: LUH-A602S-WEUR, ESP32-SOLO-1C, MCU 1.0.56.
MCU UART: ESP TX17/RX16, 9600 baud, 8N1. UART0 for programming is separate.
The Superior 6000S uses a different model/protocol and is not an LV600S alias.

## Framing

`A5 control sequence length_lo length_hi checksum version command_lo command_hi result payload...`

Length counts all bytes after the checksum (four header bytes + payload). The
checksum is the complement of the sum of all other bytes, modulo 256. LV replies
use version 0/1 and result 0. SEND controls are 02/22, the reply control is 12.
A 250 ms inter-byte timeout and a 512-byte body bound prevent a damaged length
from holding later reports indefinitely. The component uses the shared Levoit
frame builder and checksum. This component does not assume that the
purifiers' ACK policy applies to LV600S. The prior working LV implementation
also did not send automatic report ACKs.

## Status

`0x4110` polls status. The decoder accepts 16- and 20-byte replies and
20-byte `0x4111` pushes. The assembled EU unit confirmed the push path. The raw
diagnostic shows the actual payload length, including any trailing bytes received.

| Offset | Meaning |
|---|---|
| 0..2 | MCU patch, minor, major |
| 3 | Power |
| 4 | Tank state, zero = present |
| 5 | Water shortage |
| 6 | Display setting, 0/100 |
| 7 | Fog state. Zero is one input of the derived humidifying state |
| 8 | Target RH. Manual and Sleep can report 100 when there is no adjustable 40–80% target |
| 9 | Current RH |
| 10 | Temperature |
| 11 | Mode: 0 original Auto (read only), 1 Manual, 2 Humidity Sleep, 3 Humidity |
| 12 | Mist level 1..9 (internal scale; the app groups it into three levels) |
| 13 | Warm level 0..3, retained in standby |
| 14 | Uninterpreted diagnostic byte |
| 15 | MCU fault raw value; zero = no reported fault |
| 16..19 | Preserved raw diagnostics, no asserted meaning |

Heating-enabled and humidifying are **derived command states**, not measurements
of heater temperature or physical mist. Power, water, tank and fault state gate
both. Warmth also requires a nonzero retained warm setting. The display is dark
in standby and Humidity Sleep, regardless of the retained display setting.
Status older than 15 seconds is unavailable. It cannot authorize an on/change
command.

## Commands

| Command | Payload |
|---|---|
| A000 | Power 00/01 |
| A105 | Display 00/64 |
| A2E8 | 00, target RH 40..80 |
| 4113 | Mist 1..9, 00 00 00 |
| 4112 | Warm 0..3, 00 00 00 00 |
| A260 | Warm-enable, mist-enable, level (manual) |
| 4114 | RH target, 00 00 00 (humidity mode) |
| 4082 | RH target, 00 00 00 00 00 (sleep) |
| A264 | Timer seconds LE32, 0 cancels, max 43200 |
| A265 | Read remaining time; 2/4-byte LE reply |
| A266 | Report: remaining LE32, total LE32 |
| A129 | Wi-Fi pattern, on-ms LE16, off-ms LE16, repetitions |

A bounded eight-command queue confirms setters from later status reports, not
only from ACKs. The queue retries an idempotent setter at most one time. It
never retries a timer.
The Sleep command requires mode 2 and accepts either the requested target or
the observed unconfigured value (100). Humidity mode and target writes still
require agreement with the requested target.
Explicit off cancels queued setters and remains available with missing status.
The release candidate discards pending setters when MCU status becomes stale
or reports a tank, water or fault condition. A subsequent good report does
not replay the discarded writes. The explicit off command remains pending
until confirmation or timeout. Repeated timer snapshots
do not restart the countdown. The EU MCU sometimes sent a timer report only at
start and expiry. Fresh ordinary status keeps the estimate available for the
reported duration plus a 10-second confirmation window. A zero report confirms
expiry or cancellation. A stale or resumed MCU connection requires a new timer
report. After a timer power-off, the MCU can report zero remaining with the
original total still present. Cancellation was observed as 0/0 with the
appliance still on.

## Power-button events

The component emits an event only for a physical SEND 02/22 with a successful
result and a one-byte payload. The opcode/action pair must also match exactly:
D102/2 or D102/3 (pairing), D103/4 (reset request). The component rejects ACKs,
foreign envelopes and D102/4. The callback only reports the event. The owner's
configuration policy decides if it erases NVS or opens a provisioning AP. This
component never erases flash or changes credentials by itself.

## Evidence and limits

The byte layout and commands were compared with an owner's previously working
LV600S deployment and analysis of that owner's firmware. This implementation is
written independently. It does not vendor the separate, unlicensed
wdm230/levoit-lv600s-esphome source. That source is credited as prior work.

All recordings below are from November 2026, on one assembled EU
LUH-A602S-WEUR with MCU 1.0.56. The ESP ran ESPHome, and the MCU ran the
original firmware. Directions are from the ESP's point of view.

| Capture | What it showed |
|---|---|
| 33 command events and 144 status payloads, two sessions of 2 min 55 s and 2 h 13 min | The MCU answered each power write with an empty same-opcode reply after 15–27 ms and a status push after 59–75 ms. The MCU answered a timer write after 37 ms, with `0xA266` reports at 39 ms, 2.95 s and 60.2 s. All 144 payloads (69 distinct) decode with the layout above. When the water ran out, offsets 5 and 7 went to 1 and power stayed on. Standby followed 10 s later with fault byte 0. The capture did not keep headers and checksums, so the native test replays these payloads in synthetic frames. |
| 75 s standby capture, 63 complete frames | 15 `0x4110` and 15 `0xA265` request/reply pairs, one `0xA000` off, one unsolicited `0x4111`. All frames version 1, result 0. Five status replies echoed the request sequence and ten used the next value, so the decoder does not require sequence equality. Empty `0xA265` replies carry no seconds and leave a known countdown intact. |
| Tank, wet operation and reset, 724 checksum-valid records | Tank/shortage flags 0/1 (empty tank installed), 1/0 (removed) and 0/0 (refilled); an earlier run gave 1/1 with the tank removed. Panel mist 1, 5, 9 and warmth 0–3 arrived in bytes 12 and 13. Sleep from Manual gave mode 2 with target 100 and a dark display; Sleep from Humidity at 60 % kept 60. A one-minute timer reported 60/60, then 0/60 approximately 60.3 s later when the unit switched off. Holding power in standby produced `D102/02` (pairing) and `D103/04` (reset) 10 s apart. The analysis excluded one record with an unknown opcode and nonzero result. |
| Mist and warmth writes | The MCU answered each `0x4113` and `0x4112` request with an empty same-opcode, same-sequence reply. Then, after 80–85 ms, it sent an unsolicited `0x4111` with the new value in byte 12 or 13. The reply alone leaves the command pending. |
| Wi-Fi provisioning | 71 frames recovered from RAM after a physical reset, the first complete one 404 ms after boot. The capture does not include the stock ESP firmware's own power-up handshake with the MCU. |

The [UART extracts](uart/README.md) include complete frames for:

- the status polls
- unsolicited panel reports
- timer expiry
- button events
- API-initiated power, display, mist and warmth writes.

Full sessions and private setup logs remain with the device owner.

## Observations from the assembled EU unit

| Check | Observation with the earlier local firmware |
|---|---|
| MCU version | Status bytes `38 00 01` decode to 1.0.56 |
| Tank absent | Payload bytes 4/5 were 1/1. An empty installed tank gave 0/1, and a filled tank gave 0/0 |
| Water runs out | The MCU reported water shortage and inactive fog when power was still on. The MCU entered standby approximately 10 seconds later without an ESP off command |
| Display | `0xA105` with 0/100 changed only the display during the test. Standby stayed dark with a retained value of 100. The test did not demonstrate independent button backlight control |
| Timer | A two-minute timer reported 120/120 and cancelled with 0/0. A one-minute timer reported 60/60, then 0/60 at expiry and switched the appliance off after approximately 60.5 seconds |
| Mist and warmth | The MCU confirmed mist 1–9 and warmth 0–3. The three app-scale selections map to 1, 5 and 9. The test did not measure heater output |

The earlier implementation also exercised time-based power on/off from its ESPHome
configuration. The firmware component leaves scheduling to the device config or
Home Assistant. Original Auto is a reported mode without a verified setter.

### Fault diagnostics

The EU stock ESP maps payload byte 15 to these service codes. The descriptions
name the fault category. They do not identify a failed part or measure heater
temperature.

| Raw | Display/category | Stock service code |
|---:|---|---:|
| 0 | No reported MCU fault | — |
| 1 | E1, dry-run protection | 11601000 |
| 2 | E2, PTC heater | 11602000 |
| 3 | E3, overtemperature | 11603000 |
| 4 | E4, water fault | 11604000 |
| 5 | Meaning unconfirmed for LV600S | 11014000 |
| 6 | E6, communication fault | 11607000 |

E6 and raw value 6 were observed together on the isolated bench setup. The
assembled unit reported 0 in normal operation. The component exposes other
nonzero values as raw codes. A disconnected or stale MCU reports unknown status.
