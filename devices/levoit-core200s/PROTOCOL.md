[← Back](./README.md)

# Levoit Core 200S — hardware and protocol notes

## UART Protocol

The captures are in [`uart/`](./uart). All captures come from the **stock
firmware**, with a logic analyser on the MCU ↔ Wi-Fi module link (115200 8N1).
In every file, channel `Async Serial [1]` is the Wi-Fi module and
`Async Serial` is the MCU.

| Capture | Contents |
|---------|----------|
| `startup.txt` | Module boot, handshake, power on, speed change |
| `filter_reset.txt` | Filter reset from the app (app showed 100%) |
| `filter_99.txt` | Module boot while the app showed **99%** filter life |
| `nightlight.txt` | Night light Off → Mid → Full → Mid → Off |
| `childlock.txt` | Child lock on → off → on |
| `display_on_off.txt` | Display on → off |
| `filter_from_device.txt` | Filter reset with the **button on the unit**, at 99% |

The frame layout is the common Levoit layout:
`A5 | type | counter | len | 00 | cksum | mt0 mt1 mt2 | 00 | payload`. The
total size is `6 + len`. `type` is `0x22` request, `0x12` response, `0x52` ack.

### Status frame byte map

Message type `01 60 40` (MCU push) and `01 61 40` (reply to a query), with a
12-byte payload. Each mapping below has a confirmation: a command from the
stock app, compared with the status frame after it in the same capture.

