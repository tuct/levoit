[← Back](../../README.md)

# Levoit Sprout - Custom Firmware (ESPHome)

Air purifier with 4 fan speeds. Unlike other Levoit models, the Sprout has two unique hardware features:

- **White noise** — plays one of 15 built-in sounds stored as MP3s on the ESP32 flash (SPIFFS `assets` partition). Volume and sound selection are controlled by the ESP32, not the MCU.
- **LED ring** — decorative RGB light ring on the front, controllable in nightlight (static color + brightness) or breathing (pulsing) mode.

Uses the Vital flat-TLV protocol (`CMD=02 00 55`) as a base, with Sprout-specific extensions for the LED ring, white noise, PM sensors, and MCU async events.

Flashing the original ESP32 is the route tested here. Adding your own ESP32
has a config and a wiring table but has not been run on hardware yet; the
teardown and the debug header are still TODO. The steps
shared by all devices are in the [install guide](../../docs/installing.md);
this page has what is particular to the Sprout.

## Quick Facts

| Item | Value |
|------|-------|
| Model | Sprout |
| Tested MCU FW | 1.0.5 |
| ESP Module | ESP32-D0WDR2-V3 |
| Flash | 4 MB (some units 8 MB) |
| Fan Speeds | 4 |
| CADR (spec) | 144.5 m³/h |
| Noise | 22–47 dB |
| Room Size | 9-30 m² |
| ESPHome | 2026.6.0+ |

## Features

### Shared with Vital

| Feature | Type | Notes |
|---------|------|-------|
| Fan | fan | 4 speeds, presets: Manual / Auto |
| Auto Mode | select | Default / Quiet / Efficient |
| Auto Mode Room Size | number | m² |
| Auto Mode High Fan Time | text_sensor | Remaining high-speed runtime in efficient mode |
| Display | switch | Toggle LED display |
| Child Lock | switch | |
| PM2.5 | sensor | µg/m³ |
| AQI | sensor | As reported by MCU |
| Current CADR | sensor | m³/h, updated every 5s |
| Filter Life Left | sensor | % remaining |
| Filter Low | binary_sensor | On when < 5% |
| Filter Lifetime | number | Configurable in months |
| Reset Filter Stats | button | Resets CADR/runtime counters |
| Timer | number | Run timer in minutes |
| MCU Version | text_sensor | |
| Error | text_sensor | "Ok" or "Sensor Error" |

### Sprout-specific

#### Air Quality Sensors (direct to ESP32)

| Sensor | Chip | Interface | Measures |
|--------|------|-----------|----------|
| Temperature + Humidity | Sensirion SHT4x | I2C | °C / %RH. Also used to compensate SGP40 readings |
| VOC Index | Sensirion SGP40 | I2C | 1–500 VOC index |
| CO2 | Winsen MH-Z1911A | UART or PWM | True NDIR CO2, 400–5000 ppm. Mounted on carrier board "Baymax-CO2-Senser-V1.1SP2" |


MCU - Fan / etc
RX: GPIO23
TX: GPIO22

I2C - Sensirion SGP40 / Sensirion SHT4x
GPIO14 - SCL
GPIO27 - SDA

Uart MH-Z1911A
Baud: 9600
RX: GPIO02
TX: GPIO15
or reverse?

**I2S Audio** (confirmed by logic analyzer capture)

| GPIO | I2S Signal | Description |
|------|-----------|-------------|
| GPIO 5 | BCLK | Bit clock ~1 MHz (= 16 bits × 2 ch × 32kHz) |
| GPIO 18 | LRCLK / WS | Word select 32 kHz — toggles L/R channel |
| GPIO 17 | SD | Serial data |
| GPIO 19 | ENABLE / MUTE | Amp or codec enable on/off |



#### Via MCU (UART protocol)

| Feature | Type | Notes |
|---------|------|-------|
| PM 1.0 | sensor | Raw count from PM sensor (tag 0x0C) |
| PM 10 | sensor | Raw count from PM sensor (tag 0x0D) |
| Fan RPM | sensor | Fan tachometer (tag 0x27) |

#### ESP32-controlled

