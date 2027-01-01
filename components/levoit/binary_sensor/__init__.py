import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import binary_sensor
from esphome.const import CONF_ID, CONF_DEVICE_CLASS, CONF_ICON

from .. import Levoit, CONF_LEVOIT_ID, levoit_ns, levoit_core_ns

CONF_TYPE = "type"

LevoitBinarySensor = levoit_ns.class_("LevoitBinarySensor", binary_sensor.BinarySensor, cg.Component)
BinarySensorType = levoit_core_ns.enum("BinarySensorType")

TYPE_MAP = {
    "filter_low": BinarySensorType.FILTER_LOW,
    "cover_open": BinarySensorType.COVER_OPEN,
    "dark_detected": BinarySensorType.DARK_DETECTED,
    # Superior 6000S (humidifier) only below
    "water_tank_empty": BinarySensorType.WATER_TANK_EMPTY,
    "dry_active": BinarySensorType.DRY_ACTIVE,
    "humidifying": BinarySensorType.HUMIDIFYING,
    "tank_removed": BinarySensorType.TANK_REMOVED,
    "mcu_fault": BinarySensorType.MCU_FAULT,
    "heating_enabled": BinarySensorType.HEATING_ENABLED,
    "mcu_connection": BinarySensorType.MCU_CONNECTION,
    # OasisMist 450S only below
    "target_reached": BinarySensorType.TARGET_REACHED,
    # Eleva 300X only below
    "quiet_active": BinarySensorType.QUIET_ACTIVE,
    # Core models
    "power_button_held": BinarySensorType.POWER_BUTTON_HELD,
    # Vital Pet Pro only below
    "self_clean_paused": BinarySensorType.SELF_CLEAN_PAUSED,
    # NeoClassic 650S only below
    "clean_reminder": BinarySensorType.CLEAN_REMINDER,
}

TYPE_PROPS = {
    "filter_low": {
        # "problem" (on = problem), not "battery" — Home Assistant renders a
        # battery binary_sensor as a low-battery warning, which is the wrong
        # semantics and icon for a filter that needs replacing.
        CONF_DEVICE_CLASS: "problem",
        CONF_ICON: "mdi:air-filter",
    },
    "cover_open": {
        CONF_DEVICE_CLASS: "door",
        CONF_ICON: "mdi:door-open",
    },
    "dark_detected": {
        CONF_ICON: "mdi:weather-night",
    },
    "quiet_active": {
        CONF_ICON: "mdi:volume-low",
    },
    "power_button_held": {
        CONF_ICON: "mdi:power",
    },
    "self_clean_paused": {
        CONF_ICON: "mdi:broom",
    },
    "clean_reminder": {
        CONF_DEVICE_CLASS: "problem",
        CONF_ICON: "mdi:broom",
    },
}

CONFIG_SCHEMA = binary_sensor.binary_sensor_schema(LevoitBinarySensor).extend(
    {
        cv.Required(CONF_LEVOIT_ID): cv.use_id(Levoit),
        cv.Required(CONF_TYPE): cv.one_of(*TYPE_MAP.keys(), lower=True),
    }
)

async def to_code(config):
    # Tells the levoit sources this platform is in the build - see the note
    # at the top of levoit.cpp on why USE_BINARY_SENSOR is not sufficient.
    cg.add_define("USE_LEVOIT_BINARY_SENSOR")
    parent = await cg.get_variable(config[CONF_LEVOIT_ID])

    var = cg.new_Pvariable(config[CONF_ID])

    bs_type = config[CONF_TYPE]
    config = dict(config)
    for key, val in TYPE_PROPS.get(bs_type, {}).items():
        if key not in config:
            config[key] = val

    await binary_sensor.register_binary_sensor(var, config)
    await cg.register_component(var, config)

    cg.add(var.set_parent(parent))

    bst = TYPE_MAP[bs_type]
    cg.add(var.set_type(bst))
    cg.add(parent.register_binary_sensor(bst, var))
