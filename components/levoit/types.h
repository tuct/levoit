#pragma once
#include <cstdint>

namespace levoit
{

        enum ModelType : uint8_t
        {
            VITAL100S = 0,
            VITAL200S = 1,
            CORE300S = 2,
            CORE400S = 3,
            CORE200S = 4,
            CORE600S = 5,
            SPROUT = 6,
            EVERESTAIR = 7,
            SUPERIOR6000S = 8,  // humidifier (not an air purifier)
            ELEVA300X = 9,      // Vital protocol; MCU status arrives as REPORT (0x02), not SEND (0x22)
            LV600S = 10,       // Fixed-layout humidifier status at 9600 baud
            OASISMIST450S = 11, // Humidifier, 28-byte status 01 11 41 at 9600 baud (devices/levoit-oasismist-450s/uart)
            CLASSIC300S = 12,   // Humidifier, 16-byte status 01 85 40 at 9600 baud (devices/levoit-classic-300s/uart)
            NEOCLASSIC650S = 14, // Humidifier, TLV status 02 30 55 at 115200 baud (devices/levoit-neoclassic-650s/PROTOCOL.md)
            VITALPETPRO = 13,   // Vital protocol with tags of its own: Auto 08/09/0A, self clean, TVOC (devices/levoit-vital-pet-pro/uart)
        };

        enum class SwitchType : uint8_t
        {
            DISPLAY = 0,
            CHILD_LOCK = 1,
            LIGHT_DETECT = 2,
            QUICK_CLEAN = 3,
            WHITE_NOISE = 4,
            DAYTIME_ENABLED = 5,
            LED_RING = 6,       // Sprout: decorative LED ring on/off
            AUTO_DRY_POWER_OFF = 7,   // Superior 6000S: auto-dry after power off
            AUTO_DRY_WATER_EMPTY = 8, // Superior 6000S: auto-dry when tank runs dry
            MUTE = 9,                 // Eleva 300X: panel beeps off (CMD 02 17 55, status TLV 0x2D)
            AQI_RING_DIM = 10,        // Eleva 300X: AQI light ring dimmed (CMD 02 04 55 key 02, status TLV 0x32)
            QUIET_PERIOD = 11,        // Eleva 300X: quiet period on/off (CMD 02 21 55 key 05); trigger is SelectType::QUIET_TRIGGER
            // = 12 unused
            ADAPTIVE_START = 13,      // Eleva 300X: adaptive start flag (CMD 02 21 55 key 02)
            DYNAMIC_MANUAL = 14,      // Eleva 300X: manual speed jumps to turbo on pollution (CMD 02 21 55 key 03)
            DYNAMIC_SLEEP = 15,       // Eleva 300X: dynamic sleep (CMD 02 21 55 key 04)
            AUTO_OFF = 16,            // OasisMist 450S, Classic 300S: auto-off (CMD 01 E5 A5); the MCU does not report it
            SELF_CLEAN = 17           // Vital Pet Pro: pre-filter self clean running (CMD 02 07 55: 01 start, 02 pause; status TLV 0x2E)
        };
        // SwitchType aliases (flat namespace)
        static constexpr SwitchType DISPLAY = SwitchType::DISPLAY;
        static constexpr SwitchType CHILD_LOCK = SwitchType::CHILD_LOCK;
        static constexpr SwitchType LIGHT_DETECT = SwitchType::LIGHT_DETECT;
        static constexpr SwitchType QUICK_CLEAN = SwitchType::QUICK_CLEAN;
        static constexpr SwitchType WHITE_NOISE = SwitchType::WHITE_NOISE;
        static constexpr SwitchType DAYTIME_ENABLED = SwitchType::DAYTIME_ENABLED;
        static constexpr SwitchType LED_RING = SwitchType::LED_RING;
        static constexpr SwitchType AUTO_DRY_POWER_OFF = SwitchType::AUTO_DRY_POWER_OFF;
        static constexpr SwitchType AUTO_DRY_WATER_EMPTY = SwitchType::AUTO_DRY_WATER_EMPTY;
        static constexpr SwitchType MUTE = SwitchType::MUTE;
        static constexpr SwitchType AQI_RING_DIM = SwitchType::AQI_RING_DIM;
        static constexpr SwitchType QUIET_PERIOD = SwitchType::QUIET_PERIOD;
        static constexpr SwitchType ADAPTIVE_START = SwitchType::ADAPTIVE_START;
        static constexpr SwitchType DYNAMIC_MANUAL = SwitchType::DYNAMIC_MANUAL;
        static constexpr SwitchType DYNAMIC_SLEEP = SwitchType::DYNAMIC_SLEEP;
        static constexpr SwitchType AUTO_OFF = SwitchType::AUTO_OFF;
        static constexpr SwitchType SELF_CLEAN = SwitchType::SELF_CLEAN;

