import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import light
from esphome.components.light import LightType
from esphome.const import CONF_OUTPUT_ID, CONF_TYPE

from .. import Levoit, CONF_LEVOIT_ID, levoit_ns

LevoitSproutLight = levoit_ns.class_("LevoitSproutLight", light.LightOutput)
LevoitNightlight = levoit_ns.class_("LevoitNightlight", light.LightOutput)

TYPE_SPROUT = "sprout"
TYPE_NIGHTLIGHT = "nightlight"

# `type` picks the light: the Sprout LED ring (the default, so existing
# configs keep working) or the OasisMist 450S RGB night light.
CONFIG_SCHEMA = cv.typed_schema(
    {
        TYPE_SPROUT: light.light_schema(LevoitSproutLight, LightType.BRIGHTNESS_ONLY).extend(
            {
                cv.Required(CONF_LEVOIT_ID): cv.use_id(Levoit),
            }
        ),
        TYPE_NIGHTLIGHT: light.light_schema(LevoitNightlight, LightType.RGB).extend(
            {
                cv.Required(CONF_LEVOIT_ID): cv.use_id(Levoit),
            }
        ),
    },
    default_type=TYPE_SPROUT,
    lower=True,
)


async def to_code(config):
    # Tells the levoit sources this platform is in the build - see the note
    # at the top of levoit.cpp on why USE_LIGHT is not sufficient.
    cg.add_define("USE_LEVOIT_LIGHT")
    # The Sprout light adds its Breathing effect in C++ (setup_state), not
    # through `effects:` in the YAML. Since 2026.12 LightState only has
    # add_effects() when USE_LIGHT_EFFECTS is set, which ESPHome sets only for
    # a light with `effects:`. Older releases ignore the define.
    cg.add_define("USE_LIGHT_EFFECTS")
    parent = await cg.get_variable(config[CONF_LEVOIT_ID])
    var = cg.new_Pvariable(config[CONF_OUTPUT_ID])
    await light.register_light(var, config)
    cg.add(var.set_parent(parent))
    if config[CONF_TYPE] == TYPE_NIGHTLIGHT:
        cg.add(parent.register_nightlight(var))
    else:
        cg.add(parent.register_light(var))
