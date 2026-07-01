#pragma once

#include "esphome/components/climate_ir/climate_ir.h"

namespace esphome::tadiran {

static constexpr uint8_t TADIRAN_TEMP_MIN = 16;
static constexpr uint8_t TADIRAN_TEMP_MAX = 30;

static constexpr uint8_t TADIRAN_STATE_FRAME_SIZE = 8;
static constexpr uint8_t TADIRAN_FRAME_PREFIX = 0x01;

static constexpr uint32_t TADIRAN_IR_FREQUENCY = 38000;
static constexpr uint32_t TADIRAN_HEADER_MARK = 8000;
static constexpr uint32_t TADIRAN_HEADER_SPACE = 4000;

static constexpr uint32_t TADIRAN_ONE_MARK = 1618;
static constexpr uint32_t TADIRAN_ONE_SPACE = 545;
static constexpr uint32_t TADIRAN_ZERO_MARK = 545;
static constexpr uint32_t TADIRAN_ZERO_SPACE = 1618;

static constexpr uint32_t TADIRAN_REPEAT_GAP_MARK = 1618;
static constexpr uint32_t TADIRAN_REPEAT_GAP_SPACE = 31000;
static constexpr uint32_t TADIRAN_FOOTER_MARK = 1618;
static constexpr uint32_t TADIRAN_FOOTER_SPACE = 1618;

static constexpr uint8_t TADIRAN_MODE_COOL = 1;
static constexpr uint8_t TADIRAN_MODE_HEAT = 2;
static constexpr uint8_t TADIRAN_MODE_FAN = 3;
static constexpr uint8_t TADIRAN_MODE_DRY = 4;

enum TadiranModel {
  TADIRAN_MODEL_TAC490 = 0,
};

class TadiranClimate final : public climate_ir::ClimateIR {
 public:
  TadiranClimate()
      : climate_ir::ClimateIR(TADIRAN_TEMP_MIN, TADIRAN_TEMP_MAX, 1.0f,
                              true,  // supports dry
                              true,  // supports fan-only
                              {
                                  climate::CLIMATE_FAN_AUTO,
                                  climate::CLIMATE_FAN_LOW,
                                  climate::CLIMATE_FAN_MEDIUM,
                                  climate::CLIMATE_FAN_HIGH,
                              },
                              {
                                  climate::CLIMATE_SWING_OFF,
                                  climate::CLIMATE_SWING_VERTICAL,
                              }) {}

  void set_model(TadiranModel model) { this->model_ = model; }

 protected:
  void transmit_state() override;
  bool on_receive(remote_base::RemoteReceiveData data) override;
  climate::ClimateTraits traits() override;

  void build_state_(uint8_t code[TADIRAN_STATE_FRAME_SIZE]);
  void update_checksum_(uint8_t code[TADIRAN_STATE_FRAME_SIZE]);
  bool valid_checksum_(const uint8_t code[TADIRAN_STATE_FRAME_SIZE]);
  bool parse_state_frame_(const uint8_t code[TADIRAN_STATE_FRAME_SIZE]);

  uint8_t operation_mode_();
  uint8_t fan_speed_();
  uint8_t temperature_();

  TadiranModel model_{TADIRAN_MODEL_TAC490};
};

}  // namespace esphome::tadiran