        enum class NumberType : uint8_t
        {
            TIMER = 0,
            EFFICIENCY_ROOM_SIZE = 1,
            QUICK_CLEAN_MIN = 2,
            WHITE_NOISE_MIN = 3,
            SLEEP_MODE_MIN = 4,
            FILTER_LIFETIME_MONTHS = 5,
            USED_CADR = 6,
            TOTAL_RUNTIME = 7,
            // LED_VALUE = 8 — removed, controlled via light component brightness
            LED_BRIGHTNESS_MIN = 9,     // Sprout: breathing mode min brightness (0-100 pct)
            LED_SPEED = 10,             // Sprout: breathing cycle time in seconds (1-10)
            // LED_COLOR_TEMP = 11 — removed, controlled via light component CT slider
            WHITE_NOISE_VOLUME = 12,    // Sprout: white noise volume (0-255)
            AQI_SCALE = 13,             // Sprout: AQI display scale max (0–500)
            SLEEP_FAN_LEVEL = 14,       // Vital: sleep mode fan level (TLV 0x1F)
            QUICK_CLEAN_FAN_LEVEL = 15, // Vital: quick clean fan level (TLV 0x1B)
            DAYTIME_FAN_LEVEL = 16,     // Vital: daytime fan level (TLV 0x23)
            VENT_ANGLE = 17,            // EverestAir: vent louver angle 45–90° (CMD 02 12 55, status TLV 0x14)
            AUTO_PROFILE_ROOM_SIZE_INPUT = 18, // Persisted user Room Size target for Room Size/Efficient auto profile
            HUMIDITY_TARGET = 19,       // Superior 6000S: target relative humidity (%)
            QUIET_START = 20,           // Eleva 300X: quiet window start, hours (CMD 02 21 55 key 07, seconds after midnight)
            QUIET_END = 21,             // Eleva 300X: quiet window end, hours (CMD 02 21 55 key 08, seconds after midnight)
            WARM_LEVEL = 22,            // LV600S: retained warm mist level (0–3)
            AUTO_CLEAN_TIME = 23,       // Vital Pet Pro: auto clean time of day, minutes after midnight (ESP side; a time entity in ESPHome)
            AUTO_CLEAN_AFTER = 24,      // Vital Pet Pro: Auto: clean once this % of the filter is used since the last clean (ESP side)
            NIGHTLIGHT_LOW = 25,        // NeoClassic 650S: brightness of the panel button's first step, % (ESP side)
            NIGHTLIGHT_HIGH = 26,       // NeoClassic 650S: brightness of its second step, % (ESP side)
            SCENE_MINUTES = 27,         // NeoClassic 650S: how long a scene runs (ESP side)
        };
        // Note: indices 0-11 must stay stable (serialized to preferences)
        // NumberType aliases (flat namespace)
        static constexpr NumberType TIMER = NumberType::TIMER;
        static constexpr NumberType EFFICIENCY_ROOM_SIZE = NumberType::EFFICIENCY_ROOM_SIZE;
        static constexpr NumberType QUICK_CLEAN_MIN = NumberType::QUICK_CLEAN_MIN;
        static constexpr NumberType WHITE_NOISE_MIN = NumberType::WHITE_NOISE_MIN;
        static constexpr NumberType SLEEP_MODE_MIN = NumberType::SLEEP_MODE_MIN;
        static constexpr NumberType FILTER_LIFETIME_MONTHS = NumberType::FILTER_LIFETIME_MONTHS;
        static constexpr NumberType USED_CADR = NumberType::USED_CADR;
        static constexpr NumberType TOTAL_RUNTIME = NumberType::TOTAL_RUNTIME;
        static constexpr NumberType LED_BRIGHTNESS_MIN = NumberType::LED_BRIGHTNESS_MIN;
        static constexpr NumberType LED_SPEED = NumberType::LED_SPEED;
        static constexpr NumberType WHITE_NOISE_VOLUME = NumberType::WHITE_NOISE_VOLUME;
        static constexpr NumberType AQI_SCALE = NumberType::AQI_SCALE;
        static constexpr NumberType SLEEP_FAN_LEVEL = NumberType::SLEEP_FAN_LEVEL;
        static constexpr NumberType QUICK_CLEAN_FAN_LEVEL = NumberType::QUICK_CLEAN_FAN_LEVEL;
        static constexpr NumberType DAYTIME_FAN_LEVEL = NumberType::DAYTIME_FAN_LEVEL;
        static constexpr NumberType VENT_ANGLE = NumberType::VENT_ANGLE;
        static constexpr NumberType AUTO_PROFILE_ROOM_SIZE_INPUT = NumberType::AUTO_PROFILE_ROOM_SIZE_INPUT;
        static constexpr NumberType HUMIDITY_TARGET = NumberType::HUMIDITY_TARGET;
        static constexpr NumberType WARM_LEVEL = NumberType::WARM_LEVEL;
        static constexpr NumberType AUTO_CLEAN_TIME = NumberType::AUTO_CLEAN_TIME;
        static constexpr NumberType AUTO_CLEAN_AFTER = NumberType::AUTO_CLEAN_AFTER;
        static constexpr NumberType NIGHTLIGHT_LOW = NumberType::NIGHTLIGHT_LOW;
        static constexpr NumberType NIGHTLIGHT_HIGH = NumberType::NIGHTLIGHT_HIGH;
        static constexpr NumberType SCENE_MINUTES = NumberType::SCENE_MINUTES;
        static constexpr NumberType QUIET_START = NumberType::QUIET_START;
        static constexpr NumberType QUIET_END = NumberType::QUIET_END;