| Feature | Type | Notes |
|---------|------|-------|
| LED Ring | switch | Decorative front LED ring on/off (restores nightlight mode) |
| Light Mode | select | Off / Nightlight / Breathing |
| LED Brightness | number | Nightlight brightness AND breathing max brightness (0–4095 LE16) |
| LED Color Temperature | number | Nightlight color temperature (0–255, default 58) |
| LED Brightness Min | number | Breathing mode minimum brightness (0–255) |
| LED Breathing Time | number | Breathing cycle duration in seconds (1–10) |
| White Noise | switch | Enable / disable white noise playback |
| White Noise Sound | select | Off / sound 1–6 (MP3 files from `data/`, played by ESP32 via I2S) |
| White Noise Volume | number | Playback volume (0–255). Handled by ESP32, not MCU |
| Last MCU Event | text_sensor | Last async event from MCU (button press, white noise state change, cover) |
| Cover Open | binary_sensor | Filter cover/door open sensor |

## 1. Build the firmware

**With Home Assistant (recommended):** No Home Assistant template yet: build it
manually.

**Manually:** the files in this folder, built with the ESPHome CLI or pasted
into the Device Builder. [Step by step](../../docs/installing.md#manually).

| Board | ESPHome CLI | Device Builder / web builder |
|-------|-------------|------------------------------|
| original ESP32 | `levoit-sprout.yaml` | `levoit-sprout-builder.yaml` (no sound) |
| Seeed XIAO ESP32-S3, [added](#4-add-your-own-esp32-recommended) (untested) | `levoit-sprout-s3.yaml` | — |

The builder file is **kept by hand and has no sound**: the full config needs the local `levoit_audio` component and asset build script, which the Device Builder cannot use, so `make-builder-yaml.ps1` skips the Sprout.

Before building `levoit-sprout.yaml` or `levoit-sprout-s3.yaml`:

1. Download the vendored MP3 decoder header (required once per checkout, gitignored — without it the build fails with `fatal error: dr_mp3.h: No such file or directory`):
   ```bash
   curl -L https://raw.githubusercontent.com/mackron/dr_libs/master/dr_mp3.h \
     -o ../../components/levoit_audio/vendor/dr_mp3.h
   ```
   See the [levoit_audio README](../../components/levoit_audio/README.md) for details.
2. Check and update the UART pin assignments in `levoit-sprout.yaml`
3. Check the [component README](../../components/levoit/README.md) for UART pin mapping per board

### Audio Files

Up to 6 MP3 files are supported (`100001.mp3` – `100006.mp3`). Place them in `devices/levoit-sprout/data/` before building.

| File | 
|------|
| `100001.mp3` | 
| `100002.mp3` |
| `100003.mp3` | 
| `100004.mp3` | 
| `100005.mp3` | 
| `100006.mp3` |

> Only MP3 files are supported. Any `.ogg` files in `data/` are skipped with a warning during build.

### Partition Table

Two partition tables are provided — choose based on your flash size:

| File | Flash | App slots | Assets partition |
|------|-------|-----------|-----------------|
| `partitions_4mb.csv` | 4 MB | 2 × 1.25 MB | ~1.44 MB at `0x290000` |
| `partitions_custom.csv` | 8 MB | 2 × 1.5 MB | 2 MB at `0x320000` |

`levoit-sprout.yaml` defaults to `partitions_4mb.csv` + `flash_size: 4MB`. To use the 8 MB table, change both values in the yaml and update the offsets in `build_assets.py` (PlatformIO builds, before ESPHome 2026.11; the native build reads the size from the csv) and `SPIFFS_OFFSET` in `flash_assets.py`:

```yaml
esp32:
  flash_size: 8MB
  partitions: partitions_custom.csv
```

```python
# build_assets.py
ASSETS_PARTITION_OFFSET = 0x320000
ASSETS_PARTITION_SIZE   = 0x200000   # 2 MB
```

## 2. Disassembly

> TODO: add teardown steps and photos

Twist open the top head counter clockwize

### Debug Header Pinout

> TODO: add pinout and photos

## 3. Flash the original ESP32

Connect to the [debug header](#debug-header-pinout) with a USB-UART adapter (3.3V TTL), crossing TX/RX:
- Adapter TX → MCU RX
- Adapter RX → MCU TX

Connect **IO0 to GND before powering on** to enter bootloader mode. The
generic procedure, and how to restore the backup, is in the
[install guide](../../docs/installing.md#3-flash-the-original-esp32).

### Backup Existing Firmware

```bash
esptool.py --no-stub --chip esp32 -b 460800 read_flash 0 0x800000 firmware-backup.bin
```

Extract audio assets (MP3s from SPIFFS `assets` partition):
```bash
python extract_assets.py firmware-backup.bin
# output written to assets_extracted/
```

> **Important:** Only 5 of the 15 white noise sounds are pre-loaded in flash. The rest must be downloaded via the original app before flashing. **Before replacing the firmware:**
> 1. Open the original Levoit app → White Noise
> 2. Add sounds **1–5** to the playlist and tap **Save** — the ESP32 will start downloading them
> 3. Wait for the upload to finish, then add sounds **6–10** → **Save**
> 4. Wait, then add sounds **11–15** → **Save**
>
> Then re-dump the flash (`read_flash 0 0x800000`) — all 15 sounds will now be stored in the `assets` partition.

### Flash Audio Assets

The SPIFFS image is built automatically during `esphome compile` and placed at:
```
.esphome/build/levoit-sprout/build/assets.bin                         # ESPHome 2026.11 and later
.esphome/build/levoit-sprout/.pioenvs/levoit-sprout/assets_spiffs.bin # earlier (PlatformIO)
```

From ESPHome 2026.11 the build uses the native ESP-IDF toolchain, which does
not run `build_assets.py`; `levoit_audio` then has ESP-IDF build the image from
the MP3s in `data/` that fit the `assets` partition of the partitions csv, and
warns about each one it leaves out.

**OTA does not flash the assets partition** — it only transfers the firmware binary. A **full wired USB flash is required the first time** to write the new partition table (which adds the `assets` entry) together with the firmware and SPIFFS image. After that, firmware updates can be done via OTA, and audio-only updates via the assets-only mode.

Use the helper script `flash_assets.py` (auto-detects COM port, prompts if multiple):

```bash
# first time — flashes partition table + firmware + SPIFFS
python flash_assets.py full

# subsequent audio updates — SPIFFS only
python flash_assets.py assets

# explicit port
python flash_assets.py full COM3
```

If no mode is given the script will ask interactively.

Or manually with esptool (assets only, ESPHome 2026.11 path; for the earlier
one see above):
```bash
python -m esptool --chip esp32 --port COMx --baud 460800 write_flash \
  0x290000 .esphome/build/levoit-sprout/build/assets.bin
```

### Flash

```bash
esphome run levoit-sprout.yaml
```

## 4. Add your own ESP32 (recommended)

**Recommended modules:**
- [Seeed XIAO ESP32-S3](https://www.seeedstudio.com/XIAO-ESP32S3-p-5627.html?sensecap_affiliate=3gGMlPv&referring_service=link)
- [Seeed XIAO ESP32-C3](https://www.seeedstudio.com/Seeed-XIAO-ESP32C3-p-5431.html?sensecap_affiliate=3gGMlPv&referring_service=link)

Each board from the top, and under it the pins this model's config uses, seen
from below: RX (from the MCU's TX) in green, TX (to the MCU's RX) in purple.

<table>
<tr><th><a href="https://www.seeedstudio.com/XIAO-ESP32S3-p-5627.html?sensecap_affiliate=3gGMlPv&referring_service=link">Seeed XIAO ESP32-S3</a></th><th><a href="https://www.seeedstudio.com/Seeed-XIAO-ESP32C3-p-5431.html?sensecap_affiliate=3gGMlPv&referring_service=link">Seeed XIAO ESP32-C3</a></th></tr>
<tr>
<td align="center"><a href="https://www.seeedstudio.com/XIAO-ESP32S3-p-5627.html?sensecap_affiliate=3gGMlPv&referring_service=link"><img src="../../docs/images/xiao/xiao-esp32s3.jpg" width="150" alt="Seeed XIAO ESP32-S3, top"></a></td>
<td align="center"><a href="https://www.seeedstudio.com/Seeed-XIAO-ESP32C3-p-5431.html?sensecap_affiliate=3gGMlPv&referring_service=link"><img src="../../docs/images/xiao/xiao-esp32c3.jpg" width="150" alt="Seeed XIAO ESP32-C3, top"></a></td>
</tr>
<tr>
<td align="center"><img src="../../docs/images/xiao/xiao-esp32s3-pins-rx5-tx6.jpg" width="300" alt="XIAO ESP32-S3 pins from below: D4 (GPIO5) RX, D5 (GPIO6) TX"></td>
<td align="center">No config for this board</td>
</tr>
</table>

Config: [`levoit-sprout-s3.yaml`](./levoit-sprout-s3.yaml), for a XIAO
ESP32-S3. **Untested on hardware**: the pads and the original's GPIOs come from
the photos below and the logic-analyzer capture, the XIAO pins are a choice
made in the config. The S3 is the one with a config here: the Sprout needs six
signals (UART and four I2S lines) and plays MP3s.

Flash it [over USB first](../../docs/installing.md#flash-it-first). The XIAO
starts empty, so the first flash writes the partition table with the firmware;
then write the audio assets, [built with the firmware](#flash-audio-assets),
with the S3's chip and build folder (`flash_assets.py` is for the original
ESP32). With ESPHome 2026.11 and later:

```bash
python -m esptool --chip esp32s3 --port COMx --baud 460800 write_flash \
  0x290000 .esphome/build/levoit-sprout-s3/build/assets.bin
```

(Before 2026.11 the image is
`.esphome/build/levoit-sprout-s3/.pioenvs/levoit-sprout-s3/assets_spiffs.bin`.)

**Wiring.** Every signal is taken at the pad the original ESP32 drives, and
the original is parked:

| Signal | Original ESP32 | Where on the board | XIAO ESP32-S3 |
|--------|----------------|--------------------|---------------|
| MCU TX → ESP RX | GPIO23 | pad marked RX/GPIO23 next to J3 | D4 (GPIO5) |
| ESP TX → MCU RX | GPIO22 | pad marked TX/GPIO22 next to J3 | D5 (GPIO6) |
| I2S BCLK | GPIO5 | audio pads, see photos | D8 (GPIO7) |
| I2S LRCLK / WS | GPIO18 | audio pads | D9 (GPIO8) |
| I2S SD | GPIO17 | audio pads | D10 (GPIO9) |
| Amp ENABLE / MUTE | GPIO19 | audio pads | D0 (GPIO1) |
| +5 V, GND | — | marked +5V POWER / GND in the module-pins photo | 5V, GND |
| Park the original | EN | J3 `EN` → J3 `GND` | — |

J3 is the 6-pin header next to the module: `IO0`, `RXD0`, `TXD0`, `+3V3_W`,
`GND`, `EN`.

The I2C sensors (SHT4x and SGP40: GPIO14 SCL, GPIO27 SDA) and the CO2 sensor's
UART (GPIO2 / GPIO15) also go to the original ESP32, but no config here reads
them yet, so they need no wire for this config.

<img src="./images/mcu_uart_audio.jpg" width="420" alt="MCU UART and audio pads, J3">

<img src="./images/audio_connection.jpg" width="420" alt="Audio lines: SD, BCLK, WS, EN">

<img src="./images/uart_2_i2c.jpg" width="420" alt="Module pins: MCU UART, I2C sensors, CO2 UART, audio, +5 V and GND">

[Wiring, parking the original, strapping pins](../../docs/installing.md#4-add-your-own-esp32)
in the install guide.

## 5. Assembly

Reverse the disassembly: twist the top head back on clockwise. No other notes
specific to this model yet; [what to check once it is powered](../../docs/installing.md#5-assembly).

## Hardware & protocol notes

The Sprout's additional serial commands (async events, nightlight, breathing,
white noise) are in [PROTOCOL.md](./PROTOCOL.md).
