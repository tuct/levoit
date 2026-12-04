import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import switch
from esphome.const import CONF_ID, CONF_ENTITY_CATEGORY, ENTITY_CATEGORY_CONFIG

from .. import Levoit, CONF_LEVOIT_ID, levoit_ns, levoit_core_ns

CONF_TYPE = "type"

LevoitSwitch = levoit_ns.class_("LevoitSwitch", switch.Switch, cg.Component)
SwitchType = levoit_core_ns.enum("SwitchType")

TYPE_MAP = {
    "display": SwitchType.DISPLAY,
    "child_lock": SwitchType.CHILD_LOCK,
    "light_detect": SwitchType.LIGHT_DETECT,
    "quick_clean": SwitchType.QUICK_CLEAN,
    "white_noise": SwitchType.WHITE_NOISE,
    "daytime_enabled": SwitchType.DAYTIME_ENABLED,
    "led_ring": SwitchType.LED_RING,
    # Superior 6000S (humidifier) only below
    "auto_dry_power_off": SwitchType.AUTO_DRY_POWER_OFF,
    "auto_dry_water_empty": SwitchType.AUTO_DRY_WATER_EMPTY,
    # Eleva 300X only below
    "mute": SwitchType.MUTE,
    "aqi_ring_dim": SwitchType.AQI_RING_DIM,
    "quiet_period": SwitchType.QUIET_PERIOD,
    "adaptive_start": SwitchType.ADAPTIVE_START,
    "dynamic_manual": SwitchType.DYNAMIC_MANUAL,
    "dynamic_sleep": SwitchType.DYNAMIC_SLEEP,
    # OasisMist 450S only below
    "auto_off": SwitchType.AUTO_OFF,
    # Vital Pet Pro only below
    "self_clean": SwitchType.SELF_CLEAN,
}

CONFIG_SCHEMA = switch.switch_schema(LevoitSwitch).extend(
    {
        cv.Required(CONF_LEVOIT_ID): cv.use_id(Levoit),
        cv.Required(CONF_TYPE): cv.one_of(*TYPE_MAP.keys(), lower=True),
    }
)

async def to_code(config):
    # Tells the levoit sources this platform is in the build - see the note
    # at the top of levoit.cpp on why USE_SWITCH is not sufficient.
    cg.add_define("USE_LEVOIT_SWITCH")
    parent = await cg.get_variable(config[CONF_LEVOIT_ID])

    var = cg.new_Pvariable(config[CONF_ID])
    config = dict(config)
    if CONF_ENTITY_CATEGORY not in config:
        config[CONF_ENTITY_CATEGORY] = ENTITY_CATEGORY_CONFIG
    await switch.register_switch(var, config)
    await cg.register_component(var, config)

    # parent pointer for write_state -> send UART command
    cg.add(var.set_parent(parent))

    # set enum type and register into parent
    st = TYPE_MAP[config[CONF_TYPE]]
    cg.add(var.set_type(st))
    cg.add(parent.register_switch(st, var))