        enum class SensorType : uint8_t
        {
            AQI = 0,
            PM25 = 1,
            TIMER_CURRENT = 2,
            EFFICIENCY_COUNTER = 3,
            CURRENT_CADR = 4,
            FILTER_LIFE_LEFT = 5,
            PM1_0 = 6,          // Sprout: PM1.0 raw count (tag 0x0C)
            PM10 = 7,           // Sprout: PM10 raw count (tag 0x0D)
            FAN_RPM = 8,        // Sprout: fan tachometer (tag 0x27)
            HUMIDITY = 9,       // Superior 6000S: measured relative humidity (%)
            TEMPERATURE = 10,   // Superior 6000S: measured temperature (degC)
            FILTER_LIFE_MCU = 11, // Superior 6000S: filter life as reported by the MCU (%)
            AQI_INDEX = 12,     // Eleva 300X: numeric AQI 0–500 (status TLV 0x2C); AQI above is the 1–4 level
            MIST_LEVEL = 14,    // LV600S: confirmed level for history
            AMBIENT_LIGHT = 13, // Eleva 300X: raw light sensor reading (status TLV 0x34, ~4400 bright, ~700 covered)
            TVOC = 15,          // Vital Pet Pro: TVOC as the app shows it, 1–500 (status TLV 0x34)
            TVOC_LEVEL = 16,    // Vital Pet Pro: TVOC level 1–4 (status TLV 0x31)
            SELF_CLEAN_REMAINING = 17, // Vital Pet Pro: seconds left of the running self clean (status TLV 0x2F)
            AUTO_CLEAN_FILTER_USED = 18, // Vital Pet Pro: % of the filter used since the last self clean (ESP side)
            FAN_OUTPUT = 19,    // Superior 6000S: fan level the MCU runs now, 0 when idle (status TLV 0x0C)
            AIR_QUALITY_PERCENT = 20, // Vital 200S, Eleva 300X: air quality 0–100 %, falls as PM2.5 rises (status TLV 0x0A)
            CLEAN_PROGRESS = 21, // NeoClassic 650S: cleaning progress, % (status TLV 0x2A)
        };
        // SensorType aliases (flat namespace)
        static constexpr SensorType AQI = SensorType::AQI;
        static constexpr SensorType PM25 = SensorType::PM25;
        static constexpr SensorType TIMER_CURRENT = SensorType::TIMER_CURRENT;
        static constexpr SensorType EFFICIENCY_COUNTER = SensorType::EFFICIENCY_COUNTER;
        static constexpr SensorType CURRENT_CADR = SensorType::CURRENT_CADR;
        static constexpr SensorType FILTER_LIFE_LEFT = SensorType::FILTER_LIFE_LEFT;
        static constexpr SensorType PM1_0 = SensorType::PM1_0;
        static constexpr SensorType PM10 = SensorType::PM10;
        static constexpr SensorType FAN_RPM = SensorType::FAN_RPM;
        static constexpr SensorType HUMIDITY = SensorType::HUMIDITY;
        static constexpr SensorType TEMPERATURE = SensorType::TEMPERATURE;
        static constexpr SensorType FILTER_LIFE_MCU = SensorType::FILTER_LIFE_MCU;
        static constexpr SensorType AQI_INDEX = SensorType::AQI_INDEX;
        static constexpr SensorType AMBIENT_LIGHT = SensorType::AMBIENT_LIGHT;
        static constexpr SensorType MIST_LEVEL = SensorType::MIST_LEVEL;
        static constexpr SensorType TVOC = SensorType::TVOC;
        static constexpr SensorType TVOC_LEVEL = SensorType::TVOC_LEVEL;
        static constexpr SensorType SELF_CLEAN_REMAINING = SensorType::SELF_CLEAN_REMAINING;
        static constexpr SensorType AUTO_CLEAN_FILTER_USED = SensorType::AUTO_CLEAN_FILTER_USED;
        static constexpr SensorType FAN_OUTPUT = SensorType::FAN_OUTPUT;
        static constexpr SensorType AIR_QUALITY_PERCENT = SensorType::AIR_QUALITY_PERCENT;
        static constexpr SensorType CLEAN_PROGRESS = SensorType::CLEAN_PROGRESS;

