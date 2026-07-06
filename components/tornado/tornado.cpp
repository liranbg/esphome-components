#include "tornado.h"

#include "esphome/components/remote_base/remote_base.h"

namespace esphome::tornado {

static const char *const TAG = "tornado.climate";

static constexpr uint8_t TORNADO_MODE_COOL = 0;
static constexpr uint8_t TORNADO_MODE_HEAT = 1;
static constexpr uint8_t TORNADO_MODE_COUNT = 2;

static constexpr uint8_t TORNADO_FAN_LOW_INDEX = 0;
static constexpr uint8_t TORNADO_FAN_MEDIUM_INDEX = 1;
static constexpr uint8_t TORNADO_FAN_HIGH_INDEX = 2;
static constexpr uint8_t TORNADO_FAN_AUTO_INDEX = 3;
static constexpr uint8_t TORNADO_FAN_COUNT = 4;

static constexpr uint8_t TORNADO_SWING_OFF_INDEX = 0;
static constexpr uint8_t TORNADO_SWING_HORIZONTAL_INDEX = 1;
static constexpr uint8_t TORNADO_SWING_VERTICAL_INDEX = 2;
static constexpr uint8_t TORNADO_SWING_BOTH_INDEX = 3;
static constexpr uint8_t TORNADO_SWING_COUNT = 4;

static constexpr uint8_t TORNADO_TEMP_CODES[TORNADO_TEMP_COUNT] = {
    0x02,  // 16C
    0x12,  // 17C
    0x0A,  // 18C
    0x1A,  // 19C
    0x06,  // 20C
    0x16,  // 21C
    0x0E,  // 22C
    0x1E,  // 23C
    0x01,  // 24C
    0x11,  // 25C
    0x09,  // 26C
    0x19,  // 27C
    0x05,  // 28C
    0x15,  // 29C
    0x0D,  // 30C
    0x1D,  // 31C
    0x03,  // 32C
};

static constexpr uint8_t TORNADO_FAN_CODES[TORNADO_FAN_COUNT] = {
    0x06,  // low
    0x02,  // medium / mid
    0x04,  // high
    0x05,  // auto
};

static constexpr uint8_t TORNADO_OFF_FRAME[TORNADO_STATE_FRAME_SIZE] = {
    0xC3, 0xE9, 0x07, 0x00, 0x05, 0x00, 0x04, 0x00, 0x00, 0x00, 0x00, 0xA0, 0xFF,
};

static constexpr uint8_t
    TORNADO_CHECKSUMS[TORNADO_MODE_COUNT][TORNADO_FAN_COUNT][TORNADO_SWING_COUNT][TORNADO_TEMP_COUNT] = {
        {
            // cool
            {
                // low
                {0xD1, 0x49, 0x59, 0x45, 0x55, 0x4D, 0x5D, 0x43, 0x53, 0x4B, 0x5B, 0x47, 0x57, 0x4F, 0x5F, 0x40, 0x50},
                {0xD5, 0x4D, 0x5D, 0x43, 0x53, 0x4B, 0x5B, 0x47, 0x57, 0x4F, 0x5F, 0x40, 0x50, 0x48, 0x58, 0x44, 0x54},
                {0x21, 0xD1, 0xC9, 0xD9, 0xC5, 0xD5, 0xCD, 0xDD, 0xC3, 0xD3, 0xCB, 0xDB, 0xC7, 0xD7, 0xCF, 0xDF, 0xC0},
                {0x25, 0xD5, 0xCD, 0xDD, 0xC3, 0xD3, 0xCB, 0xDB, 0xC7, 0xD7, 0xCF, 0xDF, 0xC0, 0xA1, 0xC8, 0xD8, 0xC4},
            },
            {
                // medium
                {0xD6, 0x4E, 0x5E, 0x41, 0x51, 0x49, 0x59, 0x45, 0x55, 0x4D, 0x5D, 0x43, 0x53, 0x4B, 0x5B, 0x47, 0x57},
                {0xD1, 0x49, 0x59, 0x45, 0x55, 0x4D, 0x5D, 0x43, 0x53, 0x4B, 0x5B, 0x47, 0x57, 0x4F, 0x5F, 0x40, 0x50},
                {0x26, 0xD6, 0xCE, 0xDE, 0xC1, 0xD1, 0xC9, 0xD9, 0xC5, 0xD5, 0xCD, 0xDD, 0xC3, 0xD3, 0xCB, 0xDB, 0xC7},
                {0x21, 0xD1, 0xC9, 0xD9, 0xC5, 0xD5, 0xCD, 0xDD, 0xC3, 0xD3, 0xCB, 0xDB, 0xC7, 0xD7, 0xCF, 0xDF, 0xC0},
            },
            {
                // high
                {0xD2, 0x4A, 0x5A, 0x46, 0x56, 0x4E, 0x5E, 0x41, 0x51, 0x49, 0x59, 0x45, 0x55, 0x4D, 0x5D, 0x43, 0x53},
                {0xD6, 0x4E, 0x5E, 0x41, 0x51, 0x49, 0x59, 0x45, 0x55, 0x4D, 0x5D, 0x43, 0x53, 0x4B, 0x5B, 0x47, 0x57},
                {0x22, 0xD2, 0xCA, 0xDA, 0xC6, 0xD6, 0xCE, 0xDE, 0xC1, 0xD1, 0xC9, 0xD9, 0xC5, 0xD5, 0xCD, 0xDD, 0xC3},
                {0x26, 0xD6, 0xCE, 0xDE, 0xC1, 0xD1, 0xC9, 0xD9, 0xC5, 0xD5, 0xCD, 0xDD, 0xC3, 0xD3, 0xCB, 0xDB, 0xC7},
            },
            {
                // auto
                {0xD3, 0x4B, 0x5B, 0x47, 0x57, 0x4F, 0x5F, 0x40, 0x50, 0x48, 0x58, 0x44, 0xA9, 0x4C, 0x5C, 0x42, 0x52},
                {0xD7, 0x4F, 0x5F, 0x40, 0x50, 0x48, 0x58, 0x44, 0x54, 0x4C, 0x5C, 0x21, 0x52, 0x4A, 0x5A, 0x46, 0x56},
                {0x23, 0xD3, 0xCB, 0xDB, 0xC7, 0xD7, 0xCF, 0xDF, 0xC0, 0xD0, 0xC8, 0xD8, 0xC4, 0xD4, 0xCC, 0xDC, 0xC2},
                {0x27, 0xD7, 0xCF, 0xDF, 0xC0, 0xD0, 0xC8, 0xD8, 0x89, 0xD4, 0xCC, 0xDC, 0xC2, 0xD2, 0xCA, 0xDA, 0xC6},
            },
        },
        {
            // heat
            {
                // low
                {0xDF, 0x40, 0x50, 0x48, 0x58, 0x44, 0x54, 0x4C, 0x5C, 0x42, 0x52, 0x4A, 0x5A, 0x46, 0x56, 0x4E, 0x5E},
                {0xD8, 0x44, 0x54, 0x4C, 0x5C, 0x42, 0x52, 0x4A, 0x5A, 0x46, 0x56, 0x4E, 0x5E, 0x41, 0x51, 0x49, 0x59},
                {0x2F, 0xDF, 0xC0, 0xD0, 0xC8, 0xD8, 0xC4, 0xD4, 0xCC, 0xDC, 0xC2, 0xD2, 0xCA, 0xDA, 0xC6, 0xD6, 0xCE},
                {0x28, 0xD8, 0xC4, 0xD4, 0xCC, 0xDC, 0xC2, 0xD2, 0xCA, 0xDA, 0xC6, 0xD6, 0xCE, 0xDE, 0xC1, 0xD1, 0xC9},
            },
            {
                // medium
                {0xDB, 0x47, 0x57, 0x4F, 0x5F, 0x40, 0x50, 0x48, 0x58, 0x44, 0x54, 0x4C, 0x5C, 0x42, 0x52, 0x4A, 0x5A},
                {0xDF, 0x40, 0x50, 0x48, 0x58, 0x44, 0x54, 0x4C, 0x5C, 0x42, 0x52, 0x4A, 0x5A, 0x46, 0x56, 0x4E, 0x5E},
                {0x2B, 0xDB, 0xC7, 0xD7, 0xCF, 0xDF, 0xC0, 0xD0, 0xC8, 0xD8, 0xC4, 0xD4, 0xCC, 0xDC, 0xC2, 0xD2, 0xCA},
                {0x2F, 0xDF, 0xC0, 0xD0, 0xC8, 0xD8, 0xC4, 0xD4, 0xCC, 0xDC, 0xC2, 0xD2, 0xCA, 0xDA, 0xC6, 0xD6, 0xCE},
            },
            {
                // high
                {0xDD, 0x43, 0x53, 0x4B, 0x5B, 0x47, 0x57, 0x4F, 0x5F, 0x40, 0x50, 0x48, 0x58, 0x44, 0x54, 0x4C, 0x5C},
                {0xDB, 0x47, 0x57, 0x4F, 0x5F, 0x40, 0x50, 0x48, 0x58, 0x44, 0x54, 0x4C, 0x5C, 0x42, 0x52, 0x4A, 0x5A},
                {0x2D, 0xDD, 0xC3, 0xD3, 0xCB, 0xDB, 0xC7, 0xD7, 0xCF, 0xDF, 0xC0, 0xD0, 0xC8, 0xD8, 0xC4, 0xD4, 0xCC},
                {0x2B, 0xDB, 0xC7, 0xD7, 0xCF, 0xDF, 0xC0, 0xD0, 0xC8, 0xD8, 0xC4, 0xD4, 0xCC, 0xDC, 0xC2, 0xD2, 0xCA},
            },
            {
                // auto
                {0xDC, 0x42, 0x52, 0x4A, 0x5A, 0x46, 0x56, 0x4E, 0x5E, 0x41, 0x51, 0x49, 0x59, 0x45, 0x55, 0x4D, 0x5D},
                {0xDA, 0x46, 0x56, 0x4E, 0x5E, 0x41, 0x51, 0x49, 0x59, 0x45, 0x55, 0x4D, 0x5D, 0x43, 0x53, 0x4B, 0x5B},
                {0x2C, 0xDC, 0xC2, 0xD2, 0xCA, 0xDA, 0xC6, 0xD6, 0xCE, 0xDE, 0xC1, 0xD1, 0xC9, 0xD9, 0xC5, 0xD5, 0xCD},
                {0x2A, 0x3A, 0x26, 0x36, 0x2E, 0x3E, 0x21, 0x31, 0x29, 0x39, 0x25, 0x35, 0x2D, 0x3D, 0x23, 0x33, 0xCB},
            },
        },
};

climate::ClimateTraits TornadoClimate::traits() {
  auto traits = climate_ir::ClimateIR::traits();
  traits.set_supported_modes({
      climate::CLIMATE_MODE_OFF,
      climate::CLIMATE_MODE_COOL,
      climate::CLIMATE_MODE_HEAT,
  });
  return traits;
}

void TornadoClimate::transmit_state() {
  uint8_t code[TORNADO_STATE_FRAME_SIZE] = {};
  this->build_state_(code);

  auto transmit = this->transmitter_->transmit();
  auto *data = transmit.get_data();
  data->set_carrier_frequency(TORNADO_IR_FREQUENCY);

  data->mark(TORNADO_HEADER_MARK);
  data->space(TORNADO_HEADER_SPACE);

  for (uint8_t byte : code) {
    for (uint8_t mask = 0x80; mask > 0; mask >>= 1) {
      data->mark(TORNADO_BIT_MARK);
      data->space(byte & mask ? TORNADO_ONE_SPACE : TORNADO_ZERO_SPACE);
    }
  }

  data->mark(TORNADO_FOOTER_MARK);
  data->space(TORNADO_FOOTER_SPACE);

  transmit.perform();
}

void TornadoClimate::build_state_(uint8_t code[TORNADO_STATE_FRAME_SIZE]) {
  switch (this->model_) {
    case TORNADO_MODEL_MASTER22:
    default:
      break;
  }

  if (this->mode == climate::CLIMATE_MODE_OFF) {
    memcpy(code, TORNADO_OFF_FRAME, TORNADO_STATE_FRAME_SIZE);
    return;
  }

  this->build_frame_(code, this->mode_index_(), this->fan_index_(), this->swing_index_(), this->temp_index_());
}

void TornadoClimate::build_frame_(uint8_t code[TORNADO_STATE_FRAME_SIZE], uint8_t mode_index, uint8_t fan_index,
                                  uint8_t swing_index, uint8_t temp_index) {
  const uint8_t temp_code = TORNADO_TEMP_CODES[temp_index];

  code[0] = 0xC3;
  code[1] = temp_code | (swing_index >= TORNADO_SWING_VERTICAL_INDEX ? 0x00 : 0xE0);
  code[2] = (swing_index == TORNADO_SWING_HORIZONTAL_INDEX || swing_index == TORNADO_SWING_BOTH_INDEX) ? 0x00 : 0x07;
  code[3] = 0x00;
  code[4] = TORNADO_FAN_CODES[fan_index];
  code[5] = 0x00;
  code[6] = mode_index == TORNADO_MODE_HEAT ? 0x01 : 0x04;
  code[7] = 0x00;
  code[8] = 0x00;
  code[9] = mode_index == TORNADO_MODE_HEAT ? 0x0C : 0x04;
  code[10] = 0x00;
  code[11] = temp_index == 0 ? 0x80 : 0x00;

  if (mode_index == TORNADO_MODE_HEAT && fan_index == TORNADO_FAN_AUTO_INDEX &&
      swing_index == TORNADO_SWING_BOTH_INDEX && temp_index < TORNADO_TEMP_COUNT - 1) {
    code[11] = 0x80;
  }

  if (mode_index == TORNADO_MODE_COOL && fan_index == TORNADO_FAN_LOW_INDEX &&
      swing_index == TORNADO_SWING_BOTH_INDEX && temp_index == 13) {
    code[9] = 0x08;
    code[11] = 0x01;
  } else if (mode_index == TORNADO_MODE_COOL && fan_index == TORNADO_FAN_AUTO_INDEX &&
             swing_index == TORNADO_SWING_OFF_INDEX && temp_index == 12) {
    code[6] = 0x08;
    code[9] = 0x08;
  } else if (mode_index == TORNADO_MODE_COOL && fan_index == TORNADO_FAN_AUTO_INDEX &&
             swing_index == TORNADO_SWING_HORIZONTAL_INDEX && temp_index == 11) {
    code[0] = 0xE1;
    code[1] = 0xFC;
    code[2] = 0x80;
    code[4] = 0x02;
    code[5] = 0x80;
    code[6] = 0x02;
    code[9] = 0x02;
  } else if (mode_index == TORNADO_MODE_COOL && fan_index == TORNADO_FAN_AUTO_INDEX &&
             swing_index == TORNADO_SWING_BOTH_INDEX && temp_index == 8) {
    code[0] = 0x86;
    code[1] = 0x02;
    code[4] = 0x0A;
    code[6] = 0x08;
    code[9] = 0x08;
    code[11] = 0x01;
  }

  code[12] = TORNADO_CHECKSUMS[mode_index][fan_index][swing_index][temp_index];
}

bool TornadoClimate::parse_state_frame_(const uint8_t code[TORNADO_STATE_FRAME_SIZE]) {
  if (memcmp(code, TORNADO_OFF_FRAME, TORNADO_STATE_FRAME_SIZE) == 0) {
    this->mode = climate::CLIMATE_MODE_OFF;
    this->publish_state();
    return true;
  }

  uint8_t expected[TORNADO_STATE_FRAME_SIZE] = {};
  for (uint8_t mode_index = 0; mode_index < TORNADO_MODE_COUNT; mode_index++) {
    for (uint8_t fan_index = 0; fan_index < TORNADO_FAN_COUNT; fan_index++) {
      for (uint8_t swing_index = 0; swing_index < TORNADO_SWING_COUNT; swing_index++) {
        for (uint8_t temp_index = 0; temp_index < TORNADO_TEMP_COUNT; temp_index++) {
          this->build_frame_(expected, mode_index, fan_index, swing_index, temp_index);
          if (memcmp(code, expected, TORNADO_STATE_FRAME_SIZE) != 0) {
            continue;
          }

          this->mode = mode_index == TORNADO_MODE_HEAT ? climate::CLIMATE_MODE_HEAT : climate::CLIMATE_MODE_COOL;
          this->target_temperature = TORNADO_TEMP_MIN + temp_index;

          switch (fan_index) {
            case TORNADO_FAN_LOW_INDEX:
              this->fan_mode = climate::CLIMATE_FAN_LOW;
              break;
            case TORNADO_FAN_MEDIUM_INDEX:
              this->fan_mode = climate::CLIMATE_FAN_MEDIUM;
              break;
            case TORNADO_FAN_HIGH_INDEX:
              this->fan_mode = climate::CLIMATE_FAN_HIGH;
              break;
            case TORNADO_FAN_AUTO_INDEX:
            default:
              this->fan_mode = climate::CLIMATE_FAN_AUTO;
              break;
          }

          switch (swing_index) {
            case TORNADO_SWING_HORIZONTAL_INDEX:
              this->swing_mode = climate::CLIMATE_SWING_HORIZONTAL;
              break;
            case TORNADO_SWING_VERTICAL_INDEX:
              this->swing_mode = climate::CLIMATE_SWING_VERTICAL;
              break;
            case TORNADO_SWING_BOTH_INDEX:
              this->swing_mode = climate::CLIMATE_SWING_BOTH;
              break;
            case TORNADO_SWING_OFF_INDEX:
            default:
              this->swing_mode = climate::CLIMATE_SWING_OFF;
              break;
          }

          this->publish_state();
          return true;
        }
      }
    }
  }

  return false;
}

bool TornadoClimate::on_receive(remote_base::RemoteReceiveData data) {
  uint8_t code[TORNADO_STATE_FRAME_SIZE] = {};

  if (!data.expect_item(TORNADO_HEADER_MARK, TORNADO_HEADER_SPACE)) {
    return false;
  }

  for (uint8_t pos = 0; pos < TORNADO_STATE_FRAME_SIZE; pos++) {
    uint8_t byte = 0;
    for (uint8_t bit = 0; bit < 8; bit++) {
      if (!data.expect_mark(TORNADO_BIT_MARK)) {
        return false;
      }
      if (data.expect_space(TORNADO_ONE_SPACE)) {
        byte |= 0x80 >> bit;
      } else if (!data.expect_space(TORNADO_ZERO_SPACE)) {
        return false;
      }
    }
    code[pos] = byte;
  }

  return this->parse_state_frame_(code);
}

uint8_t TornadoClimate::mode_index_() {
  return this->mode == climate::CLIMATE_MODE_HEAT ? TORNADO_MODE_HEAT : TORNADO_MODE_COOL;
}

uint8_t TornadoClimate::fan_index_() {
  switch (this->fan_mode.value_or(climate::CLIMATE_FAN_AUTO)) {
    case climate::CLIMATE_FAN_LOW:
      return TORNADO_FAN_LOW_INDEX;
    case climate::CLIMATE_FAN_MEDIUM:
      return TORNADO_FAN_MEDIUM_INDEX;
    case climate::CLIMATE_FAN_HIGH:
      return TORNADO_FAN_HIGH_INDEX;
    case climate::CLIMATE_FAN_AUTO:
    default:
      return TORNADO_FAN_AUTO_INDEX;
  }
}

uint8_t TornadoClimate::swing_index_() {
  switch (this->swing_mode) {
    case climate::CLIMATE_SWING_HORIZONTAL:
      return TORNADO_SWING_HORIZONTAL_INDEX;
    case climate::CLIMATE_SWING_VERTICAL:
      return TORNADO_SWING_VERTICAL_INDEX;
    case climate::CLIMATE_SWING_BOTH:
      return TORNADO_SWING_BOTH_INDEX;
    case climate::CLIMATE_SWING_OFF:
    default:
      return TORNADO_SWING_OFF_INDEX;
  }
}

uint8_t TornadoClimate::temp_index_() {
  return static_cast<uint8_t>(roundf(clamp<float>(this->target_temperature, TORNADO_TEMP_MIN, TORNADO_TEMP_MAX))) -
         TORNADO_TEMP_MIN;
}

}  // namespace esphome::tornado
