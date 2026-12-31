#pragma once

#include <string>
#include "esphome/core/component.h"
#include "lvgl.h"

namespace esphome {
namespace desk_buddy_face {

// What a mood looks like. All sizes in pixels.
struct MoodSpec {
  const char *name;
  uint32_t color;   // eye/mouth colour (RGB hex)
  int16_t eye_w;    // iris width
  int16_t eye_h;    // iris height
  int16_t lid_top;  // how far the upper lid covers the iris
  int16_t lid_bot;  // how far the lower (round) lid pushes up -> "^^" happy eyes
  uint8_t brow;     // BROW_*
  uint8_t mouth;    // MOUTH_*
  uint8_t fx;       // FX_*
  uint16_t blink_min_ms;  // 0 = never blink
};

enum Brow : uint8_t { BROW_NONE = 0, BROW_ANGRY, BROW_WORRIED, BROW_RAISED };
enum Mouth : uint8_t { MOUTH_SMILE = 0, MOUTH_GRIN, MOUTH_FLAT, MOUTH_FROWN, MOUTH_O, MOUTH_SMALL };
enum Fx : uint8_t { FX_NONE = 0, FX_SHIVER, FX_SHAKE, FX_SWEAT, FX_BREATHE, FX_THINK, FX_TALK };

class DeskBuddyFace : public Component {
 public:
  void set_idle_animations(bool on) { this->idle_ = on; }
  float get_setup_priority() const override { return setup_priority::PROCESSOR; }
  void loop() override;
  void dump_config() override;

  /// Build the face as children of `parent` (an LVGL obj, e.g. a full-size container).
  void create(lv_obj_t *parent);
  /// Switch expression by name (see MOODS in the .cpp). Unknown names fall back to "entspannt".
  void set_mood(const std::string &name);
  /// Show a mood for `ms` milliseconds, then return to the previous one.
  void flash_mood(const std::string &name, uint32_t ms);
  /// Show an expression on top of the mood (voice assistant) until clear_overlay().
  /// Moods arriving meanwhile are remembered and shown afterwards.
  void set_overlay(const std::string &name);
  void clear_overlay();
  const std::string &get_mood() const { return this->mood_name_; }
  void blink();
  void look(int16_t dx);
  /// Fixed colour as hex ("37E0FF" or "#37E0FF"); "auto", "" or anything unparsable = colour per mood.
  void set_color(const std::string &hex);

 protected:
  void apply_(const MoodSpec &m, bool animate);
  void set_brow_(lv_obj_t *line, lv_point_precise_t *pts, bool left, uint8_t brow);
  void schedule_blink_();
  void schedule_look_();

  bool idle_{true};
  bool created_{false};
  lv_obj_t *root_{nullptr};
  lv_obj_t *eyes_{nullptr};  // container that moves when looking around
  lv_obj_t *eye_box_[2]{};
  lv_obj_t *iris_[2]{};
  lv_obj_t *lid_top_[2]{};
  lv_obj_t *lid_bot_[2]{};
  lv_obj_t *brow_[2]{};
  lv_point_precise_t brow_pts_[2][2]{};
  lv_obj_t *mouth_arc_{nullptr};
  lv_obj_t *mouth_bar_{nullptr};
  lv_obj_t *mouth_o_{nullptr};
  lv_obj_t *sweat_{nullptr};

  void apply_colors_();
  uint32_t color_() const;

  int32_t color_override_{-1};  // -1 = colour from the mood
  const MoodSpec *mood_{nullptr};
  std::string mood_name_{"entspannt"};
  bool overlay_{false};
  std::string restore_name_{};
  uint32_t restore_at_{0};
  uint32_t next_blink_{0};
  uint32_t next_look_{0};
  uint32_t next_fx_{0};
  bool fx_phase_{false};
  uint8_t shake_steps_{0};
};

}  // namespace desk_buddy_face
}  // namespace esphome
