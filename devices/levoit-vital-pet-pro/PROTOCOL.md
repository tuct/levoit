[← Back to the Vital Pet Pro guide](README.md)

# Levoit Vital Pet Pro — hardware and protocol notes

One EU unit, `LAP-P501S-WEU`, photographed open on 2026-12-03. The board points
are read off the board. The UART levels are measured. The stock firmware was
read over `J10` on 2026-12-04.

## Hardware

### Board points

One main board, `VK-6159AW-MAIN_V1.6` / `HT-PCB-500043-B2414A-C-V05`, carries
the keys and LEDs on the front. On the back, it carries the ESP32-C3-SOLO-1
(U8), the MCU (U5) and the supply. The labelled pads and headers on the front
([Figures 7–9](#figure-7--main-board-front)):

| Point | Silkscreen | Likely use (not checked) |
|---|---|---|
| `J10`, 6 pins | `EN`, `GND`, `3.3V`, `TXD`, `RXD`, `IO0` | The module's programming header, as on the Vital 200S; used for the backup and for flashing ESPHome |
| `J9`, 4 pins | `CLK/RX`, `DIO/TX`, `GND`, `+5V` | The MCU's programming header |
| Pads | `DUST-RX`, `+5V`, `DUST-TX`, `GND` | Dust (PM) sensor UART |
| Pads | `+24V`, `M-CLK`, `GND`, `M-FG` | Fan motor: drive and speed feedback |
| Pads | `+24V`, `O4`, `O3`, `O2`, `O1` | Four outputs on +24 V, likely the geared motor in the base ([Figure 5](#figure-5--base-with-the-geared-motor)) |
| Pads | `SDA-RX`, `GND`, `SCL-TX`, `VDD` | A sensor port, I²C or UART |
| Pads | `COVER`, `GND`, `GM`, `+5V` | A cover input |
| Pads | `GND`, `DIN`, `VDD` | An LED strip (`灯带` on the back, adjacent to Q6) |
| Keys | `KEY4 POWER`, `KEY3 SPEED`, `KEY2 PET`, `KEY6 LOCK` | Panel keys. `KEY2 PET` is the Auto key on the unit (tuct). There is no Pet key |
| LEDs | `D1 wifi`, `D4 FILTER`, `D10 LOCK`, D6–D8, RGB D11 and D12 | Panel indicators |
| Sticker | `VK-6159BW`, `EU`, `U5:1.0.01`, `U8:1.0.00`, `500043-B2414E` | U5 is the MCU, U8 the module |

On the back ([Figures 10–15](#figure-10--module)), the J10 holes sit
above the module, with R94 and R95 (`101`) below them. Q6 with R45–R50 and DD3
is adjacent to them. The main motor connector is marked `主电机`, and the supply
input `+24V`. U2 is a 16-pin SOIC and U6 an 8-pin SOIC. Their markings are not
legible. U1 with L1 (`330`) looks like the 5 V buck, and U7 like the 3.3 V
regulator.

### MCU link

The link between U8 and U5 runs over the two pads that tuct marked in
[Figure 11](#figure-11--module-traced). It goes from the module's top row to
the resistors near Q6. tuct's analyzer probes sat on these pads for all
captures:

| Pad | Analyzer | Signal | Module pin |
|-----|----------|--------|------------|
| above C38 | channel 0 | MCU TX → ESP RX | 27, `IO18` |
| adjacent to it, by the C of `C38` | channel 1 | ESP TX → MCU RX | 28, `IO19` |

Channel 0 carries the MCU's `02 00 55` status and channel 1 the ESP's ACKs
([Figure 16](#uart-levels)). The module has the ESP32-WROOM footprint, with the
antenna to the left in Figure 11. So its top row runs from pin 38 on the left
to pin 25 on the right. The traces end on the 11th and 12th pads from the
left, pins 28 and 27. That is the pairing of the Vital 100S (TP64 is pin 27,
the MCU's TX; TP57 pin 28, its RX), the Vital 200S and the Eleva 300X.

The stock firmware agrees. Its UART settings in the app (`ota_0`) are
115200 followed by 18 and 19. That is the order of its own log line
`idx:%d, rx_pin:%d, tx_pin:%d, rate:%d`, which puts RX on GPIO18 and TX on
GPIO19. The Eleva's app passes the same `rx = 18`, `tx = 19` to
`uart_set_pin()`. An added ESP on these two pads runs the unit (tuct, XIAO
ESP32-C3, 2026-12-04). For the wiring diagrams, refer to
[the guide](README.md#4-add-your-own-esp32-recommended).

### UART levels

Both lines are 3.3 V logic. tuct measured them with the original module running
(Logic 2, analog channels). MCU TX → ESP RX idles at 3.28 V, and ESP TX → MCU
RX at approximately 3.2 V. The lows are near 0 V. An added ESP can take both
lines directly, with no divider. The probes sat on the pads marked in Figure 11:
A0 / D0 on the pad above C38, A1 / D1 on the one by the C.

![Logic 2: an MCU status frame (A5 22, 02 00 55) on A0, idle 3.28 V, and the ESP's ACK on A1, idle about 3.2 V; both swing to about 0 V](images/16-uart-levels.png)

## Stock firmware

`J10` reaches the module. A 3.3 V USB-UART adapter on `TXD` / `RXD` / `GND`
brings up the ROM loader, with `IO0` held to GND when `EN` is tapped. Then
`esptool read-flash 0 ALL` reads the 4 MB in approximately two minutes at
460800 baud (tuct, 2026-12-04). What the backup shows:

| Item | Value |
|------|-------|
| Chip | ESP32-C3 (QFN32) rev v0.4, 4 MB embedded flash (XMC), 40 MHz crystal |
| Flash | DIO at 80 MHz, 4 MB, in the bootloader's and the app's image header |
| Flash encryption | disabled (`esptool get-security-info`, `SPI_BOOT_CRYPT_CNT` 0); the partition table and both image headers read in plain text |
| Secure boot | disabled (`get-security-info`; no key blocks in use), and the bootloader has no signature block |
| Partitions | `nvs`, `otadata`, `phy_init`, `ota_0` and `ota_1` (0x180000 each), `usercfg`, `fac_data`, `storage`, `historydata`, `log` |
| App | in `ota_0` (`ota_1` empty), built 2026-03-11, version string `1.0.00`; it names the model `LAP-P501S-AUKR` |

Both images pass their checksum and SHA-256 (`esptool image-info`), and
`esptool verify-flash` matches the backup against the chip. The stock `nvs`
sits at 0x9000, where ESPHome puts its `otadata`, so ESPHome is written with
the whole flash erased ([the guide](README.md#3-flash-the-original-esp32)).

## Protocol

The Vital link: 115200 8N1, `A5 22` / `A5 12` frames, the status `02 00 55` as
flat TLVs from frame byte 10, as in [LEVOIT_UART.md](../../LEVOIT_UART.md).
The status carries tags that the Vital table does not list (`15`, `28`, `2E`–`37`).
Fan mode `03` reads `09` ([session1](uart/session1.txt), decode at the top). The
decode grows with the captures in [uart/](uart/README.md).

### Auto clean

The app's auto clean has three settings: off, a daily time, or that time after
the filter has worn by a set %. Auto clean is a function of the stock ESP.
Across all 25 sessions, the ESP sends the MCU only start and pause for cleaning
(`02 07 55` + `01 01 01` / `01 01 02`). No command carries a time of day or a
%. The stock ESP also keeps the timer ([session11](uart/session11.txt)), the
display schedule ([session12](uart/session12.txt)) and the filter life
([session20](uart/session20.txt)). So the component runs auto clean on the
ESP. At the set time, it sends the same start as the app
([session14](uart/session14.txt), 9.052). Not captured yet: a change of the
auto clean setting in the app. That capture would show if anything reaches the
MCU.

## Other work

- FCC filing [`2AB22-LAPP501S`](https://fccid.io/2AB22-LAPP501S), *Vital Pet
  Pro Air Purifier*, Vesync (US), granted 2026-01-30. The internal photos are
  public from 2026-03-31. The block diagram and schematics are confidential.

## Board photos

### Figure 1 — Rating label

<img src="images/01-rating-label.jpg" width="420" alt="The rating label: Levoit Vital Pet Pro Air Purifier, model LAP-P501S-WEU, 24 V 2 A, 39 W; the batch number is pixelated">

### Figure 2 — Board in the housing

<img src="images/02-board-in-housing.jpg" width="420" alt="The main board in the top of the unit with the shell partly off, cables to it from below">

### Figure 3 — Front shell, inside

<img src="images/03-front-shell-inside.jpg" width="420" alt="The inside of the white front shell with the key panel along one edge and the sensor window">

### Figure 4 — Inner housing

<img src="images/04-inner-housing.jpg" width="420" alt="The black inner housing from the side">

### Figure 5 — Base with the geared motor

<img src="images/05-base-motor.jpg" width="420" alt="The white base, opened, with a small motor and gear on a black frame and its cable">

### Figure 6 — Sensor module

<img src="images/06-sensor-module.jpg" width="420" alt="The black inner housing standing up, with a sensor module mounted on its back and the cable harness running up to the board">

### Figure 7 — Main board, front

<img src="images/07-main-board-front.jpg" width="420" alt="The front of the main board: keys POWER, SPEED, PET and LOCK, their LEDs, the J10 header, the J9 header and the pads for the dust sensor, the motor and O1 to O4">

### Figure 8 — J10 header

<img src="images/08-j10-header.jpg" width="420" alt="The top of the main board's front: header J10 marked EN, GND, 3.3V, TXD, RXD, IO0, and pads GND, DIN, VDD">

### Figure 9 — Main board, front, lower end

<img src="images/09-main-board-front-lower.jpg" width="420" alt="The lower end of the main board's front: the version sticker, header J9 marked CLK/RX, DIO/TX, GND, +5V, the LOCK key and the dust sensor pads">

### Figure 10 — Module

<img src="images/10-module.jpg" width="420" alt="The ESP32-C3-SOLO-1 on the back of the main board, the row of J10 holes above it with R94 and R95 below them, and Q6 with R45 to R50 and DD3">

### Figure 11 — Module, traced

<img src="images/11-module-traced.jpg" width="420" alt="The same view with lines drawn in by tuct from two module pins at the top edge up through vias to the resistors near Q6">

### Figure 12 — Main board, back, module side

<img src="images/12-main-board-back-module-side.jpg" width="420" alt="The back of the main board below the module: regulator U7, capacitor EC5, transistors Q7 and Q8 and a 4-pin connector">

### Figure 13 — Main board, back, supply

<img src="images/13-main-board-back-supply.jpg" width="420" alt="The back of the main board: inductor L1 marked 330, regulator U1, capacitors EC1 to EC3 and a 5-pin connector">

### Figure 14 — Main board, back, MCU

<img src="images/14-main-board-back-mcu.jpg" width="420" alt="The back of the main board: the MCU U5, a QFP under coating, U6, the filter LF1 and transistor Q2">

### Figure 15 — Main board, back, connectors

<img src="images/15-main-board-back-connectors.jpg" width="420" alt="The lower end of the main board's back: the main motor connector, J3, the 16-pin chip U2, the +24V input connector and transistor Q3">
