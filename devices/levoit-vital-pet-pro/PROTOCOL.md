[← Back to the Vital Pet Pro guide](README.md)

# Levoit Vital Pet Pro — hardware and protocol notes

One EU unit, `LAP-P501S-WEU`, photographed open on 2026-12-03. Everything below
is read off the board; nothing is measured yet.

## Hardware

### Board points

One main board, `VK-6159AW-MAIN_V1.6` / `HT-PCB-500043-B2414A-C-V05`, carries
the keys and LEDs on the front and the ESP32-C3-SOLO-1 (U8), the MCU (U5) and
the supply on the back. The labelled pads and headers on the front
([Figures 7–9](README.md#figure-7--main-board-front) of the README):

| Point | Silkscreen | Likely use (not checked) |
|---|---|---|
| `J10`, 6 pins | `EN`, `GND`, `3.3V`, `TXD`, `RXD`, `IO0` | The module's programming header, as on the Vital 200S |
| `J9`, 4 pins | `CLK/RX`, `DIO/TX`, `GND`, `+5V` | The MCU's programming header |
| Pads | `DUST-RX`, `+5V`, `DUST-TX`, `GND` | Dust (PM) sensor UART |
| Pads | `+24V`, `M-CLK`, `GND`, `M-FG` | Fan motor: drive and speed feedback |
| Pads | `+24V`, `O4`, `O3`, `O2`, `O1` | Four outputs on +24 V, likely the geared motor in the base ([Figure 5](README.md#figure-5--base-with-the-geared-motor)) |
| Pads | `SDA-RX`, `GND`, `SCL-TX`, `VDD` | A sensor port, I²C or UART |
| Pads | `COVER`, `GND`, `GM`, `+5V` | A cover input |
| Pads | `GND`, `DIN`, `VDD` | An LED strip (`灯带` on the back, next to Q6) |
| Keys | `KEY4 POWER`, `KEY3 SPEED`, `KEY2 PET`, `KEY6 LOCK` | Panel keys; `KEY2 PET` is the Auto key on the unit (tuct), there is no Pet key |
| LEDs | `D1 wifi`, `D4 FILTER`, `D10 LOCK`, D6–D8, RGB D11 and D12 | Panel indicators |
| Sticker | `VK-6159BW`, `EU`, `U5:1.0.01`, `U8:1.0.00`, `500043-B2414E` | U5 is the MCU, U8 the module |

On the back ([Figures 10–15](README.md#figure-10--module)): the J10 holes sit
above the module with R94 and R95 (`101`) below them; Q6 with R45–R50 and DD3
is next to them. The main motor connector is marked `主电机`, the supply input
`+24V`. U2 is a 16-pin SOIC and U6 an 8-pin SOIC, markings not legible; U1 with
L1 (`330`) looks like the 5 V buck, U7 the 3.3 V regulator.

The MCU link between U8 and U5 runs over the two pads tuct marked in
[Figure 11](README.md#figure-11--module-traced); the analyzer probes sat there
for all captures. The pad above C38 is the MCU's TX (analyzer channel 0),
to module pin 27 (`IO18`); the pad by the C of `C38` its RX (channel 1), to
pin 28 (`IO19`): the same pins as the Vital 100S / 200S.

### UART levels

Both lines are 3.3 V logic, measured by tuct with the stock module running
(Logic 2, analog channels): MCU TX → ESP RX idles at 3.28 V, ESP TX → MCU RX
at about 3.2 V, lows near 0 V. An added ESP can take both lines directly, no
divider. The probes sat on the pads marked in Figure 11: A0 / D0 on the
pad above C38, A1 / D1 on the one by the C.

![Logic 2: an MCU status frame (A5 22, 02 00 55) on A0, idle 3.28 V, and the ESP's ACK on A1, idle about 3.2 V; both swing to about 0 V](images/16-uart-levels.png)

## Protocol

The Vital link: 115200 8N1, `A5 22` / `A5 12` frames, the status `02 00 55` as
flat TLVs from frame byte 10, as in [LEVOIT_UART.md](../../LEVOIT_UART.md).
The status carries tags the Vital table does not list (`15`, `28`, `2E`–`37`), and fan
mode `03` reads `09` ([session1](uart/session1.txt), decode at the top). The
decode grows with the captures in [uart/](uart/README.md).

## Other work

- FCC filing [`2AB22-LAPP501S`](https://fccid.io/2AB22-LAPP501S), *Vital Pet
  Pro Air Purifier*, Vesync (US), granted 2026-01-30. The internal photos are
  public from 2026-03-31; the block diagram and schematics are confidential.
