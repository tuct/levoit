[← Back](./README.md)

# Everest Air — hardware and protocol notes

## Protocol Notes

The Everest Air uses the same **Vital flat-TLV serial protocol** (`CMD=02 00 55`
status, 2-byte ACK). The status frame decodes cleanly with the existing Vital
TLV map (tags `0x00`–`0x17`). Thus the component reuses `decode_vital_status`.
The component registers the device as model `EVERESTAIR`.

The only device-specific feature is the **motorized vent louver**:

| CMD | Direction | Function |
|-----|-----------|----------|
| `02 12 55` | ESP→MCU | Set vent angle: PAY=`01 01 <deg>`, where `<deg>` is `0x2D`–`0x5A` (45–90°) |
| `02 03 55` | ESP→MCU | Set manual fan level 1–3: PAY=`01 01 <1..3>` (also forces FanMode→Manual) |
| `02 02 55` | ESP→MCU | Set fan mode: PAY=`01 01 <m>` — `00`=Manual, `01`=Sleep, `02`=Auto, **`04`=Turbo** (no Pet) |
| `02 02 55` | ESP→MCU | Set Auto Mode: PAY=`02 01 <a> 03 02 00 00` — `00`=Default, `03`=Eco (status tag `0x0F`) |
| `02 05 55` | ESP→MCU | Set filter %: PAY=`02 01 <pct>` (0–100). The ESP computes filter life and pushes it to the MCU's panel indicator |

**Fan speeds:** the unit has 3 manual fan levels (`02 03 55`). The top "Turbo"
step is *not* fan level 4. It is a distinct fan mode (`02 02 55 = 04`). Thus the
component exposes it as a fan **preset**, not as a 4th speed. When Turbo is
active, the MCU reports FanMode=4 and FanLevel=4 in the status frame.

The MCU echoes the set angle back in **status TLV tag `0x14`** on the next
`02 00 55` push. Tag `0x14` reads `0` when the unit is off. On power-up, it
defaults to `0x4B` (75°). Thus the firmware publishes the angle only when it is
not zero.

**Status TLV tag `0x15` = back/cover door sensor:** `0x00` = closed, `0x01` =
open. If you open the back, the MCU also powers the unit off (tag `0x02` Power →
`0`, `0x04` FanLevel → `0xFF`). The component exposes this tag as the
`cover_open` binary sensor.

### Status TLV reference (Everest Air)

| Tag | Field | Notes |
|-----|-------|-------|
| `0x01` | MCU version | major.minor.patch |
| `0x02` | Power | 0/1 (→0 when cover opened) |
| `0x03` | Fan mode | 0=Manual 1=Sleep 2=Auto 4=Turbo |
| `0x04` | Fan level | 1–4, `0xFF` when off |
| `0x06` | Display | 0/1 |
| `0x09` | AQI level | → AQI sensor |
| `0x0B` | PM2.5 | µg/m³ |
| `0x0C` | PM1.0 | µg/m³ (3-channel monitor) |
| `0x0D` | PM10 | µg/m³ (3-channel monitor) |
| `0x0E` | Child/display lock | 0/1 |
| `0x0F` | Auto mode | 0=Default 3=Eco |
| `0x13` | Light detect | 0/1 |
| `0x14` | Vent angle | 45–90° |
| `0x15` | Cover open | 0=closed 1=open |
