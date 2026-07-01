import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import climate_ir
from esphome.const import CONF_MODEL

from . import tadiran_ns

CODEOWNERS = ["@liranbg"]
AUTO_LOAD = ["climate_ir"]

TadiranClimate = tadiran_ns.class_("TadiranClimate", climate_ir.ClimateIR)
TadiranModel = tadiran_ns.enum("TadiranModel")

MODELS = {
    "tac490": TadiranModel.TADIRAN_MODEL_TAC490,
}

CONFIG_SCHEMA = climate_ir.climate_ir_with_receiver_schema(TadiranClimate).extend(
    {
        cv.Optional(CONF_MODEL): cv.enum(MODELS, lower=True),
    }
)


async def to_code(config):
    var = await climate_ir.new_climate_ir(config)
    cg.add(var.set_model(config.get(CONF_MODEL, MODELS["tac490"])))
