import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import binary_sensor, time
from esphome.const import CONF_TIME_ID

CODEOWNERS = ["@filipek92"]
DEPENDENCIES = ["time"]
AUTO_LOAD = ["json"]

CONF_DEFAULT_STATE = "default_state"

time_schedule_ns = cg.esphome_ns.namespace("time_schedule")
TimeScheduleBinarySensor = time_schedule_ns.class_(
    "TimeScheduleBinarySensor", binary_sensor.BinarySensor, cg.PollingComponent
)

CONFIG_SCHEMA = (
    binary_sensor.binary_sensor_schema(TimeScheduleBinarySensor)
    .extend(
        {
            cv.GenerateID(CONF_TIME_ID): cv.use_id(time.RealTimeClock),
            cv.Optional(CONF_DEFAULT_STATE, default=False): cv.boolean,
        }
    )
    .extend(cv.polling_component_schema("10s"))
)


async def to_code(config):
    var = await binary_sensor.new_binary_sensor(config)
    await cg.register_component(var, config)

    rtc = await cg.get_variable(config[CONF_TIME_ID])
    cg.add(var.set_time(rtc))
    cg.add(var.set_default_state(config[CONF_DEFAULT_STATE]))
