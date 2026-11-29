#include "st77922_touch.h"
#include "esphome/core/log.h"

namespace esphome {
namespace st77922_touch {

static const char *const TAG = "st77922.touchscreen";

// Register map (16-bit addresses), see Freenove ST77922_Touch.h
static const uint16_t REG_FW_VER = 0x0000;
static const uint16_t REG_STATUS = 0x0001;
static const uint16_t REG_MAX_X = 0x0005;
static const uint16_t REG_MAX_TOUCHES = 0x0009;
static const uint16_t REG_TOUCH_INFO = 0x0010;
static const uint16_t REG_TOUCH_POINT0 = 0x0014;
static const uint8_t POINT_SIZE = 7;
static const uint8_t MAX_POINTS = 10;

bool ST77922Touchscreen::read_reg_(uint16_t reg, uint8_t *data, size_t len) {
  return this->read_register16(reg, data, len) == i2c::ERROR_OK;
}

void ST77922Touchscreen::setup() {
  if (this->reset_pin_ != nullptr) {
    this->reset_pin_->setup();
    this->reset_pin_->digital_write(false);
    // Freenove holds reset 100 ms low and waits 100 ms afterwards.
    this->set_timeout(100, [this]() {
      this->reset_pin_->digital_write(true);
      this->set_timeout(100, [this]() { this->continue_setup_(); });
    });
  } else {
    this->continue_setup_();
  }
}

void ST77922Touchscreen::continue_setup_() {
  uint8_t status = 0xFF;
  // Controller reports a non-zero low nibble while its firmware is still booting.
  if (!this->read_reg_(REG_STATUS, &status, 1) || (status & 0x0F) != 0) {
    if (++this->ready_tries_ < 20) {
      this->set_timeout(50, [this]() { this->continue_setup_(); });
      return;
    }
    ESP_LOGE(TAG, "Touch controller not ready (status 0x%02X)", status);
    this->mark_failed();
    return;
  }

  uint8_t max_points = 1;
  if (this->read_reg_(REG_MAX_TOUCHES, &max_points, 1) && max_points >= 1 && max_points <= MAX_POINTS) {
    this->max_points_ = max_points;
  }

  if (this->interrupt_pin_ != nullptr) {
    this->interrupt_pin_->setup();
    this->attach_interrupt_(this->interrupt_pin_, gpio::INTERRUPT_FALLING_EDGE);
  }

  if (this->x_raw_max_ == this->x_raw_min_) {
    uint8_t buf[4];
    if (this->read_reg_(REG_MAX_X, buf, 4)) {
      // MAX_X (0x0005) and MAX_Y (0x0007) are big-endian 16 bit, 0 means unknown
      uint16_t mx = (buf[0] << 8) | buf[1];
      uint16_t my = (buf[2] << 8) | buf[3];
      if (mx > 0 && my > 0 && mx <= 1024 && my <= 1024) {
        this->x_raw_max_ = mx;
        this->y_raw_max_ = my;
      }
    }
  }
  if (this->x_raw_max_ == this->x_raw_min_) {
    this->x_raw_max_ = this->display_->get_native_width();
    this->y_raw_max_ = this->display_->get_native_height();
  }
  ESP_LOGD(TAG, "Touch ready, %u points, raw range %d x %d", this->max_points_, this->x_raw_max_,
           this->y_raw_max_);
}

void ST77922Touchscreen::update_touches() {
  uint8_t info = 0;
  if (!this->read_reg_(REG_TOUCH_INFO, &info, 1)) {
    this->status_set_warning();
    return;
  }
  this->status_clear_warning();
  if ((info & 0x08) == 0)  // no new data
    return;

  uint8_t data[POINT_SIZE * MAX_POINTS];
  size_t len = POINT_SIZE * this->max_points_;
  if (!this->read_reg_(REG_TOUCH_POINT0, data, len))
    return;

  for (uint8_t i = 0; i < this->max_points_; i++) {
    const uint8_t *p = &data[i * POINT_SIZE];
    if ((p[0] & 0x80) == 0)  // point not active
      continue;
    int16_t x = ((p[0] & 0x3F) << 8) | p[1];
    int16_t y = ((p[2] & 0x3F) << 8) | p[3];
    this->add_raw_touch_position_(i, x, y);
  }
}

void ST77922Touchscreen::dump_config() {
  ESP_LOGCONFIG(TAG, "ST77922 Touchscreen:");
  LOG_I2C_DEVICE(this);
  LOG_PIN("  Interrupt Pin: ", this->interrupt_pin_);
  LOG_PIN("  Reset Pin: ", this->reset_pin_);
  ESP_LOGCONFIG(TAG, "  Max touch points: %u", this->max_points_);
}

}  // namespace st77922_touch
}  // namespace esphome
