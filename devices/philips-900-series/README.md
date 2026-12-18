[← Back](../../README.md)
# Philips Series 900 Air Purifier — AC0950 / AC0951

> ✅ **Working on hardware.** An **AC0951** runs an ESP32-C3 on the MCU
> link with the [`philips`](../../components/philips) component. It is fully local.
>
> The MCU↔module link uses the *same* protocol that the component already uses for
> the AC0650/AC0651. It is 115200 8N1, with an almost identical datapoint map.
> The decode comes from the logic-analyzer captures in [`captures/`](./captures).
> Every write frame is checked byte-for-byte against them. Refer to
> [Protocol](./PROTOCOL.md#protocol--decoded-from-the-captures).
>
> ⚠️ The **AC0950** is still unverified. Every capture and the working install
> are from an AC0951. The AC0950 has never been observed.

The goal for these units is the same as for the
[600-series](../philips-600-series). You **disable the original module and drive
the purifier's MCU from your own ESP32** over the internal UART. The result is
fully local, with no cloud and no vendor firmware left in the loop.

The route is to add your own ESP32 ([step 4](#4-add-your-own-esp32-recommended)).
The [install guide](../../docs/installing.md) gives the steps that are the same
for all devices. This page gives the steps that are particular to the 900 series.

## Quick Facts

| Item | Value |
|------|-------|
| Models | AC0950, AC0951 |
| Brand | Philips (Versuni) |
| Original module | **MXCHIP EMC6069-P** — 2.4 GHz Wi-Fi + BLE, FCC ID [`P53-EMC6069`](https://fccid.io/P53-EMC6069) |
| Module form | Blue castellated daughterboard (`EMC6069-HF`), soldered to the main PCB |
| Main MCU | Unmarked QFP, centre of the board — part number still unidentified |
| MCU link | ✅ UART, **115200 8N1**, **3.3 V** — verified; same `FE FF` framing as the 600 series |
| MCU firmware | `0.3.3` (module firmware `0.8.6`) |
| Internal model string | `AC0951/13`, codename **`Unicorn`** |
| ESPHome support | ✅ [`philips`](../../components/philips) (`model: AC0951` — confirmed on hardware; `AC0950` untested) |
| Stock local control | ✅ CoAP (`AWS_Philips_AIR`) without opening the case |

## Features

The 900 has the 600-series entities ([Features](../philips-600-series/README.md#features))
and the entities below. [`common.yaml`](./common.yaml) and the per-model yamls
list them.

### Entities the 900 adds

| Platform | `type` | Datapoint |
|----------|--------|-----------|
| `switch` | `child_lock` | `0x03` |
| `switch` | `beep` | `0x30` (written as `0` / `100`, not `0` / `1`) |
| `select` | `display_brightness` | `0x04` — `off` / `low` / `bright` |
| `number` | `timer` | `0x10` — hours, `0` (off) to `12` |
| `sensor` | `timer_remaining` | `0x11` — minutes left, MCU-counted, read-only |

The 900 also has the 600-series **`standby_sensor`** switch (DP `0x34`).
This switch keeps the particulate sensor measuring when the unit is on standby.
Thus, PM2.5 and the allergen index stay live with the fan off. It is an AC0951-only
feature, so it is in
[`philips-ac0951-c3_dev.yaml`](./philips-ac0951-c3_dev.yaml) and not in
[`common.yaml`](./common.yaml). The AC0950 has no PM sensor to keep running.

Two behaviours are important when you read those entities back:

- **Display brightness reads `off` whenever the unit is powered off**, because
  the MCU sets DP `0x04` to zero together with the power. It means "the user turned
  the display off" only when DP `0x02` is `1`.
- **Physical button presses never produce a SET**, so the component must poll
  group `0x03` to detect them. There is nothing to subscribe to.

## Component support

[`components/philips`](../../components/philips) implements `AC0950` / `AC0951`.
Set `model:`. The rest is the same as for the 600 series. Every write frame that
the component sends is checked byte-for-byte against the captures in
[`captures/`](./captures). An **AC0951 is confirmed running it on hardware**.

### What differs from the 600 series

| | 600 series | 900 series |
|---|---|---|
| Medium fan mode (DP `0x0C`) | `0x01` | **`0x13`** |
| HEPA total (filter reset) | `4800` (`00 00 12 C0`) | **`9600`** (`00 00 25 80`) |
| Extra datapoints | — | child lock, beep, display brightness, sleep timer |
| Status TLV types | `0x73` string | `0x73` string **+ `0x74` blob** |

Everything else is identical: framing, CRC, command IDs, power, sleep/turbo/auto,
filters, PM2.5, allergen index and standby sensor.

### Still unknown

- If the **AC0950** has other differences than that it does not report `0x20`/`0x21`.
  Every capture is from an AC0951. The AC0950 support is an assumption, modelled
  on the AC0650/AC0651 split.
- What `DP 0x0A`, `0x2A`–`0x2C`, `0x36` and `0x40` are. They never change. Thus,
  they can be config constants, and it is possible that observation cannot identify them at all.
- Where the **ambient-light sensor** is reported, if it is reported at all.

## 1. Build the firmware

**With Home Assistant (recommended):** [Levoit ESPHome](https://github.com/tuct/levoit-esphome-ha)
→ *Add device* → **Philips 900 series** (AC0950) → Seeed XIAO ESP32-C3 or
Seeed XIAO ESP32-S3. There is no Home Assistant template for the AC0951 yet. Build it
manually. [Step by step](../../docs/installing.md#with-home-assistant-recommended).

**Manually:** use the files in this folder. Build them with the ESPHome CLI, or paste
them into the Device Builder. [Step by step](../../docs/installing.md#manually).

| Model | Board | ESPHome CLI | Device Builder / web builder |
|-------|-------|-------------|------------------------------|
| AC0950 | Seeed XIAO ESP32-C3 | [`philips-ac0950.yaml`](./philips-ac0950.yaml) | [`philips-ac0950-builder.yaml`](./philips-ac0950-builder.yaml) |
| AC0950 | Seeed XIAO ESP32-S3 | [`philips-ac0950-s3.yaml`](./philips-ac0950-s3.yaml) | [`philips-ac0950-builder-s3.yaml`](./philips-ac0950-builder-s3.yaml) |
| AC0951 | Seeed XIAO ESP32-C3 | [`philips-ac0951-c3_dev.yaml`](./philips-ac0951-c3_dev.yaml) | — |
| — (passive UART sniffer) | Seeed XIAO ESP32-C3 | [`philips-900-uart-sniffer.yaml`](./philips-900-uart-sniffer.yaml) | — |

```bash
esphome run philips-ac0951-c3_dev.yaml
```

## 2. Disassembly

> ⚠️ **Unplug the unit first.** Part of the control board is on mains.

You do not remove screws to start. The arrangement is the same as on the
[600 series](../philips-600-series/README.md#2-disassembly).

1. **Twist the top cap counter-clockwise** (to the left).
2. Lift off the top cap. This exposes the control PCB.

## 3. Flash the original ESP32

This is not an option so far. The original module is an MXCHIP `EMC6069-P`.
MXCHIP does not publish its silicon, so nobody can yet say if you can reflash it.
For now, the working assumption is the same as for the 600 series. **Add an ESP32
and park the original module**, in place of a reflash. For details, refer to
[What the teardown answered](./PROTOCOL.md#what-the-teardown-answered).

## 4. Add your own ESP32 (recommended)

> ⚠️ **Unplug the unit first.** Part of the control board is on mains.
>
> ✅ **This has been done and works** on an AC0951. The photos below show that
> install. The pads, the pin assignment and the parking method are all the same as in that install.

The method is the same as on the [600 series](../philips-600-series). Park the
original module. Then let your own ESP32 talk to the purifier's MCU over the
internal UART.

**Recommended modules:**
- [Seeed XIAO ESP32-S3](https://www.seeedstudio.com/XIAO-ESP32S3-p-5627.html?sensecap_affiliate=3gGMlPv&referring_service=link)
- [Seeed XIAO ESP32-C3](https://www.seeedstudio.com/Seeed-XIAO-ESP32C3-p-5431.html?sensecap_affiliate=3gGMlPv&referring_service=link)

The table shows each board from the top. Under each board, a view from below shows
the pins that this model's configs use. RX (from the MCU's TX) is green. TX (to
the MCU's RX) is purple.

<table>
<tr><th><a href="https://www.seeedstudio.com/XIAO-ESP32S3-p-5627.html?sensecap_affiliate=3gGMlPv&referring_service=link">Seeed XIAO ESP32-S3</a></th><th><a href="https://www.seeedstudio.com/Seeed-XIAO-ESP32C3-p-5431.html?sensecap_affiliate=3gGMlPv&referring_service=link">Seeed XIAO ESP32-C3</a></th></tr>
<tr>
<td align="center"><a href="https://www.seeedstudio.com/XIAO-ESP32S3-p-5627.html?sensecap_affiliate=3gGMlPv&referring_service=link"><img src="../../docs/images/xiao/xiao-esp32s3.jpg" width="150" alt="Seeed XIAO ESP32-S3, top"></a></td>
<td align="center"><a href="https://www.seeedstudio.com/Seeed-XIAO-ESP32C3-p-5431.html?sensecap_affiliate=3gGMlPv&referring_service=link"><img src="../../docs/images/xiao/xiao-esp32c3.jpg" width="150" alt="Seeed XIAO ESP32-C3, top"></a></td>
</tr>
<tr>
<td align="center"><img src="../../docs/images/xiao/xiao-esp32s3-pins-rx44-tx9.jpg" width="300" alt="XIAO ESP32-S3 pins from below: D7 (GPIO44) RX, D10 (GPIO9) TX"></td>
<td align="center"><img src="../../docs/images/xiao/xiao-esp32c3-pins-rx20-tx10.jpg" width="300" alt="XIAO ESP32-C3 pins from below: D7 (GPIO20) RX, D10 (GPIO10) TX"></td>
</tr>
</table>

All the connection points are on the **top edge of the MXCHIP module**:

<img src="./images/mxchip_emc6069_pins.jpg" width="420" alt="Annotated MXCHIP pads: +5V and GND on the header, A/B UART pair and C reset">

| Marked | What it is | Goes to |
|--------|-----------|---------|
| `+5V` | 5 V rail, on the 4-pin through-hole header up and left of the module | ESP32 `5V` / `VIN` |
| `GND` | ground, same header | ESP32 `GND` |
| **A** | UART, **MCU → module** (carries `STATUS`) | ESP32 `RX` |
| **B** | UART, **module → MCU** (carries `HS1` / `QUERY` / `SET`) | ESP32 `TX` |
| **C** | module **reset / enable**, 10k pull-up on the PCB | tie to GND to park the original module |

### Which of A and B is which

The captures show this:

- **A carries MCU → module** — the `STATUS` (`cmd 0x0007`) frames. It is the
  **MCU's TX**, so it goes to the **ESP32's RX**.
- **B carries module → MCU** — `HS1` / `QUERY` / `SET` (`0x0001` / `0x0004` /
  `0x0003`). It is the **MCU's RX**, so it goes to the **ESP32's TX**.

You can confirm this again on your own board. This is a good idea, because a
different revision can route the lines differently. To do this:

1. Keep the original module fitted and running.
2. Probe both lines read-only (refer to
   [Capturing the UART](./PROTOCOL.md#capturing-the-uart)).
3. Look at the payloads, not at the probe order. The line that sends `STATUS` is
   always the MCU's TX.

You cannot trust the probe order. `cap1` and `cap2` came out with the analyzer
channels swapped. That is why the decoder labels in `cap1.txt` are inverted.

### Parking the stock module

The ESP32 and the MXCHIP module cannot both drive the MCU's RX line. Pad **C** is
the module's reset/enable. **Hold it low** so the module stays fitted but silent.
The 600 series uses the same method on the original ESP32's `EN` pin.

**A 10k resistor on the PCB pulls C up** (measured). This decides how to
hold C low:

**Use a plain wire to GND.** This is the method used here, and it works. With
a 10k pull-up and nothing else that drives the net, the wire sinks only
`3.3 V / 10k ≈ 0.33 mA`. There is nothing to protect against, so a series
resistor gives no benefit.

**Do not copy the 600 series' ~10k here.** That value works on the 600's ESP32
`EN` pin. But with this board's 10k pull-up, it would form an even divider and
leave C at ~1.65 V. That is squarely in the indeterminate band, where the module
can fail to stay in reset at all. If you want a resistor and not a hard tie, it must
be **≤ 3.3 kΩ**. Then C goes below the ~0.8 V that a 3.3 V input needs to read low.
1 kΩ gives ~0.3 V with plenty of margin.

You can also drive C from a spare ESP32 GPIO (output-low). This lets you release
the module without unsoldering.

Do not connect your ESP32's TX until C is held low. Until then, treat the setup as
receive-only. Two drivers on the MCU's RX line is the one wiring mistake that
can damage something.

### Wiring

```
        ESP32-C3                 AC0951 control board
        --------                 --------------------
  5V / VIN  <--------------------  +5V  (4-pin header)
       GND  <-------------------->  GND  (4-pin header)
  RX GPIO20 <--------------------  A    (MCU TX — STATUS frames)
  TX GPIO10 -------------------->  B    (MCU RX)
                                    C  ---> GND  (parks the stock module)
```

<img src="./images/xiao_esp32c3.jpg" width="420" alt="Seeed XIAO ESP32-C3 with its external antenna">

The configs here assume a **Seeed XIAO ESP32-C3**. On that board:

| XIAO pad | GPIO | Purpose | Board pad |
|----------|------|---------|-----------|
| `5V` | — | supply in (through the onboard regulator) | `+5V` header |
| `GND` | — | ground | `GND` header |
| `D7` | `GPIO20` | UART **RX** | **A** (MCU TX) |
| `D10` | `GPIO10` | UART **TX** | **B** (MCU RX) |
| any free pad, for example `D0` | `GPIO2` | *optional* — hold **C** low from software | **C** |

Conveniently, **all four connections are on the same edge** of the XIAO. That
side runs `5V`, `GND`, `3V3`, `D10`, `D9`, `D8`, `D7` from top to bottom. Thus,
power, ground and both UART lines come off one row.

These are the defaults in
[`philips-ac0951-c3_dev.yaml`](./philips-ac0951-c3_dev.yaml)
(`rx_pin: GPIO20` / `tx_pin: GPIO10`).

`GPIO20` is the C3's **default UART0 RX**. That is why
[`common.yaml`](./common.yaml) moves the logger to `USB_SERIAL_JTAG`. If it did not,
the log output would fight the MCU on the same wire. TX deliberately uses
`GPIO10`, not `GPIO21` (UART0 TX). This keeps `D6` free. More importantly, it
avoids `D8`/`D9`, which are **strapping pins** on the C3. `D9` is also the BOOT
button. A line held low there at reset puts the board into serial-download mode.
The board then does not run your firmware.

You need the optional GPIO for **C** only if you want to release the original module
without unsoldering. So far, the install uses a wire straight to GND.

**A and B are 3.3 V logic — measured, not assumed.** Thus, they connect straight to
an ESP32-C3 GPIO with no level shifting. (Only the `+5V` header pad is 5 V. It
goes to the XIAO's `5V` pin, never to a GPIO.)

These diagrams show the wiring on the board for each XIAO config:

![Wiring diagram for a Seeed XIAO ESP32-C3: 5 V from +5V on the 4-pin header to 5V, GND on the 4-pin header to GND, pad A (MCU TX) to D7 (RX), D10 (TX) to pad B (MCU RX), and EN to GND (header)](images/wiring-xiao-c3.jpg)

![Wiring diagram for a Seeed XIAO ESP32-S3: 5 V from +5V on the 4-pin header to 5V, GND on the 4-pin header to GND, pad A (MCU TX) to D7 (RX), D10 (TX) to pad B (MCU RX), and EN to GND (header)](images/wiring-xiao-s3.jpg)

[`tools/wiring_diagrams.py`](../../tools/wiring_diagrams.py) makes the diagrams
from [`wiring.json`](wiring.json). Each diagram names the board revision that it shows.

### The install

These photos show the install on the AC0951, from start to finish. The MXCHIP module
stays soldered in place. Only pad **C** connects to GND to keep the module quiet.

<img src="./images/install_01.jpg" width="420" alt="ESP32-C3 wired to the control board">

<img src="./images/install_02.jpg" width="420" alt="Wiring, wider view">

The ESP32-C3 fits into the cavity above the fan, with the antenna clear of the
board. Route the wires so that the cap does not pinch them when you put it back on.

<img src="./images/install_03.jpg" width="420" alt="ESP32-C3 positioned in the housing">

<img src="./images/install_04.jpg" width="420" alt="Board and ESP seated">

<img src="./images/install_05.jpg" width="420" alt="Wire routing before closing up">

<img src="./images/install_06.jpg" width="420" alt="Ready to close">

### Then flash

1. Flash the config for your model and board:
   - [`philips-ac0951-c3_dev.yaml`](./philips-ac0951-c3_dev.yaml).
   - Or [`philips-ac0950.yaml`](./philips-ac0950.yaml) for the non-sensor model. In
     the ESPHome Device Builder, use [`philips-ac0950-builder.yaml`](./philips-ac0950-builder.yaml).
   - With a **Seeed XIAO ESP32-S3** instead of a C3:
     [`philips-ac0950-s3.yaml`](./philips-ac0950-s3.yaml) / [`philips-ac0950-builder-s3.yaml`](./philips-ac0950-builder-s3.yaml).
     Use the same pads (D7 = pad A, D10 = pad B; GPIO44 / GPIO9 on the S3). Untested.
2. Watch the log. `MCU link up` means that the handshake completed. If it does not
   appear, refer to [Boot sequence](./PROTOCOL.md#boot-sequence). The original module's *first*
   handshake attempt reliably fails. Only the second attempt succeeds, approximately two
   minutes later. Thus, the component retries. It does not assume that the first `HS1`
   receives an answer.

For more information, refer to
[Wiring, parking the original, strapping pins](../../docs/installing.md#4-add-your-own-esp32)
in the install guide.

## 5. Assembly

### Refitting the top cap — watch the orientation

The cap goes back on in only one way. The slats around the inner ring are evenly
spaced **except for one, which is noticeably wider**.

1. Align the wide slat with the matching gap on the housing.
2. Twist the cap clockwise to lock it.

<img src="./images/top_cap_orientation.jpg" width="420" alt="The wider slat that keys the top cap">

Do not push the cap if it resists. If the orientation is wrong, the cap does not seat.
No force is necessary in either orientation. Back off and check the wide slat again.

### Running

<img src="./images/installed_running.jpg" width="420" alt="The AC0951 reassembled and running">

Refer to [What to check](../../docs/installing.md#5-assembly) after you connect power.

## Other routes

Without opening the case, you can run an AC0950/AC0951 on stock firmware
cloud-free over local CoAP. Refer to
[Cloud-free without ESPHome](../../docs/philips-coap.md)
in the docs.

## Hardware & protocol notes

[PROTOCOL.md](./PROTOCOL.md) has these notes:

- The reverse-engineering log
- What the teardown answered
- Board observations
- The protocol as decoded from the captures
- How to capture the UART
- The list of captures

## Files

| File | Status | Purpose |
|------|--------|---------|
| [`philips-900-uart-sniffer.yaml`](./philips-900-uart-sniffer.yaml) | ✅ usable | Passive UART capture in both directions, with the original module left running. Use it to check the pads again on another board revision and to capture unmapped datapoints. Not a purifier config; use the board configs below |
| [`common.yaml`](./common.yaml) | ✅ | Shared entity config |
| [`philips-ac0950.yaml`](./philips-ac0950.yaml) | ⚠️ untested | AC0950 board config — same protocol assumed, never verified |
| [`philips-ac0950-s3.yaml`](./philips-ac0950-s3.yaml) | ⚠️ untested | AC0950 on a Seeed XIAO ESP32-S3 — same pads (D7 / D10) as the C3 config |
| [`philips-ac0950-builder.yaml`](./philips-ac0950-builder.yaml), [`philips-ac0950-builder-s3.yaml`](./philips-ac0950-builder-s3.yaml) | ⚠️ untested | The two AC0950 configs with everything inlined, for the Device Builder / web builder; generated, do not edit |
| [`philips-ac0951-c3_dev.yaml`](./philips-ac0951-c3_dev.yaml) | ✅ working | AC0951 board config; adds PM2.5, allergen index and the standby-sensor switch |
| [`secrets-example.yaml`](./secrets-example.yaml) | ✅ | Template — copy to `secrets.yaml` |
| [`captures/`](./captures) | — | UART captures — refer to [Captures](./PROTOCOL.md#captures) |
| [`images/`](./images) | — | Teardown / PCB photos |
