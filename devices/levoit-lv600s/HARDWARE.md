# LV600S EU teardown and serial access

This guide covers the observed `LUH-A602S-WEUR` with an original ESP32-SOLO-1C,
ESP32-S0WD revision 1.0 and 4 MB of flash. Check the model and module marking on
your unit before you use this guide. Board layouts and firmware can vary.

> [!WARNING]
> **Unplug the mains cord before you start. Reconnect it only after you fully
> reassemble the unit.** Empty and dry the appliance before you open it. Work
> only on the isolated low-voltage display board. Disconnect any external supply
> and USB adapter before you solder. This modification is at your own risk.
> Incorrect wiring, power or firmware can permanently damage the appliance.

## Disassembly

The housing is easy to open. Serial programming requires soldering to the module pads.

1. Remove the water tank and set it aside.
2. Remove the lid, nozzle and any other loose parts that can drop out when you
   handle the base.
3. Drain the base.
4. Let the base dry.
5. Remove the screws on the rear side of the front display housing (refer to
   Figure 1).
6. Keep these screws separate from the circuit-board screws.
7. Carefully fold the display housing forward (refer to Figure 2).
8. Support the display housing so its weight does not pull on the harness.
9. Remove the circuit-board screws that Figure 2 shows.
10. Release any connector by its housing or latch.
11. Lift the board out.
12. Turn the board over to expose the display and Wi-Fi module. Figure 3 shows
    the wires soldered to the ESP32 module.
13. Before you solder, disconnect all power.
14. Identify each point by continuity to the corresponding module pin.
15. After you solder, check for bridges and strain on the wires.

### Figure 1 — Screws on the rear of the display housing

![Four recessed screw locations circled in red on the rear of the display housing](images/01-display-housing-screws.jpg)

### Figure 2 — Display folded forward and board retaining screws

![Display housing folded forward, with four circuit-board retaining screws circled in red](images/02-display-board-screws.jpg)

### Figure 3 — ESP32 programming wires and 5 V input

![Component side of the display board with wires soldered to the ESP32 module and the CN1 +5 V and GND contacts outlined in green](images/03-serial-and-power-wiring.jpg)

The green outline marks the `+5V` and `GND` contacts on CN1 for the external
supply on this board. Use the table to verify the ESP32 programming connections
before you solder.

| ESP32-SOLO-1C signal | Serial setup |
|---|---|
| GND | Common ground for the low-voltage supply and the USB–UART adapter |
| GPIO1 / U0TXD | Module transmit to adapter receive |
| GPIO3 / U0RXD | Module receive from adapter transmit |
| GPIO0 | Boot strap. Hold low for reset into the ROM bootloader and release before normal boot |
| EN | Reset or enable if the verified wiring uses it |

The appliance MCU uses a separate 9600-baud 8N1 link on GPIO17 TX and GPIO16 RX.
Trace the connector marked UART on the display board before you use any of its
pins. The ROM bootloader uses UART0. [Espressif pin definitions and
operating conditions](https://documentation.espressif.com/esp32-solo-1_datasheet_en.html) ·
[ESP32 boot mode selection](https://docs.espressif.com/projects/esptool/en/latest/esp32/advanced-topics/boot-mode-selection.html)

## Power and first read

- Unplug the appliance's wiring harness from the display board before you
  connect the external supply. Power the isolated display board from an
  **external isolated, regulated 5 V supply** at the verified 5 V input and
  GND. Check that the supply holds under load. Check that the board's regulator
  supplies a stable 3.3 V at the module during startup. Apply 5 V at the
  verified board input only.
- Set the USB–UART adapter's **TX/RX logic to 3.3 V**. Connect TX, RX and GND
  as the table above shows. For the power connections, the adapter shares GND
  with the board and external supply. Leave the adapter's VCC/3.3 V lead
  disconnected.
- With external power off, bridge the verified **GPIO0 pad to GND**. To enter
  the ROM download mode, apply external 5 V or reset with GPIO0 held low.
  Before the next normal boot, switch off the external supply. Then remove the
  GPIO0–GND bridge. This is the boot strap for the LV600S's original ESP32.
- Identify the correct USB–UART port. Confirm the ROM download mode. Read the
  chip, the detected flash size and the available protection status. Stop and
  find the cause if there are brownouts, inconsistent reads or unknown
  protection settings. Leave the module's protection settings intact. A normal
  UART0 boot log confirms the port and transmit path. You must do the separate
  ROM download check before you read flash.
- Read all 4 MB two times on the documented unit. Compare the sizes and SHA-256
  hashes. Keep a private copy in a second location. The dumps and generated
  firmware can contain credentials or device identifiers. Keep both private.
  Use the verified original partition table for the owner profile. A validated
  initial image set and its offsets are specific to that table and device.

## What the first conversion established

- Original `1.1.03` appeared in a normal UART0 boot log after an isolated 5 V
  restart with the adapter's 3.3 V supply pin disconnected. Reset and brownout
  messages during early bench work made stable power a prerequisite for further
  work. The two original dumps matched. The observed unit reported Secure Boot
  and flash encryption disabled. These findings apply to the tested module.
- After the first serial install, the bootloader, partition table, OTA start
  data and app matched their build files in a separate flash verification.
  Normal startup followed after the release of the GPIO0 strap. The MCU replied
  over its local serial link. Sensor and actuator checks required the reassembled
  appliance, with the tank and sensors fitted. The original vendor OTA path
  remains unverified.
- For reassembly, disconnect the external supply and the USB–UART adapter.
  Remove the temporary wires and the boot strap. Reconnect the harnesses. Then
  reinstall the board and the housing. Check for pinched wiring or loose
  hardware. Refit the tank and loose parts. Reconnect mains only with the
  housing closed. Later owner-profile updates used encrypted ESPHome OTA.
