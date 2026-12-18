[← Back](../README.md)

# Installing ESPHome on a purifier

This page gives the steps that all device guides share, in one location.
Each guide under [`devices/`](../devices/) uses the same order. It adds only
the data that is particular to its model: the screws, the pads, the board
revisions, the photos. Read the guide for your model first. Then refer to
this page for the details of a step.

1. [Build the firmware](#1-build-the-firmware): with Home Assistant
   (recommended) or manually
2. [Disassembly](#2-disassembly): open the unit and find the board
3. [Flash the original ESP32](#3-flash-the-original-esp32), **or**
4. [Add your own ESP32](#4-add-your-own-esp32) and leave the original in place
5. [Assembly](#5-assembly): close the unit and make sure that it comes online

[Back to stock](#back-to-stock) is at the end.

For the hardware-hack devices (LV-PUR131, LV-PUR131S, Mini), you replace or
modify the board instead of steps 3 and 4. Their own guides describe that part.

## Choosing a route

| | **Add your own ESP32** (recommended) | **Flash the original ESP32** |
|---|---|---|
| What | A small ESP32 of your own, wired to the MCU's UART; the original ESP stays on the board, held in reset | The purifier's own ESP32, flashed with ESPHome |
| Parts | A [Seeed XIAO ESP32-C3](https://www.seeedstudio.com/Seeed-XIAO-ESP32C3-p-5431.html?sensecap_affiliate=3gGMlPv&referring_service=link) or [XIAO ESP32-S3](https://www.seeedstudio.com/XIAO-ESP32S3-p-5627.html?sensecap_affiliate=3gGMlPv&referring_service=link) (or any ESP32 ESPHome supports) and four or five wires | A USB-UART adapter and wires to the board's pads |
| First flash | Over USB at your desk, before you install it | Over the board's UART pads, with the purifier open |
| A bad build | Affects only your ESP; flash it again over USB | Can keep the purifier offline until you open it again |
| Back to stock | Remove the wires; the stock firmware stays unchanged | Restore your backup over the pads |
| Locked modules | Works on every model | Only modules without secure boot (not the Philips AC0650) |

<table>
<tr><th><a href="https://www.seeedstudio.com/Seeed-XIAO-ESP32C3-p-5431.html?sensecap_affiliate=3gGMlPv&referring_service=link">Seeed XIAO ESP32-C3</a></th><th><a href="https://www.seeedstudio.com/XIAO-ESP32S3-p-5627.html?sensecap_affiliate=3gGMlPv&referring_service=link">Seeed XIAO ESP32-S3</a></th></tr>
<tr>
<td align="center"><a href="https://www.seeedstudio.com/Seeed-XIAO-ESP32C3-p-5431.html?sensecap_affiliate=3gGMlPv&referring_service=link"><img src="images/xiao/xiao-esp32c3.jpg" width="150" alt="Seeed XIAO ESP32-C3, top"></a></td>
<td align="center"><a href="https://www.seeedstudio.com/XIAO-ESP32S3-p-5627.html?sensecap_affiliate=3gGMlPv&referring_service=link"><img src="images/xiao/xiao-esp32s3.jpg" width="150" alt="Seeed XIAO ESP32-S3, top"></a></td>
</tr>
</table>

A third route keeps both ESPs on the UART. A two-position switch on the
original's `EN` selects which ESP runs. With this route, one movement of the
switch gives you the stock firmware for MCU updates. Operate the switch only
when the purifier is unplugged.

## 1. Build the firmware

Each device folder has one YAML file for each board. It also has a builder
file of each YAML file, with all content inlined:

| File | Board | Use it with |
|------|-------|-------------|
| `<model>.yaml` | the original ESP32 | ESPHome CLI, from a clone of this repo |
| `<model>-c3.yaml` | Seeed XIAO ESP32-C3 | ESPHome CLI |
| `<model>-s3.yaml` | Seeed XIAO ESP32-S3 | ESPHome CLI |
| `<model>-builder*.yaml` | the same three | ESPHome Device Builder or web builder: one file, no clone, no `!include` |

The builder files pull the component from the **`stable`** branch. This branch
moves to each new release. The device guide lists the files in its folder.

### With Home Assistant (recommended)

The [Levoit ESPHome](https://github.com/tuct/levoit-esphome-ha) integration
makes the config and builds it. After that, it keeps the device up to date. It
needs the **ESPHome Device Builder add-on** (Home Assistant OS or Supervised).

1. Install the integration:
   [setup steps](https://github.com/tuct/levoit-esphome-ha#installation).
2. Go to **Settings → Devices & services → Levoit ESPHome → Add device**, or
   select *Add device* on its sidebar page.
3. Select **New device** and the model.
4. Select the ESP: original, Seeed XIAO ESP32-C3, ESP32-C3 or Seeed XIAO
   ESP32-S3. For all other boards, select **Other ESP**. Then enter the
   ESPHome board name and the RX / TX pins.
5. The integration writes the config into the Device Builder. The config
   contains a new API encryption key and your Wi-Fi from the Device Builder's
   `secrets.yaml`. Then the integration compiles the config.
6. Flash the config one time over USB from the Device Builder: the config →
   **Install** → **Plug into this computer**. For your own ESP32, use its USB
   port. For the original ESP32, use a USB-UART adapter on the board's pads
   ([step 3](#3-flash-the-original-esp32)).
7. When the ESP connects to your Wi-Fi, the integration adds it to Home
   Assistant automatically. After that, new releases appear under
   **Settings → Updates** and install over the air.

For the template of each model, refer to
[supported models](https://github.com/tuct/levoit-esphome-ha#supported-models).
For a model without a template (the humidifiers, the hardware-hack devices),
build the firmware manually.

### Manually

**ESPHome Device Builder or web builder, no clone.**

1. Take the builder file for your board from the device folder.
2. Paste it into the ESPHome Device Builder, or upload it to the
   [ESPHome web builder](https://builder.esphome.io).
3. Add `wifi_ssid`, `wifi_password`, `wifi_ap_password`, `api_key` and
   `ota_password` to its `secrets.yaml`.

To build from each merge instead of each release, change `ref: stable` to
`ref: main` in your copy.

**ESPHome CLI, from a clone.**

1. In the device folder, copy `secrets-example.yaml` → `secrets.yaml`.
2. In `secrets.yaml`, enter your Wi-Fi and encryption key. Do not add
   `secrets.yaml` to commits.
3. If you operate more than one unit, change the device name in the YAML.
4. Compile:

   ```bash
   esphome compile levoit-core300s.yaml
   ```

5. Flash over USB (your own ESP32) or over the UART pads (the original). Give
   the port, or omit `--device` and ESPHome asks for it:

   ```bash
   esphome run levoit-core300s.yaml --device COM5
   ```

Refer to the [component README](../components/levoit/README.md) for the
minimum ESPHome version. If you build your own config, it also gives the UART
pins for each board.

## 2. Disassembly

Unplug the purifier first. The device guide gives the screws, clips and photos.

**Look at the board before you open anything.** Levoit's FCC filings are under
grantee [`2ARBY`](https://fccid.io/2ARBY) (Arovast Corporation). Most of them
include internal photos of the bare PCB. These photos are sufficient to find
the Wi-Fi module and the test pads. Examples:
[Core 200S](https://fccid.io/2ARBY-CORE-200S) ·
[Core 300S](https://fccid.io/2ARBY-CORE-300S) ·
[Core 600S](https://fccid.io/2ARBY-CORE600S) ·
[Sprout](https://fccid.io/2ARBY-B381S). The hyphenation is not consistent
(`CORE-300S` but `CORE600S`). Thus, browse the grantee index and do not guess
an ID.

Photograph each connector before you unplug it.

## 3. Flash the original ESP32

### Connect

1. Solder or clip wires to the original ESP32's **TX, RX, IO0, 3V3 and GND**.
   The device guide shows where. On some boards they are through-holes or a
   header.
2. Connect the wires to a 3.3 V USB-UART adapter: adapter TX → ESP RX,
   adapter RX → ESP TX.
3. Make sure that the purifier is unplugged from the mains.
4. Hold **IO0 to GND**.
5. Power the ESP32 from the adapter's 3V3. Keep IO0 at GND during power-up:
   this starts the bootloader.

### Back up the stock firmware

Do this before anything else. It is the only way back to stock on this route.

```bash
esptool read_flash 0 ALL levoit-core300s-backup.bin
```

Keep the file. On some boards, the backup can fail. If it fails, continue only
if you accept that there is no way back.

### Flash

Hold IO0 low again at power-up. Then flash the config from
[step 1](#1-build-the-firmware): **Install → Plug into this computer** in the
Device Builder, or

```bash
esphome run levoit-core300s.yaml --device COM5
```

Remove the IO0 wire, then power-cycle. In the log, make sure that the ESP
joins your Wi-Fi and that the MCU's status frames arrive. From now on, updates
go over the air.

## 4. Add your own ESP32

### Flash it first

Flash the config from [step 1](#1-build-the-firmware) over USB at your desk.
Make sure that the ESP joins your Wi-Fi before you install it in the purifier.

### Wire it in

| Connection | Notes |
|-----------|-------|
| `5V` or `3V3`, and `GND` | Tap the board's own supply; the device guide shows where |
| ESP `RX` ← MCU `TX` | The line that carries the status frames |
| ESP `TX` → MCU `RX` | The line that the original ESP32 transmits on |
| Original ESP32 `EN` → `GND` | Parks the original; refer to the text below |

The images show the XIAO pads from below. Each device guide shows the RX and
TX pads that its configs use.

<table>
<tr><th><a href="https://www.seeedstudio.com/Seeed-XIAO-ESP32C3-p-5431.html?sensecap_affiliate=3gGMlPv&referring_service=link">Seeed XIAO ESP32-C3</a></th><th><a href="https://www.seeedstudio.com/XIAO-ESP32S3-p-5627.html?sensecap_affiliate=3gGMlPv&referring_service=link">Seeed XIAO ESP32-S3</a></th></tr>
<tr>
<td align="center"><img src="images/xiao/xiao-esp32c3-pins.jpg" width="300" alt="Seeed XIAO ESP32-C3 pins from below: 5V, GND, 3V3, D10 to D7 on the left, D0 to D6 on the right, each D pad with its GPIO"></td>
<td align="center"><img src="images/xiao/xiao-esp32s3-pins.jpg" width="300" alt="Seeed XIAO ESP32-S3 pins from below: 5V, GND, 3V3, D10 to D7 on the left, D0 to D6 on the right, each D pad with its GPIO"></td>
</tr>
</table>

**Park the original ESP32.** Pull its `EN` (enable) pin to GND. The original
ESP32 stays soldered in place and stays in reset. You can reverse this change.
If you do not park it, both ESPs drive the same line. Before you choose a
resistor, check for an existing pull-up. With a 10k pull-up, a 10k pull-down
pulls the line only to half the rail. Then it can fail to hold reset. For more
data, refer to
[adding a new device](./adding-a-new-device.md#4-park-the-original-wi-fi-module).

**Watch the logic level and the strapping pins.** Measure the logic level
before you connect a GPIO directly. On an ESP32-C3, `GPIO8`/`GPIO9` are
strapping pins. `GPIO9` is usually the BOOT button. If a line holds `GPIO9`
low at reset, the board starts in download mode and does not run your firmware.

Insulate the board and every joint.

## 5. Assembly

Do the disassembly steps in the reverse order. The device guide tells you what
to be careful of on each model. In general:

- Route the new wires away from the fan and from screw posts. Then the halves
  cannot pinch a wire when they close.
- Attach your ESP32 with tape or a dab of hot glue on its insulated side. Then
  it cannot rattle against the board.
- Plug every connector back in where your photos show it.
- Do not overtighten screws into plastic.

Plug in the purifier. The ESP joins your Wi-Fi and appears in Home Assistant.
The log shows the MCU's status frames. If the ESP connects but no status
frames arrive, first make sure that RX and TX are not swapped. Also make sure
that the original ESP32 is parked.

## Back to stock

- **Your own ESP32:** unplug the purifier. Remove the wires of your ESP32 and
  the `EN` wire. The original ESP32 then runs the stock firmware again.
- **Original ESP32:** connect as in [step 3](#connect), with IO0 low. Then
  write the backup back to the ESP32:

  ```bash
  esptool erase_flash
  esptool write_flash 0x00 levoit-core300s-backup.bin
  ```
