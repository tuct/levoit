import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import number
from esphome.const import (
    CONF_ID,
    CONF_DEVICE_CLASS,
    CONF_UNIT_OF_MEASUREMENT,
    CONF_ICON,
    CONF_ENTITY_CATEGORY,
    ENTITY_CATEGORY_CONFIG,
    CONF_MIN_VALUE,
    CONF_MAX_VALUE,
    CONF_STEP,
    CONF_MODE,
)

from .. import Levoit, CONF_LEVOIT_ID, levoit_ns, levoit_core_ns

CONF_TYPE = "type"

LevoitNumber = levoit_ns.class_("LevoitNumber", number.Number, cg.Component)
NumberType = levoit_core_ns.enum("NumberType")

TYPE_MAP = {
    "timer": NumberType.TIMER,
    "efficiency_room_size": NumberType.EFFICIENCY_ROOM_SIZE,
    #VITALS only below
    "quick_clean_min": NumberType.QUICK_CLEAN_MIN,
    "quick_clean_minutes": NumberType.QUICK_CLEAN_MIN,
    "quick_clean_fan_level": NumberType.QUICK_CLEAN_FAN_LEVEL,
    "daytime_fan_level": NumberType.DAYTIME_FAN_LEVEL,
    "white_noise_min": NumberType.WHITE_NOISE_MIN,
    "white_noise_minutes": NumberType.WHITE_NOISE_MIN,
    "sleep_mode_min": NumberType.SLEEP_MODE_MIN,
    "sleep_minutes": NumberType.SLEEP_MODE_MIN,
    "sleep_fan_level": NumberType.SLEEP_FAN_LEVEL,
    "filter_lifetime_months": NumberType.FILTER_LIFETIME_MONTHS,
    # Sprout only below
    "led_brightness_min": NumberType.LED_BRIGHTNESS_MIN,
    "led_speed": NumberType.LED_SPEED,
    "white_noise_volume": NumberType.WHITE_NOISE_VOLUME,
    "aqi_scale": NumberType.AQI_SCALE,
    # EverestAir only below
    "vent_angle": NumberType.VENT_ANGLE,
    # Remembered Room Size target for Room Size/Efficient auto profile
    "auto_profile_room_size_input": NumberType.AUTO_PROFILE_ROOM_SIZE_INPUT,
    # Superior 6000S (humidifier) only below
    "humidity_target": NumberType.HUMIDITY_TARGET,
    "warm_level": NumberType.WARM_LEVEL,
    # Eleva 300X only below: quiet window, hours after midnight (21.5 = 21:30)
    "quiet_start": NumberType.QUIET_START,
    "quiet_end": NumberType.QUIET_END,
    "auto_clean_after": NumberType.AUTO_CLEAN_AFTER,
    # NeoClassic 650S only below: the night light button's two steps
    "nightlight_low": NumberType.NIGHTLIGHT_LOW,
    "nightlight_high": NumberType.NIGHTLIGHT_HIGH,
    "scene_minutes": NumberType.SCENE_MINUTES,
}

