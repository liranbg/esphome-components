from esphome.components import climate_ir

from . import tadiran_ns

CODEOWNERS = ["@liranbg"]
AUTO_LOAD = ["climate_ir"]

TadiranClimate = tadiran_ns.class_("TadiranClimate", climate_ir.ClimateIR)

CONFIG_SCHEMA = climate_ir.climate_ir_schema(TadiranClimate)

"""
Using climate_ir_schema, not climate_ir_with_receiver_schema, until we implement original-remote decoding. 
ESPHome existing delonghi component is a good reference if we later add receiver_id support, 
since it uses climate_ir_with_receiver_schema and implements on_receive().
"""


async def to_code(config):
    await climate_ir.new_climate_ir(config)
