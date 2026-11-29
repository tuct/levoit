import logging
from pathlib import Path
import shutil

import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import esp32, select
from esphome.const import CONF_ID
from esphome.core import CORE

_LOGGER = logging.getLogger(__name__)

# dr_mp3.h, downloaded once per checkout (see README.md). ESPHome copies only
# the component's top-level files into the build, so the folder goes on the
# include path.
VENDOR_DIR = Path(__file__).resolve().parent / "vendor"

# The SPIFFS partition the sounds are played from (see the device's
# partitions csv), and the per-file overhead build_assets.py allows for.
ASSETS_PARTITION = "assets"
SPIFFS_PAGE_SIZE = 256

CODEOWNERS = []

levoit_audio_ns = cg.esphome_ns.namespace("levoit_audio")
LevoitAudio = levoit_audio_ns.class_("LevoitAudio", cg.Component)
LevoitAudioSelect = levoit_audio_ns.class_("LevoitAudioSelect", select.Select, cg.Component)

CONF_BCLK_PIN = "bclk_pin"
CONF_LRCLK_PIN = "lrclk_pin"
CONF_DOUT_PIN = "dout_pin"
CONF_AMP_ENABLE_PIN = "amp_enable_pin"

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(): cv.declare_id(LevoitAudio),
        cv.Required(CONF_BCLK_PIN): cv.int_range(min=0, max=39),
        cv.Required(CONF_LRCLK_PIN): cv.int_range(min=0, max=39),
        cv.Required(CONF_DOUT_PIN): cv.int_range(min=0, max=39),
        cv.Required(CONF_AMP_ENABLE_PIN): cv.int_range(min=0, max=39),
    }
).extend(cv.COMPONENT_SCHEMA)


def _assets_partition_size():
    """Size of the assets partition in the device's partitions csv, or None."""
    partitions = CORE.config.get("esp32", {}).get("partitions")
    if not isinstance(partitions, (str, Path)):
        return None  # no csv, or partitions listed inline in the yaml
    for line in CORE.relative_config_path(partitions).read_text(encoding="utf-8").splitlines():
        cols = [c.strip() for c in line.split(",")]
        if len(cols) >= 5 and cols[0] == ASSETS_PARTITION:
            return int(cols[4], 0)
    return None


def _stage_assets():
    """Copy the MP3s in data/ that fit the assets partition into the build
    folder, as build_assets.py does under PlatformIO. Returns the folder, or
    None when there is nothing to put in the image."""
    data_dir = CORE.relative_config_path("data")
    size = _assets_partition_size()
    if size is None or not data_dir.is_dir():
        return None
    staging = CORE.relative_build_path("levoit_audio_assets")
    shutil.rmtree(staging, ignore_errors=True)
    staging.mkdir(parents=True)
    usable = size - SPIFFS_PAGE_SIZE
    used = 0
    count = 0
    for f in sorted(data_dir.iterdir()):
        if not f.is_file() or f.suffix.lower() != ".mp3":
            continue
        cost = f.stat().st_size + SPIFFS_PAGE_SIZE
        if used + cost > usable:
            _LOGGER.warning("levoit_audio: %s does not fit the assets partition, skipped", f.name)
            continue
        shutil.copy2(f, staging / f.name)
        used += cost
        count += 1
    return staging if count else None


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)

    # Pass pin numbers as build-time defines — used in levoit_audio.cpp
    cg.add_build_flag(f"-DSPROUT_I2S_BCLK=(gpio_num_t){config[CONF_BCLK_PIN]}")
    cg.add_build_flag(f"-DSPROUT_I2S_LRCLK=(gpio_num_t){config[CONF_LRCLK_PIN]}")
    cg.add_build_flag(f"-DSPROUT_I2S_DOUT=(gpio_num_t){config[CONF_DOUT_PIN]}")
    cg.add_build_flag(f"-DSPROUT_AMP_ENABLE=(gpio_num_t){config[CONF_AMP_ENABLE_PIN]}")

    # ESPHome leaves both IDF components out of the build unless a component
    # asks for them. Asking here means the build no longer depends on the
    # PlatformIO pre-script build_assets.py for them, which ESPHome 2026.11's
    # native ESP-IDF toolchain does not run.
    esp32.include_builtin_idf_component("esp_driver_i2s")
    esp32.include_builtin_idf_component("spiffs")

    if CORE.using_toolchain_esp_idf and hasattr(esp32, "add_src_cmake"):
        # Native toolchain (ESPHome 2026.11 on): build flags other than -D,
        # -W and -Wl, are dropped, so the include path goes into CMake.
        esp32.add_src_cmake(
            f'target_include_directories(${{COMPONENT_LIB}} PRIVATE "{VENDOR_DIR.as_posix()}")'
        )
        # The SPIFFS image with the sounds, built by ESP-IDF as assets.bin in
        # the build folder; under PlatformIO build_assets.py makes it.
        staging = _stage_assets()
        if staging is not None:
            esp32.add_src_cmake(
                f'spiffs_create_partition_image({ASSETS_PARTITION} "{staging.as_posix()}")'
            )
    else:
        cg.add_build_flag(f"-I{VENDOR_DIR.as_posix()}")
