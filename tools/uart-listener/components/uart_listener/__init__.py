"""Passive listener for the UART lines between a Levoit MCU and its Wi-Fi module."""

import esphome.codegen as cg
import esphome.config_validation as cv
from esphome import pins
from esphome.const import CONF_BAUD_RATE, CONF_ID

uart_listener_ns = cg.esphome_ns.namespace("uart_listener")
UartListener = uart_listener_ns.class_("UartListener", cg.Component)

CONF_MCU_TX_PIN = "mcu_tx_pin"
CONF_ESP_TX_PIN = "esp_tx_pin"
CONF_FRAME_GAP = "frame_gap"


def _different_pins(config):
    if config[CONF_MCU_TX_PIN] == config[CONF_ESP_TX_PIN]:
        raise cv.Invalid("mcu_tx_pin and esp_tx_pin must be different pins")
    return config


CONFIG_SCHEMA = cv.All(
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(UartListener),
            cv.Required(CONF_MCU_TX_PIN): pins.internal_gpio_input_pin_number,
            cv.Required(CONF_ESP_TX_PIN): pins.internal_gpio_input_pin_number,
            cv.Optional(CONF_BAUD_RATE, default=115200): cv.int_range(
                min=1200, max=1000000
            ),
            cv.Optional(
                CONF_FRAME_GAP, default="5ms"
            ): cv.positive_time_period_microseconds,
        }
    ).extend(cv.COMPONENT_SCHEMA),
    _different_pins,
    cv.only_on_esp32,
)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    cg.add(var.set_pins(config[CONF_MCU_TX_PIN], config[CONF_ESP_TX_PIN]))
    cg.add(var.set_baud_rate(config[CONF_BAUD_RATE]))
    cg.add(var.set_frame_gap_us(config[CONF_FRAME_GAP].total_microseconds))