        enum class BinarySensorType : uint8_t {
            FILTER_LOW = 0,
            COVER_OPEN = 1,     // Sprout: cover/filter door open (CMD=02 08 55 tag 0x04)
            DARK_DETECTED = 2,  // Vital: ambient light sensor reads dark (TLV 0x17)
            WATER_TANK_EMPTY = 3, // Superior 6000S: water tank empty
            DRY_ACTIVE = 4,       // Superior 6000S: drying cycle running
            HUMIDIFYING = 5,      // Superior 6000S: actively misting
            QUIET_ACTIVE = 6,     // Eleva 300X: quiet period currently lowering the fan (CMD 02 21 55 REPORT key 09: 7 = start, 8 = end)
            POWER_BUTTON_HELD = 7, // Core: On/Off button held (CMD 01 02 D1: 02 = hold registered, 03 = released)
            TANK_REMOVED = 8,     // LV600S: tank switch
            MCU_FAULT = 9,        // LV600S: nonzero fault byte; Classic 300S: nonzero error code (E1, ...)
            HEATING_ENABLED = 10, // LV600S: derived from power, safety and warm mist level
            MCU_CONNECTION = 11, // LV600S: fresh validated MCU status
            TARGET_REACHED = 12, // OasisMist 450S, Classic 300S: auto-off stopped misting at the target
            SELF_CLEAN_PAUSED = 13, // Vital Pet Pro: a self clean was paused and can still be resumed (status TLV 0x16 = 0x80)
            CLEAN_REMINDER = 14,    // NeoClassic 650S: the unit asks to be cleaned (status TLV 0x29)
        };
        static constexpr BinarySensorType FILTER_LOW = BinarySensorType::FILTER_LOW;
        static constexpr BinarySensorType COVER_OPEN = BinarySensorType::COVER_OPEN;
        static constexpr BinarySensorType DARK_DETECTED = BinarySensorType::DARK_DETECTED;
        static constexpr BinarySensorType WATER_TANK_EMPTY = BinarySensorType::WATER_TANK_EMPTY;
        static constexpr BinarySensorType DRY_ACTIVE = BinarySensorType::DRY_ACTIVE;
        static constexpr BinarySensorType HUMIDIFYING = BinarySensorType::HUMIDIFYING;
        static constexpr BinarySensorType QUIET_ACTIVE = BinarySensorType::QUIET_ACTIVE;
        static constexpr BinarySensorType POWER_BUTTON_HELD = BinarySensorType::POWER_BUTTON_HELD;
        static constexpr BinarySensorType TANK_REMOVED = BinarySensorType::TANK_REMOVED;
        static constexpr BinarySensorType MCU_FAULT = BinarySensorType::MCU_FAULT;
        static constexpr BinarySensorType HEATING_ENABLED = BinarySensorType::HEATING_ENABLED;
        static constexpr BinarySensorType MCU_CONNECTION = BinarySensorType::MCU_CONNECTION;
        static constexpr BinarySensorType TARGET_REACHED = BinarySensorType::TARGET_REACHED;
        static constexpr BinarySensorType SELF_CLEAN_PAUSED = BinarySensorType::SELF_CLEAN_PAUSED;
        static constexpr BinarySensorType CLEAN_REMINDER = BinarySensorType::CLEAN_REMINDER;

