[← Back](../../README.md)

# Levoit Sprout - Custom Firmware (ESPHome)

Air purifier with 4 fan speeds. Unlike other Levoit models, the Sprout has two unique hardware features:

- **White noise** — plays one of 15 built-in sounds stored as MP3s on the ESP32 flash (SPIFFS `assets` partition). The ESP32, not the MCU, controls the volume and the sound selection.
- **LED ring** — decorative RGB light ring on the front, with two modes: nightlight (static color + brightness) and breathing (pulsing).

The Sprout uses the Vital flat-TLV protocol (`CMD=02 00 55`) as a base. It adds Sprout-specific extensions for the LED ring, white noise, PM sensors and MCU async events.

The tested route is to flash the original ESP32. For your own added ESP32,
there is a config and a wiring table, but nobody has run them on hardware yet.
The teardown and the debug header are still TODO. The steps for all devices
are in the [install guide](../../docs/installing.md). This page gives the
steps that are particular to the Sprout.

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
| Temperature + Humidity | Sensirion SHT4x | I2C | °C / %RH. Also compensates the SGP40 readings |
| VOC Index | Sensirion SGP40 | I2C | 1–500 VOC index |
| CO2 | Winsen MH-Z1911A | UART or PWM | True NDIR CO2, 400–5000 ppm. On the carrier board "Baymax-CO2-Senser-V1.1SP2" |


MCU - Fan and other functions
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
| White Noise Sound | select | Off / sound 1–6 (MP3 files from `data/`, the ESP32 plays them through I2S) |
| White Noise Volume | number | Playback volume (0–255). The ESP32 controls it, not the MCU |
| Last MCU Event | text_sensor | Last async event from MCU (button press, white noise state change, cover) |
| Cover Open | binary_sensor | Filter cover/door open sensor |

## 1. Build the firmware

**With Home Assistant (recommended):** There is no Home Assistant template yet.
Build the firmware manually.

