import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import climate_ir
from esphome.const import CONF_MODEL

from . import tornado_ns

CODEOWNERS = ["@liranbg"]
AUTO_LOAD = ["climate_ir"]

TornadoClimate = tornado_ns.class_("TornadoClimate", climate_ir.ClimateIR)
TornadoModel = tornado_ns.enum("TornadoModel")

MODELS = {
    "master22": TornadoModel.TORNADO_MODEL_MASTER22,
}

CONFIG_SCHEMA = climate_ir.climate_ir_with_receiver_schema(TornadoClimate).extend(
    {
        cv.Optional(CONF_MODEL): cv.enum(MODELS, lower=True),
    }
)


async def to_code(config):
    var = await climate_ir.new_climate_ir(config)
    cg.add(var.set_model(config.get(CONF_MODEL, MODELS["master22"])))
