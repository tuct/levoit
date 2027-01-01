# Levoit UART Protocol

This document describes the UART protocol between the Levoit MCU and the ESP32, as the ESPHome component implements it.

All models share the same frame format. Payload structure differs by series:

| Series | Models | Payload format | CMD family |
|--------|--------|----------------|------------|
| **Core** | Core 200S, 300S, 400S, 600S | Fixed-field (byte offsets) | cmd[0] = `0x01` |
| **Vital** | Vital 100S, 200S (Pro) | Flat TLV (tag/len/value) | cmd[0] = `0x02` |
| **Sprout** | Sprout | Vital TLV base + Sprout extensions | cmd[0] = `0x02` |
| **Vital Pet Pro** | Vital Pet Pro | Vital TLV base + tags of its own ([below](#vital-pet-pro)) | cmd[0] = `0x02` |

The Sprout uses the same flat-TLV protocol as Vital (`CMD=02 00 55` for status, `CMD=02 02/03/04 55` for fan control).
It also has Sprout-specific CMDs for these functions:

- The LED ring
- White noise
- The CO₂/VOC sensors
- MCU async events

The data comes from the community. It agrees with the current component implementation.

Thanks to [mulcmu](https://github.com/mulcmu/), [acvigue](https://github.com/acvigue/), [targor](https://github.com/targor/).

Main reference: [protocol sheet](https://docs.google.com/spreadsheets/d/1vSKuPWYplPWVsKXIuISHjPhHEBLqe_wB/edit?usp=sharing&ouid=109862782260450893370&rtpof=true&sd=true) (also [local snapshot](./Levoit%20Uart%20Communication.xlsx)).

---

## Transport

- **Baud rate:** 115200
- **Format:** 8N1

---

## Frame Format

```
[0]  0xA5          start byte
[1]  msg_type      0x22=SEND  0x12=ACK  0x52=ACK (Core200S / Core600S / Sprout)
[2]  counter       increments per sent packet, starts at 0x10; MCU echoes ESP's counter
[3]  length        number of bytes after the checksum byte: msg.size() - 6
[4]  0x00          reserved
[5]  checksum      0xFF - (sum of all bytes except [5]) & 0xFF
[6]  cmd[0]        \
[7]  cmd[1]         > command / payload type (3 bytes, model-specific)
[8]  cmd[2]        /
[9]  0x00          reserved
[10+] payload      starts here
```

**Checksum** (from `levoit_checksum()`): sum all bytes except byte[5], take `0xFF - (sum & 0xFF)`.

**Counter** starts at `0x10` (16). The ESP increments it for each outgoing packet. The MCU echoes the same counter value in its ACK.

---

## Message Types

| Value | Name | Direction | Notes |
|-------|------|-----------|-------|
| `0x22` | SEND | both | Normal message carrying payload |
| `0x12` | ACK  | both | Acknowledgement, minimal or no payload |
| `0x52` | ACK  | both | Core600S and Sprout — replaces `0x12` with trailing `0x01`. The stock Core 200S ESP answers every MCU frame with it, with the MCU's counter |

### `0x22` CMD Families

The first byte of the three CMD bytes (frame bytes [6][7][8]) identifies the protocol family:

**Core series — cmd[0] = `0x01`**

The second byte identifies the subsystem. The third byte identifies the direction/category:

| cmd[1] | cmd[2] | Description |
|--------|--------|-------------|
| `0x30` / `0xB0` / `0x60` / `0x40` | `0x40` / `0x41` | Status push (MCU→ESP) — fixed-field payload |
| `0x00` | `0xA0` | Power on/off |
| `0x60` | `0xA2` | Set fan speed |
| `0xE0` | `0xA5` | Set fan mode |
| `0xE6` | `0xA5` | Set auto mode / room size |
| `0x05` | `0xA1` | Set display brightness |
| `0x00` | `0xD1` | Set child lock |
| `0x29` | `0xA1` | Set Wi-Fi LED |
| `0xE9` | `0xA5` | Set light detect (Core600S) |
| `0x03` | `0xA0` | Set nightlight (Core200S) |
| `0xE2` | `0xA5` | Set filter LED |
| `0x64` / `0x65` / `0x66` | `0xA2` | Timer (set / request / update) |

**Vital / Sprout series — cmd[0] = `0x02`**

The second byte identifies the function. The third byte is always `0x50` (control/timer) or `0x55` (status/feature):

| cmd[1] | cmd[2] | Description |
|--------|--------|-------------|
| `0x00` | `0x55` | Status push (MCU→ESP) — flat TLV payload |
| `0x00` | `0x50` | Power on/off |
| `0x02` | `0x55` | Set fan mode / auto mode |
| `0x03` | `0x55` | Set fan speed |
| `0x04` | `0x55` | Set display |
| `0x11` | `0x55` | Set light detect |
| `0x40` | `0x51` | Set child lock |
| `0x18` | `0x50` | Set Wi-Fi LED |
| `0x19` | `0x50` | Set timer |
| `0x1A` | `0x50` | Request timer status |
| `0x1B` | `0x50` | Timer update pushed (MCU→ESP) |
| `0x08` | `0x55` | Sprout: async event (MCU→ESP) |
| `0x0B` | `0x55` | Sprout: set nightlight |
| `0x0C` | `0x55` | Sprout: set breathing |
| `0x07` | `0x55` | Sprout: set white noise |
| `0x06` | `0x55` | Sprout: set AQI scale |

---

## Command IDs (Status / Inbound from MCU)

| Model | CMD bytes | msg_type | Notes |
|-------|-----------|----------|-------|
| Core 200S | `01 60 40` | `0x22` | MCU pushes status |
| Core 300S | `01 30 40` | `0x22` | MCU pushes status |
| Core 300S (FW ≥ 3.x) | `01 B0 40` | `0x22` | Newer MCU firmware |
| Core 300S (MCU 1.0.0, LAP-C302S-WGC) | `01 32 40` | `0x22` | 19-byte payload, refer to the section below |
| Core 400S | `01 30 40` / `01 B0 40` | `0x22` | Same as 300S |
| Core 600S | `01 40 41` | `0x22` | MCU pushes status |
| Vital 100/200S, Sprout | `02 00 55` | `0x22` | Flat-TLV payload |

Timer responses (MCU→ESP):

| Series | CMD bytes | msg_type | Notes |
|--------|-----------|----------|-------|
| Core | `01 65 A2` | `0x12` | Timer status ACK |
| Core | `01 66 A2` | `0x22` | Timer update pushed |
| Vital/Sprout | `02 1A 50` | `0x12` | Timer status ACK |
| Vital/Sprout | `02 1B 50` | `0x22` | Timer update pushed |

Sprout async events (MCU→ESP):

| CMD bytes | msg_type | Notes |
|-----------|----------|-------|
| `02 08 55` | `0x22` | Button events, white noise state, cover sensor |

---

## Core Status Payload (Fixed Fields)

The payload starts at frame byte **[10]** (offset 0 in the payload arrays below).

### Common header (all Core models)

| Offset | Frame byte | Field | Values |
|--------|------------|-------|--------|
| 0 | B.10 | MCU version patch | — |
| 1 | B.11 | MCU version minor | — |
| 2 | B.12 | MCU version major | — |
| 3 | B.13 | Power | `0x00`=off, `0x01`=on |
| 4 | B.14 | Fan mode | `0x00`=Manual, `0x01`=Sleep, `0x02`=Auto |

### Core 200S — CMD `01 60 40`

| Offset | Frame byte | Field | Values |
|--------|------------|-------|--------|
| 5 | B.15 | Fan speed | `0x01`–`0x03` |
| 6 | B.16 | Display | `0x00`=off, non-zero=on |
| 10 | B.20 | Child lock | `0x00`=off, `0x01`=on |
| 11 | B.21 | Nightlight | `0x00`=off, `0x32`=mid, `0x64`=full |

### Core 300S — CMD `01 30 40` / `01 B0 40`

| Offset | Frame byte | Field | Values |
|--------|------------|-------|--------|
| 5 | B.15 | Fan speed | `0x01`–`0x03` |
| 6 | B.16 | Display | `0x00`=off, non-zero=on |
| 10 | B.20 | AQI | `0x01`–`0x04` |
| 11–12 | B.21–B.22 | PM2.5 | LE16 µg/m³ |
| 13 | B.23 | Child lock | `0x00`=off, `0x01`=on |
| 14 | B.24 | Auto mode | `0x00`=Default, `0x01`=Quiet, `0x02`=Room Size |
| 15–16 | B.25–B.26 | Efficiency area | LE16 raw (refer to [Room Size Encoding](#room-size-encoding)) |
| 17 | B.27 | Error | `0x00`=ok, non-zero=sensor error |

### Core 300S — CMD `01 32 40` (19 bytes)

This status is seen on a LAP-C302S-WGC whose MCU reports 1.0.0. It sends this and never
`01 30 40` or `01 B0 40`. It is the 18-byte layout with one byte inserted at offset 6.
Payloads: [`devices/levoit-core300s/uart/status_32_40.txt`](./devices/levoit-core300s/uart/status_32_40.txt).

| Offset | Frame byte | Field | Values |
|--------|------------|-------|--------|
| 5 | B.15 | Selected manual speed | `0x01`–`0x03`, kept while off and in auto |
| 6 | B.16 | Plasma | `0x00`=off, `0x01`=on. Follows the panel's plasma button |
| 7 | B.17 | Display backlight right now | `0x00` / `0x64`. Lights for approximately 3 s on a button press even with the display set to off |
| 8 | B.18 | Display setting | `0x00`=off, `0x01`=on |
| 9 | B.19 | Running speed | the speed in manual, `0x00` in sleep and in auto with clean air, `0xFF` when off. The component reports this as the fan speed in auto |
| 10 | B.20 | Filter LED | `0x00`=off, `0x01`=on |
| 11 | B.21 | AQI | `0x01`–`0x04` |
| 12–13 | B.22–B.23 | PM2.5 | LE16 µg/m³ |
| 14 | B.24 | Child lock | `0x00`=off, `0x01`=on |
| 15 | B.25 | Auto mode | `0x00`=Default, `0x01`=Quiet, `0x02`=Room Size. Follows `01 E6 A5` |
| 16–17 | B.26–B.27 | Efficiency area | LE16 raw, as sent in `01 E6 A5`. Kept after the mode returns to Default |
| 18 | B.28 | Unknown | `0x00` / `0x01`. Not an error flag: `0x01` appears in normal running |

This MCU acks the status request `01 31 40` with an empty payload. It answers
`01 33 40` with an ack that carries the 19-byte status. Pushed frames arrive
only on a change and one time each minute. Thus, three seconds after boot, the
component sends `01 33 40` one time if it has not decoded a status yet. MCUs on
`01 30 40` / `01 B0 40` push several times a second. The component never sends
`01 33 40` to them.

### On/Off button hold — CMD `01 02 D1`

The MCU sends this frame when the On/Off button is held. The payload is `0x02`
when the hold registers, a few seconds into the hold. The payload is `0x03` on
release. The stock ESP32 firmware logs "netcfg is start" on this frame.
The [Core 300S manual](https://files.vesync.com/desc/LEVOIT_Core300S_USER_MANUAL.pdf)
says to hold On/Off to set up Wi-Fi (page 5). It says to hold On/Off for 15
seconds to disconnect Wi-Fi and restore defaults (page 7). The panel has no
Wi-Fi button. The Wi-Fi symbol above On/Off is an indicator. This frame is seen
on a Core 300S. The component publishes it as the `power_button_held` binary
sensor.

### Core 400S — CMD `01 30 40` / `01 B0 40`

The layout is the same as Core 300S, with these differences:

| Offset | Frame byte | Field | Values |
|--------|------------|-------|--------|
| 5 | B.15 | Fan speed | `0x00`=sleep, `0x01`–`0x04`=speeds, `0xFF`=off |
| **7** | **B.17** | Display | `0x00`=off, non-zero=on *(offset differs from 300S)* |

### Core 600S — CMD `01 40 41`

| Offset | Frame byte | Field | Values |
|--------|------------|-------|--------|
| 5 | B.15 | Fan speed | `0x01`–`0x04` |
| 8 | B.18 | Display | `0x00`=off, non-zero=on |
| 11 | B.21 | AQI | `0x01`–`0x04` |
| 12–13 | B.22–B.23 | PM2.5 | LE16 µg/m³ |
| 14 | B.24 | Child lock | `0x00`=off, `0x01`=on |
| 15 | B.25 | Auto mode | `0x00`=Default, `0x01`=Quiet, `0x02`=Room Size, `0x03`=ECO |
| 16–17 | B.26–B.27 | Efficiency area | LE16 raw (refer to [Room Size Encoding](#room-size-encoding)) |
| 21 | B.31 | Light detect | `0x00`=off, `0x01`=on |

---

## Vital / Sprout Status TLV (CMD `02 00 55`)

The payload is a flat TLV sequence that starts at frame byte **[10]**.
Each block is `[tag:1] [len:1] [value:len]`.

| TLV ID | Len | Field | Values | ESPHome Entity |
|--------|-----|-------|--------|----------------|
| `0x00` | 4 | Device ID | u32 identifier | — |
| `0x01` | 3 | MCU version | bytes: patch, minor, major | `mcu_version` |
| `0x02` | 1 | Power | `0x00`=off, `0x01`=on | fan power |
| `0x03` | 1 | Fan mode | `0x00`=Manual, `0x01`=Sleep, `0x02`=Auto, `0x05`=Pet | fan preset |
| `0x04` | 1 | Fan level | `0x00`=min … `0x04`=max | fan speed % |
| `0x05` | 1 | Fan speed (alt) | alternative speed representation | — |
| `0x06` | 1 | Display illuminated | `0x00`=off, `0x01`=on | `display` switch |
| `0x07` | 1 | Display state | display on/off state | — |
| `0x08` | 1 | Unknown | — | — |
| `0x09` | 1 | AQI | `0x01`–`0x04` | `aqi` sensor |
| `0x0A` | 1 | Air quality percent | 100 in clean air, falls as PM2.5 rises (Vital 200S, Eleva 300X; #272). Other models: `0x00`=sensor error, non-zero=ok | `air_quality_percent` sensor (Vital 200S, Eleva 300X), else `error_message` |
| `0x0B` | 2 | PM2.5 | LE16 µg/m³ | `pm25` sensor |
| `0x0C` | 2 | PM1.0 raw | LE16 raw count *(Sprout only)* | `pm1_0` sensor |
| `0x0D` | 2 | PM10 raw | LE16 raw count *(Sprout only)* | `pm10` sensor |
| `0x0E` | 1 | Child lock | `0x00`=off, `0x01`=on | `child_lock` switch |
| `0x0F` | 1 | Auto mode | `0x00`=Default, `0x01`=Quiet, `0x02`=Efficient | `auto_mode` select |
| `0x10` | 2 | Efficiency room size | LE16 raw (refer to [Room Size Encoding](#room-size-encoding)) | `efficiency_room_size` number |
| `0x11` | 2 | Efficiency counter | LE16 seconds remaining at high speed | `efficiency_counter` sensor |
| `0x12` | 1 | Auto mode profile | — | — |
| `0x13` | 1 | Light detect | `0x00`=off, `0x01`=on | `light_detect` switch |
| `0x16` | 1 | Wi-Fi LED state | — | — |
| `0x17` | 1 | Dark detected | ambient light sensor | — |
| `0x18` | 1 | Sleep mode type | `0x00`=Default, `0x01`=Custom | `sleep_preference` select |
| `0x19` | 1 | Quick clean enabled | `0x00`/`0x01` | `quick_clean` switch |
| `0x1A` | 2 | Quick clean minutes | LE16, the app goes up to 239 | `quick_clean_minutes` number |
| `0x1B` | 1 | Quick clean fan speed | `0x00`=Minimum, `0x01`–`0x04` | `quick_clean_fan_speed` select |
| `0x1C` | 1 | White noise enabled | `0x00`/`0x01` | `white_noise` switch |
| `0x1D` | 2 | White noise minutes | LE16, the app goes up to 239 | `white_noise_minutes` number |
| `0x1E` | 1 | White noise fan speed | `0x00`=Minimum, `0x01`–`0x04` | `white_noise_fan_speed` select |
| `0x1F` | 1 | Sleep fan speed | `0x00`=Minimum, `0x01`–`0x04`, `0x05`=Auto | `sleep_fan_speed` select |
| `0x20` | 2 | Sleep mode minutes | LE16, the app goes up to 719 | `sleep_minutes` number |
| `0x21` | 1 | Daytime enabled | `0x01`=on after sleep, `0x00`=off after sleep | `daytime_enabled` switch |
| `0x22` | 1 | Daytime fan mode | `0x00`=Manual, `0x02`=Auto, `0x05`=Pet | `daytime_work_mode` select |
| `0x23` | 1 | Daytime fan speed | `0x01`–`0x04`, used in Manual | `daytime_work_mode` select |
| `0x24` | 4 | Nightlight state *(Sprout)* | `{on, brightness_pct, ct_lo, ct_hi}` — brightness 0–100, color temp Kelvin LE16 | `light` |
| `0x25` | 6 | Breathing state *(Sprout)* | `{mode, speed_sec, ct_lo, ct_hi, min_pct, max_pct}` — mode `0x01`=breathing; cycle 1–10 s; CT Kelvin LE16; brightness 0–100 | `light` |
| `0x26` | 1 | Breathing active *(Sprout)* | `0x01`=breathing running, `0x00`=off | — |
| `0x27` | 2 | Fan RPM *(Sprout)* | LE16 tachometer reading | `fan_rpm` sensor |

---

## Core Commands (ESP→MCU)

| Command | CMD bytes | Payload | Notes |
|---------|-----------|---------|-------|
| Power on/off | `01 00 A0` | `{0x01}` / `{0x00}` | |
| Fan speed 1–4 | `01 60 A2` | `{0x01, 0x01, speed}` | speed = 1–4 |
| Fan mode | `01 E0 A5` | `{mode}` | 0=Manual, 1=Sleep, 2=Auto |
| Display on | `01 05 A1` | `{0x64}` | brightness full |
| Display off | `01 05 A1` | `{0x00}` | |
| Child lock on/off | `01 00 D1` | `{0x01}` / `{0x00}` | |
| Auto mode Default | `01 E6 A5` | `{0x00, 0x00, 0x00}` | |
| Auto mode Quiet | `01 E6 A5` | `{0x01, 0x00, 0x00}` | |
| Auto mode Room Size | `01 E6 A5` | `{0x02, size_lo, size_hi}` | refer to [Room Size Encoding](#room-size-encoding) |
| Auto mode ECO | `01 E6 A5` | `{0x03, 0x00, 0x00}` | Core600S only |
| Light detect on/off | `01 E9 A5` | `{0x01}` / `{0x00}` | Core600S only |
| Nightlight off | `01 03 A0` | `{0x00, 0x00}` | Core200S only |
| Nightlight mid | `01 03 A0` | `{0x00, 0x32}` | Core200S only |
| Nightlight full | `01 03 A0` | `{0x00, 0x64}` | Core200S only |
| Filter LED on/off | `01 E2 A5` | `{0x01}` / `{0x00}` | |
| Wi-Fi LED on | `01 29 A1` | `{0x01, 0x7D, 0x00, 0x7D, 0x00, 0x00}` | solid |
| Wi-Fi LED off | `01 29 A1` | `{0x00, 0xF4, 0x01, 0xF4, 0x01, 0x00}` | |
| Wi-Fi LED blink | `01 29 A1` | `{0x02, 0xF4, 0x01, 0xF4, 0x01, 0x00}` | connecting |
| Timer set | `01 64 A2` | `{sec_b0, sec_b1, sec_b2, sec_b3}` | LE32 seconds |
| Timer stop | `01 64 A2` | `{0x00, 0x00, 0x00, 0x00}` | |
| Timer request | `01 65 A2` | — | request current timer |
| Plasma | `01 E8 A5` | `{0x01}` = on | From stock firmware only, refer to [below](#plasma-01-e8-a5) |

### Plasma (`01 E8 A5`)

This information comes from the stock ESP firmware of a Core 300S
(`VS_WFON_APR_LAP-C302S-WGC_AE`, built Feb 2025). This project has not sent the
command to a purifier yet.

That unit confirms the state: offset 6 of the [19-byte `01 32 40` status](#core-300s--cmd-01-32-40-19-bytes)
follows the panel's plasma button. The button sends no frame of its own.

- The function that sends it logs as `purifier_uart_set_plasma`. It sends a
  1-byte payload. The firmware builds it the same way as child lock
  (`01 00 D1`) and the filter LED (`01 E2 A5`).
- The VeSync cloud action `alterPlasma` drives it. This action takes
  `"plasma": "on"` or `"off"`. `"on"` becomes `0x01`. `"off"` is very likely
  `0x00`, but that branch was not traced.
- The firmware reports it back to the cloud as `plasmaPower`.

---

## Vital Commands (ESP→MCU)

Vital commands use flat TLV payloads (the same tag/len/value format as status).

| Command | CMD bytes | Payload (TLV) | Notes |
|---------|-----------|---------------|-------|
| Power on/off | `02 00 50` | `{01 01 on/off}` | on=`0x01`, off=`0x00` |
| Fan speed 1–4 | `02 03 55` | `{01 01 speed}` | speed = 1–4 |
| Fan mode Manual | `02 02 55` | `{01 01 00}` | |
| Fan mode Sleep | `02 02 55` | `{01 01 01}` | |
| Fan mode Auto | `02 02 55` | `{01 01 02}` | |
| Fan mode Pet | `02 02 55` | `{01 01 05}` | |
| Auto mode Default | `02 02 55` | `{02 01 00  03 02 00 00}` | tag01=mode, tag03=room_size |
| Auto mode Quiet | `02 02 55` | `{02 01 01  03 02 00 00}` | |
| Auto mode Efficient | `02 02 55` | `{02 01 02  03 02 size_lo size_hi}` | refer to [Room Size Encoding](#room-size-encoding) |
| Display on | `02 04 55` | `{01 01 64}` | |
| Display off | `02 04 55` | `{01 01 00}` | |
| Child lock on/off | `02 40 51` | `{01 01 01}` / `{01 01 00}` | |
| Light detect on/off | `02 11 55` | `{01 01 01}` / `{01 01 00}` | |
| Timer set | `02 19 50` | `{01 04 b0 b1 b2 b3}` | tag01: LE32 seconds |
| Timer stop | `02 19 50` | `{01 04 00 00 00 00}` | |
| Timer request | `02 1A 50` | — | |
| Wi-Fi LED on | `02 18 50` | `{01 01 01  02 02 7D 00  03 02 7D 00  04 01 00}` | |
| Wi-Fi LED off | `02 18 50` | `{01 01 00  02 02 F4 01  03 02 F4 01  04 01 00}` | |
| Wi-Fi LED blink | `02 18 50` | `{01 01 02  02 02 F4 01  03 02 F4 01  04 01 00}` | |
| Wi-Fi LED blink fast | `02 18 50` | `{01 01 02  02 02 7D 00  03 02 7D 00  04 01 00}` | while the original module connects (Vital 200S) |

### Vital 200S, original module

This section comes from captures of a Vital 200S with its original module,
made with the [UART listener](./tools/uart-listener/README.md):
[`boot.txt`](./devices/levoit-vital200s/uart/listener/boot.txt) shows the
start of the module, pairing, and the connection to the VeSync app;
[`filter_reset_from_device.txt`](./devices/levoit-vital200s/uart/listener/filter_reset_from_device.txt)
shows a filter reset on the panel.

- **ACK:** `A5 12 <MCU seq> 04 00 <cs> 02 xx xx 00`. The ACK carries the MCU's
  sequence number, as on the Vital 100S. All 37 ACKs in the capture have this
  format. They come 2.5 ms to 20 ms after the frame (median 11.6 ms).
- **No ACK:** the MCU sends the status push 4 times, at intervals of 0.5 s.
  It sends the next status push 5 s later, with the next sequence number.
- **With ACKs:** the MCU sends each status push 1 time, every 5 s and after a
  change.
- **Commands:** the original module sends a command only after the MCU's ACK
  of the previous command. The MCU's ACK comes 4 ms to 48 ms after the
  command.
- **Pairing:** a long push of the power key sends `02 42 51 {01 01 02}`, then
  `{01 01 03}` approximately 0.7 s later. The module sets the Wi-Fi LED to
  blink. Then the module sends no ACK for 3.7 s, and after that it sends all
  ACKs together.
- **Connection:** while the module connects, the Wi-Fi LED blinks fast. When
  it is connected, the LED is on.
- **Filter reset in the app:** the module sends `02 05 55 {03 00}`
  ([`timer_and_reset.txt`](./devices/levoit-vital200s/uart/listener/timer_and_reset.txt)
  1865.1), as on the Vital Pet Pro.
- **After the connection to the app:** in 350 ms, the module sends its
  stored state: `02 02 55 {01 01 00}`, `02 03 55 {01 01 01}`,
  `02 04 55 {01 01 64}`, `02 19 50 {01 04 00 00 00 00}`,
  `02 40 51 {01 01 00}`, `02 02 55 {02 01 00 03 02 00 00}`,
  `02 00 50 {01 01 01}`.
- **Display:** status `0x06` shows if the display is lit, `0x07` is the
  setting. In Sleep, `0x06` goes to `0` after approximately 6 s and `0x07`
  stays `1` (1192.7–1198.6). Display off, at the panel or in the app
  (`02 04 55`), sets both to `0` (1397.6, 1438.5). Refer to
  [`display_light_lock.txt`](./devices/levoit-vital200s/uart/listener/display_light_lock.txt),
  also for the two items that follow.
- **Child lock:** `0x0E` changes in the same way from the app (`02 40 51`,
  1447.7) and from the panel (1498.6).
- **Light detection:** the app sends `02 11 55`, and the MCU sets `0x13`. With
  the sensor covered, `0x17` goes to `1` and `0x06` to `0`; `0x07` stays `1`
  (1587.2). Without the cover, both go back (1591.1). `0x12` went to `0`
  together with `0x13` (1446.5), and to `1` 0.6 s after `0x13` (1582.1). But it
  was also `1` with `0x13` at `0`, from the start of the capture. Its meaning
  is not known.
- **Filter reset on the panel:** the MCU sends `02 05 55 {03 01 00}`
  (755.4065), as on the Eleva 300X and the Vital Pet Pro. The module only
  sends the ACK. It sends no filter % to the MCU, in 13 minutes or after the
  reset. No value in the status push changes at the reset: the filter life
  is on the module.

#### Custom sleep mode

[`cmd_from_app_2.txt`](./devices/levoit-vital200s/uart/listener/cmd_from_app_2.txt)
shows the page "Sleep Mode Settings" of the VeSync app. The app calls the
stages Quick Clean, White Noise, Sleep and Daytime. White noise is a fan stage,
as quick clean is: a fan speed for a set time.

Each change sends all 12 values in one frame, `02 02 55`. The status tag is the
command tag + `0x14`.

| Command tag | Status tag | App setting | Values | Seen at (s) |
|-------------|------------|-------------|--------|-------------|
| `0x04` | `0x18` | Default / Custom | `01`=Custom | all |
| `0x05` | `0x19` | Quick Clean on/off | `01`=on | all |
| `0x06` | `0x1A` | Quick Clean timer | LE16 minutes, maximum 239 in the app | 96.9 |
| `0x07` | `0x1B` | Quick Clean fan speed | `00`=Minimum, `01`–`04` | 96.9, 543.6 |
| `0x08` | `0x1C` | White Noise on/off | `01`=on | all |
| `0x09` | `0x1D` | White Noise timer | LE16 minutes, maximum 239 in the app | 102.1 |
| `0x0A` | `0x1E` | White Noise fan speed | `00`=Minimum, `01`–`04` | 102.1, 548.0 |
| `0x0B` | `0x1F` | Sleep fan speed | `00`=Minimum, `01`–`04`, `05`=Auto | 553.7, 569.9 |
| `0x0C` | `0x20` | Sleep timer | LE16 minutes, maximum 719 | 110.0, 605.1 |
| `0x0D` | `0x21` | Daytime "Turn the device" | `01`=On, `00`=Off | 593.4 |
| `0x0E` | `0x22` | Daytime work mode | `02`=Auto, `05`=Pet, `00`=a fan speed | 121.6, 578.7, 584.1 |
| `0x0F` | `0x23` | Daytime fan speed | `01`–`04`; the app does not change it for Auto and Pet | 584.1 |

---

## Vital Pet Pro

The Vital Pet Pro uses the Vital frames and commands above, with differences and
tags of its own. This section comes from 25 captures of an EU LAP-P501S-WEU,
MCU 1.0.01, stock ESP firmware 1.0.0
([devices/levoit-vital-pet-pro/uart](./devices/levoit-vital-pet-pro/uart/README.md)).
The ACKs of the original module carry the MCU's sequence number, as on the Vital 100S.

Status `02 00 55`, where it differs from the table above:

| Tag | Len | Field | Values |
|-----|-----|-------|--------|
| `0x00` | 1 | — | `01` |
| `0x03` | 1 | Fan mode | `00` Manual, `01` Sleep, `08` Auto quiet, `09` Auto balanced, `0A` Auto performance. No Pet mode |
| `0x04` | 1 | Fan level running | `01`–`03` Manual and Auto, `0F` seen in Auto balanced, `06` Sleep, `FF` off |
| `0x05` | 1 | Manual speed | `01`–`03`, kept through Auto, Sleep and off |
| `0x06` | 1 | Display lit | becomes `00` in Sleep and on a timeout, `01` on a key press |
| `0x07` | 1 | Display setting | `00`/`01` |
| `0x09` | 1 | AQI | `01`–`04`, the app's very good / good / moderate / bad |
| `0x16` | 1 | Self clean paused | `80` while a paused run can be resumed, for as long as it had left; otherwise `00` |
| `0x28` | 1 | Mute | `00`/`01` |
| `0x2E` | 1 | Self clean running | `00`/`01` |
| `0x2F` | 2 | Self clean left | LE16 seconds, down 5 per status |
| `0x30` | 2 | Self clean length | LE16 seconds: `720` new, less on a resume |
| `0x31` | 1 | TVOC level | `01`–`04` |
| `0x33` | 2 | Self clean done | LE16 seconds the paused run had cleaned; `0` after a complete run |
| `0x34` | 4 | TVOC | LE32, 1–500 as the app shows it |
| `0x35` | 1 | Display mode | `01` always on, `02` on a schedule |
| `0x36`, `0x37` | 4 | Display on from, until | LE32 seconds of the day (`28800` = 08:00); the original module, not the MCU, switches the display |
| `0x08`, `0x12`, `0x15` | 1 | — | `00`, `01`, `00` in every capture |

Commands, ESP → MCU unless marked:

| Command | CMD | Payload | Notes |
|---------|-----|---------|-------|
| Auto | `02 02 55` | `{01 01 08/09/0A}` | quiet / balanced / performance; the app's plain Auto sends `09` |
| Manual speed | `02 03 55` | `{01 01 01..03}` | also leaves Auto |
| Display setting | `02 19 55` | `{01 01 on  02 01 mode  03 04 start  04 04 end}` | sent together with every `02 04 55` |
| Mute | `02 17 55` | `{01 04 01 00 00 00}` / `{01 04 00 00 00 00}` | as on the Eleva 300X |
| Self clean | `02 07 55` | `{01 01 01}` start or resume, `{01 01 02}` pause | a fan command pauses it too |
| Filter % | `02 05 55` | `{02 01 pct}` | one time each minute from the original module |
| Filter reset (app) | `02 05 55` | `{03 00}` | |
| Filter reset (panel), MCU → ESP | `02 05 55` | `{03 01 00}` | |
| Power key held, MCU → ESP | `02 42 51` | `{01 01 02}` held, `{01 01 03}` approximately 2 s later | the original module starts pairing on `02` |
| Timer | `02 19 50` | `{01 04 00 00 00 00  02 01 00}` | only in the burst from the original module after pairing; the timer runs on the original module, which sends power off when the timer ends |

---

## Sprout Commands (ESP→MCU)

Sprout uses the Vital command set plus these additional commands.

### Nightlight — CMD `02 0B 55`

TLV payload:

| Tag | Len | Value | Description |
|-----|-----|-------|-------------|
| `01` | 1 | `0x01`/`0x00` | on/off |
| `02` | 1 | 0–100 | brightness % |
| `03` | 2 | LE16 Kelvin | color temperature (for example `0x07D0`=2000K, `0x0DAC`=3500K) |

### Breathing — CMD `02 0C 55`

TLV payload. The tags are not in numeric order. This order is important for the MCU:

| Tag | Len | Value | Description |
|-----|-----|-------|-------------|
| `01` | 1 | `0x01` | breathing on |
| `03` | 2 | LE16 Kelvin | color temperature |
| `02` | 1 | 1–10 | cycle time in seconds |
| `04` | 1 | 0–100 | min brightness % |
| `05` | 1 | 0–100 | max brightness % |

### White Noise — CMD `02 07 55`

TLV payload:

| Tag | Len | Value | Description |
|-----|-----|-------|-------------|
| `01` | 3 | `{active, volume, sound_index}` | active: 0/1; volume: 0–255; sound_index: 0–14 |
| `03` | 3 | `{0x05, 0x08, 0xF2}` | constant trailer — purpose unknown |

### White Noise Fan Mode — CMD `02 02 55`

Payload: `{0x10, 0x01, 0x01}` (enable) / `{0x10, 0x01, 0x00}` (disable)

### AQI Scale — CMD `02 06 55`

TLV: `{01 02 aqi_lo aqi_hi}` — LE16 AQI max value (for example `0x01F4`=500)

### Async Events — CMD `02 08 55` (MCU→ESP)

TLV:

| Tag | Len | Value | Description |
|-----|-----|-------|-------------|
| `01` | 1 | `0x01`/`0x00` | button press / release |
| `03` | 3 | `{active, volume, sound_index}` | white noise state change |
| `04` | 1 | `0x01`/`0x00` | cover open / closed |

---

## Room Size Encoding

The protocol sends room sizes as raw integer values, calculated from square feet.

| Series | Formula | Direction |
|--------|---------|-----------|
| Vital (tag `0x10`) | `raw = round(m² × 10.764 × 1.3)` | ESP→MCU |
| Core / Core600S | `raw = round(m² × 10.764 × 3.15)` | ESP→MCU |

Decode (MCU→ESP): `m² = raw / (10.764 × factor)` where factor = 1.3 (Vital) or 3.15 (Core). The component rounds Core status values to the nearest whole m² before it publishes them. Thus values encoded with `round(m² × 10.764 × 3.15)` round-trip at the range edges.

---

## Timer Encoding

| Series | CMD | Payload |
|--------|-----|---------|
| Core set/stop | `01 64 A2` | LE32 seconds |
| Core request | `01 65 A2` | empty |
| Vital set/stop | `02 19 50` | TLV `{01 04 sec_le32}` |
| Vital request | `02 1A 50` | empty |

The timer status that the MCU pushes contains the remaining seconds and the initial seconds. Core sends both as two LE32 values. Core200S sends only the remaining seconds.

Vital 200S ([`timer_and_reset.txt`](./devices/levoit-vital200s/uart/listener/timer_and_reset.txt)):

- The MCU does not push a new timer. The original module asks for it every 10 s
  with `02 1A 50` (1746.2–1796.2).
- At the end, the MCU pushes `02 1B 50` with tag `0x01` = the time as set and
  tag `0x02` = 0 (1805.5), and turns the unit off. The module sends no power off.
- When the module cancels a timer, the MCU pushes `02 1B 50` with both tags at 0
  (1816.2).