        enum class ButtonType : uint8_t {
            RESET_FILTER_STATS = 0,
            RESET_CLEAN_REMINDER = 1, // NeoClassic 650S (CMD 02 65 55)
        };
        static constexpr ButtonType RESET_FILTER_STATS = ButtonType::RESET_FILTER_STATS;
        static constexpr ButtonType RESET_CLEAN_REMINDER = ButtonType::RESET_CLEAN_REMINDER;
        
        enum class TextSensorType : uint8_t
        {
            MCU_VERSION = 0,
            ESP_VERSION = 1,
            TIMER_DURATION_INITIAL = 2,
            TIMER_DURATION_CURRENT = 3,
            AUTO_MODE_ROOM_SIZE_HIGH_FAN = 4,
            ERROR_MESSAGE = 5,
            SPROUT_EVENT = 6,   // Sprout: last MCU event string (CMD=02 08 55)
            MODEL = 7,          // configured model (`model:` of the levoit block), e.g. CORE300S
            REPORTED_MODE = 8,  // LV600S: MCU mode, including read-only values
        };
        static constexpr TextSensorType MCU_VERSION = TextSensorType::MCU_VERSION;
        static constexpr TextSensorType ESP_VERSION = TextSensorType::ESP_VERSION;
        static constexpr TextSensorType TIMER_DURATION_INITIAL = TextSensorType::TIMER_DURATION_INITIAL;
        static constexpr TextSensorType TIMER_DURATION_CURRENT = TextSensorType::TIMER_DURATION_CURRENT;
        static constexpr TextSensorType AUTO_MODE_ROOM_SIZE_HIGH_FAN = TextSensorType::AUTO_MODE_ROOM_SIZE_HIGH_FAN;
        static constexpr TextSensorType ERROR_MESSAGE = TextSensorType::ERROR_MESSAGE;
        static constexpr TextSensorType SPROUT_EVENT = TextSensorType::SPROUT_EVENT;
        static constexpr TextSensorType MODEL = TextSensorType::MODEL;
        static constexpr TextSensorType REPORTED_MODE = TextSensorType::REPORTED_MODE;



