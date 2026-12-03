import esphome.codegen as cg
from esphome.components import sensor
import esphome.config_validation as cv
from esphome.const import (
    DEVICE_CLASS_TEMPERATURE,
    ENTITY_CATEGORY_DIAGNOSTIC,
    STATE_CLASS_MEASUREMENT,
    UNIT_CELSIUS,
    UNIT_PERCENT,
)
import esphome.final_validate as fv

from .. import (
    CC2500_DEVICE_SCHEMA,
    CONF_CC2500_ID,
    CONF_GDO0_PIN,
    cc2500_ns,
    register_cc2500_device,
)

DEPENDENCIES = ["cc2500"]
CODEOWNERS = ["@rrooggiieerr"]

CONF_TEMPERATURE_VALUE = "temperature"
CONF_PACKET_SUCCESS = "packet_success"

CC2500TemperatureSensor = cc2500_ns.class_(
    "CC2500TemperatureSensor", sensor.Sensor, cg.PollingComponent
)
CC2500PacketSuccessSensor = cc2500_ns.class_(
    "CC2500PacketSuccessSensor", sensor.Sensor, cg.PollingComponent
)

CONFIG_SCHEMA = cv.All(
    cv.Schema(
        {
            cv.Optional(CONF_TEMPERATURE_VALUE): sensor.sensor_schema(
                CC2500TemperatureSensor,
                unit_of_measurement=UNIT_CELSIUS,
                accuracy_decimals=1,
                device_class=DEVICE_CLASS_TEMPERATURE,
                state_class=STATE_CLASS_MEASUREMENT,
                entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
            ).extend(cv.polling_component_schema("60s")),
            # Percentage of received packets with a valid CRC
            cv.Optional(CONF_PACKET_SUCCESS): sensor.sensor_schema(
                CC2500PacketSuccessSensor,
                unit_of_measurement=UNIT_PERCENT,
                accuracy_decimals=0,
                icon="mdi:check-network-outline",
                state_class=STATE_CLASS_MEASUREMENT,
                entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
            ).extend(cv.polling_component_schema("60s")),
        }
    ).extend(CC2500_DEVICE_SCHEMA),
    cv.has_at_least_one_key(CONF_TEMPERATURE_VALUE, CONF_PACKET_SUCCESS),
)


def _require_gdo0_pin(parent_config):
    if CONF_GDO0_PIN not in parent_config:
        raise cv.Invalid(
            f"The cc2500 temperature sensor requires {CONF_GDO0_PIN} to be set on the cc2500 component"
        )
    return parent_config


def _final_validate(config):
    if CONF_TEMPERATURE_VALUE in config:
        fv.id_declaration_match_schema(_require_gdo0_pin)(config[CONF_CC2500_ID])
    return config


FINAL_VALIDATE_SCHEMA = _final_validate


async def to_code(config):
    if temperature_config := config.get(CONF_TEMPERATURE_VALUE):
        var = await sensor.new_sensor(temperature_config)
        await cg.register_component(var, temperature_config)
        parent = await cg.get_variable(config[CONF_CC2500_ID])
        cg.add(parent.enable_temperature_sensor())
        await register_cc2500_device(var, config)
    if packet_success_config := config.get(CONF_PACKET_SUCCESS):
        var = await sensor.new_sensor(packet_success_config)
        await cg.register_component(var, packet_success_config)
        await register_cc2500_device(var, config)
