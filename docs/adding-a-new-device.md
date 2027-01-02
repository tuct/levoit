[← Back to the project README](../README.md)

# Adding a new device

This page gives the end-to-end path to run ESPHome on an unsupported purifier or
humidifier. Most devices in this repo followed exactly these steps.

You do **not** have to do all of it. The hard part is a good UART dump. From
there, someone else can do the protocol decoding and the component work. Say so
in the issue.

> ⚠️ **Unplug the unit before you open it.** Part of the control board on most of
> these devices is at mains voltage.

---

## 1. Open the unit and look at the PCB

Answer this question first: **is there an ESP32 (or similar Wi-Fi module) that
talks to a separate MCU over UART?**

This whole repo relies on that two-chip split. The Wi-Fi module handles cloud
and app. A separate MCU runs the fan, sensors and display. The two chips talk
over a serial link. If the device has this design, you can almost certainly
convert it.

What to look for:

- **A Wi-Fi module** — a shielded can or a small daughterboard, often on one
  edge of the board. Note the marking (`ESP32-WROOM`, `ESP32-SOLO-1`,
  `MXCHIP EMC6069`, …). Photograph it.
- **A larger MCU** — usually an unmarked or obscure QFP near the centre.
- **Test pads or a header** between them. Manufacturers nearly always leave
  programming/debug pads. These pads are the easiest probe points.

If there is only one chip that does everything, or no obvious Wi-Fi module,
this approach does not work. The device then becomes a custom-hardware project.
That is still welcome, but it has a different shape (refer to the 🔴 *Custom HW*
rows in the README table).

Record what you find: board photos, chip markings, and any FCC ID on the module.

### Check the PCB before you open anything

Each radio device for sale in the US has an FCC filing. These filings
usually include **internal photos**: the manufacturer's own pictures of the bare
board. The photos often answer the ESP32-plus-MCU question. They also show the
Wi-Fi module and the location of the test pads. Use them *before* you buy a
device or take one apart.