        enum class SelectType : uint8_t
        {
            AUTO_MODE = 0,
            SLEEP_MODE = 1,
            // = 2 reserved (was SelectType::QUICK_CLEAN_FAN_LEVEL, never used
            // by any YAML; quick-clean fan level is now NumberType::QUICK_CLEAN_FAN_LEVEL)
            WHITE_NOISE_FAN_LEVEL = 3,
            SLEEP_MODE_FAN_MODE_LEVEL = 4,
            DAYTIME_FAN_MODE = 5,           // Vital: daytime preset fan-mode enum (TLV 0x22).
                                            // Renamed from DAYTIME_FAN_MODE_LEVEL — the
                                            // old name was misleading (TLV 0x22 is a fan-mode
                                            // enum, not a level value).
            NIGHTLIGHT = 6,
            LIGHT_MODE = 7,         // Sprout: Off / Nightlight / Breathing
            WHITE_NOISE_SOUND = 8,  // Sprout: white noise sound index (0-14, 15 sounds)
            SLEEP_PREFERENCE = 9,   // Vital: sleep mode preference type (TLV 0x18)
            FAN_OPERATING_MODE_SELECT = 10, // Active fan mode: Manual/Sleep/Auto/Pet/Turbo where supported
            AUTO_PROFILE = 11,      // Superior 6000S: Home / Away auto profile
            HUMIDITY_SUBTYPE = 12,  // Superior 6000S: Smart / Fan humidity sub-mode
            DRY_LEVEL = 13,         // Superior 6000S: dry cycle level (Low / High)
            QUIET_TRIGGER = 14,     // Eleva 300X: quiet period trigger, Light (0) / Timer (1) (CMD 02 21 55 key 06)
            AUTO_CLEAN_MODE = 15,   // Vital Pet Pro: auto clean Off (0) / Schedule (1) / Auto (2), run by the ESP
            SCENE = 16,             // NeoClassic 650S: Off (0) / Wake Up (1) / Sleep Aid (2) / Rhythm (3), ended by the ESP
            // Vital 200S custom sleep mode, with the options of the VeSync app
            // (devices/levoit-vital200s/uart/listener/cmd_from_app_2.txt):
            QUICK_CLEAN_FAN_SPEED = 17, // Minimum (0), 1-4; TLV 0x1B, the same byte as NumberType::QUICK_CLEAN_FAN_LEVEL
            WHITE_NOISE_FAN_SPEED = 18, // Minimum (0), 1-4; TLV 0x1E
            SLEEP_FAN_SPEED = 19,       // Minimum (0), 1-4, Auto (5); TLV 0x1F, the same byte as NumberType::SLEEP_FAN_LEVEL
            DAYTIME_WORK_MODE = 20,     // Auto, 1-4, Pet; TLV 0x22 (mode) and 0x23 (speed)
        };
        static constexpr SelectType AUTO_MODE = SelectType::AUTO_MODE;
        static constexpr SelectType SLEEP_MODE = SelectType::SLEEP_MODE;
        // (SelectType QUICK_CLEAN_FAN_LEVEL alias removed; the flat-namespace
        // name now refers to NumberType::QUICK_CLEAN_FAN_LEVEL above.)
        static constexpr SelectType WHITE_NOISE_FAN_LEVEL = SelectType::WHITE_NOISE_FAN_LEVEL;
        static constexpr SelectType SLEEP_MODE_FAN_MODE_LEVEL = SelectType::SLEEP_MODE_FAN_MODE_LEVEL;
        static constexpr SelectType DAYTIME_FAN_MODE = SelectType::DAYTIME_FAN_MODE;
        static constexpr SelectType NIGHTLIGHT = SelectType::NIGHTLIGHT;
        static constexpr SelectType LIGHT_MODE = SelectType::LIGHT_MODE;
        static constexpr SelectType WHITE_NOISE_SOUND = SelectType::WHITE_NOISE_SOUND;
        static constexpr SelectType SLEEP_PREFERENCE = SelectType::SLEEP_PREFERENCE;
        static constexpr SelectType FAN_OPERATING_MODE_SELECT = SelectType::FAN_OPERATING_MODE_SELECT;
        static constexpr SelectType AUTO_PROFILE = SelectType::AUTO_PROFILE;
        static constexpr SelectType HUMIDITY_SUBTYPE = SelectType::HUMIDITY_SUBTYPE;
        static constexpr SelectType DRY_LEVEL = SelectType::DRY_LEVEL;
        static constexpr SelectType QUIET_TRIGGER = SelectType::QUIET_TRIGGER;
        static constexpr SelectType AUTO_CLEAN_MODE = SelectType::AUTO_CLEAN_MODE;
        static constexpr SelectType SCENE = SelectType::SCENE;
        static constexpr SelectType QUICK_CLEAN_FAN_SPEED = SelectType::QUICK_CLEAN_FAN_SPEED;
        static constexpr SelectType WHITE_NOISE_FAN_SPEED = SelectType::WHITE_NOISE_FAN_SPEED;
        static constexpr SelectType SLEEP_FAN_SPEED = SelectType::SLEEP_FAN_SPEED;
        static constexpr SelectType DAYTIME_WORK_MODE = SelectType::DAYTIME_WORK_MODE;



