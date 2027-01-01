import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import select
from esphome.const import CONF_ID, CONF_OPTIONS, CONF_ENTITY_CATEGORY, ENTITY_CATEGORY_CONFIG


from .. import Levoit, CONF_LEVOIT_ID, levoit_ns, levoit_core_ns

CONF_TYPE = "type"

LevoitSelect = levoit_ns.class_("LevoitSelect", select.Select, cg.Component)

SelectType = levoit_core_ns.enum("SelectType")

TYPE_MAP = {
    "auto_mode": SelectType.AUTO_MODE,
    "sleep_mode": SelectType.SLEEP_MODE,
    # "quick_clean_fan_level" removed — Vital quick-clean fan level is a
    # NumberType (1–5 integer), not a select. Old SelectType entry was
    # dead code (no YAML used it).
    "white_noise_fan_level": SelectType.WHITE_NOISE_FAN_LEVEL,
    "sleep_mode_fan_mode_level": SelectType.SLEEP_MODE_FAN_MODE_LEVEL,
    "daytime_fan_mode": SelectType.DAYTIME_FAN_MODE,
    "nightlight": SelectType.NIGHTLIGHT,
    "light_mode": SelectType.LIGHT_MODE,
    "white_noise_sound": SelectType.WHITE_NOISE_SOUND,
    "sleep_preference": SelectType.SLEEP_PREFERENCE,
    # Vital 200S only: custom sleep mode, with the options of the VeSync app
    "quick_clean_fan_speed": SelectType.QUICK_CLEAN_FAN_SPEED,
    "white_noise_fan_speed": SelectType.WHITE_NOISE_FAN_SPEED,
    "sleep_fan_speed": SelectType.SLEEP_FAN_SPEED,
    "daytime_work_mode": SelectType.DAYTIME_WORK_MODE,
    "fan_operating_mode": SelectType.FAN_OPERATING_MODE_SELECT,
    # Superior 6000S (humidifier) only below
    "auto_profile": SelectType.AUTO_PROFILE,
    "humidity_subtype": SelectType.HUMIDITY_SUBTYPE,
    "dry_level": SelectType.DRY_LEVEL,
    # Eleva 300X only below
    "quiet_trigger": SelectType.QUIET_TRIGGER,
    # Vital Pet Pro only below
    "auto_clean_mode": SelectType.AUTO_CLEAN_MODE,
    # NeoClassic 650S only below
    "scene": SelectType.SCENE,
}

CONFIG_SCHEMA = select.select_schema(LevoitSelect).extend(
    {
        cv.Required(CONF_LEVOIT_ID): cv.use_id(Levoit),
        cv.Required(CONF_TYPE): cv.one_of(*TYPE_MAP.keys(), lower=True),
    }
)

async def to_code(config):
    # Tells the levoit sources this platform is in the build - see the note
    # at the top of levoit.cpp on why USE_SELECT is not sufficient.
    cg.add_define("USE_LEVOIT_SELECT")
    parent = await cg.get_variable(config[CONF_LEVOIT_ID])
    var = cg.new_Pvariable(config[CONF_ID])
    ntype = config[CONF_TYPE]

    config = dict(config)
    if CONF_ENTITY_CATEGORY not in config:
        config[CONF_ENTITY_CATEGORY] = ENTITY_CATEGORY_CONFIG

    await select.register_select(var, config, options=["Default"])
    await cg.register_component(var, config)

    cg.add(var.set_parent(parent))

    st = TYPE_MAP[ntype]
    cg.add(var.set_type(st))
    cg.add(parent.register_select(st, var))