Search [fccid.io](https://fccid.io) for the ID on the rating label of the device,
or browse by manufacturer:

| Grantee | Maker | Covers |
|---------|-------|--------|
| [`2ARBY`](https://fccid.io/2ARBY) | Arovast Corporation | **Levoit** / VeSync — purifiers *and* humidifiers |
| [`2AB22`](https://fccid.io/2AB22) | Vesync (US) Corporation | The newer **Levoit** filings, for example the Eleva and the Vital Pet Pro |
| [`P53`](https://fccid.io/P53) | MXCHIP | The Wi-Fi modules Philips uses, for example [`P53-EMC6069`](https://fccid.io/P53-EMC6069) |

Known Levoit filings, as examples of the naming:

| Device | FCC ID |
|--------|--------|
| Core 200S | [`2ARBY-CORE-200S`](https://fccid.io/2ARBY-CORE-200S) |
| Core 300S | [`2ARBY-CORE-300S`](https://fccid.io/2ARBY-CORE-300S) |
| Core 600S | [`2ARBY-CORE600S`](https://fccid.io/2ARBY-CORE600S) |
| Sprout air purifier | [`2ARBY-B851S`](https://fccid.io/2ARBY-B851S) |
| Dual 200S humidifier | [`2ARBY-DUAL200S`](https://fccid.io/2ARBY-DUAL200S) |
| OasisMist LV450S / LV600S | [`2ARBY-LV450S`](https://fccid.io/2ARBY-LV450S) · [`2ARBY-LV600S`](https://fccid.io/2ARBY-LV600S) |

The hyphenation is not consistent: `CORE-300S` but `CORE600S`. Do not guess an
ID from the model name. Use the [grantee index](https://fccid.io/2ARBY), or the
list of [supported and missing Levoit models](./missing-devices.md).

There are two caveats. Some internal photos are under **short-term
confidentiality**. They only appear months after the grant date. Schematics and
block diagrams are almost always permanently confidential. The Philips AC2889
filing is an example. Also, the photographed revision can be different from the
unit in your hands. Treat the filings as reconnaissance, not ground truth.

## 2. Identify the UART pins and capture dumps

Find the two lines between the Wi-Fi module and the MCU. Then record the traffic
on them in both directions as you operate the device.

- Series resistors clustered at the module's pads are the usual probe points.
- Probe **read-only** first, with the original module still fitted and running.
  The aim is to record its conversation with the MCU.
- Capture *both* directions. One line alone is not enough to reconstruct a
  protocol.

For the full method, including baud rate, the Logic 2 setup and the frame
decoder, refer to **[Capturing and decoding a UART dump](./capturing-uart.md)**.

No logic analyzer? The ESP32 that you add in step 5 can record the dumps first.
Refer to [Capture first, flash the ESP later](../tools/uart-listener/README.md#capture-first-flash-the-esp-later).

Where possible, capture one action in each dump. Give each dump a label. A file
named `filter_reset.txt` that contains exactly one filter reset is worth far
more than a long recording of everything. Contributors decoded the Philips 900
series and the Core 200S filter counter this way.

Useful dumps to take:

| Dump | Why |
|------|-----|
| Power-up / handshake | Shows how the link starts |
| Power on, then off | The most basic command pair |
| Each fan speed and mode | Maps the mode enum |
| Every toggle the app offers | One capture each: display, child lock, timer, … |
| Anything device-specific | Filter reset, sensor toggles, lights |

## 3. Decode the protocol and build firmware support

This is where the dumps turn into a component: frame format, checksum,
datapoint map, then the entity wiring.

**You can hand off this step.** Open an issue with your dumps and the device
details, and someone can continue from there. If you want to do it yourself, use
the existing components as the reference. [`levoit`](../components/levoit/README.md)
and [`philips`](../components/philips/README.md) both document their protocols.
The `devices/*/README.md` files show how contributors wrote up a decode.

Include with the dumps:

- The **MCU firmware version**, if the app shows one
- A list of everything the device can do — speeds, modes, sensors, lights,
  timers
- What the app displays, and its values at capture time. For example, the note
  *"The app shows 100% filter life right now"* identified the Core 200S filter
  byte.

## 4. Park the original Wi-Fi module

After your own ESP can drive the MCU, the original module must stop talking.
Otherwise, both modules drive the same line.

The usual method is to **pull the original module's `EN` (enable) pin to GND**.
This holds the module in reset, but it stays soldered in place. You remove
nothing, and you can reverse the change.

- On the Levoit boards this is the `EN` pin of the original ESP32.
- On the Philips 900 series it is a pad on the MXCHIP module. A plain wire holds
  it low. Refer to
  [that wiring guide](../devices/philips-900-series/README.md#parking-the-stock-module)
  for the measurement of the pull-up value and why that value matters.

Check for an existing pull-up before you choose a resistor. Against a 10k
pull-up, a 10k pull-down only reaches half the rail. It can fail to hold reset
at all.

Until you park the original module, keep your ESP's TX disconnected. Treat the
setup as receive-only.

## 5. Add your own ESP32

Wire the new board in:

| Connection | Notes |
|-----------|-------|
| `5V` / `3V3` and `GND` | Tap the board's own supply if it has a convenient header |
| ESP `RX` ← MCU `TX` | The line carrying status frames |
| ESP `TX` → MCU `RX` | The line the original module transmitted on |
| Original module `EN` → `GND` | Step 4 |

Watch the logic level. Measure it before you connect a GPIO directly.

Do not use strapping pins. On an ESP32-C3, `GPIO8`/`GPIO9` are strapping pins.
`GPIO9` is usually the BOOT button. A line that holds it low at reset puts the
board into download mode, so your firmware does not run.

Then flash a config that uses the component. Watch the log for the link to come
up.

## 6. Contribute it back

Open a pull request with:

- Board photos and chip markings
- The labelled UART dumps
- A `devices/<model>/` folder: example YAML, wiring notes, and a README
- Component changes, if you made them

Refer to [CONTRIBUTING.md](../CONTRIBUTING.md) for the mechanics. Use any
existing `devices/` folder as the shape to follow.

Partial contributions are useful. Photos and dumps alone are enough to start
work on a device.
