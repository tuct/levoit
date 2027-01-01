[← Back to Components](../README.md)

# Levoit ESPHome Component

This is a custom ESPHome component for Levoit air purifiers (Core and Vital series)
and humidifiers (Superior 6000S). It gives local control without a cloud dependency.

> The **Superior 6000S** is a humidifier, not a purifier. But it speaks the same
> MCU protocol, so it is one more `model:` here. It is ported from
> [Jyers/esphome-projects](https://github.com/Jyers/esphome-projects) and
> **has not been verified on hardware**. Refer to
> [devices/levoit-superior-6000s](../../devices/levoit-superior-6000s).

[Refer to the Supported Models, the Feature Matrix and the Changelog](../../README.md)


## Installation

### Hardware Setup

- ⚠️ The first flash requires disassembly and serial access (TX, RX, GND, EN, GPIO0)
- 💡 The FCC filing for most Levoit models includes **internal photos of the
  bare PCB**. Look at them before you open the unit. Browse grantee
  [`2ARBY`](https://fccid.io/2ARBY) (Arovast Corporation) or
  [`2AB22`](https://fccid.io/2AB22) (VeSync, newer models) to find your model.
  The photos show the module and the test pads in advance


#### Option 1: Flash Original ESP32 Directly
Flash ESPHome directly onto the original ESP32-Solo-1 module with a serial connection.

#### Option 2: Dual ESP Setup (Preserve Original)
Keep the original ESP32 functional and add a custom ESP32 for ESPHome control. With this setup, you can switch between firmware versions and do MCU firmware updates.

**Hardware Setup:**
1. Install a **2-position switch** to select the active ESP32. Do not operate the switch when the unit has power.
2. Wire the switch:
   - **Common (middle)**: Connect to GND
   - **Position A**: Connect to EN pin of original ESP32
   - **Position B**: Connect to EN pin of new ESP32

3. Connect new ESP32:
   - Power (3.3V) and GND from purifier PCB
   - TX/RX to MCU UART pins (parallel to original ESP32)

**Benefits:**
- ✅ Revert to factory firmware at any time
- ✅ Perform official MCU firmware updates when needed
- ✅ Test ESPHome changes without risk
- ⚠️ **Note**: New MCU firmware may require protocol updates in this component


**Recommended modules:**
- **[Seeed XIAO ESP32-S3](https://www.seeedstudio.com/XIAO-ESP32S3-p-5627.html?sensecap_affiliate=3gGMlPv&referring_service=link)** - Compact form factor, easy to integrate
- **[Seeed XIAO ESP32-C3](https://www.seeedstudio.com/Seeed-XIAO-ESP32C3-p-5431.html?sensecap_affiliate=3gGMlPv&referring_service=link)** - Budget-friendly alternative
- Any ESP32 module with UART and sufficient GPIO pins

<table>
<tr><th><a href="https://www.seeedstudio.com/XIAO-ESP32S3-p-5627.html?sensecap_affiliate=3gGMlPv&referring_service=link">Seeed XIAO ESP32-S3</a></th><th><a href="https://www.seeedstudio.com/Seeed-XIAO-ESP32C3-p-5431.html?sensecap_affiliate=3gGMlPv&referring_service=link">Seeed XIAO ESP32-C3</a></th></tr>
<tr>
<td align="center"><a href="https://www.seeedstudio.com/XIAO-ESP32S3-p-5627.html?sensecap_affiliate=3gGMlPv&referring_service=link"><img src="../../docs/images/xiao/xiao-esp32s3.jpg" width="150" alt="Seeed XIAO ESP32-S3, top"></a></td>
<td align="center"><a href="https://www.seeedstudio.com/Seeed-XIAO-ESP32C3-p-5431.html?sensecap_affiliate=3gGMlPv&referring_service=link"><img src="../../docs/images/xiao/xiao-esp32c3.jpg" width="150" alt="Seeed XIAO ESP32-C3, top"></a></td>
</tr>
</table>

### Hardware Access

Each model has a different disassembly procedure. Refer to the model-specific guides in [projects/free-levoit](../../projects/free-levoit/) for:
- PCB pinout diagrams
- Disassembly instructions
- UART pin locations
- Photos and wiring diagrams


### Software Installation

#### Step 1: Add External Component
In your ESPHome YAML configuration:

**Local Development:**
```yaml
external_components:
  - source:
      type: local
      path: ../../../components  # Relative to your YAML file
    components: [levoit]
```

**Production (GitHub):**
```yaml
external_components:
  - source:
      type: git
      url: https://github.com/tuct/esphome-projects
      ref: main
    components: [levoit]
```

#### Step 2: Set esp32 variant

For Core 300/400s and Levoit 100s/200s:

esp32:
  board: esp32dev
  framework:
    type: esp-idf
    sdkconfig_options:
      CONFIG_FREERTOS_UNICORE: y

For a custom ESP, set the values for its board.


#### Step 3: Configure UART
Match your hardware connections:
```yaml
uart:
  tx_pin: GPIO17   # ESP TX → MCU RX for original ESP32!
  rx_pin: GPIO16   # ESP RX → MCU TX for original ESP32!
  baud_rate: 115200
```

#### Step 4: Add Levoit Component
Specify your model (it must match the device):
```yaml
levoit:
  id: air_purifier
  model: CORE300S  # Options: VITAL100S, VITAL200S, CORE200S, CORE300S, CORE400S,
                   #          CORE600S, SPROUT, EVERESTAIR, SUPERIOR6000S, ELEVA300X,
                   #          LV600S, OASISMIST450S, CLASSIC300S, VITALPETPRO, NEOCLASSIC650S
```

#### Step 5: Compile and Flash
```bash
# Compile only (check for errors)
esphome compile your-config.yaml

# Compile and upload via serial
esphome run your-config.yaml

# Upload via OTA (after initial flash)
esphome upload your-config.yaml --device your-device.local
```

For complete working examples, refer to the [free-levoit project configurations](../../projects/free-levoit/).

### Troubleshooting Installation

**No communication with MCU:**
- Verify that TX/RX are not swapped (a common mistake)
- Check 3.3V power supply voltage under load
- Enable UART debugging: `uart: debug: { direction: BOTH }`
- Confirm baud rate is 115200

**Boot loops or crashes:**
- Check that `model:` matches your actual device
- Verify that the GPIO pins do not conflict with the ESP32 bootstrap pins
- If you use an ESP32-S3, try to disable PSRAM: `psram_mode: disabled`

**Device not responding in Home Assistant:**
- Confirm that the ESPHome API is enabled
- Check WiFi credentials and network connectivity
- Review logs: `esphome logs your-config.yaml`
- Verify model detection: Look for "Model set to: CORE300S (ModelType=2)" in the logs




## Architecture

### Component Structure
```
levoit/
├── levoit.cpp/.h           # Main component, UART handling, message routing
├── levoit_message.h/.cpp   # Message building and frame construction utilities
├── decoder.cpp/.h          # Frame parsing and message dispatch
├── types.h                 # Enum definitions for commands and entity types
├── core_status.cpp/.h      # Core series status/timer payload decoders
├── vital_status.cpp/.h     # Vital series status payload decoders
├── core_commands.cpp/.h    # Core series command builders (300S/400S)
├── vital_commands.cpp/.h   # Vital series command builders (100S/200S)
├── decoder_helpers.h       # Shared utility functions
├── tlv.cpp/.h             # TLV encoding for complex payloads
└── [platform]/            # ESPHome platform integrations
    ├── fan/               # Fan entity
    ├── switch/            # Switch entities (display, lock, etc.)
    ├── number/            # Number entities (timer, room size)
    ├── select/            # Select entities (auto mode)
    ├── sensor/            # Sensor entities (PM2.5, CADR, filter life)
    ├── binary_sensor/     # Binary sensor entities (filter low status)
    ├── button/            # Button entities (filter reset)
    └── text_sensor/       # Text sensor entities (timer display)
```

### Protocol Details
- **Interface**: UART at 115200 baud
- **Frame Format**: `A5 [type:3] [seq:1] [len:1] [reserved:1] [chk:1] [cmd:1] [payload:N]`
- **Byte Order**: Little-endian for multi-byte values
- **Message Counter**: Global sequence number (`messageUpCounter`) tracks outgoing messages
- **Model Detection**: Automatic based on initial handshake (TODO)
- **Checksum**: Sum of all bytes excluding checksum byte itself


## Configuration Example

```yaml
external_components:
  - source:
      type: local
      path: ../../../components  # or use git source
    components: [levoit]

uart:
  tx_pin: GPIO4
  rx_pin: GPIO5
  baud_rate: 115200

levoit:
  id: air_purifier
  model: CORE300S  # or VITAL100S, VITAL200S, CORE200S, CORE400S, CORE600S,
                   #    SPROUT, EVERESTAIR, ELEVA300X, VITALPETPRO, SUPERIOR6000S (humidifier),
                   #    NEOCLASSIC650S (humidifier),
                   #    LV600S, OASISMIST450S, CLASSIC300S (humidifiers, uart at 9600)

fan:
  - platform: levoit
    levoit: air_purifier
    name: "Air Purifier"

switch:
  - platform: levoit
    levoit: air_purifier
    name: "Display"
    type: display
  - platform: levoit
    levoit: air_purifier
    name: "Child Lock"
    type: child_lock

number:
  - platform: levoit
    levoit: air_purifier
    name: "Timer"
    type: timer
  - platform: levoit
    levoit: air_purifier
    name: "Filter Lifetime (months)"
    type: filter_lifetime_months

sensor:
  - platform: levoit
    levoit: air_purifier
    name: "Current CADR"
    type: current_cadr
  - platform: levoit
    levoit: air_purifier
    name: "Filter Life Left"
    type: filter_life_left

binary_sensor:
  - platform: levoit
    levoit: air_purifier
    name: "Filter Low"
    type: filter_low

button:
  - platform: levoit
    levoit: air_purifier
    name: "Reset Filter Stats"
    type: reset_filter_stats

text_sensor:
  - platform: levoit
    levoit: air_purifier
    name: "Timer Remaining"
    type: timer_duration_remaining
  - platform: levoit
    levoit: air_purifier
    name: "MCU Version"
    type: mcu_version

select:
  - platform: levoit
    levoit: air_purifier
    name: "Night Light"
    type: nightlight  # Core200S only
```

For complete configuration examples, refer to the [free-levoit project](../../projects/free-levoit/).

## Filter Life Calculation

The **Filter Life Left** sensor shows the filter life as a percentage (0-100%). The calculation is the one that the stock Vital ESP firmware uses ([#272](https://github.com/tuct/levoit/issues/272)). It applies to all air purifiers.

### How It Works

1. **Two counters**:
   - `filter_seconds` is the wear. A second at full CADR in normal air counts one second. A second at a speed that moves half the air counts half.
   - The filter use time is the seconds that the unit is on, at all speeds, also in Sleep mode.
   - The component adds the time from the last pass on every pass of the main loop.
   - It saves the counters one time per completed hour and when the firmware shuts down. Thus a power cut loses one hour at most.

2. **PM2.5 weight**:
   - The wear also follows the air quality, with the PM2.5 steps of the stock firmware.
   - The weight is 5 / 30 / 75 / 125 / 200 for a PM2.5 of up to 10 / 50 / 100 / 150 / more than 150 µg/m³. The component divides the weight by 8.
   - Before the first PM2.5 reading, and on models without a PM2.5 sensor (Core 200S), the weight is 8 ÷ 8 = 1.

3. **CADR at the current speed**:
   - Vital 100S and Vital 200S: the airflow table of the stock firmware for the running level 0 (Sleep and Auto idle) to 4.
   - Vital 100S: 50, 94, 148, 194, 246. Vital 200S: 98, 150, 212, 292, 421. The CADR is `CADR × airflow ÷ airflow at level 4`.
   - All other models: `CADR × speed ÷ max_speed`. Level 1 derates to approximately 63% in Sleep mode.

4. **Percentage Calculation**:
   ```
   Lifetime       = 30 days × 24 hours × 3600 s × Filter Lifetime (months)
   Wear %         = 100 - (filter_seconds ÷ Lifetime × 100)
   Highest %      = 100 - (use time ÷ Lifetime × 100)
   Lowest %       = 100 - (use time ÷ (Lifetime × 2/3) × 100)
   Filter Life %  = Wear %, kept between Lowest % and Highest %
   ```
   - Thus the filter lasts for the lifetime of use in clean air, at all speeds. In bad air, it lasts for 2/3 of the lifetime at least.
   - At the default of 8 months, this is 240 days and 160 days of use, the same as the stock Vital firmware.
   - The **Used CADR** number shows the wear in cubic metres (`filter_seconds × CADR ÷ 3600`).
   - The component clamps the value to the 0-100% range. It publishes the value every 10 seconds, as a float with one decimal place.
   - The humidifiers do not use the use-time band.

5. **Binary Sensor Threshold**:
   - The **Filter Low** binary sensor activates when `Filter Life % < 5%`.
   - Use it for automations (for example, reminders to order a replacement).

6. **Update from an earlier version**:
   - Before 1.9, the wear counter was in cubic metres. The firmware converts an existing value one time, at the first boot.
   - Before the use time was added, the firmware did not count it. At the first boot, the firmware sets the use time to `filter_seconds`, so the percentage does not change at the update.

### Resetting Filter Stats

- Use the **Reset Filter Stats** button to reset `filter_seconds`, the use time and `total_runtime` to 0.
- This sets the filter life percentage back to 100%.
- The component writes the reset to device storage immediately.

### Configuration

Set the filter lifetime with the **Filter Lifetime (months)** number entity:
```yaml
number:
  - platform: levoit
    levoit: air_purifier
    name: "Filter Lifetime (months)"
    type: filter_lifetime_months
    min_value: 1
    max_value: 24
    step: 1
```

Default: 8 months. The default applies only to a unit without a saved value. Set the value to the rated life of your filter in clean air.

## Development Notes

### Code Organization
- **Message Building**: Centralized in `levoit_message.h/.cpp` with inline functions for efficiency
- **Command Builders**: Separated into `core_commands.cpp` and `vital_commands.cpp` for model-specific logic
- **Global Counter**: `messageUpCounter` tracks outgoing message sequence (inline variable in `levoit_message.h`)

### The core without ESPHome
The protocol lives in `LevoitDevice` ([levoit_device.h](levoit_device.h)) and
in the decoders and builders around it. They are in namespace `levoit`, with no
ESPHome in them. A firmware that is not ESPHome (for example, a Matter firmware)
takes this folder as an ESP-IDF component through the component manager. It
implements two small interfaces:

- `LevoitPlatform` ([levoit_platform.h](levoit_platform.h)): the UART, clock,
  timeouts and saved counters.
- `LevoitHost` ([levoit_state.h](levoit_state.h)): it receives the state changes
  and maps them to whatever the firmware exposes.

```yaml
# main/idf_component.yml
dependencies:
  levoit:
    git: https://github.com/tuct/levoit.git
    path: components/levoit
    version: "1.12.0"   # a tag of this repo
```

[tests/idf](../../tests/idf) is the smallest such project; CI builds it on
every change to this folder. The plan and the steps that led here are in
[docs/shared-core.md](../../docs/shared-core.md).

### Adding New Commands
1. Add an enum value to `CommandType` in [types.h](types.h)
2. Implement the command in `build_core_command()` or `build_vital_command()`, for the model series
3. Pattern: Define `msg_type` and `payload` vectors, return `build_levoit_message(msg_type, payload, messageUpCounter)`
4. The `build_levoit_message()` function handles frame construction, counter insertion, and checksum calculation

### Debugging
Enable verbose logging in your YAML:
```yaml
logger:
  level: VERBOSE
  
uart:
  debug:
    direction: BOTH  # Monitor raw UART traffic
```



## Known Issues & TODO
- [x] Implement custom sleep mode settings (Vital 200S)
- [ ] Model-specific room size validation based on CADR ratings
- [x] Verify Core 300S/400S protocol differences (MCU version dependency)
- [x] WiFi LED control and status indication after connection
- [x] Add filter life time and current CADR sensors
- [x] Add filter low binary sensor (< 5% threshold)
- [x] Add reset filter stats button
- [x] Enable filter reset from Home Assistant
- [x] Enable filter reset from Device (Long press sleep)
- [x] Add appropriate icons for entities
- [x] Test compatibility with ESPHome 2025.12+ (preset mode API changes)
- [x] Update to ESPHome 2025.12.5 (completed)


## Credits

Special thanks to the original developers who reverse-engineered the Levoit protocols:
- [targor](https://github.com/targor/) - [Levoit Vital integration](https://github.com/targor/levoit_vital/)
- [mulcmu](https://github.com/mulcmu/) - [Levoit Core 300S](https://github.com/mulcmu/esphome-levoit-core300s)
- [acvigue](https://github.com/acvigue/) - [Levoit Core integration](https://github.com/acvigue/esphome-levoit-air-purifier)
- [Jyers](https://github.com/Jyers/) - [Superior 6000S humidifier support](https://github.com/Jyers/esphome-projects)

## License

This component is provided as-is for educational and personal use. Levoit and related trademarks are property of their respective owners.

## Features

Core200s

![PCB back](../../devices/levoit-core200s/images/controls_sensors.png)
![PCB back](../../devices/levoit-core200s/images/config_diag.png)

Core300s - with Air Quality and Auto

![PCB back](../../devices/levoit-core300s/images/filters.png)
![PCB back](../../devices/levoit-core300s/images/config.png)

#### Fan

The fan is a native Home Assistant Fan component with preset support.
The available speed levels and presets depend on the model.

| Model | Speed Levels | Preset Modes |
|---------|------------|-------------|
| C200S | 1–3 | Manual, Sleep |
| C300S | 1–3 | Auto, Manual, Sleep |
| C400S | 1–4 | Auto, Manual, Sleep |
| C600S | 1–4 | Auto, Manual, Sleep |
| V100S | 1–4 | Auto, Manual, Sleep, Pet |
| V200S | 1–4 | Auto, Manual, Sleep, Pet |
| Sprout | 1–4 | Auto, Manual |
| EverestAir | 1–3 | Auto, Turbo, Manual |
| Eleva 300X | 1–4 (4 = Turbo) | Auto, Manual, Sleep |
| Vital Pet Pro | 1–3 | Auto, Manual, Sleep |
| OasisMist 450S | 1–9 (mist level) | Auto, Manual |
| Classic 300S | 1–9 (mist level) | Auto, Manual, Sleep |
| NeoClassic 650S | 1–5 (mist level) | Auto, Manual, Sleep |

The `fan_operating_mode` select exposes the active fan mode as a normal ESPHome select. It is for dashboards that do not render fan presets directly. It stays synchronized with the MCU fan-mode status. It uses the same model-specific Manual / Sleep / Auto / Pet / Turbo modes as the fan preset path.


#### Vent Angle & Cover (EverestAir)

The Everest Air adds a **motorized vent louver** and a **cover/door sensor**. The other models do not have them:

| Feature | Type | Config Key | Description |
|---------|----|------------|-------------|
| Vent Angle | number | `vent_angle` | Motorized louver angle, 45–90° (CMD `02 12 55`, status TLV `0x14`) **EverestAir only** |
| Cover Open | binary_sensor | `cover_open` | Back/filter door open. The unit powers itself off when the door is open (TLV `0x15`) **Sprout + EverestAir** |

You set the vent angle with a number entity (45° = nearly closed/upward, 90° = fully open/forward). The MCU echoes the current angle back in status tag `0x14`. The angle reads `0` when the unit is powered off.


#### Mute, AQI Ring & AQI (Eleva 300X)

The Eleva 300X speaks the Vital protocol, with a few additions. Its MCU pushes status (`02 00 55`) as a REPORT frame (type `0x02`) instead of SEND (`0x22`). The component echoes every sensor report (`02 23 55`) back to the MCU, as the stock firmware does. Turbo is fan level 4, not a fan mode as on the EverestAir.

| Feature | Type | Config Key | Description |
|---------|----|------------|-------------|
| Mute | switch | `mute` | Panel beeps off (CMD `02 17 55`, 4-byte value, status TLV `0x2D`) **Eleva 300X only** |
| AQI Ring Dim | switch | `aqi_ring_dim` | Dim the AQI light ring (CMD `02 04 55` key `0x02`, status TLV `0x32`) **Eleva 300X only** |
| AQI | sensor | `aqi_index` | Numeric AQI 0–500 (status TLV `0x2C`); `aqi` carries the 1–4 air-quality level **Eleva 300X only** |
| Ambient Light | sensor | `ambient_light` | Raw light sensor reading (status TLV `0x34`) **Eleva 300X only** |
| Quiet Period | switch | `quiet_period` | Quiet period on/off. It lowers the fan one level when active (CMD `02 21 55` key `0x05`) **Eleva 300X only** |
| Quiet Trigger | select | `quiet_trigger` | Light (darkness) / Timer (`quiet_start`–`quiet_end`) (key `0x06`) **Eleva 300X only** |
| Quiet Start / End | number | `quiet_start`, `quiet_end` | Quiet window in hours after midnight, 22.5 = 22:30 (keys `0x07`/`0x08`) **Eleva 300X only** |
| Quiet Active | binary_sensor | `quiet_active` | Quiet period currently active (MCU event key `0x09`: 7 start, 8 end) **Eleva 300X only** |
| Adaptive Start | switch | `adaptive_start` | Adaptive start flag (key `0x02`); VeSync runs the on/off logic in the cloud **Eleva 300X only** |
| Dynamic Manual | switch | `dynamic_manual` | Manual speed jumps to turbo on pollution (key `0x03`) **Eleva 300X only** |
| Dynamic Sleep | switch | `dynamic_sleep` | Dynamic sleep (key `0x04`) **Eleva 300X only** |

The MCU runs the quiet period itself. For the Timer trigger, it needs the local time. It asks for the time at boot (`02 22 55`). Give the `levoit:` block a `time_id` (for example, Home Assistant or SNTP time). The component then answers that request and sends the time again after every clock sync. The timer uses the Vital `timer` number. The MCU pushes its countdown as a REPORT every second. The ESP estimates the filter life, as for the other models. The `reset_filter_stats` button also sends the stock reset pair to the MCU (`02 05 55` + `03 00`, then `04 01 00` = not a genuine filter). A filter reset on the panel of the unit (`02 05 55` + `03 01 00` from the MCU) resets the ESP counters. At boot, the component reports "not a genuine filter" (`04 01 00`), as a stock unit with an unlinked filter does. The protocol notes are in [the Eleva 300X folder](../../devices/levoit-eleva-300x/PROTOCOL.md).


#### Custom Sleep Mode (Vital 200S)

In the custom sleep mode, the unit does these stages in sequence: quick clean, white noise, sleep, daytime. The entities have the options of the VeSync app.

| Feature | Type | Config Key | Description |
|---------|----|------------|-------------|
| Sleep Mode Type | select | `sleep_preference` | Default / Custom1 / Custom2. With Default, the MCU ignores changes to the settings below (TLV `0x18`) |
| Quick Clean | switch, number, select | `quick_clean`, `quick_clean_minutes`, `quick_clean_fan_speed` | On/off, minutes, fan speed Minimum / 1–4 (TLV `0x19`–`0x1B`) |
| White Noise | switch, number, select | `white_noise`, `white_noise_minutes`, `white_noise_fan_speed` | On/off, minutes, fan speed Minimum / 1–4. It is fan noise, not a speaker (TLV `0x1C`–`0x1E`) |
| Sleep | number, select | `sleep_minutes`, `sleep_fan_speed` | Minutes, fan speed Minimum / 1–4 / Auto (TLV `0x20`, `0x1F`) |
| Daytime | switch, select | `daytime_enabled`, `daytime_work_mode` | On: the unit continues after sleep. Off: the unit goes off. Work mode Auto / 1–4 / Pet (TLV `0x21`–`0x23`) |

The earlier types `quick_clean_fan_level`, `sleep_fan_level`, `daytime_fan_level` and `daytime_fan_mode` continue to work in your own configurations.

#### OasisMist 450S (humidifier)

Use `model: OASISMIST450S`, with the UART at **9600** baud. The decode comes from captures of an EU LUH-O451S-WEU with MCU 1.0.21 and the stock ESP ([uart/](../../devices/levoit-oasismist-450s/uart/)). The entities are in [common.yaml](../../devices/levoit-oasismist-450s/common.yaml). It is tested on hardware with an added XIAO ESP32-C3.

| Feature | Type | Config Key | Description |
|---------|----|------------|-------------|
| Humidifier | fan | — | Power, mist level 1–9 as the speed, Manual / Auto as the preset |
| Night Light | light | `type: nightlight` | RGB night light. The colour carries the brightness, as the app sends it (CMD `01 C2 40`) |
| Target Humidity | number | `humidity_target` | 40–80 %. Set `min_value`/`max_value` in YAML. The component also sends it with Auto |
| Warm Mist Level | number | `warm_level` | 0–3 (CMD `01 12 41`) |
| Timer | number | `timer` | Minutes. The timer runs on the ESP, as on the stock firmware, and ends with a power off. A power off of the unit clears it |
| Auto Off | switch | `auto_off` | The app's auto-off (CMD `01 E5 A5`), an Auto setting. On: Auto stops misting at the target. Off: Auto keeps misting. Outside Auto, the component sends nothing and the switch goes back. The MCU does not report it. The switch shows the last value sent and turns on when Target Reached does |
| Display | switch | `display` | Display on/off |
| Humidity, Temperature | sensor | `humidity`, `temperature` | Humidity reads unknown until the sensor has a reading after mains power |
| Mist Level | sensor | `mist_level` | The level the mister runs at. 0 when off |
| Water Tank Empty, Tank Removed, Humidifying | binary_sensor | `water_tank_empty`, `tank_removed`, `humidifying` | With an empty tank, the MCU switches the unit off itself after approximately 9 s |
| Target Reached | binary_sensor | `target_reached` | Auto-off stopped Auto at its target (status offset 22), the app's "Target reached" |

The MCU pushes its status on a change and approximately one time each minute. Thus the component asks for the status one time at boot and after each target change, as the stock ESP does. The `type` of the light platform defaults to `sprout`, so existing Sprout configs do not change.


#### Classic 300S (humidifier)

Use `model: CLASSIC300S`, with the UART at **9600** baud. The decode comes from captures of an EU unit with MCU 1.0.25 and the stock ESP ([uart/](../../devices/levoit-classic-300s/uart/)). The entities are in [common.yaml](../../devices/levoit-classic-300s/common.yaml). It works on an added XIAO ESP32-C3. The XIAO S3 and the original module are untested.

| Feature | Type | Config Key | Description |
|---------|----|------------|-------------|
| Humidifier | fan | — | Power, mist level 1–9 as the speed, Manual / Sleep / Auto as the preset |
| Target Humidity | number | `humidity_target` | 30–80 %. Set `min_value`/`max_value` in YAML. The component sends it with Auto or Sleep (CMD `01 80 40` / `01 82 40`). In Manual or when off, it sends nothing and the number goes back |
| Night Light | select | `nightlight` | Off / Mid (50 %) / Full (100 %) (CMD `01 03 A0`) |
| Timer | number | `timer` | Minutes. The timer runs on the ESP, as on the stock firmware, and ends with a power off. The MCU only shows the timer icon (CMD `01 6A A2`) |
| Auto Off | switch | `auto_off` | CMD `01 E5 A5`. On: misting stops at the target. Off: misting continues at level 1. Auto and Sleep only. The MCU does not report it. The switch turns on when Target Reached does |
| Display | switch | `display` | Display on/off |
| Humidity, Temperature, Mist Level | sensor | `humidity`, `temperature`, `mist_level` | Mist level is 0 when the unit does not mist |
| Water Tank Empty, Tank Removed, Humidifying, Target Reached | binary_sensor | `water_tank_empty`, `tank_removed`, `humidifying`, `target_reached` | |
| Fault, Error Message | binary_sensor, text_sensor | `mcu_fault`, `error_message` | The MCU's error code (`E1`), from [Taxom's protocol notes](../../devices/levoit-classic-300s/PROTOCOL.md#other-work), not seen in a capture |
| Power Button Held | binary_sensor | `power_button_held` | On at approximately 5 s into a hold. Off on release or at 15 s. The component does not reset anything at 15 s |


#### NeoClassic 650S (humidifier)

Use `model: NEOCLASSIC650S`, with the UART at 115200 baud. The commands and the status fields come from the stock ESP firmware of a LUH-N651S-WUS ([PROTOCOL.md](../../devices/levoit-neoclassic-650s/PROTOCOL.md)). There is no capture of the stock ESP. The [frames of the MCU](../../devices/levoit-neoclassic-650s/uart/), version 1.0.05, come from a run with this component. The entities are in [common.yaml](../../devices/levoit-neoclassic-650s/common.yaml). It runs on the original modules of two units.

| Feature | Type | Config Key | Description |
|---------|----|------------|-------------|
| Humidifier | fan | — | Power, mist level 1–5 as the speed, Manual / Sleep / Auto as the preset (CMD `02 00 50`, `02 33 55`, `02 32 55`). The component refuses a mode or a level without water or tank, as the stock ESP does |
| Night Light | light | `type: white_nightlight` | White light, 1–100 %, 1700–5500 K (CMD `02 0B 55`). A brightness from the light entity lasts until the light goes off |
| Night Light Low, High | number | `nightlight_low`, `nightlight_high` | The two brightness steps of the panel button, 1–100 % |
| Target Humidity | number | `humidity_target` | 20–90 % (CMD `02 36 55`). Set `min_value`/`max_value` in YAML. Auto and Sleep only. In Manual or when off, the component sends nothing and the number goes back |
| Auto Preference | select | `auto_mode` | Smart / Turbo / Moderate / Gentle (CMD `02 37 55`). It does not change the mode. Refused when off |
| Timer | number | `timer` | Minutes. The timer runs on the ESP, as on the stock firmware, and ends with a power off. The MCU shows it (CMD `02 19 50`) |
| Scene | select | `scene` | Off / Wake Up / Sleep Aid / Rhythm (CMD `02 60 55`, `02 66 55`, `02 61 55`). The MCU brightens the light gradually, dims it gradually, or pulses it; the mist goes on as it is. At the end, the state from before comes back. From the stock firmware. The status does not show what the light does |
| Scene Length | number | `scene_minutes` | 1–240 minutes, 15 at first. For the next scene. The ESP counts and saves it |
| Display | switch | `display` | The display setting (CMD `02 0F 50`). Refused when off and in Sleep |
| Humidity, Temperature, Mist Level | sensor | `humidity`, `temperature`, `mist_level` | Mist level is 0 when the unit does not mist |
| Cleaning Progress, Cleaning Due | sensor, binary_sensor | `clean_progress`, `clean_reminder` | Status tags `2A` and `29` |
| Reset Cleaning Reminder | button | `reset_clean_reminder` | CMD `02 65 55` |
| Water Tank Empty, Tank Removed, Humidifying, Target Reached | binary_sensor | `water_tank_empty`, `tank_removed`, `humidifying`, `target_reached` | The MCU reports the tank only when the unit is on |
| Fault, Error Message | binary_sensor, text_sensor | `mcu_fault`, `error_message` | Status tags `2B` and `11`, from the stock firmware, not seen in a capture |
| Power Button Held | binary_sensor | `power_button_held` | On at approximately 5 s into a hold (CMD `02 42 51`). Off after the hold or at 15 s. The component does not reset anything at 15 s |


#### Vital Pet Pro

Use `model: VITALPETPRO`, with the UART at 115200 like the other Vital models. The decode comes from 25 captures of an EU LAP-P501S-WEU with MCU 1.0.01 and the stock ESP 1.0.0 ([uart/](../../devices/levoit-vital-pet-pro/uart/README.md)). The entities are in [common.yaml](../../devices/levoit-vital-pet-pro/common.yaml). It is tested on that unit, on its original ESP32-C3 module and on a XIAO ESP32-C3.

| Feature | Type | Config Key | Description |
|---------|----|------------|-------------|
| Fan | fan | — | Power, speed 1–3, Manual / Sleep / Auto as the preset. The speed is the Manual speed (status tag `0x05`). Tag `0x04` also carries the level that Auto and Sleep run at |
| Auto Mode | select | `auto_mode` | Quiet / Balanced / Performance: fan modes `08` / `09` / `0A`. The component sends each one as the mode (CMD `02 02 55`). A selection switches the fan to Auto. The fan's Auto preset sends the last one (Balanced at first), as the app does |
| Display | switch | `display` | The display setting (status `0x07`). It sends `02 04 55`. As the stock ESP does, it also sends the display setting `02 19 55` with the stored schedule. The schedule itself (on from/until, status `0x35`–`0x37`) runs on the stock ESP. The component does not offer it |
| Mute | switch | `mute` | Panel beeps off (CMD `02 17 55`, status `0x28`) |
| Child Lock | switch | `child_lock` | As on the Vital (CMD `02 40 51`, status `0x0E`). The LOCK key also reports here |
| Self Clean | switch | `self_clean` | Pre-filter self clean, 720 s (status `0x2E`). On starts it (CMD `02 07 55` + `01`). Off pauses it (`02`). A start within the time that a paused run had left resumes that run. A later start starts over. A fan change pauses a running clean. The MCU runs the fan at Manual 1 during the clean |
| Self Clean Remaining | sensor | `self_clean_remaining` | Seconds left (status `0x2F`) |
| Self Clean Paused | binary_sensor | `self_clean_paused` | A paused run can still be resumed (status `0x16` = `0x80`) |
| TVOC, TVOC Level | sensor | `tvoc`, `tvoc_level` | TVOC as the app shows it, 1–500, no unit (status `0x34`), and its level 1–4 (`0x31`) |
| PM2.5, AQI | sensor | `pm25`, `aqi` | As on the Vital. AQI 1–4 is the app's four steps. In one capture (session10), it looked like the worse of PM2.5 and TVOC |
| Timer | number | `timer` | Minutes. The timer runs on the ESP, as on the stock firmware, and ends with a power off |
| Filter | sensor, button | `filter_life_left`, `reset_filter_stats` | Filter life on the ESP. The component pushes its % to the panel (`02 05 55` + `02 01 <pct>`). The button also sends the app's reset (`03 00`). A reset on the panel (`03 01 00` from the MCU) resets the ESP counters. Current CADR and the filter wear follow the level the fan runs at (tag `0x04`), spec 251 m³/h at level 3. Sleep (`06`) and the `0F` seen in Auto count as the lowest level, derated as Sleep |
| Power Button Held | binary_sensor | `power_button_held` | On a few seconds into a hold of the power key. Off approximately 2 s later (CMD `02 42 51` from the MCU, `02` / `03`). The stock ESP starts Wi-Fi pairing on it |
| Auto Clean Mode | select | `auto_clean_mode` | Off / Schedule / Auto. The ESP runs it, as the stock ESP does: no capture shows the setting reaching the MCU. Schedule starts a self clean every day at Auto Clean Time. Auto starts one at that time only after Auto Clean After % of the filter is used since the last clean. A clean starts within 15 min of the set time, one time each day, and not during a running clean. It needs `time_id` on the `levoit` block |
| Auto Clean Time | datetime | `setting: auto_clean_time` | The time of day, 10:00 at first (`datetime` platform, type time) |
| Auto Clean After | number | `auto_clean_after` | 5–50 % of the filter's life, 5 at first |
| Filter Used Since Clean | sensor | `auto_clean_filter_used` | % of the filter's life used since the last self clean started, from the app, the panel or the schedule. A filter reset starts it again |

Pet mode and the app's Auto plus scenes are not on the MCU. Nothing reaches the MCU when they change. The protocol notes are in [the Vital Pet Pro folder](../../devices/levoit-vital-pet-pro/PROTOCOL.md). The auto clean entities and the Home Assistant time they need are in [common.yaml](../../devices/levoit-vital-pet-pro/common.yaml). The ESP saves the auto clean settings.


#### Display / Light

| Feature | Type | Config Key | Description |
|---------|----|------------|-------------|
| Display | switch | `display` | Toggle the LED display on/off |
| Child Lock | switch | `child_lock` | Disable physical buttons on the device |
| Light Detect | switch | `light_detect` | Auto-dim display when ambient light is low **Vital Series + Core 600S + EverestAir + Eleva 300X** |
| Night Light | select | `nightlight` | Night light brightness: Off / Mid / Full **Core200S + Classic 300S** |

#### Timer

| Feature | Type | Config Key | Description |
|---------|----|------------|-------------|
| Timer | number | `timer` | Run timer in minutes |
| Timer Set | text_sensor | `timer_duration_initial` | Originally set timer as a readable string (for example "2h 30 min") |
| Timer Remaining | text_sensor | `timer_duration_remaining` | Time left on the active timer (for example "1h 15 min") |

#### Filter Lifetime

| Feature | Type | Config Key | Description |
|---------|----|------------|-------------|
| Filter Lifetime | number | `filter_lifetime_months` | Expected filter lifespan in months (1–12); used to compute Filter Life % |
| Filter Life Left | sensor | `filter_life_left` | Remaining filter life as %. The component computes it from the accumulated CADR |
| Filter Low | binary_sensor | `filter_low` | `on` when Filter Life % drops below 5% ⁽¹⁾ |
| Current CADR | sensor | `current_cadr` | Calculated Clean Air Delivery Rate at current fan speed in m³/h ⁽¹⁾ |
| Reset Filter Stats | button | `reset_filter_stats` | Reset the cumulative CADR and runtime counters. This restores Filter Life % to 100%. On Core200S, Eleva 300X and Vital Pet Pro, it also sends the MCU its own filter reset |

> On every model, the component computes the filter percentage from the
> accumulated CADR. No Levoit MCU reports it. The Core200S MCU keeps a counter
> of its own, which the stock app resets. The button clears that counter too,
> but that counter does not feed the sensor.

#### Auto Mode

| Feature | Type | Config Key | Description |
|---------|----|------------|-------------|
| Auto Mode | select | `auto_mode` | Auto mode type. The options change with the model (refer to the table below) **Not for Core200S** |
| Auto Mode Room Size | number | `efficiency_room_size` | MCU-reported room area for efficient auto mode in m². It shows the device status (`0` outside Room Size). A new value goes to the MCU at once and switches the fan to Auto. In the Core 300S / 400S / 600S and Vital configs, it is a **diagnostic** entity: set the Preset instead **Not for Core200S / EverestAir** |
| Auto Mode Room Size Preset | number | `auto_profile_room_size_input` | The room size to use. The component sends it when you select Room Size/Efficient, and **at once when Room Size is already active**. It persists across reboots, so Default/Quiet status resets do not erase the target. **Not for Core200S / EverestAir** |
| Efficiency Counter | sensor | `efficiency_counter` | Seconds remaining at high fan speed in efficient auto mode **Vital only** |
| Auto Mode High Fan Time | text_sensor | `auto_mode_room_size_high_fan` | Time still running at high speed in efficient auto mode, human readable **Vital only** |

Auto Mode configures the purifier's automatic behavior. It is different from the active fan preset/mode. On models with fan Auto support, a change of Auto Mode enters the fan's Auto preset. Direct fan speed changes switch the fan preset to Manual.

When you select Room Size/Efficient, the purifier uses **Auto Mode Room Size Preset** (`auto_profile_room_size_input`) as the coverage target. It sends that value to the MCU automatically. A change of the Preset when Room Size is the active auto mode sends the new size immediately. The fan mode does not change. The **Auto Mode Room Size** number (`efficiency_room_size`) still shows what the MCU reports back in status payloads. Default and Quiet profiles report `0`, which is normal. Thus, set the Preset. The device configs show Auto Mode Room Size under *Diagnostic* in Home Assistant (`entity_category: diagnostic`). The exception is the Sprout, which has no Preset.

Auto mode options per model:

| Model | Options | Room Size Range |
|-------|---------|----------------|
| C200S | — | up to 40 m² (430 ft²) |
| C300S | Default / Quiet / Room Size | 9–50 m² (97–538 ft²) |
| C400S | Default / Quiet / Room Size | 9–38 m² (97–409 ft²) |
| C600S | Default / Quiet / Room Size / ECO | 9–147 m² (97–1,582 ft²) |
| V100S | Default / Quiet / Efficient | 9–52 m² (97–560 ft²) |
| V200S | Default / Quiet / Efficient | 9–87 m² (97–936 ft²) |
| Sprout| Default / Quiet / Efficient | 9–57 m² (97–936 ft²) |
| EverestAir| Default / Eco | — (no room-size setting) |
| Vital Pet Pro | Quiet / Balanced / Performance | — (no room-size setting) |

#### Air Quality Sensors

| Feature | Type | Config Key | Description |
|---------|----|------------|-------------|
| PM2.5 | sensor | `pm25` | Particulate matter concentration in µg/m³ from built-in sensor **Not for Core200S** |
| PM1.0 | sensor | `pm1_0` | Particulate matter concentration in µg/m³ from built-in sensor **only Sprout, EverestAir and Eleva 300X** |
| PM10 | sensor | `pm10` | Particulate matter concentration in µg/m³ from built-in sensor **only Sprout, EverestAir and Eleva 300X** |
| AQI | sensor | `aqi` | Air Quality Index that the MCU reports **Not for Core200S** |

#### Info and Debug

| Feature | Type | Config Key | Description |
|---------|----|------------|-------------|
| MCU Version | text_sensor | `mcu_version` | Firmware version string of the purifier MCU chip |
| ESP Version | text_sensor | `esp_version` | Component version and the commit of the build, for example `1.7.0+3fa21c4 esphome` |
| Model | text_sensor | `model` | The configured `model:`, for example `CORE300S`. With it, Home Assistant (the Levoit ESPHome integration) can tell the device type without the config |
| Error | text_sensor | `error_message` | Device error status: "Ok" or "Sensor Error" **Not for Core200S** |
| On/Off Button Held | binary_sensor | `power_button_held` | `on` from a few seconds into a hold of the On/Off button until you release it (CMD `01 02 D1`). Use it for a long-press action such as a reset. Seen on a Core 300S **Core models** |

## Change Log

#### ESP Version: 1.12.0 - 2027.01.01

The NeoClassic 650S humidifier is a new model. Every purifier counts the filter
life as the stock Vital firmware does, and timers run to the end. The Vital 200S
gets the sleep settings of the VeSync app and its panel filter reset.

**Breaking for the Vital 200S config:** selects replace "Sleep Fan Level
(5=auto)", "Quick Clean Fan Level", "Daytime Fan Level" and "Daytime Fan Mode".
Automations that use them need the new entities. The component types stay, so
custom configs that use them still build. The "Error" entity is gone from this
config; the value was the air quality.

**Levoit component**

* **Enhancement** · **Filter life**: the stock Vital calculation (#272) on every
  purifier: wear weighted by PM2.5, a use-time counter that keeps it between the
  lifetime and 2/3 of it, the stock airflow table on the Vital 100S / 200S,
  default 8 months ([#279](https://github.com/tuct/levoit/pull/279))
* **Fix** · **Timer**: shows the last minute and goes to 0 at the end, on Core,
  Vital, Everest Air, Sprout and Eleva 300X; the Vital 200S shows the time left
  of a new timer
  ([`timer_and_reset.txt`](../../devices/levoit-vital200s/uart/listener/timer_and_reset.txt))
  ([#292](https://github.com/tuct/levoit/pull/292))

**Levoit Core models**

* **Fix** · **Core 200S**: the answer to a `01 61 40` status query is decoded,
  so a config that sends this query gets the right state back after a command
  the MCU never got. The component does not send it by itself. Frames in
  [`startup.txt`](../../devices/levoit-core200s/uart/startup.txt)
  ([#271](https://github.com/tuct/levoit/pull/271)); the ESP now answers each
  MCU frame with the same ACK as the stock firmware: type `52`, the MCU's
  sequence and a trailing `01`, in place of `12` with byte 4 `FF`. Frames in
  [`startup.txt`](../../devices/levoit-core200s/uart/startup.txt) (#274)
  ([#275](https://github.com/tuct/levoit/pull/275))

**Levoit Vital models**

* **New** · **Air quality sensor**: the Vital 200S and Eleva 300X get
  `air_quality_percent`, TLV `0A`: 100 in clean air, falling as PM2.5 rises. It
  is no sensor error, so the Vital 200S stops reporting "Sensor Error" (#272)
  ([#280](https://github.com/tuct/levoit/pull/280))
* **Enhancement** · **Vital 200S custom sleep mode**: white noise stage, fan
  speeds and daytime work mode as selects, and timers in 1 min steps, as in the
  VeSync app
  ([`cmd_from_app_2.txt`](../../devices/levoit-vital200s/uart/listener/cmd_from_app_2.txt)).
  The selects replace the sleep, quick clean and daytime level numbers and
  Daytime Fan Mode ([#290](https://github.com/tuct/levoit/pull/290))
* **Fix** · **Vital 200S**: ACKs use `04 00` and the MCU's sequence, as in all
  37 stock ACKs of
  [`boot.txt`](../../devices/levoit-vital200s/uart/listener/boot.txt), recorded
  with the original module (#274)
  ([#287](https://github.com/tuct/levoit/pull/287)); the filter reset on the
  panel (`02 05 55 {03 01 00}`) now resets the filter life, as on the Eleva 300X
  and the Vital Pet Pro. Frame at 755.4 s of
  [`filter_reset_from_device.txt`](../../devices/levoit-vital200s/uart/listener/filter_reset_from_device.txt)
  ([#288](https://github.com/tuct/levoit/pull/288))
* **Fix** · **Eleva 300X**: ACKs use `04 00` and the MCU's sequence, a report's
  ACK the sequence of the last MCU command, as in all 349 stock ACKs of
  [`filter_reset.txt`](../../devices/levoit-eleva-300x/uart/saleae/filter_reset.txt)
  (#274) ([#281](https://github.com/tuct/levoit/pull/281))
* **Fix** · **Vital 100S / 200S status**: the Vital 200S display switch follows
  the display setting (TLV `07`), so it no longer turns off in sleep mode
  ([baseline](../../docs/MCU_2.0.0_baseline.md)). On both models, a PM2.5 of
  `0xFFFF` keeps the last reading (#272)
  ([#276](https://github.com/tuct/levoit/pull/276))

**Levoit humidifiers**

* **New** · **NeoClassic 650S**: `model: NEOCLASSIC650S`; new types
  `white_nightlight`, `nightlight_low`, `nightlight_high`, `clean_reminder`,
  `clean_progress`, `reset_clean_reminder`, `scene`, `scene_minutes`. Checked
  with [MCU frames](../../devices/levoit-neoclassic-650s/uart/)
  ([#277](https://github.com/tuct/levoit/pull/277))

#### ESP Version: 1.11.0 - 2026.12.23

The component builds on ESPHome 2026.12 again. The Vital Pet Pro gets auto
clean, run on the ESP, and the Superior 6000S gets the fixes from discussion
#78 and a Fan Output sensor.

**Levoit component**

* **Fix** · **Builds on ESPHome 2026.12**: the light platform (Sprout LED ring,
  OasisMist night light) failed to compile on 2026.12, which declares
  `add_effects()` only with `USE_LIGHT_EFFECTS`; the platform now sets it for
  the Breathing effect ([#249](https://github.com/tuct/levoit/pull/249))

**Levoit Vital models**

* **New** · **Vital Pet Pro auto clean**: Auto Clean Mode (Off / Schedule /
  Auto), Auto Clean Time (a datetime time entity, new `datetime` platform), Auto
  Clean After (%) and Filter Used Since Clean; runs on the ESP with `time_id`,
  settings saved on the ESP ([#236](https://github.com/tuct/levoit/pull/236))

**Levoit humidifiers**

* **Enhancement** · **Superior 6000S**: New sensor type `fan_output`: the fan
  level the MCU runs now from status tag 0x0C, 0 when the unit idles; the fan
  entity cannot show 0
  ([capture](../../devices/levoit-superior-6000s/uart/capture_2.0.11.txt))
  ([#267](https://github.com/tuct/levoit/pull/267))
* **Fix** · **Superior 6000S**: decode status tag `0x1F` as
  `auto_dry_water_empty` so the switch reflects MCU state (LEH-S601S-WCA / MCU
  2.0.11 capture in
  [`capture_2.0.11.txt`](../../devices/levoit-superior-6000s/uart/capture_2.0.11.txt))
  ([#246](https://github.com/tuct/levoit/pull/246)); send the five expiry
  zero-timer frames at 1-second intervals instead of 60-second intervals, so the
  timer clears and sends `setDeviceOFF` in ~5 seconds rather than 5 minutes late
  (discussion #78) ([#247](https://github.com/tuct/levoit/pull/247)); drive
  `BinarySensorType::FILTER_LOW` from MCU tag `0x17` (< 5%) instead of the ESP
  CADR estimate, and enable `has_mcu_filter_reset()` so `reset_filter_stats`
  sends `02 44 55` (`protocol_sheet_1.0.5.txt` c21)
  ([#248](https://github.com/tuct/levoit/pull/248))

#### ESP Version: 1.10.0 - 2026.12.04

The Vital Pet Pro joins as a model, tested on one EU unit on its stock
ESP32-C3 and on an added XIAO ESP32-C3. Its CADR follows the speed it runs at.

**Levoit Vital models**

* **New** · **Vital Pet Pro**: `model: VITALPETPRO`: speeds 1-3, Auto
  quiet/balanced/performance, self clean, TVOC, mute, display, child lock, timer
  and filter on the ESP, and the current CADR from the running level (251 m³/h
  at speed 3), decoded from 25 captures of an EU unit (MCU 1.0.01);
  tested on it on the stock module and on a XIAO ESP32-C3
  ([#231](https://github.com/tuct/levoit/pull/231))

#### ESP Version: 1.9.0 - 2026.12.02

Three humidifiers join as models: the Classic 300S and the OasisMist 450S, both
run on an added XIAO ESP32-C3, and the LV600S on the shared core. The Superior
6000S gets fixes for its speeds, modes and MCU 1.0.9. Filter life is counted in
speed-weighted seconds; an existing counter is converted once at the first boot.

**Levoit component**

* **New** · **LV600S on the shared core**: Add `model: LV600S` with a fan
  entity, MCU-confirmed controls and timer feedback based on the [LV600S UART
  captures](../../devices/levoit-lv600s/uart/)
  ([#181](https://github.com/tuct/levoit/pull/181))
* **Enhancement** · **Filter life**: `LevoitDevice` accrues wear as seconds at
  full CADR (`get_filter_seconds`), saved under `levoit_filter_seconds` once per
  completed hour and in `shutdown()`, seeded once from `levoit_used_cadr`;
  `get_used_cadr` and the reset keep their meaning
  ([#175](https://github.com/tuct/levoit/pull/175))
* **Enhancement** · **Protocol core**: per-model capabilities (`speed_count`, `has_auto`,
  `has_air_quality`, `display_name`) and `set_filter_percent` are public on
  `LevoitDevice`; the existing CADR, speed and Auto tables route through them.
  No behaviour change ([#173](https://github.com/tuct/levoit/pull/173))

**Levoit humidifiers**

* **New** · **Classic 300S**: `model: CLASSIC300S` with its own decoder and
  builder for the `01 85 40` status; `nightlight`, `auto_off` and
  `target_reached` also work on it, from [the
  captures](../../devices/levoit-classic-300s/uart/)
  ([#225](https://github.com/tuct/levoit/pull/225))
* **New** · **OasisMist 450S**: `model: OASISMIST450S` with its own decoder and
  builder for the `01 11 41` status, a `nightlight` RGB type on the light
  platform (the Sprout light stays the default) and an `auto_off` switch, from
  [the captures](../../devices/levoit-oasismist-450s/uart/)
  ([#197](https://github.com/tuct/levoit/pull/197))
* **Fix** · **Superior 6000S**: Send commands in order
  ([mode_speed.txt](../../devices/levoit-superior-6000s/uart/mode_speed.txt),
  §06), report MCU 1.0.9 power
  ([power.txt](../../devices/levoit-superior-6000s/uart/power.txt)), fix Dry
  state/level/time
  ([drying.txt](../../devices/levoit-superior-6000s/uart/drying.txt))
  ([#176](https://github.com/tuct/levoit/pull/176)); Stop repeated status pushes
  on MCU 1.0.9 by acknowledging with protocol 02; [before/after
  capture](../../devices/levoit-superior-6000s/uart/status_acks.txt)
  ([#183](https://github.com/tuct/levoit/pull/183)); the fan offers the Humidity
  preset, Auto Profile (50%/55%) and Humidity Mode (Smart/Fan) get their two
  options, and the timer number is in hours (0–12 h) as the code always read it;
  found in [#78](https://github.com/tuct/levoit/discussions/78)
  ([#184](https://github.com/tuct/levoit/pull/184))
* **Fix** · **Fan entity**: the speed count and the no-Auto rule come from the
  core's per-model facts (`speed_count()`, `has_auto()`) instead of a second
  table in the entity, which had 4 speeds for the Superior 6000S where the core
  and the README have 9 ([#174](https://github.com/tuct/levoit/pull/174))

#### ESP Version: 1.8.0 - 2026.11.27

The protocol core is its own class (`LevoitDevice`) in namespace `levoit`,
builds without ESPHome and as an ESP-IDF component, and the ESPHome component
is a shell around it. Nothing changes in Home Assistant, apart from the fixes
below; a YAML lambda that spelled out `esphome::levoit::` needs
`esphome::levoit_component::`.

* **Filter LED**: the boot blink is gone; on the Core 300S / 400S / 600S the
  filter LED now shows `FILTER_LOW`, off at boot and lit under 5 %. Core 200S
  keeps it off (its MCU owns the filter counter). Host test with a worn-filter
  boot ([#168](https://github.com/tuct/levoit/pull/168))
* **Core 300S on the `01 32 40` status**: the device state keeps the manual
  speed last picked (`[5]`) as `FanState::selected_speed` next to the running
  speed, for hosts other than the ESPHome fan entity. Frames in
  [`status_32_40.txt`](../../devices/levoit-core300s/uart/status_32_40.txt)
  ([#167](https://github.com/tuct/levoit/pull/167))
* **UART frame handling**: the receive loop decodes both length bytes, bounds
  the frame, drops a partial frame after 250 ms of silence, and keeps complete
  frames in bursts longer than the buffer. Core 600S and Vital 100S reject error
  and foreign-version envelopes and echo the incoming sequence in ACKs; other
  models keep their ACK bytes. Parser regression under ASan and UBSan in CI;
  tested on a Core 600S (MCU 1.0.12) and a Vital 100S (MCU 1.0.5)
  ([#153](https://github.com/tuct/levoit/pull/153)); the status-push dedup uses
  a 32-bit FNV-1a payload fingerprint instead of an 8-bit XOR/rotate one, which
  matched about 1 in 256 changed payloads and skipped them. Affects all models
  using status-push dedup; based on the Core 300S
  [`status_32_40.txt`](../../devices/levoit-core300s/uart/status_32_40.txt)
  ("speed 3") ([#165](https://github.com/tuct/levoit/pull/165)); after an
  `on_*_command`, unchanged status pushes stay skipped for 1.5 s while the MCU
  applies it; the first unchanged push after that is decoded once and replaces
  the requested value in the device state if the MCU did not carry the command
  out. Host test with a Core 300S `01 32 40` frame
  ([#166](https://github.com/tuct/levoit/pull/166))
* **Room size**: Vital 100S room size numbers configured with a 1 m² step round
  MCU reports and normalise saved presets to whole square metres
  ([#154](https://github.com/tuct/levoit/pull/154))
* **UART frame encoding**: shared encoding now accepts the control byte and
  writes both length bytes. The LV600S uses the same checksum and frame builder
  as the purifiers ([#152](https://github.com/tuct/levoit/pull/152))

#### ESP Version: 1.7.3 - 2026.11.23

**Philips UART check and new device configs.** The `levoit` component code is
unchanged from 1.7.2. The version moves because the repo has one version, and
`stable` brings the new device configs (Eleva 300X on a XIAO ESP32-C3, Superior
6000S on its stock module, XIAO ESP32-S3 / C3 configs for every model): see the
[project change log](../../CHANGELOG.md).

* **`philips`: UART settings checked at config validation**: the 115200 8N1
  check moves from the deprecated `check_uart_settings()` (a warning on every
  Philips build, removed in ESPHome 2027.3.0) to config validation. A wrong
  UART setting now fails `esphome config` with "Component philips requires
  baud rate 115200" instead of a warning in the device log
  ([#129](https://github.com/tuct/levoit/pull/129))

#### ESP Version: 1.7.2 - 2026.11.22

**Vital fixes from real units.** Timer, filter wear, Wi-Fi LED and the daytime
fan mode, tested on a Vital 100S and a Vital 200S. Most of these came from
wasdennnoch, thanks!

* **Vital timer**: no more status request every 10 seconds forever when no
  timer runs (an empty timer reply left the timer marked active). Duplicate
  frames are now skipped only for the periodic status messages; timer replies,
  button events and other answers are always handled
  ([#114](https://github.com/tuct/levoit/pull/114))
* **Filter wear in Auto at the lowest speed**: when the Vital idles below
  level 1 (`FanLevel` 0), Current CADR and filter wear use the derated sleep
  speed instead of level 1. Changing *Filter Lifetime Months* updates Filter %
  and the remaining filter life at once. The fan entity still shows 25% there
  (four speed steps), now documented in the Vital 100S README
  ([#113](https://github.com/tuct/levoit/pull/113))
* **Wi-Fi LED no longer stuck blinking after boot**: a fixed 2-second
  "blink" command could overwrite the solid LED when Wi-Fi connected quickly.
  The LED now follows the connection state, and is set again once the MCU
  first answers ([#116](https://github.com/tuct/levoit/pull/116))
* **Filter-LED blink at boot only on Core models** (200S / 300S / 400S /
  600S), which have that LED command. On Vital, Everest Air and Sprout the
  same code meant something else: the Vital display was toggled every second
  until Wi-Fi connected ([#112](https://github.com/tuct/levoit/pull/112))
* **Daytime fan mode** (`daytime_fan_mode`, Vital 200S) offers Manual, Sleep,
  Auto and Pet, without the Unknown3 / Unknown4 placeholders; options map to
  the device's mode values by name, through one shared table
  ([#111](https://github.com/tuct/levoit/pull/111))
* **`dark_detected`** no longer has `device_class: light`: Home Assistant read
  that as "light detected" and showed the opposite. It now shows on / off
  ([#110](https://github.com/tuct/levoit/pull/110))
* No compiler warning on ESP32-C3 builds at log level `VERBOSE` (Superior
  6000S dry-time log line) ([#118](https://github.com/tuct/levoit/pull/118))

#### ESP Version: 1.7.1 - 2026.11.22

**Firmware updates from Home Assistant, step one: the version tells the build,
and the device tells its model.** Plus an Everest Air fix and clean ESP32-C3
builds. Needs ESPHome **2026.6.0** or newer.

* **Minimum ESPHome 2026.6.0** (was 2026.5.3)
  ([#105](https://github.com/tuct/levoit/pull/105))
* No compiler warnings on ESP32-C3 / RISC-V builds any more: `uint32_t` log
  values use `PRIu32`, and the number command switch has a `default`
  ([#106](https://github.com/tuct/levoit/pull/106))
* **New `model` text sensor** (`type: model`): reports the configured `model:`,
  e.g. `CORE300S`, so Home Assistant (the Levoit ESPHome integration) can tell
  the device type without its config ([#104](https://github.com/tuct/levoit/pull/104))
* The component version has one source now, `components/levoit/VERSION`. The
  build compiles it in and the `esp_version` sensor reports it as before
  (`1.7.0 esphome`); a new `Version check` workflow keeps it in step with this
  change log and with release tags ([#98](https://github.com/tuct/levoit/pull/98))
* **The version now includes the commit it was built from**, e.g.
  `1.7.0+3fa21c4 esphome` on the `esp_version` sensor (`.dirty` for a local
  checkout with uncommitted changes). Builds from `main` between two releases
  can now be told apart from the release. Without git around the component
  it stays `1.7.1` ([#100](https://github.com/tuct/levoit/pull/100))
* **Everest Air: one "set speed" action now leaves Auto/Sleep/Turbo**, like on
  the other models; no need to set the Manual preset first
  ([#92](https://github.com/tuct/levoit/issues/92)). The Manual mode frame
  (`02 02 55`) is now sent before the fan level (`02 03 55`) on this model
  ([#99](https://github.com/tuct/levoit/pull/99))
* Everest Air: fan level `0xFF` (reported while off) no longer reads as speed 3,
  so setting 100% on a unit that is off also sends the level

#### ESP Version: 1.7.0 - 2026.11.21

**A new device, the Levoit Eleva 300X, and ESPHome 2026.11 support.** Thanks to
@Scags104 for the 2026.11 fix and @benedikt-bartscher for the Ethernet fix.

* **Builds on ESPHome 2026.11**, still on the minimum 2026.5.3
  ([#93](https://github.com/tuct/levoit/pull/93)). 2026.11 removed the
  `format_hex_pretty()` overload returning a `std::string`; the UART logs now
  use `format_hex_pretty_to()` (available since 2026.3). The Sprout light's
  breathing effect is registered through the new pointer-and-count
  `add_effects()` on 2026.11 and the initializer list on older releases
* Add Levoit Eleva 300X support (`model: ELEVA300X`), Vital protocol over the stock ESP32-C3
  ([#95](https://github.com/tuct/levoit/pull/95))
  * MCU status and sensor frames arrive as REPORT (type `0x02`); they are now ACKed and decoded for this model
  * Sensor reports (`02 23 55`) are echoed back to the MCU like the stock firmware
  * New `mute` and `aqi_ring_dim` switches, new `aqi_index` sensor (numeric AQI 0–500), `ambient_light` sensor
  * Quiet period (`quiet_period` switch, `quiet_trigger` select, `quiet_start` / `quiet_end` numbers, `quiet_active` binary sensor), `adaptive_start`, `dynamic_manual` and `dynamic_sleep` switches, all via the MCU's auto-mode config block `02 21 55`
  * New optional `time_id` on `levoit:`: answers the Eleva MCU's time request (`02 22 55`) with local time and re-sends it on every clock sync
  * Timer: countdown REPORTs accepted, set/stop carry the trailing `02 01 00` the stock firmware sends
  * Filter reset in both directions: the button sends the stock `02 05 55` reset pair, a panel reset resets the ESP filter counters
  * Fan level 0 (sleep) and 255 (off) are ignored, so the fan keeps its last manual speed
* ⚠️ Eleva 300X not verified on hardware yet (MCU UART on GPIO18 / GPIO19, same ESP32-C3-SOLO-1 module as the Vital 100S / 200S)
* **Builds on Ethernet boards.** The Wi-Fi LED status read
  `wifi::global_wifi_component`, so a config without the `wifi` component (an
  external ESP32 with Ethernet, e.g. an Olimex ESP32-POE2) failed to compile
  with `wifi/wifi_component.h: No such file or directory`. The LED now follows
  `network::is_connected()`, which covers Wi-Fi and Ethernet; on Wi-Fi nothing
  changes. The "WiFi component not found" warning is gone with it
  ([#86](https://github.com/tuct/levoit/pull/86))
* New compile test `test-ethernet.yaml` covers the wired case in CI
* CI builds every test config against the newest ESPHome and the minimum
  2026.5.3; `components/run-compile-tests.sh` / `.ps1` run the same builds
  locally

#### ESP Version: 1.6.0 - 2026.10.25

**Core 200S filter life, properly this time.** 1.5.0 shipped a guess that made
things worse on some units — see the warning under 1.5.0 below. It is reverted,
and the real causes are fixed. Thanks to everyone in
[#60](https://github.com/tuct/levoit/issues/60) for the reports, the captures
and the byte maps.

* **Fixes filter life never moving off 100%.** The per-minute CADR
  accumulation did `cadr_per_hour / 60` in integer arithmetic, which truncates
  to **zero** for any model under 60 m³/h at the current speed. A Core 200S on
  speed 1 (41 m³/h as it was then calculated) or in Sleep accumulated nothing
  at all, so the sensor sat at exactly 100% indefinitely — for months, in the
  reports. Higher speeds lost 28–46% to the same truncation, which is why the
  graph looked like a staircase where a Core 400S shows a smooth slope. The
  remainder is now carried between minutes
* **Fixes the estimate decaying a further 25% too slowly.** The CADR
  calculation used a 4-speed divisor for the Core 200S, which has 3 speeds
* Fixes the **Superior 6000S losing speeds 5–9** entirely: the accumulator was
  gated on `speed <= 4`, while its fan has 9
* **Reverts the 1.5.0 Core 200S filter mapping.** Status byte 6 is not filter
  life. A capture taken while the stock app displayed 99% still reports byte 6
  as `0x64` (100), and no message in any capture carries a percentage or a
  runtime counter. On MCU 4.0.34 byte 6 is a transient flag, which is why that
  release reported **0.0% or 1.0%** flipping with the display
* **Display works across MCU firmware versions.** Bytes 6 and 7 are a pair —
  one carries the brightness (`0x00`/`0x64`), the other a transient flag that
  trips for a few seconds after any command — and **they swap between firmware
  versions**: 2.0.11 puts brightness in byte 6, 4.0.34 on the Core 200S Plus
  puts it in byte 7. The decoder matches on the value `0x64` across both bytes
  instead of a fixed position, so either layout works
* **A filter reset done on the unit itself now resets the sensor.** `01 E4 A5`
  is bidirectional: the MCU pushes it back when the panel button is used.
  Handled ahead of the payload-dedup cache so two resets in a row both take
  effect, and keyed on message direction rather than payload, because the push
  carries `0x01` on MCU 2.0.11 but `0x00` on 4.0.34
* The full byte map, both firmware layouts and a symptom-to-cause table are in
  [the Core 200S protocol notes](../../devices/levoit-core200s/PROTOCOL.md)

> **The Core 200S filter percentage is an estimate and always was.** Three
> independent counters exist on these units: the VeSync cloud's, the MCU's own
> timer that drives the red filter light, and ESPHome's CADR estimate. The MCU
> never reports a percentage on the wire, so the number in Home Assistant will
> not track the panel light exactly. Tune `filter_lifetime_months` to taste.

#### ESP Version: 1.5.0 - 2026.09.26

> ⚠️ **Superseded for the Core 200S — upgrade to 1.6.0.** This release read
> status byte 6 as an MCU filter-life percentage and moved the Display switch to
> byte 7. Both were wrong. On MCU 4.0.34 it made `filter_life_left` report
> **0.0% or 1.0%** and `filter_low` show a problem on a brand-new filter; on
> other firmwares it pinned the sensor at a constant 100%. Fixed in 1.6.0.

* **Core 200S: read filter life from the MCU status frame** and suppress the
  ESP-side estimate on that model — incorrect, see the warning above
* **Filter Reset now also resets the MCU's own counter** (`01 E4 A5`, captured
  from the stock firmware). Previously there was no core implementation of
  `resetFilter` at all. This part was right and is kept

* Fix `filter_low` device class — it is a `problem` binary sensor, not a
  `battery` one, so a low filter now shows as a problem in Home Assistant

* Add **Levoit Superior 6000S** (`model: SUPERIOR6000S`) — an evaporative
  humidifier on the same MCU protocol as the purifiers. Ported from
  [Jyers/esphome-projects](https://github.com/Jyers/esphome-projects)
  * New entities: `auto_dry_power_off` / `auto_dry_water_empty` switches,
    `humidity_target` and `timer` numbers, `humidity` / `temperature` /
    `filter_life_mcu` / `timer_remaining` sensors, `auto_profile` /
    `humidity_subtype` / `dry_level` selects, and `water_tank_empty` /
    `humidifying` / `dry_active` binary sensors
  * `select` and `number` gained Superior types; the fan now supports 9 speeds
    and the Humidity / Dry modes
  * **The timer runs on the ESP**, not the MCU: this MCU only stores a
    "remaining" value pushed to it, so the component owns the countdown and
    refreshes it once a minute. The `timer` number is in **hours** here, where
    the purifiers use minutes
  * **`dry_level` does not act on its own** — the select records Low/High and
    the value is applied when Dry is picked on the fan entity
* **Fix two build failures around optional platforms.** A levoit config with
  only a fan did not build at all, and one with an unrelated `template` switch
  (or select, number, …) failed the same way: several sources included
  `number/levoit_number.h` and friends either unguarded or guarded on the
  *generic* `USE_SWITCH` / `USE_NUMBER` macros, which any component defines,
  while ESPHome only copies `levoit/<platform>/` when a **levoit** entity of
  that platform is configured
  * Each platform now defines its own `USE_LEVOIT_*` macro, and the entity
    classes are confined to `levoit.cpp` behind new value accessors
    (`try_get_number_state()`, `try_get_select_index()`,
    `try_get_switch_state()`, `apply_fan_status()`), so the other sources no
    longer need those headers at all
  * Added compile tests in [`tests/`](./tests) covering every entity type and
    both of the above cases, run by GitHub Actions on every PR
* `publish_sensor` widened `uint32_t` → `float` so the humidifier can report
  fractional temperature and humidity (it already converted internally)
* ⚠️ Superior 6000S not verified on hardware — see
  [the device README](../../devices/levoit-superior-6000s)

#### ESP Version: 1.4.1 - 2026.09.08

* Add `fan_operating_mode` select: the active fan mode as a normal ESPHome select, for dashboards that don't render fan presets (@EdenNelson, #50)
  * Stays in sync with MCU fan-mode status and with changes made through the fan entity
* Make fan mode commands coherent between the Manual and Auto paths (@EdenNelson, #48)
* Fix Core room size round trip — value written and value read back now match (@EdenNelson, #46)
* Fix: setting the same fan level while Sleep/Auto was active sent no UART command, so the device stayed in the preset. A speed call that leaves a non-Manual preset now counts as a change (@Bleialf, #53)
* Add `auto_profile_room_size_input` number: persisted Room Size target for Room Size/Efficient auto profile (@EdenNelson, #56)
  * Automatically sent to the MCU when Room Size/Efficient is selected — no manual "Apply" step needed
  * Survives Default/Quiet status resets that report room size as `0`
  * Restores saved target on reboot, clamped to model-specific min/max
  * Model ranges: C300S 9–50 m², C400S 9–38 m², C600S 9–147 m², V100S 9–52 m², V200S 9–87 m²
  * Sprout: Room Size/Efficient mode is protocol-inherited from Vital but unverified on hardware — `auto_profile_room_size_input` not included for Sprout
* Clear the compiler warnings the component emits during an ESP-IDF build (@EdenNelson, #59)
  * `types.h`: `command_type_to_string` is now `inline` instead of `static` — as a static function in a header it was reported unused by each of the nine translation units that include `types.h` without calling it, which accounted for most of the warning output
  * Cast `uint32_t` log arguments to `unsigned` in the `ESP_LOGx` calls that mismatched `%u` (`uint32_t` is `unsigned long` on xtensa), including the VERBOSE-only sites in `core_commands.cpp`, `vital_commands.cpp` and `core_status.cpp`
  * `decoder.cpp`: parenthesize the `&&` operands inside the `||` in the Core300S/400S status ptype test — grouping unchanged, only stated explicitly
  * Fix the restore log labelling `total_runtime` as hours when the counter is incremented once per minute — 60× overstated, and disagreeing with the sibling line that already says "min". Log text only
  * No behaviour change. The one warning left is the `-Wswitch` in `on_number_command`, which needs a decision on whether `white_noise_min` should reach the MCU

#### ESP Version: 1.4.0 - 2026.06.14

* Added Levoit Everest Air support 
* Everest Air motorized vent louver as a number (45–90°, `vent_angle`, CMD `02 12 55`)
* Everest Air back/cover door sensor as a binary_sensor (`cover_open`, status tag `0x15`) — unit powers off while open



#### ESP Version: 1.3.1 - 2026.06.09

* ESPHome min version updated to **2026.5.3**
* Correct Core400S CADR and Room Size limits (@EdenNelson)
* Fix fan preset modes for newer ESPHome (`set_supported_preset_modes` moved to `FanTraits`) (@EdenNelson)
* Fix Core300S/400S falsely reporting "Sensor error" (removed incorrect status byte mapping)
* Add Vital 200S Pro support for MCU FW 2.0.0 with bulk-prefs SET (@TheDave94)
* LevoitSwitch: set has_state on publish to match Select/Number behavior (@TheDave94)
* Fix race condition where the led stays blinking even after conenction is restored (@Ahmed-max)



#### ESP Version: 1.3.0 - 2026.03.28

* Added Core 600S support: 4 fan speeds, 4 auto modes (Default / Quiet / Room Size / ECO), Light Detect switch, CADR 641 m³/h
* Added Vital 200S (Pro) support: same protocol as Vital 100S, tested with original ESP
* Updated Auto Mode select to show model-specific options (3 for Core/Vital, 4 for Core 600S)


#### ESP Version: 1.2.0-esphome - 2026.03.22

* Added Core200s support and readme / example.
* Renamed/moved repo to tuct/levoit - for easier collaboration with pull requests, ...

#### 2026.03.21

* Works with ESPHome 2026.3+
* Sensors - added state class measurement -> allow statistics to be tracked

#### 2026.01.15 ESPHome 2025.12.5+ Compatibility

* The component has been updated for ESPHome 2025.12.5