# (min_value, max_value, step, extra_props)
TYPE_RANGE = {
    "warm_level": (0.0, 3.0, 1.0, {CONF_ICON: "mdi:heat-wave"}),
    "efficiency_room_size": (9.0, 296.0, 1.0, {
        CONF_DEVICE_CLASS: "area",
        CONF_UNIT_OF_MEASUREMENT: "m²",
        CONF_ENTITY_CATEGORY: ENTITY_CATEGORY_CONFIG,
    }),
    "auto_profile_room_size_input": (9.0, 296.0, 1.0, {
        CONF_DEVICE_CLASS: "area",
        CONF_UNIT_OF_MEASUREMENT: "m²",
        CONF_ENTITY_CATEGORY: ENTITY_CATEGORY_CONFIG,
    }),
    "timer": (0.0, 720.0, 30.0, {
        CONF_DEVICE_CLASS: "duration",
        CONF_UNIT_OF_MEASUREMENT: "min",
    }),
    "filter_lifetime_months": (1.0, 12.0, 1.0, {
        CONF_UNIT_OF_MEASUREMENT: "months",
        CONF_ICON: "mdi:air-filter",
        CONF_ENTITY_CATEGORY: ENTITY_CATEGORY_CONFIG,
    }),
    "led_brightness_min": (0.0, 100.0, 1.0, {
        CONF_ICON: "mdi:brightness-3",
        CONF_ENTITY_CATEGORY: ENTITY_CATEGORY_CONFIG,
    }),
    "led_speed": (1.0, 10.0, 1.0, {
        CONF_ICON: "mdi:timer-outline",
        CONF_UNIT_OF_MEASUREMENT: "s",
        CONF_ENTITY_CATEGORY: ENTITY_CATEGORY_CONFIG,
    }),
    "aqi_scale": (0.0, 500.0, 1.0, {
        CONF_ICON: "mdi:air-filter",
        CONF_UNIT_OF_MEASUREMENT: "µg/m³",
        CONF_ENTITY_CATEGORY: ENTITY_CATEGORY_CONFIG,
    }),
    "white_noise_volume": (0.0, 255.0, 1.0, {
        CONF_ICON: "mdi:volume-high",
        CONF_ENTITY_CATEGORY: ENTITY_CATEGORY_CONFIG,
    }),
    # Vital 200S: the VeSync app sets these timers in steps of 1 min, sleep up to
    # 11 h 59 min (devices/levoit-vital200s/uart/listener/cmd_from_app_2.txt 605.1237)
    "sleep_minutes": (0.0, 719.0, 1.0, {
        CONF_DEVICE_CLASS: "duration",
        CONF_UNIT_OF_MEASUREMENT: "min",
        CONF_ICON: "mdi:sleep",
        CONF_ENTITY_CATEGORY: ENTITY_CATEGORY_CONFIG,
    }),
    # 5 = auto (MCU-decided), 1-4 = explicit fan level
    "sleep_fan_level": (1.0, 5.0, 1.0, {
        CONF_ICON: "mdi:fan",
        CONF_ENTITY_CATEGORY: ENTITY_CATEGORY_CONFIG,
    }),
    # The app stops at 3 h 59 min for white noise and quick clean
    "white_noise_minutes": (1.0, 239.0, 1.0, {
        CONF_DEVICE_CLASS: "duration",
        CONF_UNIT_OF_MEASUREMENT: "min",
        CONF_ICON: "mdi:waveform",
        CONF_ENTITY_CATEGORY: ENTITY_CATEGORY_CONFIG,
    }),
    "quick_clean_minutes": (1.0, 239.0, 1.0, {
        CONF_DEVICE_CLASS: "duration",
        CONF_UNIT_OF_MEASUREMENT: "min",
        CONF_ICON: "mdi:broom",
        CONF_ENTITY_CATEGORY: ENTITY_CATEGORY_CONFIG,
    }),
    "quick_clean_fan_level": (1.0, 5.0, 1.0, {
        CONF_ICON: "mdi:fan",
        CONF_ENTITY_CATEGORY: ENTITY_CATEGORY_CONFIG,
    }),
    "daytime_fan_level": (1.0, 5.0, 1.0, {
        CONF_ICON: "mdi:fan",
        CONF_ENTITY_CATEGORY: ENTITY_CATEGORY_CONFIG,
    }),
    "vent_angle": (45.0, 90.0, 1.0, {
        CONF_ICON: "mdi:angle-acute",
        CONF_UNIT_OF_MEASUREMENT: "°",
        CONF_ENTITY_CATEGORY: ENTITY_CATEGORY_CONFIG,
    }),
    "quiet_start": (0.0, 23.75, 0.25, {
        CONF_ICON: "mdi:weather-night",
        CONF_UNIT_OF_MEASUREMENT: "h",
        CONF_ENTITY_CATEGORY: ENTITY_CATEGORY_CONFIG,
    }),
    "quiet_end": (0.0, 23.75, 0.25, {
        CONF_ICON: "mdi:weather-sunny",
        CONF_UNIT_OF_MEASUREMENT: "h",
        CONF_ENTITY_CATEGORY: ENTITY_CATEGORY_CONFIG,
    }),
    "nightlight_low": (1.0, 100.0, 1.0, {
        CONF_ICON: "mdi:lightbulb-on-30",
        CONF_UNIT_OF_MEASUREMENT: "%",
        CONF_ENTITY_CATEGORY: ENTITY_CATEGORY_CONFIG,
    }),
    "nightlight_high": (1.0, 100.0, 1.0, {
        CONF_ICON: "mdi:lightbulb-on",
        CONF_UNIT_OF_MEASUREMENT: "%",
        CONF_ENTITY_CATEGORY: ENTITY_CATEGORY_CONFIG,
    }),
    "scene_minutes": (1.0, 240.0, 1.0, {
        CONF_DEVICE_CLASS: "duration",
        CONF_UNIT_OF_MEASUREMENT: "min",
        CONF_ICON: "mdi:timer-sand",
        CONF_ENTITY_CATEGORY: ENTITY_CATEGORY_CONFIG,
    }),
    # Vital Pet Pro: Auto clean runs once this % of the filter is used
    "auto_clean_after": (5.0, 50.0, 5.0, {
        CONF_ICON: "mdi:broom",
        CONF_UNIT_OF_MEASUREMENT: "%",
        CONF_ENTITY_CATEGORY: ENTITY_CATEGORY_CONFIG,
    }),
}