**Manually:** build the files in this folder with the ESPHome CLI, or paste
them into the Device Builder. [Step by step](../../docs/installing.md#manually).

| Board | ESPHome CLI | Device Builder / web builder |
|-------|-------------|------------------------------|
| original ESP32 | `levoit-sprout.yaml` | `levoit-sprout-builder.yaml` (no sound) |
| Seeed XIAO ESP32-S3, [added](#4-add-your-own-esp32-recommended) (untested) | `levoit-sprout-s3.yaml` | — |

The builder file is **edited by hand and has no sound**. The full config needs the local `levoit_audio` component and the asset build script. The Device Builder cannot use them, so `make-builder-yaml.ps1` skips the Sprout.

Before you build `levoit-sprout.yaml` or `levoit-sprout-s3.yaml`:

1. Download the vendored MP3 decoder header. Do this one time for each checkout. The file is gitignored:
   ```bash
   curl -L https://raw.githubusercontent.com/mackron/dr_libs/master/dr_mp3.h \
     -o ../../components/levoit_audio/vendor/dr_mp3.h
   ```
   Without this header, the build fails with `fatal error: dr_mp3.h: No such file or directory`.
   Refer to the [levoit_audio README](../../components/levoit_audio/README.md) for details.
2. Check the UART pin assignments in `levoit-sprout.yaml`.
3. Update the UART pin assignments in `levoit-sprout.yaml`.
4. Refer to the [component README](../../components/levoit/README.md) for the UART pin mapping for each board.

### Audio Files

The firmware supports up to 6 MP3 files (`100001.mp3` – `100006.mp3`). Put them in `devices/levoit-sprout/data/` before you build.

| File | 
|------|
| `100001.mp3` | 
| `100002.mp3` |
| `100003.mp3` | 
| `100004.mp3` | 
| `100005.mp3` | 
| `100006.mp3` |

> The firmware supports only MP3 files. The build skips each `.ogg` file in `data/` and shows a warning.

### Partition Table

There are two partition tables. Select the one for your flash size:

| File | Flash | App slots | Assets partition |
|------|-------|-----------|-----------------|
| `partitions_4mb.csv` | 4 MB | 2 × 1.25 MB | ~1.44 MB at `0x290000` |
| `partitions_custom.csv` | 8 MB | 2 × 1.5 MB | 2 MB at `0x320000` |

`levoit-sprout.yaml` uses `partitions_4mb.csv` and `flash_size: 4MB` by default.
To use the 8 MB table:

1. Change both values in the yaml.
2. Update the offsets in `build_assets.py`. This applies to PlatformIO builds,
   before ESPHome 2026.11. The native build reads the size from the csv.
3. Update `SPIFFS_OFFSET` in `flash_assets.py`.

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

Twist the top head counterclockwise to open it.

### Debug Header Pinout

> TODO: add pinout and photos

## 3. Flash the original ESP32

1. Connect a USB-UART adapter (3.3V TTL) to the [debug header](#debug-header-pinout). Cross TX and RX:
   - Adapter TX → MCU RX
   - Adapter RX → MCU TX
2. Connect **IO0 to GND before you power on** the unit. This starts bootloader mode.

The [install guide](../../docs/installing.md#3-flash-the-original-esp32) gives
the generic procedure, and how to restore the backup.

### Backup Existing Firmware

```bash
esptool.py --no-stub --chip esp32 -b 460800 read_flash 0 0x800000 firmware-backup.bin
```

Extract the audio assets (the MP3s from the SPIFFS `assets` partition):
```bash
python extract_assets.py firmware-backup.bin
# output written to assets_extracted/
```

> **Important:** The flash holds only 5 of the 15 white noise sounds. Download the other sounds with the original app before you flash. **Before you replace the firmware:**
> 1. Open the original Levoit app → White Noise.
> 2. Add sounds **1–5** to the playlist.
> 3. Tap **Save**. The ESP32 starts to download the sounds.
> 4. Wait for the download to finish.
> 5. Add sounds **6–10** to the playlist.
> 6. Tap **Save**.
> 7. Wait for the download to finish.
> 8. Add sounds **11–15** to the playlist.
> 9. Tap **Save**.
> 10. Dump the flash again (`read_flash 0 0x800000`). The `assets` partition now holds all 15 sounds.

### Flash Audio Assets

`esphome compile` builds the SPIFFS image automatically and puts it at:
```
.esphome/build/levoit-sprout/build/assets.bin                         # ESPHome 2026.11 and later
.esphome/build/levoit-sprout/.pioenvs/levoit-sprout/assets_spiffs.bin # earlier (PlatformIO)
```

From ESPHome 2026.11, the build uses the native ESP-IDF toolchain. This
toolchain does not run `build_assets.py`. Instead, `levoit_audio` has ESP-IDF
build the image from the MP3s in `data/` that fit the `assets` partition of the
partitions csv. `levoit_audio` shows a warning for each MP3 that it leaves out.

**OTA does not flash the assets partition.** OTA transfers only the firmware binary. **The first time, a full wired USB flash is necessary.** This flash writes the new partition table, the firmware and the SPIFFS image together. The new partition table adds the `assets` entry. After that, you can do firmware updates with OTA. You can do audio-only updates with the assets-only mode.

Use the helper script `flash_assets.py`. It finds the COM port automatically. If there is more than one COM port, it asks you:

```bash
# first time — flashes partition table + firmware + SPIFFS
python flash_assets.py full

# subsequent audio updates — SPIFFS only
python flash_assets.py assets

# explicit port
python flash_assets.py full COM3
```

If you give no mode, the script asks you for one.

Or flash manually with esptool (assets only, with the ESPHome 2026.11 path; for
the earlier path, refer to the paths above):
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

The table shows each board from the top. Under it are the pins that this
model's config uses, seen from below. RX (from the MCU's TX) is green. TX (to
the MCU's RX) is purple.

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
ESP32-S3. **Untested on hardware.** The pads and the GPIOs of the original
ESP32 come from the photos below and the logic-analyzer capture. The XIAO pins
are a choice in the config. Only the S3 has a config here. The Sprout needs six
signals (UART and four I2S lines) and plays MP3s.

1. Flash it [over USB first](../../docs/installing.md#flash-it-first). The XIAO
   starts empty, so this first flash writes the partition table with the
   firmware.
2. Write the audio assets ([built with the firmware](#flash-audio-assets)).
   Use the chip and the build folder of the S3. `flash_assets.py` is for the
   original ESP32. With ESPHome 2026.11 and later:

```bash
python -m esptool --chip esp32s3 --port COMx --baud 460800 write_flash \
  0x290000 .esphome/build/levoit-sprout-s3/build/assets.bin
```

(Before 2026.11, the image is
`.esphome/build/levoit-sprout-s3/.pioenvs/levoit-sprout-s3/assets_spiffs.bin`.)

**Wiring.** Take each signal at the pad that the original ESP32 drives. Park
the original ESP32:

| Signal | Original ESP32 | Where on the board | XIAO ESP32-S3 |
|--------|----------------|--------------------|---------------|
| MCU TX → ESP RX | GPIO23 | pad marked RX/GPIO23 adjacent to J3 | D4 (GPIO5) |
| ESP TX → MCU RX | GPIO22 | pad marked TX/GPIO22 adjacent to J3 | D5 (GPIO6) |
| I2S BCLK | GPIO5 | audio pads, refer to the photos | D8 (GPIO7) |
| I2S LRCLK / WS | GPIO18 | audio pads | D9 (GPIO8) |
| I2S SD | GPIO17 | audio pads | D10 (GPIO9) |
| Amp ENABLE / MUTE | GPIO19 | audio pads | D0 (GPIO1) |
| +5 V, GND | — | marked +5V POWER / GND in the module-pins photo | 5V, GND |
| Park the original | EN | J3 `EN` → J3 `GND` | — |

J3 is the 6-pin header adjacent to the module: `IO0`, `RXD0`, `TXD0`, `+3V3_W`,
`GND`, `EN`.

The I2C sensors (SHT4x and SGP40: GPIO14 SCL, GPIO27 SDA) also go to the
original ESP32. The UART of the CO2 sensor (GPIO2 / GPIO15) also goes to the
original ESP32. No config here reads these sensors yet, so they need no wire
for this config.

<img src="./images/mcu_uart_audio.jpg" width="420" alt="MCU UART and audio pads, J3">

<img src="./images/audio_connection.jpg" width="420" alt="Audio lines: SD, BCLK, WS, EN">

<img src="./images/uart_2_i2c.jpg" width="420" alt="Module pins: MCU UART, I2C sensors, CO2 UART, audio, +5 V and GND">

The install guide has more on [wiring, parking the original, strapping pins](../../docs/installing.md#4-add-your-own-esp32).

## 5. Assembly

Reverse the disassembly: twist the top head back on clockwise. There are no
other notes for this model yet. The install guide tells you
[what to check when the unit has power](../../docs/installing.md#5-assembly).

## Hardware & protocol notes

The Sprout's additional serial commands (async events, nightlight, breathing,
white noise) are in [PROTOCOL.md](./PROTOCOL.md).