| Byte | Meaning | Values | Confirmed by |
|------|---------|--------|--------------|
| 0–2 | MCU firmware version, patch/minor/major | `0B 00 02` → 2.0.11 | matches the version the app shows |
| 3 | Power | `00` / `01` | `01 00 A0` in `startup.txt` |
| 4 | Fan mode | `00` Manual, `01` Sleep (no Auto on the 200S) | `01` seen in `filter_from_device.txt` |
| 5 | Fan speed | `00`–`03` | `01 60 A2` in `startup.txt` |
| 6 / 7 | **Display brightness** | `00` off, `64` on | `01 05 A1` in `display_on_off.txt` |
| 7 / 6 | Transient flag | `01` for a few seconds after any command | [#60](https://github.com/tuct/levoit/issues/60) |
| 8 | unused | constant per unit (`00` on 2.0.11, `01` on 4.0.34) | — |
| 9 | unused | `00` in every frame of every capture | — |
| 10 | **Child lock** | `00` / `01` | `01 00 D1` in `childlock.txt` |
| 11 | **Night light** | `00` off, `32` mid, `64` full | `01 03 A0` in `nightlight.txt` |

#### The display pair swaps between firmware versions

Bytes 6 and 7 are a pair. One byte holds the **display brightness** (`0x00` /
`0x64`, exactly the value that `01 05 A1` writes). The other byte is a
**transient flag**. It becomes `0x01` for a few seconds after any command. The
position of each byte **depends on the MCU firmware**:

| MCU FW | Unit | Brightness | Transient |
|--------|------|-----------|-----------|
| 2.0.11 | Core 200S | byte **6** | byte 7 |
| 4.0.34 | Core 200S Plus (`lap-c201s-musw`) | byte **7** | byte 6 |

```
display on,  2.0.11 : 0B 00 02 01 00 03 | 64 01 | 00 00 01 00
display on,  4.0.34 : 22 00 04 01 00 03 | 01 64 | 01 00 00 00
display off, both   : .. .. .. 01 00 03 | 00 00 | .. .. .. ..
```

For this reason, the component matches on the **value** `0x64` across both
bytes, not on a position. This handles the two layouts. The component does not
have to detect the firmware version.

The transient flag also makes a short capture misleading. A display toggle
sets the brightness byte *and* trips the flag in the same frame. Thus the two
bytes look locked together until you watch for a few seconds longer.

### Filter life is not in the status frame

This note is here because this error caused a wrong release. Byte 6 is at
`0x64` (100) in every frame. Thus it looks exactly like a filter percentage.
Also, the stock app showed 100% at that time.

Byte 6 is not a filter percentage. The app showed **99%** during the
`filter_99.txt` capture. This capture covers a full module boot, with the
module's own `01 61 40` status query. Byte 6 still came back `0x64`. The value
`0x63` is not in the file. No other message in any capture carries a filter
percentage or a runtime counter. Then `display_on_off.txt` showed byte 6
tracking the display command directly.

Thus the **stock Wi-Fi module** and the cloud keep the percentage that the app
shows, not the MCU. For this reason, ESPHome calculates its own percentage from
accumulated CADR, the same as on every other model.

But the MCU does monitor the filter. It never reports a number. This device has
**three independent filter counters**:

| Counter | Owner | Visible as | Reset by |
|---------|-------|------------|----------|
| Percentage shown in the VeSync app | Stock Wi-Fi module + cloud | the app only | the app |
| Internal filter timer | **MCU** | the red filter light on the unit | the panel button, or `01 E4 A5 00` |
| CADR estimate | ESPHome | `filter_life_left` | Reset Filter Stats |

Units that run ESPHome instead of the original module confirm the MCU's own
timer. On these units, the red filter light still comes on after a few months.
ESPHome has no code path that lights it. ESPHome uses that LED only to signal
the Wi-Fi state during boot. It stops when Wi-Fi connects. Thus the MCU itself
decides when the filter is due. It reports that decision only as a lamp, never
as a value on the UART.

Reset Filter Stats clears the ESPHome estimate. Through `01 E4 A5`, it also
clears the MCU's timer and its light.

### Commands seen from the stock module

Only the payloads in the middle column appear in the captures. Some commands
occur in only one of their states in the captures. For these, the meaning comes
from the existing command table of the component and is not proven here. This
difference is important. To assume the unseen half is exactly how the byte 6
mistake happened.

| Message type | Payloads observed | Meaning |
|--------------|-------------------|---------|
| `01 61 40` | *(empty)* | Query status |
| `01 00 A0` | `01` | Power on. `00` for off is assumed, not seen |
| `01 60 A2` | `00 01 02`, `00 01 03` | Set fan speed (`00 01 <speed>`) |
| `01 05 A1` | `00`, `64` | Display off / on — both states seen |
| `01 00 D1` | `00`, `01` | Child lock off / on — both states seen |
| `01 03 A0` | `00 00`, `00 32`, `00 64` | Night light off / mid / full — all three seen |
| `01 29 A1` | `00 F4 01 F4 01 00`, `01 7D 00 7D 00 00` | Wi-Fi LED, `<mode> <on_ms LE16> <off_ms LE16> 00`. Off with 500/500 ms and on with 125/125 ms; the blinking variant (`02 …`) was not seen |
| `01 E2 A5` | `00` | Named "filter LED off" in the component; only this payload was ever sent, always shortly after boot, so the name is unverified |
| `01 E4 A5` | `00` | Reset the MCU filter counter, sent when the filter was reset in the app. The MCU sends the same type back with `01`. Refer to the section below |

### Reported symptoms, and which fix covers them

The symptoms are from [#60](https://github.com/tuct/levoit/issues/60). The
reports come from several units and firmware versions: Core 200S, Core 200S-P
and Core 200S Plus, MCU 1.1.23, 2.0.11 and 4.0.34.

| Symptom | Cause |
|---------|-------|
| **Filter life stuck at exactly 100%**, for months | Per-minute CADR accumulation truncated to zero at low speeds |
| **A "downward staircase"** instead of the smooth slope a Core 400S shows | Same truncation: nothing accrues on speed 1, whole units jump on speeds 2–3 |
| **Filter life reads 0.0% or 1.0%**, flipping with the display | The 1.5.0 pre-release published byte 6 as a filter percentage. On 4.0.34 byte 6 is the transient flag, so the sensor reported its `0`/`1` |
| **Filter Low shows "Problem"** on a new filter | Follows from the 0.0% above |
| **Panel filter reset does nothing in HA** | The inbound `01 E4 A5` push was not handled |
| **HA's Reset Filter button does not clear the unit's red light** | There was no `resetFilter` implementation for Core models at all |

That thread also gives a useful independent check. **Current CADR** read
125 / 83 / 41 m³/h at speeds 3 / 2 / 1. That is `167 × speed ÷ 4`. This
confirms the wrong 4-speed divisor on a 3-speed unit. It also confirms that the
41 m³/h at speed 1, divided by 60, truncates to zero.

### The MCU pushes a filter reset (`01 E4 A5`)

`01 E4 A5` travels **both ways**. The reverse direction is the more interesting
one. From `filter_from_device.txt`, with a filter reset from the button on the
unit, not from the app:

```
12.755  MCU -> module   typ=22   01 E4 A5   01     unsolicited push
12.761  module -> MCU   typ=52   01 E4 A5          plain ack
```

**The payload is not a reliable marker.** MCU 2.0.11 pushes `01`, but 4.0.34
pushes `00` ([#60](https://github.com/tuct/levoit/issues/60)). Only the
direction identifies the event. Our own reset leaves as a `0x22`, and the MCU
answers with a `0x12`. Thus any **inbound** `0x22` of this type came from the
button on the unit. The component keys on the direction, not on the payload.

Thus the MCU reports the event as a normal `0x22` request. The module
acknowledges it like any other request. ESPHome handles this event: a panel
filter reset also clears the ESP-side CADR counters. Thus the sensor follows
the button on the unit.

This is also the only filter-related message that the MCU ever originates. It
carries no percentage, only the fact that a reset happened.

### Still unexplained

* **Byte 7.** In `display_on_off.txt`, it moved together with byte 6 under
  `01 05 A1`. Thus it looked like a display flag. It is not that simple. In
  `filter_from_device.txt`, byte 6 goes `00` → `64`, but byte 7 stays `00`
  throughout. `filter_99.txt` also shows `64`/`00`. The display command writes
  byte 6, so byte 6 drives the Display switch. Byte 7 stays undecoded.
* **The `0B` on the reply** to a module-initiated `01 E4 A5`, where every other
  acknowledgement in every capture is empty.
* **Byte 6 changing with no command on the wire**, seen in
  `filter_from_device.txt` around the button presses. This is consistent with
  byte 6 reflecting the actual display state, not a stored setting.
