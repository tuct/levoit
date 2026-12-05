import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import datetime
from esphome.const import CONF_ENTITY_CATEGORY, CONF_ICON, ENTITY_CATEGORY_CONFIG

from .. import Levoit, CONF_LEVOIT_ID, levoit_ns, levoit_core_ns

# `type` is taken by the datetime schema (TIME), so the setting has its own key.
CONF_SETTING = "setting"

LevoitTime = levoit_ns.class_("LevoitTime", datetime.TimeEntity, cg.Component)
NumberType = levoit_core_ns.enum("NumberType")

# A time of day the core keeps as minutes after midnight, shown as a time entity.
SETTINGS = {
    # Vital Pet Pro: when auto clean runs, the ESP's schedule
    "auto_clean_time": NumberType.AUTO_CLEAN_TIME,
}

SETTING_PROPS = {
    "auto_clean_time": {CONF_ICON: "mdi:broom"},
}

CONFIG_SCHEMA = datetime.time_schema(LevoitTime).extend(
    {
        cv.Required(CONF_LEVOIT_ID): cv.use_id(Levoit),
        cv.Required(CONF_SETTING): cv.one_of(*SETTINGS, lower=True),
    }
).extend(cv.COMPONENT_SCHEMA)


async def to_code(config):
    # Tells the levoit sources this platform is in the build, as the other
    # platforms do (see the note at the top of levoit.cpp).
    cg.add_define("USE_LEVOIT_DATETIME")
    parent = await cg.get_variable(config[CONF_LEVOIT_ID])

    setting = config[CONF_SETTING]
    config = dict(config)
    if CONF_ENTITY_CATEGORY not in config:
        config[CONF_ENTITY_CATEGORY] = ENTITY_CATEGORY_CONFIG
    for key, val in SETTING_PROPS.get(setting, {}).items():
        config.setdefault(key, val)

    var = await datetime.new_datetime(config)
    await cg.register_component(var, config)
    cg.add(var.set_parent(parent))
    st = SETTINGS[setting]
    cg.add(var.set_type(st))
    cg.add(parent.register_time(st, var))
