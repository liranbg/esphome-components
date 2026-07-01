#include "tadiran.h"

#include "esphome/components/remote_base/remote_base.h"

/*
when sending ON, this version explicitly sets code[5] = 0x30. In the original source, send(true, ...)
relies on constructor state and does not reset code[5] from OFF back to ON;
that can bite in a persistent ESPHome object. The original OFF frame sets code[5] = 0xC0.
*/

namespace esphome::tadiran {

static const char *const TAG = "tadiran.climate";

climate::ClimateTraits TadiranClimate::traits() {
  auto traits = climate_ir::ClimateIR::traits();

  // IRTadiran maps modes as cool/heat/fan/dry.
  // Do not expose Home Assistant's HEAT_COOL/AUTO unless you later verify a real Tadiran auto mode.
  auto modes = traits.get_supported_modes();
  modes.erase(climate::CLIMATE_MODE_HEAT_COOL);
  traits.set_supported_modes(modes);

  return traits;
}

void TadiranClimate::transmit_state() {
  uint8_t code[TADIRAN_STATE_FRAME_SIZE] = {};
  this->build_state_(code);

  auto transmit = this->transmitter_->transmit();
  auto *data = transmit.get_data();
  data->set_carrier_frequency(TADIRAN_IR_FREQUENCY);

  for (uint8_t repeat = 0; repeat < 2; repeat++) {
    data->mark(TADIRAN_HEADER_MARK);
    data->space(TADIRAN_HEADER_SPACE);

    for (uint8_t byte : code) {
      for (uint8_t mask = 1; mask > 0; mask <<= 1) {
        const bool bit = byte & mask;
        data->mark(bit ? TADIRAN_ONE_MARK : TADIRAN_ZERO_MARK);
        data->space(bit ? TADIRAN_ONE_SPACE : TADIRAN_ZERO_SPACE);
      }
    }

    if (repeat == 0) {
      data->mark(TADIRAN_REPEAT_GAP_MARK);
      data->space(TADIRAN_REPEAT_GAP_SPACE);
    }
  }

  data->mark(TADIRAN_FOOTER_MARK);
  data->space(TADIRAN_FOOTER_SPACE);

  transmit.perform();
}

void TadiranClimate::build_state_(uint8_t code[TADIRAN_STATE_FRAME_SIZE]) {
  switch (this->model_) {
    case TADIRAN_MODEL_TAC490:
    default:
      break;
  }

  if (this->mode == climate::CLIMATE_MODE_OFF) {
    code[0] = TADIRAN_FRAME_PREFIX;
    code[1] = 0x21;
    code[2] = 0x30;
    code[3] = 0x00;
    code[4] = 0x00;
    code[5] = 0xC1;
    code[6] = 0x00;
    code[7] = 0x14;
    return;
  }

  code[0] = TADIRAN_FRAME_PREFIX;
  code[1] = (this->fan_speed_() << 4) | (this->operation_mode_() & 0x0F);
  code[2] = 2 * this->temperature_();
  code[3] = 0x00;
  code[4] = 0x00;
  code[5] = this->mode == climate::CLIMATE_MODE_HEAT && this->fan_speed_() == 3 ? 0x32 : 0x30;
  code[6] = 0x00;
  code[7] = 0x00;

  if (this->swing_mode == climate::CLIMATE_SWING_VERTICAL) {
    code[6] |= 0xC0;
  }

  this->update_checksum_(code);
}

void TadiranClimate::update_checksum_(uint8_t code[TADIRAN_STATE_FRAME_SIZE]) {
  int sum = 0;
  for (uint8_t i = 0; i < 7; i++) {
    sum += code[i];
  }

  const int temperature = code[2] / 2;
  const int fan = (code[1] & 0xF0) >> 4;
  const bool swing = (code[6] & 0xC0) != 0;

  const int factor = 0x0F * (3 + temperature / 8) + fan * 0x0F + (swing ? 0xB4 : 0);
  code[7] = static_cast<uint8_t>(sum - factor);
}

bool TadiranClimate::valid_checksum_(const uint8_t code[TADIRAN_STATE_FRAME_SIZE]) {
  uint8_t expected[TADIRAN_STATE_FRAME_SIZE];
  memcpy(expected, code, TADIRAN_STATE_FRAME_SIZE);
  this->update_checksum_(expected);
  return expected[7] == code[7];
}

bool TadiranClimate::parse_state_frame_(const uint8_t code[TADIRAN_STATE_FRAME_SIZE]) {
  if (code[0] != TADIRAN_FRAME_PREFIX) {
    return false;
  }

  if (code[1] == 0x21 && code[2] == 0x30 && code[3] == 0x00 && code[4] == 0x00 && code[5] == 0xC1 && code[6] == 0x00 &&
      code[7] == 0x14) {
    this->mode = climate::CLIMATE_MODE_OFF;
    this->publish_state();
    return true;
  }

  if (!this->valid_checksum_(code)) {
    return false;
  }

  switch (code[1] & 0x0F) {
    case TADIRAN_MODE_COOL:
      this->mode = climate::CLIMATE_MODE_COOL;
      break;
    case TADIRAN_MODE_HEAT:
      this->mode = climate::CLIMATE_MODE_HEAT;
      break;
    case TADIRAN_MODE_FAN:
      this->mode = climate::CLIMATE_MODE_FAN_ONLY;
      break;
    case TADIRAN_MODE_DRY:
      this->mode = climate::CLIMATE_MODE_DRY;
      break;
    default:
      return false;
  }

  this->target_temperature = clamp<float>(code[2] / 2.0f, TADIRAN_TEMP_MIN, TADIRAN_TEMP_MAX);

  switch ((code[1] & 0xF0) >> 4) {
    case 1:
      this->fan_mode = climate::CLIMATE_FAN_LOW;
      break;
    case 2:
      this->fan_mode = climate::CLIMATE_FAN_MEDIUM;
      break;
    case 3:
      this->fan_mode = climate::CLIMATE_FAN_HIGH;
      break;
    case 0:
    case 4:
      this->fan_mode = climate::CLIMATE_FAN_AUTO;
      break;
    default:
      return false;
  }

  this->swing_mode = (code[6] & 0xC0) != 0 ? climate::CLIMATE_SWING_VERTICAL : climate::CLIMATE_SWING_OFF;
  this->publish_state();
  return true;
}

bool TadiranClimate::on_receive(remote_base::RemoteReceiveData data) {
  uint8_t code[TADIRAN_STATE_FRAME_SIZE] = {};

  if (!data.expect_item(TADIRAN_HEADER_MARK, TADIRAN_HEADER_SPACE)) {
    return false;
  }

  for (uint8_t pos = 0; pos < TADIRAN_STATE_FRAME_SIZE; pos++) {
    uint8_t byte = 0;
    for (uint8_t bit = 0; bit < 8; bit++) {
      if (data.expect_item(TADIRAN_ONE_MARK, TADIRAN_ONE_SPACE)) {
        byte |= 1 << bit;
      } else if (!data.expect_item(TADIRAN_ZERO_MARK, TADIRAN_ZERO_SPACE)) {
        return false;
      }
    }
    code[pos] = byte;
  }

  return this->parse_state_frame_(code);
}

uint8_t TadiranClimate::operation_mode_() {
  switch (this->mode) {
    case climate::CLIMATE_MODE_COOL:
      return TADIRAN_MODE_COOL;
    case climate::CLIMATE_MODE_HEAT:
      return TADIRAN_MODE_HEAT;
    case climate::CLIMATE_MODE_FAN_ONLY:
      return TADIRAN_MODE_FAN;
    case climate::CLIMATE_MODE_DRY:
      return TADIRAN_MODE_DRY;
    case climate::CLIMATE_MODE_OFF:
    default:
      return TADIRAN_MODE_COOL;
  }
}

uint8_t TadiranClimate::fan_speed_() {
  switch (this->fan_mode.value_or(climate::CLIMATE_FAN_AUTO)) {
    case climate::CLIMATE_FAN_LOW:
      return 1;
    case climate::CLIMATE_FAN_MEDIUM:
      return 2;
    case climate::CLIMATE_FAN_HIGH:
      return 3;
    case climate::CLIMATE_FAN_AUTO:
    default:
      return 4;
  }
}

uint8_t TadiranClimate::temperature_() {
  return static_cast<uint8_t>(roundf(clamp<float>(this->target_temperature, TADIRAN_TEMP_MIN, TADIRAN_TEMP_MAX)));
}

}  // namespace esphome::tadiran
