[← Back to the project README](../README.md)

# Capturing and decoding a UART dump

This page tells you how to record the MCU↔module conversation on a device.
This is step 2 of [Adding a new device](./adding-a-new-device.md). It is also
the starting point to support a new model or firmware revision.

### Capturing a UART Dump

The ESP32 and MCU communicate over UART at **115200 baud, 8N1**. The Levoit
Classic 300S, LV600S and OasisMist 450S use **9600 baud, 8N1**. Refer to [Levoit UART Protocol Details](../LEVOIT_UART.md) for a full description of the packet format. To capture traffic:

> Refer to the individual device README for the teardown steps, PCB photos, and the exact solder points for your model.

1. Open the device.
2. Find the correct solder points. Refer to the individual device README for the exact pads.
   > **Note:** You use the debug pin header RX/TX pins to flash the ESP32. They are **not** the UART line between the ESP32 and the MCU. Connect to the dedicated ESP↔MCU communication pads (test points or vias near the ESP32), not to the header.
3. Connect a logic analyzer to both the **ESP TX** and **MCU TX** lines, with a shared GND.
4. In **Saleae Logic 2**, add an **Async Serial** analyzer on each channel:
   - Baud rate: `115200` (`9600` for the Classic 300S, LV600S and OasisMist 450S)
   - Bits per frame: `8`
   - Stop bits: `1`
   - No parity
5. Power on the device.
6. Capture a separate, clearly labelled dump for each action. With one action in each capture, it is much easier to find which bytes correspond to which command:

   | Dump | Action |
   |------|--------|
   | `bootup` | Power on → wait until Wi-Fi connects and the app shows online |
   | `speed_1-4_app` | Switch through fan speeds 1 → 2 → 3 → 4 with the **app** |
   | `speed_1-4_device` | Switch through fan speeds 1 → 2 → 3 → 4 with the **physical buttons** |
   | `mode_app` | Switch through all modes (Manual / Auto / Sleep / Pet) with the **app** |
   | `mode_device` | Switch through all modes with the **physical buttons** |
   | `auto_mode` | Switch through all auto mode sub-options (for example Default / Quiet / Room Size) |
   | `display_on_off` | Toggle the display on and off |
   | `child_lock` | Enable and disable child lock |
   | `timer` | Set a timer with the app |
   | `filter_reset` | Reset filter stats |
   | *(model-specific)* | Any unique features, for example lights, white noise, CO₂ sensor |

   Label each file clearly (for example `core300s_2.0.11_speed_app.txt`).

   > **Example:** Refer to [`devices/levoit-sprout/uart/uart_dumps`](../devices/levoit-sprout/uart/uart_dumps) for a real Sprout dump. It covers boot, speed switching, light modes, and white noise. Each section has a label with the action that it shows.

7. In Logic 2, use **Export Data** → export the analyzer results as a text/CSV file (not the `.sal` session). A plain text file with the decoded HLA output is sufficient.

### Capturing without a logic analyzer

A spare ESP32 can record the two lines instead of a logic analyzer. The
[UART listener](../tools/uart-listener/README.md) receives only, so the
module keeps control of the device. It gives each frame its start time, and
it writes the same text format as the decoded Logic 2 captures. Use it for
long recordings, or if you do not have a logic analyzer.

The listener is for all Levoit devices, at 115200 and 9600 baud. It also records
the bytes of other devices. You can start with the capture and flash the same
ESP32 with the device config later. Refer to
[Capture first, flash the ESP later](../tools/uart-listener/README.md#capture-first-flash-the-esp-later).

### Decoding with the Logic 2 HLA

The folder [`logic2/levoit_uart/`](../logic2/levoit_uart/) contains a High-Level Analyzer for the Levoit UART protocol.

**Install:**
1. Open Logic 2 → **Extensions** (puzzle icon) → **Load Existing Extension**
2. Select the `logic2/levoit_uart/` folder

**Use:**
1. Add an **Async Serial** analyzer on the **ESP TX** channel (115200 baud, 8N1). This channel carries the ESP→MCU traffic.
2. Add a second **Async Serial** analyzer on the **MCU TX** channel. This channel carries the MCU→ESP traffic.
3. Add a **Levoit UART Extractor** HLA on top of the first Async Serial.
4. Set its **Channel** to `ESP->MCU`.
5. Add a second **Levoit UART Extractor** HLA on top of the second Async Serial.
6. Set its **Channel** to `MCU->ESP`.

The decoded packets appear as: `[MCU->ESP] RESP(0x52) |  CMD=01 40 41  |  PAY=00 01 ...`

Both HLAs run side by side, so that you can see the full request/response exchange in one view.

Refer to [`logic2/levoit_uart/README.md`](../logic2/levoit_uart/README.md) for full details.
