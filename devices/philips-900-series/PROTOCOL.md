[← Back](./README.md)

# Philips Series 900 Air Purifier — hardware and protocol notes

## Reverse-engineering log

The running plan, approximately in order. `tbc`: this list grows with each new
finding.

**1. Obtain a device.** ✅ Done.

**2. Work out how to open it.** ✅ Done. Twist the top to the left, the same as
the 600 series. Refer to [Disassembly](./README.md#2-disassembly).

**3. Identify the MCU, pull its datasheet.** ⬜ Open.
The large unmarked QFP in the centre of the board is the main MCU. The part
number gives its pinout. The pinout narrows down *which* pins carry the UART, so
we do not have to guess from the module side alone.
- Read the top marking (angled light / a phone macro shot helps).
- With the datasheet, map the peripheral pins to the traces that go to the
  MXCHIP module.

**4. Sniff traffic on those pins.** ✅ Done. Refer to
[Protocol](#protocol--decoded-from-the-captures) and [`captures/`](./captures).
- We captured both directions with a logic analyzer at **115200 8N1**
  (measured: 86.4–86.6 µs per byte = 10 bit-times at 115200).
- The frames use **exactly the same `FE FF` framing** the
  [`philips`](../../components/philips) component already speaks, with the same
  CRC-16/CCITT-FALSE and the same command IDs. All 1026 frames across
  `cap2`/`cap3` verify against the existing `crc16_()` with zero mismatches.
- Still open: visually trace what *other* pins are in use. There may be more
  than a plain two-wire UART between MCU and module (reset, boot-mode, an
  enable line).

**5. Is the air-quality sensor wired to the MCU or to the MXCHIP?** ✅ Answered:
**the MCU owns the readings.** It reports PM2.5 (group `0x03` DP `0x21`) and
the allergen index (DP `0x20`) in its own status frames. In auto mode, it ramps
the fan from them with no involvement from the module. Nothing in the captures
ever *writes* those datapoints. Thus, a replacement module does *not* have to
pick up the sensor as well. (We have not followed the PCB trace by eye. But the
data path is settled, and that is what matters for the port.)

**Still to schedule:**
- Find how to **park the original module**. The 600 series pulls the original
  ESP32's `EN` low. Identify the equivalent pin on the EMC6069.
- Read the chip marking under the module can (or from the
  [FCC internal photos](https://fccid.io/P53-EMC6069)). This settles the
  reflash-vs-replace question for good.
- ~~Add `AC0950` / `AC0951` to the `philips` component~~ ✅ done. Refer to
  [Component support](./README.md#component-support).
- **Run it against real hardware.** We have not tested anything below the
  protocol work on a device yet.
- Find where the **ambient-light sensor** shows in the data, if it shows at
  all. Take a capture and change only the light that falls on the unit.
- Confirm if the **AC0950** (no PM sensor) uses the same datapoint map as
  the AC0951 captured here. Everything below is from an AC0951.

## What the teardown answered

The CoAP guide's [open question](../../docs/philips-coap.md#-open-question--can-the-mxchip-models-run-esphome-after-all)
asked *"which MXCHIP part is in there"*. For the 900 series, we now have the
answer:

**MXCHIP `EMC6069-P`**, marked `EMC6069-HF` on the daughterboard silkscreen,
FCC ID `P53-EMC6069`, certified 2023-12-20 as a 2.4 GHz Wi-Fi/BLE combo module.

What that means for the reflash idea:

- It is **not** an EMW3080 / MX1290. Thus, the known-good
  RTL8710BN → [LibreTiny](https://docs.libretiny.eu/) → ESPHome path does
  **not** automatically apply here.
- MXCHIP does not publish the EMC6069's silicon. The FCC filing keeps the
  block diagram and schematics confidential. Only the user manual, test
  reports and internal photos are public. To know if it is a LibreTiny target, read
  the die/chip marking off the module itself (or from the filing's internal
  photos).
- Thus, for now the working assumption is the 600-series one: **add an ESP32
  and park the original module**, and do not reflash it.

## Board observations

From the control-PCB photos (refer to [`images/`](./images)). All are of an
AC0951.

### Component side

![AC0951 control PCB, component side](./images/ac0951_pcb.jpg)

![MXCHIP EMC6069-P module close-up](./images/mxchip_emc6069.jpg)

![Power section and the resistor cluster at the module pads](./images/ac0951_pcb_detail.jpg)

- The MXCHIP module sits on the right-hand side of the board. It has
  castellated pads along its top and bottom edges. Series resistors
  (`R168`–`R171`, `R20`, `R21`, `R24`, `R81`) sit in a cluster directly at
  those pads. That is the usual place to find the UART lines, and a convenient
  place to probe them.
- A large QFP in the centre of the board is the main MCU. **Its top marking is
  not legible in any photo taken so far.** It reads as blank under flat light.
  Thus, step 3 of the log still needs an angled or macro shot.
- A piezo buzzer is at the top centre. Several JST fan/motor connectors are
  along the left edge.
- A small connector near the bottom-right has the silkscreen **PM2.5**. The
  AC0951's particulate sensor plugs in there. The captures confirm that the MCU
  owns those readings (refer to step 5 above).

### Display side

![User-facing side: LED matrix and the three button springs](./images/ac0951_pcb_display_side.jpg)

- The user-facing side of the same board carries the LED matrix (DP `0x04`
  dims it). It also has separate status LEDs and an RGB strip.
- **Three button springs** match the three physical controls that the captures
  exercise: power, speed and display. Refer to
  [Physical buttons vs. the app](#physical-buttons-vs-the-app).
- Board markings `TL-2780-C-V1.0` (main) and `TLC2700-C-V1.0` (LED module).
- We have not identified an ambient-light sensor here by eye. This is
  consistent with the wire: nothing light-related appears on it.

## Protocol — decoded from the captures

**The 900 series speaks the same protocol as the AC0650/AC0651.** Framing, CRC,
command IDs, the status-report layout and most of the datapoint numbering are
identical. Thus, the [600-series protocol
notes](../philips-600-series/PROTOCOL.md#protocol-mcu--wi-fi-module-uart) apply here
almost verbatim. This section documents only the deltas.

```
FE FF | cmd(LE16) | len(1) | data[len] | crc(BE16, CRC-16/CCITT-FALSE over data)
115200 8N1
```

Every one of the 1026 frames in [`cap2.txt`](./captures/cap2.txt) and
[`cap3`](./captures/cap3) validates against the existing
[`crc16_()`](../../components/philips/philips.cpp), with no mismatches. Command
IDs are unchanged: `0x0001` HS1, `0x0002` HS2, `0x0003` SET, `0x0004` QUERY,
`0x0007` STATUS.

> **Reading the capture files:** the two logic-analyzer channels are *not* in
> the same order in every file. In [`cap1.txt`](./captures/cap1.txt) the
> `[MCU->module]` / `[module->MCU]` labels are **inverted**. In `cap2`/`cap3`
> they are correct. The reliable test is the payload, not the label. `HS1`,
> `QUERY` and `SET` are always module→MCU. `STATUS` is always MCU→module.
> `cap1.txt` also has a different column layout (7 columns) than `cap2`/`cap3`
> (5 columns). This matters if you script over them.

### Device info (group `0x01`)

| DP | Value on the captured unit | Notes |
|----|---------------------------|-------|
| `0x03` | `"Air Purifier"` | **device name — writable**; the app writes the user's name here |
| `0x04` | `"Unicorn"` | internal codename (the 600 series reports `MUJI`) |
| `0x05` | `"AC0951/13"` | model string |
| `0x0D` | 12-digit string | device / serial identifier |
| `0x0F` | `"0.0.0"` → `"0.8.6"` | **Wi-Fi module firmware** — the module writes its own version here at boot. The app shows this as its *Wi-Fi firmware* (`86`). |
| `0x12` | `"0.3.3"` | **Device (MCU) firmware** — the app shows this as its *device firmware*. |

The two version strings are **confirmed against the app UI**. The app reports
exactly these two values: Wi-Fi firmware `86` (= `0x0F`, `0.8.6`) and device
firmware `0.3.3` (= `0x12`). Thus, the split is not an inference: `0x0F` is the
module's own version and `0x12` is the MCU's.

### Datapoint groups

Same numbering as the 600 series, plus one new group:

| Group | Contents | vs. 600 series |
|-------|----------|----------------|
| `0x01` | Device info (above) | same |
| `0x02` | Wi-Fi state — DP `0x02` link, DP `0x03` colour/command | same, bidirectional |
| `0x03` | **Operating state** — refer to below. LEN=64 on the AC0951 | same DP numbering, more DPs |
| `0x04` | small flags (DP `0x02`/`0x03`/`0x04`, all `0`) | same |
| `0x05` | Filters — pre-filter `0x07`/`0x0D`, HEPA `0x08`/`0x0E` | same DPs, **different totals** |
| `0x08` | network info — fw string + counters | same, **plus a new `0x74` blob DP**; refer to the note below on which firmware its string holds |
| `0x0B` | **new** — MCU replies `LEN=3, DATA=03 0B 00` | not present on the 600 |

The module polls group `0x0B` approximately every 10 s. The MCU always answers
with the same 3-byte frame. This frame does not even carry the normal 6-byte
status header. It reads like a "no such group" reply. We have seen nothing use
it.

The group name comes from the 600 series. But **group `0x08`'s firmware string
is the MCU's, not the module's**. `DP 0x03` there reads `"0.3.3"`, the same
value as group `0x01` DP `0x12`. The module's own `0.8.6` appears only in group
`0x01` DP `0x0F`. Do not treat group `0x08` DP `0x03` as a Wi-Fi version.

Group `0x08` gained **DP `0x06`: a 128-byte blob with a new TLV type byte
`0x74`** (all zeros in every capture so far). It appears only after the second
boot attempt. It grows the group `0x08` payload from 31 to 162 bytes. Note that
the existing parser only special-cases the `0x73` string type. Thus, it reads
`0x74` as a 116-byte integer length and abandons the TLV walk. That is
bounds-checked and harmless today, because nothing consumes group `0x08`. But
the parser must handle it before anything does.

### Datapoints (group `0x03`)

Confirmed with this method: operate each control from the Philips app, and
watch the SET plus the resulting status change ([`cap3`](./captures/cap3),
[`brighness_from_app.txt`](./captures/brighness_from_app.txt),
[`childlock_on_off.txt`](./captures/childlock_on_off.txt)):

| DP | Meaning | Values | Status |
|----|---------|--------|--------|
| `0x02` | power | `0` / `1` | same as 600 |
| `0x03` | **child lock** | `0` / `1` | ✅ new |
| `0x04` | **display brightness**, linked to `0x05` (also `0` when powered off) | `0` off / `0x73` low / `0x7B` bright | ✅ new |
| `0x05` | **display brightness**, mirrors `0x04` | follows `0x04` | ✅ new |
| `0x0C` | **fan mode** | refer to the table below | numbering differs |
| `0x0D` | **current speed** | `1`–`4`, `0x12` turbo, `0` when powered off | same DP as 600 |
| `0x10` | **timer setting** (index, app-written) | `0` off, `2`–`13` = 1–12 h | ✅ new |
| `0x11` | **timer remaining**, minutes (2-byte, MCU-derived, counts down) | `0`–`720` | ✅ new |
| `0x20` | allergen index | `0`–`12` | same as 600 |
| `0x21` | PM2.5 µg/m³ | 2-byte BE; observed `0`–`317` | same as 600 |
| `0x30` | **beep / sound** | `0` off / `100` (`0x64`) on | ✅ new |
| `0x34` | standby sensor monitoring | `0` / `1` | same as 600 |
| `0x0A` `0x2A` `0x2B` `0x2C` `0x36` `0x40` | unknown, static in captures | | ❓ |

**Power — group `0x03` DP `0x02`**: the app writes it exactly as on the 600
series ([`power_from_app.txt`](./captures/power_from_app.txt)):

```
power off : FE FF 03 00 05 03 02 01 00 00   (SET group 03, DP 02 = 0)
power on  : FE FF 03 00 05 03 02 01 01 00   (SET group 03, DP 02 = 1)
```

Thus, the existing `set_power()` needs no change. Power-off also drives
`DP 0x0D` to `0`. Refer to [Physical buttons vs. the app](#physical-buttons-vs-the-app).

**Fan modes — group `0x03` DP `0x0C`.** Three of the four match the 600 series.
**Medium does not**:

| App button | AC0951 value | AC0650/51 value |
|-----------|--------------|-----------------|
| Auto | `0x00` | `0x00` ✅ |
| Sleep | `0x11` | `0x11` ✅ |
| **Medium** | **`0x13`** | `0x01` ❌ |
| Turbo | `0x12` | `0x12` ✅ |

`DP 0x0D` reports the resulting speed:
- sleep → `1`
- medium → `2`
- auto → the level the MCU picks itself (`1`–`4`, seen ramping with PM2.5)
- turbo → `0x12`. This is deliberately outside the 1–4 range.

**`DP 0x04` / `DP 0x05` are the display brightness, as a linked pair**
([`brighness_from_app.txt`](./captures/brighness_from_app.txt)). The app offers
three positions. It writes one fixed value for each position:

| App position | Value written |
|--------------|---------------|
| off | `0x00` |
| low | `0x73` (115) |
| bright | `0x7B` (123) |

The app writes `0x04` and `0x05` as two separate SETs, ~60 ms apart. But **the
MCU applies both on the write to `0x04`**. The write to `0x05` that follows
produces no state change at all. A write to `0x04` alone is enough.

The values are not a 0–100 percentage. The two non-zero values differ only in
bit 3 (`0b1110011` → `0b1111011`). Thus, they may well be a bitfield, not a
level. To control the device, this does not matter: treat them as three opaque
constants.

> The unit does appear to have an **ambient-light sensor** (auto-dimming), but
> nothing in any capture so far reports it. Across every capture, only these
> datapoints change without a preceding SET: PM2.5 (`0x21`), the allergen
> index (`0x20`), fan level (`0x0D`) and the Wi-Fi state. Also, the group
> `0x03` payload is a constant 64 bytes throughout. Thus, no light-level DP
> appears and disappears either. Either the MCU keeps the reading to itself and
> only uses it internally. Or we need a capture in which someone deliberately
> changes the light on the sensor. That test is worth doing: change *only* the
> lighting and watch for any DP that moves on its own.

**The timer is two datapoints.** The app writes only `DP 0x10`, an index. The
MCU derives `DP 0x11`, the remaining time in minutes, and reports it back
~25 ms later. One run captured every preset from 1 h to 12 h
([`timer_1_to_12_h.txt`](./captures/timer_1_to_12_h.txt)). The
mapping is a straight formula:

```
minutes (DP 0x11) = (index (DP 0x10) - 1) * 60        index 2..13 = 1..12 h
```

| `0x10` | 0 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 | 13 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| **`0x11`** | 0 | 60 | 120 | 180 | 240 | 300 | 360 | 420 | 480 | 540 | 600 | 660 | 720 |
| **hours** | off | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 |

Index `1` is the one value never seen. The app jumps directly from off to
1 h. The formula would put it at 0 minutes, so it is probably unused.

`DP 0x11` is a **live countdown**, not only an echo of the setting. After the
selection of the 12 h preset, it ticked `720 → 719 → 718` at ~60 s intervals.
It is MCU-derived. Never write it.

**`DP 0x30` is the beep.** The app writes it as `0` (off) or `100` (`0x64`,
on). The 0–100 encoding suggests that the MCU stores it as a volume
percentage. But the app exposes only the two endpoints, and we have never
seen an intermediate value. It never moves on its own and never responds to a
physical button. Power cycling does not affect it.

### Physical buttons vs. the app

**Button presses never produce a SET.** All three `from_device_*` captures
contain zero `cmd 0x0003` frames. The MCU updates its own state, and the
change is visible only in the next status report. This matches the 600
series. It means that anything that replaces the module **must poll** group
`0x03` to notice physical interaction. There is no push to subscribe to.

The **speed button cycles** in a fixed order. It writes the same `DP 0x0C`
values that the app uses ([`from_device_speed_med_turbo_auto_sleep.txt`](./captures/from_device_speed_med_turbo_auto_sleep.txt)):

```
sleep (0x11) -> medium (0x13) -> turbo (0x12) -> auto (0x00) -> sleep ...
```

The **display button is a plain on/off toggle**
([`from_device_dsp_on_off.txt`](./captures/from_device_dsp_on_off.txt)). It
moves `DP 0x04`/`0x05` between `0` and `0x7B` only. It never selects the
`0x73` low setting that the app offers. Thus, the three-position control is
app-only.

**Powering off changes more than `DP 0x02`**
([`from_device_power_off_on.txt`](./captures/from_device_power_off_on.txt)).
A single press of the power button moves three datapoints at the same time:

| | power off | power on |
|---|---|---|
| `0x02` power | `1` -> `0` | `0` -> `1` |
| `0x0D` speed | `1` -> `0` | `0` -> `1` |
| `0x04`/`0x05` display | `123` -> `0` | `0` -> `123` |

Thus, `DP 0x04` = `0` does **not** by itself mean that the user turned the
display off. A powered-off unit also reports it. Any brightness entity must
interpret it together with `DP 0x02`.

Power-on restores a **remembered brightness level**. This level is not a
fixed constant: `0x7B` came back in
[`from_device_power_off_on.txt`](./captures/from_device_power_off_on.txt) and
`0x73` in [`power_from_app.txt`](./captures/power_from_app.txt). It is also
not the immediately preceding on-screen state. In the second capture, the
display read `0` when the unit was still on. Power-on brought it back at
`0x73` and did not leave it dark. Thus, the MCU appears to keep a brightness
*preference* (`0x73` or `0x7B`) separately from the momentary display state.
It applies it again on power-on. We have not pinned down the exact persistence
rule. Thus, read the value; do not predict it.

### Filters (group `0x05`)

Same datapoints as the 600 series, different capacity:

| DP | Meaning | AC0951 | AC0650/51 |
|----|---------|--------|-----------|
| `0x07` / `0x0D` | pre-filter total / remaining | `720` | `720` |
| `0x08` / `0x0E` | HEPA total / remaining | **`9600`** | `4800` |

Filters are **MCU-managed**, as on the 600 series. The MCU stores and
decrements the remaining counters. A reset is the app **writing the total
back**. Both frames are confirmed on the wire
([`reset_from_app_clean_the_replace.txt`](./captures/reset_from_app_clean_the_replace.txt)):

```
reset pre-filter ("clean")   : FE FF 03 00 06 05 0D 02 02 D0 00 FA 44
reset HEPA       ("replace") : FE FF 03 00 08 05 0E 04 00 00 25 80 00 3B 07
```

Note: the HEPA payload is `00 00 25 80` = 9600, **not** the 600 series'
`00 00 12 C0` = 4800. This is the one place where the existing
`reset_filter()` would write the wrong value.

The app sends these even when the counters are already at maximum. That is
why a capture on a brand-new unit was possible at all. A reset triggered
**from the unit itself** emits no SET (like every other physical action).
Thus, it is invisible on the wire until the counters have actually
decremented.

### Boot sequence

The first handshake attempt **reliably fails**, identically in both cold-start
captures:

```
module -> MCU   QUERY group 0x08          (before the handshake, unlike the 600)
MCU -> module   STATUS group 0x08
module -> MCU   SET group 0x08 DP 0x02 = 0
module -> MCU   HS1(0x0001) 03 00     x3  at +1.00 s, +1.00 s, +0.05 s
                ...no HS2. Both lines go low ~0.94 s after the last HS1.
                ...~124 s of complete silence...
module -> MCU   QUERY group 0x08          second attempt
module -> MCU   HS1(0x0001) 03 00
MCU -> module   HS2(0x0002) 00 03 00      link up
module -> MCU   QUERY group 0x01 -> device info
module -> MCU   SET group 0x01 DP 0x0F = "0.8.6"   (module SW version)
module -> MCU   QUERY groups 0x02 / 0x03 / 0x04 ...
```

The timing of the failed attempt is deterministic to the millisecond across
captures (last HS1 → lines low: 0.939 s in `cap1`, 0.945 s in `cap2`). Thus,
it is the module's own behaviour, not a capture artefact. If you control this
MCU, expect to retry the handshake. Do not assume that the MCU answers the first
`HS1`.

You can rely on two more behaviours:

- The module **polls at ~1 Hz** (groups `0x02`/`0x03`/`0x04` every second,
  `0x01`/`0x05`/`0x0B` every ~10 s). This is noticeably slower than the 600
  series' ~5 Hz.
- The MCU **pushes an unsolicited STATUS ~25 ms after every SET**, in addition
  to the poll. You do not have to poll again after a write.

A factory-fresh unit announces itself. The first group `0x02` read returns
`(DP02=1, DP03=2)`. This is the same "reset Wi-Fi / enter pairing" signal
[documented for the 600 series](../philips-600-series/PROTOCOL.md#datapoint-groups).

## Capturing the UART

The captures so far come from a **logic analyzer** on both lines, exported
from Saleae Logic as an analyzer table. That is the recommended route. It gives
exact timing (the baud rate and the boot behaviour come from that timing), and
it cannot drop bytes.

![Logic analyzer wired to the MCU-module UART](./images/uart_capture_setup.jpg)

![The same rig mid-capture, unit reassembled](./images/uart_capture_running.jpg)

1. Probe both UART lines plus GND.
2. Leave the original MXCHIP module powered and running. The point is to
   record its conversation with the MCU.
3. Run the built-in **Async Serial** analyzer on both channels at
   **115200 8N1**.
4. Add a `philips_uart` frame decoder on top.
5. Export the analyzer table to [`captures/`](./captures).
6. Put a one-line note at the top that says what you did. `cap3` does this.
   It makes the file readable months later.
7. Prefer **one action per capture**. `cap3` is valuable because it has five
   short segments, and each changes exactly one thing.

The ESPHome alternative is [`philips-900-uart-sniffer.yaml`](./philips-900-uart-sniffer.yaml).
It needs no analyzer hardware, but it gives no timing detail.

1. Copy [`secrets-example.yaml`](./secrets-example.yaml) to `secrets.yaml`.
2. Wire an ESP32-C3 to the board **read-only** (GND plus one GPIO per
   direction, no TX).
3. Flash it.
4. Watch the logs.

## Captures

| File | Contents |
|------|----------|
| [`captures/cap1.txt`](./captures/cap1.txt) | First cold start. Failed handshake only, then power drop. **Direction labels are inverted** and the column layout differs from the others. |
| [`captures/digital_initial.csv`](./captures/digital_initial.csv) | Raw logic levels for `cap1` — this is what shows the lines idle low before power-up and dropping again at the end. |
| [`captures/cap2.txt`](./captures/cap2.txt) | Cold start through to a working link: failed first handshake, 124 s gap, successful handshake, device info, **Wi-Fi provisioning** and device rename, then auto-mode fan ramp as PM2.5 rises 0 → 98. 509 frames. |
| [`captures/digital.csv`](./captures/digital.csv) | Raw logic levels for `cap2`. |
| [`captures/cap3`](./captures/cap3) | Five concatenated segments, one control each, driven from the app: **fan modes** (`0x0C`), **brightness** (`0x04`/`0x05`), **child lock** (`0x03`), **beep** (`0x30`), **standby sensor** (`0x34`). Each segment is preceded by a plain-text label line naming the control. 517 frames. |
| [`captures/brighness_from_app.txt`](./captures/brighness_from_app.txt) | **Display brightness** from the app: off → low → bright. Cleaner than the matching `cap3` segment — it shows that writing `DP 0x04` alone already applies to `0x05`. 104 frames. |
| [`captures/childlock_on_off.txt`](./captures/childlock_on_off.txt) | **Child lock** on, then off — `DP 0x03` = `1` / `0`. 49 frames. |
| [`captures/timer_from_app.txt`](./captures/timer_from_app.txt) | **Timer** set to 1 h then 2 h — shows `DP 0x10` written by the app and `DP 0x11` (minutes) derived by the MCU. 121 frames. |
| [`captures/timer_1_to_12_h.txt`](./captures/timer_1_to_12_h.txt) | **Timer, every preset 1 h → 12 h** in one run, plus two minutes of countdown on `DP 0x11`. Completes the `DP 0x10` index map. 1169 frames. |
| [`captures/sensor_monitoring_on_off_on.txt`](./captures/sensor_monitoring_on_off_on.txt) | **Standby sensor monitoring** toggled from the app — `DP 0x34`. 72 frames. |
| [`captures/power_from_app.txt`](./captures/power_from_app.txt) | **Power from the app** — the `DP 0x02` SET frames, identical in form to the 600 series. Also shows the remembered brightness level being re-applied on power-on. 44 frames. |
| [`captures/from_device_power_off_on.txt`](./captures/from_device_power_off_on.txt) | **Power button on the unit.** No SET frames; shows `0x02`, `0x0D` and the display DPs all moving together. 43 frames. |
| [`captures/from_device_speed_med_turbo_auto_sleep.txt`](./captures/from_device_speed_med_turbo_auto_sleep.txt) | **Speed button on the unit**, cycling medium -> turbo -> auto -> sleep. No SET frames; same `DP 0x0C` values as the app. 103 frames. |
| [`captures/from_device_dsp_on_off.txt`](./captures/from_device_dsp_on_off.txt) | **Display button on the unit**, toggled repeatedly — `0` / `0x7B` only, never `0x73`. No SET frames. 63 frames. |
| [`captures/reset_from_app_clean_the_replace.txt`](./captures/reset_from_app_clean_the_replace.txt) | **Filter reset from the app**, pre-filter then HEPA — the two group `0x05` SET frames. 192 frames. |
| [`captures/from_device_filter_reset.txt`](./captures/from_device_filter_reset.txt) | Filter reset attempted **on the unit**. Deliberately kept as a negative result: no SET, and no status change because the counters were already full. 69 frames. |

> `cap3` holds five separate captures in one file. Thus, its timestamps restart
> at each segment boundary. Split it on a decreasing timestamp before you
> analyse it.