        typedef enum
        {
            ack, //
            setDeviceON,
            setDeviceOFF,
            setDeviceFanLvl1,
            setDeviceFanLvl2,
            setDeviceFanLvl3,
            setDeviceFanLvl4, // not used for core300s
            setDisplayLockOn,
            setDisplayLockOff,
            setDisplayOn,
            setDisplayOff,
            setAutoModeQuiet,
            setAutoModeDefault,
            setAutoModeEfficient,
            setAutoModeEco,
            setTimerMinutes,
            setTimerStop,       // send 00 00 00 00 (clears timer without touching num->state)
            requestTimerStatus,
            setFanModeManual,
            setFanModeAuto,
            setFanModeSleep,
            resetFilter, // use with care, the filter value is stored in the SC95F8617/ chip and cannot be manipulated
            setWifiLedOn,
            setWifiLedOff,
            setWifiLedBlinking,
            setFilterLedOn,
            setFilterLedOff,
            // dedicated command for setTimer
            // Vitals only below
            setLightDetectOn,
            setLightDetectOff,
            setFanModePet,
            setFanModeTurbo,    // EverestAir: CMD=02 02 55 PAY=01 01 04 (fan mode 4 = Turbo)
            setPowerMode,
            setSleepModeDefault,
            // Core200S nightlight
            setNightlightOff,
            setNightlightMid,
            setNightlightFull,
            // Sprout LED ring
            setSproutLedOff,            // turn LED ring off (tag01=00)
            setSproutLightNightlight,   // CMD=02 0B 55 — nightlight: brightness pct, CT Kelvin (from light component)
            setSproutLightBreathing,    // CMD=02 0C 55 — breathing: max pct, LED_BRIGHTNESS_MIN, LED_SPEED, CT Kelvin
            // Sprout white noise (CMD=02 07 55 + CMD=02 02 55)
            setSproutWhiteNoiseOn,      // CMD=02 07 55: active=1 (uses WN_VOLUME + WHITE_NOISE_SOUND select)
            setSproutWhiteNoiseOff,     // CMD=02 07 55: active=0
            setSproutWhiteNoiseModeOn,  // CMD=02 02 55: PAY=10 01 01 (enable WN fan mode)
            setSproutWhiteNoiseModeOff, // CMD=02 02 55: PAY=10 01 00 (disable WN fan mode)
            setSproutAqiScale,          // CMD=02 06 55: sets AQI display scale max (0–500)
            setBulkPrefs,               // CMD=02 02 55 tags 0x04..0x0F: bulk sleep/QC/WN/DT prefs (12 TLVs, Vital)
            setVentAngle,               // CMD=02 12 55: EverestAir vent louver angle (45–90°)
            setFilterPercent,           // CMD=02 05 55: EverestAir filter % pushed to MCU panel (0–100)
            // Superior 6000S (humidifier)
            setDeviceFanLvl5,
            setDeviceFanLvl6,
            setDeviceFanLvl7,
            setDeviceFanLvl8,
            setDeviceFanLvl9,
            setFanModeHumidity,
            setAutoProfileHome,
            setAutoProfileAway,
            setHumiditySubtypeSmart,
            setHumiditySubtypeFan,
            setHumidityTarget,
            setDryLevelLow,
            setDryLevelHigh,
            setAutoDryPowerOffOn,
            setAutoDryPowerOffOff,
            setAutoDryWaterEmptyOn,
            setAutoDryWaterEmptyOff,
            // Eleva 300X
            setMuteOn,          // CMD=02 17 55 PAY=01 04 01 00 00 00
            setMuteOff,         // CMD=02 17 55 PAY=01 04 00 00 00 00
            setAqiRingBright,   // CMD=02 04 55 PAY=02 01 00
            setAqiRingDim,      // CMD=02 04 55 PAY=02 01 01
            setElevaQuietConfig,      // CMD=02 21 55 keys 05 06 07 08 (quiet timer/light, window)
            setElevaAutoFlags,        // CMD=02 21 55 keys 01 02 03 04 (adaptive start, dynamic manual/sleep; 01 echoed)
            requestElevaAutoConfig,   // CMD=02 21 55 PAY=0C 01 00, MCU answers with the block in its ACK
            setElevaLocalTime,        // CMD=02 22 55 PAY=01 04 <local epoch LE32>
            setElevaFilterNotGenuine, // CMD=02 05 55 PAY=04 01 00, sent after resetFilter like the stock app
            requestCore300sStatus,    // CMD=01 33 40, no payload; MCU answers with the 19-byte status in its ACK
            // OasisMist 450S (humidifier)
            setWarmLevel,             // CMD=01 12 41 PAY=<0..3> 00 00 00 00, level from NumberType::WARM_LEVEL
            setNightlightColor,       // CMD=01 C2 40 PAY=<on> 01 R G B, from send_nightlight_color
            requestHumidifierStatus,  // CMD=01 10 41 (Classic 300S: 01 84 40), no payload; MCU answers with the status in its ACK
            setAutoOffOn,             // CMD=01 E5 A5 PAY=01
            setAutoOffOff,            // CMD=01 E5 A5 PAY=00
            // Classic 300S (humidifier): the ESP keeps the timer, the MCU only shows its icon
            setTimerIndicatorOn,      // CMD=01 6A A2 PAY=01
            setTimerIndicatorOff,     // CMD=01 6A A2 PAY=00
            // Vital Pet Pro
            setSelfCleanStart,        // CMD=02 07 55 PAY=01 01 01 (resumes a paused run)
            setSelfCleanPause,        // CMD=02 07 55 PAY=01 01 02
            setDisplaySetting,        // CMD=02 19 55 PAY=01 01 <on> 02 01 <mode> 03 04 <start> 04 04 <end>
            // NeoClassic 650S
            setAutoPreference,        // CMD=02 37 55 PAY=01 01 <3, 5, 6, 7>, from SelectType::AUTO_MODE
            setNightlightWhite,       // CMD=02 0B 55, from send_white_light
            resetCleanReminder,       // CMD=02 65 55 PAY=00 01 00
            setSceneConfig,           // CMD=02 60 55, mist and light of the scene, from get_scene()
            setSceneStart,            // CMD=02 66 55 PAY=01 01 00
            setSceneEnd,              // CMD=02 66 55 PAY=01 01 01
            setSceneRestore,          // CMD=02 61 55, what ran before the scene, from get_scene()
            COMMAND_TYPE_MAX

            // dedicated command for setSleepModeCustom
        } CommandType;