CONFIG_SCHEMA = number.number_schema(LevoitNumber).extend(
    {
        cv.Required(CONF_LEVOIT_ID): cv.use_id(Levoit),
        cv.Required(CONF_TYPE): cv.one_of(*TYPE_MAP.keys(), lower=True),
        cv.Optional(CONF_MIN_VALUE): cv.float_,
        cv.Optional(CONF_MAX_VALUE): cv.float_,
        cv.Optional(CONF_STEP): cv.positive_float,
    }
)

async def to_code(config):
    # Tells the levoit sources this platform is in the build - see the note
    # at the top of levoit.cpp on why USE_NUMBER is not sufficient.
    cg.add_define("USE_LEVOIT_NUMBER")
    parent = await cg.get_variable(config[CONF_LEVOIT_ID])

    ntype = config[CONF_TYPE]
    min_default, max_default, step_default, extra_props = TYPE_RANGE.get(ntype, (0.0, 1000.0, 1.0, {}))
    min_value = config.get(CONF_MIN_VALUE, min_default)
    max_value = config.get(CONF_MAX_VALUE, max_default)
    step = config.get(CONF_STEP, step_default)

    var = cg.new_Pvariable(config[CONF_ID])
    config = dict(config)
    for key, val in extra_props.items():
        if key not in config:
            config[key] = val

    await number.register_number(
        var,
        config,
        min_value=min_value,
        max_value=max_value,
        step=step,
    )
    await cg.register_component(var, config)

    if CONF_MODE in config:
        number_ns = cg.esphome_ns.namespace("number")
        NumberMode = number_ns.enum("NumberMode")
        mode_map = {
            "auto":   NumberMode.NUMBER_MODE_AUTO,
            "box":    NumberMode.NUMBER_MODE_BOX,
            "slider": NumberMode.NUMBER_MODE_SLIDER,
        }
        if config[CONF_MODE] in mode_map:
            cg.add(var.set_mode(mode_map[config[CONF_MODE]]))

    # parent pointer for write_state -> send UART command
    cg.add(var.set_parent(parent))

    # set enum type and register into parent
    st = TYPE_MAP[ntype]
    cg.add(var.set_type(st))
    cg.add(parent.register_number(st, var))

