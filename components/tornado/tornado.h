#pragma once

#include "esphome/components/climate_ir/climate_ir.h"

namespace esphome::tornado {

static constexpr uint8_t TORNADO_TEMP_MIN = 16;
static constexpr uint8_t TORNADO_TEMP_MAX = 32;
static constexpr uint8_t TORNADO_TEMP_COUNT = TORNADO_TEMP_MAX - TORNADO_TEMP_MIN + 1;

static constexpr uint8_t TORNADO_STATE_FRAME_SIZE = 13;

static constexpr uint32_t TORNADO_IR_FREQUENCY = 38000;
static constexpr uint32_t TORNADO_HEADER_MARK = 9650;
static constexpr uint32_t TORNADO_HEADER_SPACE = 4900;

static constexpr uint32_t TORNADO_BIT_MARK = 560;
static constexpr uint32_t TORNADO_ONE_SPACE = 1800;
static constexpr uint32_t TORNADO_ZERO_SPACE = 600;

static constexpr uint32_t TORNADO_FOOTER_MARK = 560;
static constexpr uint32_t TORNADO_FOOTER_SPACE = 109000;

enum TornadoModel {
  TORNADO_MODEL_MASTER22 = 0,
};

class TornadoClimate final : public climate_ir::ClimateIR {
 public:
  TornadoClimate()
      : climate_ir::ClimateIR(TORNADO_TEMP_MIN, TORNADO_TEMP_MAX, 1.0f,
                              false,  // supports dry
                              false,  // supports fan-only
                              {
                                  climate::CLIMATE_FAN_AUTO,
                                  climate::CLIMATE_FAN_LOW,
                                  climate::CLIMATE_FAN_MEDIUM,
                                  climate::CLIMATE_FAN_HIGH,
                              },
                              {
                                  climate::CLIMATE_SWING_OFF,
                                  climate::CLIMATE_SWING_HORIZONTAL,
                                  climate::CLIMATE_SWING_VERTICAL,
                                  climate::CLIMATE_SWING_BOTH,
                              }) {}

  void set_model(TornadoModel model) { this->model_ = model; }

 protected:
  void transmit_state() override;
  bool on_receive(remote_base::RemoteReceiveData data) override;
  climate::ClimateTraits traits() override;

  void build_state_(uint8_t code[TORNADO_STATE_FRAME_SIZE]);
  void build_frame_(uint8_t code[TORNADO_STATE_FRAME_SIZE], uint8_t mode_index, uint8_t fan_index, uint8_t swing_index,
                    uint8_t temp_index);
  bool parse_state_frame_(const uint8_t code[TORNADO_STATE_FRAME_SIZE]);

  uint8_t mode_index_();
  uint8_t fan_index_();
  uint8_t swing_index_();
  uint8_t temp_index_();

  TornadoModel model_{TORNADO_MODEL_MASTER22};
};

}  // namespace esphome::tornado