        inline const char *command_type_to_string(CommandType cmd)
        {
            static const char *const names[] = {
                "ack",
                "setDeviceON",
                "setDeviceOFF",
                "setDeviceFanLvl1",
                "setDeviceFanLvl2",
                "setDeviceFanLvl3",
                "setDeviceFanLvl4",
                "setDisplayLockOn",
                "setDisplayLockOff",
                "setDisplayOn",
                "setDisplayOff",
                "setAutoModeQuiet",
                "setAutoModeDefault",
                "setAutoModeEfficient",
                "setAutoModeEco",
                "setTimerMinutes",
                "setTimerStop",
                "requestTimerStatus",
                "setFanModeManual",
                "setFanModeAuto",
                "setFanModeSleep",
                "resetFilter",
                "setWifiLedOn",
                "setWifiLedOff",
                "setWifiLedBlinking",
                "setFilterLedOn",
                "setFilterLedOff",
                "setLightDetectOn",
                "setLightDetectOff",
                "setFanModePet",
                "setFanModeTurbo",
                "setPowerMode",
                "setSleepModeDefault",
                "setNightlightOff",
                "setNightlightMid",
                "setNightlightFull",
                "setSproutLedOff",
                "setSproutLightNightlight",
                "setSproutLightBreathing",
                "setSproutWhiteNoiseOn",
                "setSproutWhiteNoiseOff",
                "setSproutWhiteNoiseModeOn",
                "setSproutWhiteNoiseModeOff",
                "setSproutAqiScale",
                "setBulkPrefs",
                "setVentAngle",
                "setFilterPercent",
                "setDeviceFanLvl5",
                "setDeviceFanLvl6",
                "setDeviceFanLvl7",
                "setDeviceFanLvl8",
                "setDeviceFanLvl9",
                "setFanModeHumidity",
                "setAutoProfileHome",
                "setAutoProfileAway",
                "setHumiditySubtypeSmart",
                "setHumiditySubtypeFan",
                "setHumidityTarget",
                "setDryLevelLow",
                "setDryLevelHigh",
                "setAutoDryPowerOffOn",
                "setAutoDryPowerOffOff",
                "setAutoDryWaterEmptyOn",
                "setAutoDryWaterEmptyOff",
                "setMuteOn",
                "setMuteOff",
                "setAqiRingBright",
                "setAqiRingDim",
                "setElevaQuietConfig",
                "setElevaAutoFlags",
                "requestElevaAutoConfig",
                "setElevaLocalTime",
                "setElevaFilterNotGenuine",
                "requestCore300sStatus",
                "setWarmLevel",
                "setNightlightColor",
                "requestHumidifierStatus",
                "setAutoOffOn",
                "setAutoOffOff",
                "setTimerIndicatorOn",
                "setTimerIndicatorOff",
                "setSelfCleanStart",
                "setSelfCleanPause",
                "setDisplaySetting",
                "setAutoPreference",
                "setNightlightWhite",
                "resetCleanReminder",
                "setSceneConfig",
                "setSceneStart",
                "setSceneEnd",
                "setSceneRestore",
            };
            static_assert(
                sizeof(names) / sizeof(names[0]) == COMMAND_TYPE_MAX,
                "CommandType string table out of sync"
            );
            if (cmd < 0 || cmd >= COMMAND_TYPE_MAX)
                return "UNKNOWN_COMMAND";

            return names[cmd];
        }

} // namespace levoit
