from esphome import pins
import esphome.codegen as cg
from esphome.components import spi
import esphome.config_validation as cv
from esphome.const import (
    CONF_ATTENUATION,
    CONF_ID,
    CONF_INTERNAL,
    CONF_NAME,
    CONF_NUMBER,
    CONF_PIN,
    CONF_RAW,
    CONF_UPDATE_INTERVAL,
)
from esphome.core import CORE

DEPENDENCIES = ["spi"]
CODEOWNERS = ["@rrooggiieerr"]

cc2500_ns = cg.esphome_ns.namespace("cc2500")
CC2500Component = cc2500_ns.class_("CC2500Component", cg.Component, spi.SPIDevice)
CC2500Device = cc2500_ns.class_("CC2500Device")

CONF_CC2500_ID = "cc2500_id"
CONF_GDO0_PIN = "gdo0_pin"
CONF_GDO2_PIN = "gdo2_pin"
CONF_OUTPUT_POWER = "output_power"

# The generated adc entry lives in the validated config so the ID pass sees its ID
_KEY_GENERATED_ADC = "_generated_adc"


def _auto_load(config):
    """Load adc only when gdo0_pin is set, so the temperature sampler can be built."""
    if config is not None and CONF_GDO0_PIN in config:
        return ["sensor", "voltage_sampler", "adc"]
    return []


AUTO_LOAD = _auto_load


def validate_gdo2_pin(value):
    value = pins.internal_gpio_input_pin_schema(value)
    if CORE.is_esp8266 and value[CONF_NUMBER] >= 16:
        raise cv.Invalid(
            "Pins GPIO16 and GPIO17 cannot be used as receive interrupt pin on ESP8266."
        )
    return value


def _build_internal_adc(config):
    """Validate the hidden adc sensor that reads the GDO0 temperature voltage."""
    from esphome.components.adc import sensor as adc_sensor

    adc_id = f"{config[CONF_ID].id}_gdo0_adc"
    adc_config = {
        CONF_ID: adc_id,
        # The adc schema validates and claims the pin, so gdo0_pin is only claimed once
        CONF_PIN: config[CONF_GDO0_PIN],
        CONF_NAME: f"{adc_id} voltage",
        CONF_INTERNAL: True,
        CONF_RAW: False,
        CONF_UPDATE_INTERVAL: "never",
        # Average a few conversions per reading; the ESP8266 adc in particular is noisy
        adc_sensor.CONF_SAMPLES: 4,
    }
    if CORE.is_esp32:
        # GDO0 stays below about 0.96 V (85 C, datasheet Table 10). 2.5 dB covers that on the
        # ESP32 (up to 1.25 V) and the ESP32-C3 (up to 1.05 V), where 0 dB could clip on the C3
        adc_config[CONF_ATTENUATION] = "2.5db"
    return adc_sensor.CONFIG_SCHEMA(adc_config)


def _build_gdo0_adc(config):
    if CONF_GDO0_PIN in config:
        config[_KEY_GENERATED_ADC] = _build_internal_adc(config)
    return config


_BASE_SCHEMA = (
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(CC2500Component),
            # Not validated as a pin here: the internal adc sensor claims it
            cv.Optional(CONF_GDO0_PIN): cv.valid,
            cv.Optional(CONF_GDO2_PIN): validate_gdo2_pin,
            cv.Optional(CONF_OUTPUT_POWER, default=255): cv.uint8_t,
        }
    )
    .extend(cv.COMPONENT_SCHEMA)
    .extend(spi.spi_device_schema(cs_pin_required=True))
)

CONFIG_SCHEMA = cv.All(_BASE_SCHEMA, _build_gdo0_adc)


async def _create_internal_adc(config):
    """Create the internal adc sensor and return its variable."""
    from esphome.components.adc import sensor as adc_sensor

    adc_config = config[_KEY_GENERATED_ADC]
    await adc_sensor.to_code(adc_config)
    return await cg.get_variable(adc_config[CONF_ID])


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    if CONF_GDO2_PIN in config:
        pin = await cg.gpio_pin_expression(config[CONF_GDO2_PIN])
        cg.add(var.set_gdo2_pin(pin))
    if CONF_OUTPUT_POWER in config:
        cg.add(var.set_output_power(config[CONF_OUTPUT_POWER]))
    if _KEY_GENERATED_ADC in config:
        sampler = await _create_internal_adc(config)
        cg.add(var.set_temperature_sampler(sampler))

    await cg.register_component(var, config)
    await spi.register_spi_device(var, config)


# A schema to use for all CC2500 devices, all CC2500 integrations must extend this!
CC2500_DEVICE_SCHEMA = cv.Schema(
    {
        cv.GenerateID(CONF_CC2500_ID): cv.use_id(CC2500Component),
    }
)


async def register_cc2500_device(var, config):
    parent = await cg.get_variable(config[CONF_CC2500_ID])
    cg.add(var.set_parent(parent))
