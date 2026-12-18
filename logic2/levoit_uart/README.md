# Levoit UART Extractor — Saleae Logic 2 HLA

A High-Level Analyzer (HLA) for Saleae Logic 2. It decodes the Levoit flat-TLV UART protocol of the Core 300S / 400S / 600S and Vital 100S / 200S air purifiers.

## Protocol

Packets start with `0xA5`. A message type byte, command bytes, a length byte, and a payload follow:

```
A5  <type>  <cmd0> <cmd1> <cmd2>  <len>  [payload...]  <checksum>
```

| Type byte | Label |
|-----------|-------|
| `0x22`    | SEND (ESP→MCU) |
| `0x12`    | ACKN (MCU→ESP, Core/Vital) |
| `0x52`    | RESP (MCU→ESP, Core 600S) |

The HLA shows decoded frames as:

```
[ESP->MCU] SEND(0x22) |  CMD=01 40 B0  |  PAY=01
```

## Installation

1. Open **Logic 2**.
2. Open **Extensions** (puzzle piece icon).
3. Click **Load Existing Extension**.
4. Select the `levoit_uart` folder (the folder that contains `extension.json`).

## Settings

| Setting | Options | Description |
|---------|---------|-------------|
| Channel | ESP->MCU / MCU->ESP / - | Labels each frame with the traffic direction |
| Include Raw Bytes | No / Yes | Appends the full raw hex bytes to each frame |

## Usage

1. Find the correct solder points on the PCB. Refer to the device README for the exact pads.
   > **Note:** The RX/TX pins of the debug pin header are for flashing the ESP32. They are **not** the UART line between the ESP32 and the MCU. Connect to the dedicated ESP↔MCU communication pads (test points or vias near the ESP32), not to the header.
2. Connect a logic analyzer to the **ESP TX** and **MCU TX** lines, with shared GND.
3. Capture UART traffic at **115200 baud, 8N1**.
4. Add an **Async Serial** analyzer on the **ESP TX** channel (115200 baud, 8N1).
5. Add a second **Async Serial** analyzer on the **MCU TX** channel.
6. Add a **Levoit UART Extractor** HLA on top of the first Async Serial.
7. Set its **Channel** to `ESP->MCU`.
8. Add a second **Levoit UART Extractor** HLA on top of the second Async Serial.
9. Set its **Channel** to `MCU->ESP`.

The two HLAs run side by side. Thus you can see the full request/response exchange in one view.

## What to Capture

Capture a separate dump with a clear label for each action. With one action in each capture, it is much easier to find which bytes belong to which command:

| Dump | Action |
|------|--------|
| `bootup` | Power on. Wait until Wi-Fi is connected and the app shows online |
| `speed_1-4_app` | Switch through fan speeds 1 → 2 → 3 → 4 with the **app** |
| `speed_1-4_device` | Switch through fan speeds 1 → 2 → 3 → 4 with the **physical buttons** |
| `mode_app` | Switch through all modes (Manual / Auto / Sleep / Pet) with the **app** |
| `mode_device` | Switch through all modes with the **physical buttons** |
| `auto_mode` | Switch through all auto mode sub-options (for example Default / Quiet / Room Size) |
| `display_on_off` | Toggle the display on and off |
| `child_lock` | Enable and disable child lock |
| `timer` | Set a timer with the app |
| `filter_reset` | Reset filter stats |
| *(model-specific)* | All unique features, for example lights, white noise, CO₂ sensor |

Give each file a clear label (for example `core300s_2.0.11_speed_app.txt`).

Use **Export Data** in Logic 2 to export the analyzer results as a text/CSV file. We need only a plain text file with the decoded HLA output. We do not need `.sal` session files.

> **Example:** Refer to [`devices/levoit-sprout/uart/uart_dumps`](../../devices/levoit-sprout/uart/uart_dumps) for a real Sprout dump. It covers boot, speed switching, light modes, and white noise. Each section has a label with the action performed.
