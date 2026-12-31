#include "desk_buddy_face.h"
#include <cstdlib>
#include "esphome/core/hal.h"
#include "esphome/core/helpers.h"
#include "esphome/core/log.h"

namespace esphome {
namespace desk_buddy_face {

static const char *const TAG = "desk_buddy_face";

// Geometry, relative to the centre of the face container. EYE_DX and BOX_W follow the
// container width in create(): 90/124 at 480 px (landscape), 74/112 at 320 px (portrait).
static int16_t EYE_DX = 90;             // horizontal distance eye centre <-> face centre
static const int16_t EYE_Y = -25;       // vertical offset of the eyes
static int16_t BOX_W = 124;             // eye clip box
static const int16_t BOX_H = 140;
static const int16_t LID_BOT_W = 190;   // round lower lid (makes "^^" happy eyes)
static const int16_t LID_BOT_H = 130;
static const int16_t MOUTH_Y = 82;      // mouth line, below the face centre
static const int16_t ARC_D = 110;       // diameter of the smile/frown arc
static const uint32_t BG = 0x000000;
static const uint32_t TRANSITION_MS = 260;

// clang-format off
static const MoodSpec MOODS[] = {
  // name          colour    w    h    top  bot  brow          mouth        fx           blink
  {"entspannt",    0x37E0FF, 80, 100,   0,   0, BROW_NONE,    MOUTH_SMILE, FX_NONE,     2500},
  {"froehlich",    0x37E0FF, 86, 104,   0,  46, BROW_NONE,    MOUTH_GRIN,  FX_NONE,     3000},
  {"muede",        0x2A9FBF, 82,  96,  48,   0, BROW_NONE,    MOUTH_FLAT,  FX_NONE,     1800},
  {"schlaeft",     0x1E6E85, 84,   8,   0,   0, BROW_NONE,    MOUTH_SMALL, FX_BREATHE,     0},
  {"genervt",      0xFFA028, 80,  96,  30,   0, BROW_ANGRY,   MOUTH_FLAT,  FX_NONE,     3500},
  {"lueften",      0xFF4646, 76,  92,  22,   0, BROW_ANGRY,   MOUTH_FROWN, FX_SHAKE,    3000},
  {"frierend",     0x8CC4FF, 70,  86,  10,   0, BROW_WORRIED, MOUTH_FROWN, FX_SHIVER,   2000},
  {"schwitzen",    0xFFD24A, 80,  92,  26,   0, BROW_WORRIED, MOUTH_FLAT,  FX_SWEAT,    2500},
  {"ueberrascht",  0x37E0FF, 96, 124,   0,   0, BROW_RAISED,  MOUTH_O,     FX_NONE,        0},
  // shown by the voice assistant (esphome/desk-buddy-audio.yaml)
  {"zuhoeren",     0x4CFF6A, 90, 112,   0,   0, BROW_RAISED,  MOUTH_SMALL, FX_NONE,     4000},
  {"denken",       0xB07CFF, 80,  96,  30,   0, BROW_WORRIED, MOUTH_FLAT,  FX_THINK,    2500},
  {"sprechen",     0x37E0FF, 82, 100,   0,   0, BROW_NONE,    MOUTH_O,     FX_TALK,     2500},
};
// clang-format on
static const size_t MOOD_COUNT = sizeof(MOODS) / sizeof(MOODS[0]);

static const MoodSpec *find_mood(const std::string &name) {
  for (size_t i = 0; i < MOOD_COUNT; i++) {
    if (name == MOODS[i].name)
      return &MOODS[i];
  }
  return nullptr;
}

// ---- small LVGL helpers -------------------------------------------------

static lv_obj_t *plain_obj(lv_obj_t *parent) {
  lv_obj_t *o = lv_obj_create(parent);
  lv_obj_remove_style_all(o);
  lv_obj_remove_flag(o, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_add_flag(o, LV_OBJ_FLAG_EVENT_BUBBLE);
  return o;
}

static void fill(lv_obj_t *o, uint32_t rgb) {
  lv_obj_set_style_bg_color(o, lv_color_hex(rgb), 0);
  lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
}

static void exec_height(void *o, int32_t v) { lv_obj_set_height((lv_obj_t *) o, v); }
static void exec_width(void *o, int32_t v) { lv_obj_set_width((lv_obj_t *) o, v); }
static void exec_y(void *o, int32_t v) { lv_obj_set_y((lv_obj_t *) o, v); }
static void exec_tx(void *o, int32_t v) { lv_obj_set_style_translate_x((lv_obj_t *) o, v, 0); }
static void exec_ty(void *o, int32_t v) { lv_obj_set_style_translate_y((lv_obj_t *) o, v, 0); }

static void animate(lv_obj_t *o, lv_anim_exec_xcb_t cb, int32_t from, int32_t to, uint32_t ms,
                    uint32_t reverse_ms = 0, uint32_t reverse_delay = 0, bool forever = false) {
  lv_anim_t a;
  lv_anim_init(&a);
  lv_anim_set_var(&a, o);
  lv_anim_set_exec_cb(&a, cb);
  lv_anim_set_values(&a, from, to);
  lv_anim_set_duration(&a, ms);
  lv_anim_set_path_cb(&a, lv_anim_path_ease_in_out);
  if (reverse_ms > 0) {
    lv_anim_set_reverse_duration(&a, reverse_ms);
    lv_anim_set_reverse_delay(&a, reverse_delay);
  }
  if (forever)
    lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
  lv_anim_start(&a);
}

// ---- building the face ----------------------------------------------------

void DeskBuddyFace::create(lv_obj_t *parent) {
  if (this->created_)
    return;
  this->root_ = parent;
  lv_obj_update_layout(parent);
  int32_t width = lv_obj_get_width(parent);
  if (width > 0 && width < 440) {
    EYE_DX = (int16_t) (width * 23 / 100);  // 320 px -> 73
    BOX_W = (int16_t) (width * 35 / 100);   // 320 px -> 112
  }
  lv_obj_set_style_bg_color(parent, lv_color_hex(BG), 0);
  lv_obj_set_style_bg_opa(parent, LV_OPA_COVER, 0);
  lv_obj_remove_flag(parent, LV_OBJ_FLAG_SCROLLABLE);

  this->eyes_ = plain_obj(parent);
  lv_obj_set_size(this->eyes_, lv_pct(100), lv_pct(100));
  lv_obj_center(this->eyes_);

  for (int i = 0; i < 2; i++) {
    int16_t x = (i == 0) ? -EYE_DX : EYE_DX;
    lv_obj_t *box = plain_obj(this->eyes_);
    lv_obj_set_size(box, BOX_W, BOX_H);
    lv_obj_align(box, LV_ALIGN_CENTER, x, EYE_Y);
    this->eye_box_[i] = box;

    lv_obj_t *iris = plain_obj(box);
    lv_obj_set_size(iris, 80, 100);
    lv_obj_set_style_radius(iris, 30, 0);
    lv_obj_align(iris, LV_ALIGN_CENTER, 0, 0);
    this->iris_[i] = iris;

    lv_obj_t *top = plain_obj(box);
    lv_obj_set_size(top, BOX_W, 20);
    fill(top, BG);
    lv_obj_align(top, LV_ALIGN_TOP_MID, 0, 0);
    this->lid_top_[i] = top;

    lv_obj_t *bot = plain_obj(box);
    lv_obj_set_size(bot, LID_BOT_W, LID_BOT_H);
    lv_obj_set_style_radius(bot, LV_RADIUS_CIRCLE, 0);
    fill(bot, BG);
    lv_obj_align(bot, LV_ALIGN_CENTER, 0, 50 + LID_BOT_H / 2);
    this->lid_bot_[i] = bot;

    lv_obj_t *brow = lv_line_create(this->eyes_);
    lv_obj_remove_flag(brow, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_flag(brow, LV_OBJ_FLAG_EVENT_BUBBLE);
    lv_obj_set_style_line_width(brow, 10, 0);
    lv_obj_set_style_line_rounded(brow, true, 0);
    lv_obj_add_flag(brow, LV_OBJ_FLAG_HIDDEN);
    this->brow_[i] = brow;
  }

  // sweat drop next to the right eye
  this->sweat_ = plain_obj(this->eyes_);
  lv_obj_set_size(this->sweat_, 16, 22);
  lv_obj_set_style_radius(this->sweat_, LV_RADIUS_CIRCLE, 0);
  fill(this->sweat_, 0x6EC8FF);
  lv_obj_align(this->sweat_, LV_ALIGN_CENTER, EYE_DX + BOX_W / 2 + 6, EYE_Y - 50);
  lv_obj_add_flag(this->sweat_, LV_OBJ_FLAG_HIDDEN);

  // mouth variants
  this->mouth_arc_ = lv_arc_create(parent);
  lv_obj_remove_style(this->mouth_arc_, nullptr, LV_PART_KNOB);
  lv_obj_remove_flag(this->mouth_arc_, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_flag(this->mouth_arc_, LV_OBJ_FLAG_EVENT_BUBBLE);
  lv_obj_set_size(this->mouth_arc_, ARC_D, ARC_D);
  lv_arc_set_value(this->mouth_arc_, 0);
  lv_obj_set_style_arc_opa(this->mouth_arc_, LV_OPA_TRANSP, LV_PART_INDICATOR);
  lv_obj_set_style_arc_width(this->mouth_arc_, 10, LV_PART_MAIN);
  lv_obj_set_style_arc_rounded(this->mouth_arc_, true, LV_PART_MAIN);
  lv_obj_set_style_bg_opa(this->mouth_arc_, LV_OPA_TRANSP, LV_PART_MAIN);

  this->mouth_bar_ = plain_obj(parent);
  lv_obj_set_size(this->mouth_bar_, 70, 10);
  lv_obj_set_style_radius(this->mouth_bar_, LV_RADIUS_CIRCLE, 0);
  lv_obj_align(this->mouth_bar_, LV_ALIGN_CENTER, 0, MOUTH_Y);

  this->mouth_o_ = plain_obj(parent);
  lv_obj_set_size(this->mouth_o_, 36, 40);
  lv_obj_set_style_radius(this->mouth_o_, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_style_border_width(this->mouth_o_, 8, 0);
  lv_obj_set_style_border_opa(this->mouth_o_, LV_OPA_COVER, 0);
  lv_obj_align(this->mouth_o_, LV_ALIGN_CENTER, 0, MOUTH_Y - 8);

  this->created_ = true;
  const MoodSpec *m = find_mood(this->mood_name_);
  this->apply_(m != nullptr ? *m : MOODS[0], false);
  this->schedule_blink_();
  this->schedule_look_();
  ESP_LOGD(TAG, "Face created");
}

void DeskBuddyFace::set_brow_(lv_obj_t *line, lv_point_precise_t *pts, bool left, uint8_t brow) {
  if (brow == BROW_NONE) {
    lv_obj_add_flag(line, LV_OBJ_FLAG_HIDDEN);
    return;
  }
  int32_t inner_low = 0, outer_low = 0, y = EYE_Y - BOX_H / 2 - 8;
  switch (brow) {
    case BROW_ANGRY:  // inner end pulled down
      inner_low = 24;
      break;
    case BROW_WORRIED:  // inner end pulled up
      outer_low = 22;
      break;
    case BROW_RAISED:
      y -= 14;
      break;
    default:
      break;
  }
  // points run left -> right; for the left eye the inner end is the right one
  pts[0].x = 0;
  pts[0].y = left ? outer_low : inner_low;
  pts[1].x = 72;
  pts[1].y = left ? inner_low : outer_low;
  lv_line_set_points(line, pts, 2);
  lv_obj_align(line, LV_ALIGN_CENTER, left ? -EYE_DX + 6 : EYE_DX - 6, y);
  lv_obj_remove_flag(line, LV_OBJ_FLAG_HIDDEN);
}

uint32_t DeskBuddyFace::color_() const {
  if (this->color_override_ >= 0)
    return (uint32_t) this->color_override_;
  return this->mood_ != nullptr ? this->mood_->color : MOODS[0].color;
}

void DeskBuddyFace::apply_colors_() {
  uint32_t rgb = this->color_();
  lv_color_t c = lv_color_hex(rgb);
  for (int i = 0; i < 2; i++) {
    fill(this->iris_[i], rgb);
    lv_obj_set_style_line_color(this->brow_[i], c, 0);
  }
  lv_obj_set_style_arc_color(this->mouth_arc_, c, LV_PART_MAIN);
  fill(this->mouth_bar_, rgb);
  lv_obj_set_style_border_color(this->mouth_o_, c, 0);
}

void DeskBuddyFace::set_color(const std::string &hex) {
  int32_t value = -1;
  std::string h = hex;
  if (!h.empty() && h[0] == '#')
    h = h.substr(1);
  if (h.size() == 6) {
    char *end = nullptr;
    unsigned long v = strtoul(h.c_str(), &end, 16);
    if (end != nullptr && *end == '\0')
      value = (int32_t) (v & 0xFFFFFF);
  }
  if (value == this->color_override_)
    return;
  this->color_override_ = value;
  ESP_LOGD(TAG, "Colour -> %s", value < 0 ? "per mood" : h.c_str());
  if (this->created_ && this->mood_ != nullptr)
    this->apply_colors_();
}

void DeskBuddyFace::apply_(const MoodSpec &m, bool animate_it) {
  const MoodSpec *old = this->mood_;
  this->mood_ = &m;
  uint32_t ms = animate_it ? TRANSITION_MS : 0;

  for (int i = 0; i < 2; i++) {
    lv_anim_delete(this->iris_[i], nullptr);
    int32_t top_h = (BOX_H - m.eye_h) / 2 + m.lid_top;
    int32_t bot_y = m.eye_h / 2 - m.lid_bot + LID_BOT_H / 2;
    if (ms > 0 && old != nullptr) {
      animate(this->iris_[i], exec_height, lv_obj_get_height(this->iris_[i]), m.eye_h, ms);
      animate(this->iris_[i], exec_width, lv_obj_get_width(this->iris_[i]), m.eye_w, ms);
      animate(this->lid_top_[i], exec_height, lv_obj_get_height(this->lid_top_[i]), top_h, ms);
      animate(this->lid_bot_[i], exec_y, lv_obj_get_y_aligned(this->lid_bot_[i]), bot_y, ms);
    } else {
      lv_obj_set_size(this->iris_[i], m.eye_w, m.eye_h);
      lv_obj_set_height(this->lid_top_[i], top_h);
      lv_obj_set_y(this->lid_bot_[i], bot_y);
    }
    this->set_brow_(this->brow_[i], this->brow_pts_[i], i == 0, m.brow);
  }

  // mouth
  lv_obj_add_flag(this->mouth_arc_, LV_OBJ_FLAG_HIDDEN);
  lv_obj_add_flag(this->mouth_bar_, LV_OBJ_FLAG_HIDDEN);
  lv_obj_add_flag(this->mouth_o_, LV_OBJ_FLAG_HIDDEN);
  this->apply_colors_();
  switch (m.mouth) {
    case MOUTH_SMILE:
      lv_arc_set_bg_angles(this->mouth_arc_, 45, 135);
      lv_obj_set_style_arc_width(this->mouth_arc_, 9, LV_PART_MAIN);
      lv_obj_align(this->mouth_arc_, LV_ALIGN_CENTER, 0, MOUTH_Y - ARC_D / 2);
      lv_obj_remove_flag(this->mouth_arc_, LV_OBJ_FLAG_HIDDEN);
      break;
    case MOUTH_GRIN:
      lv_arc_set_bg_angles(this->mouth_arc_, 20, 160);
      lv_obj_set_style_arc_width(this->mouth_arc_, 12, LV_PART_MAIN);
      lv_obj_align(this->mouth_arc_, LV_ALIGN_CENTER, 0, MOUTH_Y - ARC_D / 2);
      lv_obj_remove_flag(this->mouth_arc_, LV_OBJ_FLAG_HIDDEN);
      break;
    case MOUTH_FROWN:
      lv_arc_set_bg_angles(this->mouth_arc_, 230, 310);
      lv_obj_set_style_arc_width(this->mouth_arc_, 9, LV_PART_MAIN);
      lv_obj_align(this->mouth_arc_, LV_ALIGN_CENTER, 0, MOUTH_Y + ARC_D / 2 - 8);
      lv_obj_remove_flag(this->mouth_arc_, LV_OBJ_FLAG_HIDDEN);
      break;
    case MOUTH_O:
      lv_obj_remove_flag(this->mouth_o_, LV_OBJ_FLAG_HIDDEN);
      break;
    case MOUTH_SMALL:
      lv_obj_set_width(this->mouth_bar_, 30);
      lv_obj_remove_flag(this->mouth_bar_, LV_OBJ_FLAG_HIDDEN);
      break;
    case MOUTH_FLAT:
    default:
      lv_obj_set_width(this->mouth_bar_, 70);
      lv_obj_remove_flag(this->mouth_bar_, LV_OBJ_FLAG_HIDDEN);
      break;
  }

  // effects: stop whatever ran before
  lv_anim_delete(this->eyes_, nullptr);
  lv_anim_delete(this->sweat_, nullptr);
  lv_anim_delete(this->mouth_o_, nullptr);
  lv_obj_set_size(this->mouth_o_, 36, 40);
  lv_obj_set_style_translate_x(this->eyes_, 0, 0);
  lv_obj_set_style_translate_y(this->eyes_, 0, 0);
  lv_obj_add_flag(this->sweat_, LV_OBJ_FLAG_HIDDEN);
  this->shake_steps_ = 0;
  this->next_fx_ = millis() + 500;
  switch (m.fx) {
    case FX_BREATHE:
      animate(this->eyes_, exec_ty, 0, 6, 2200, 2200, 0, true);
      break;
    case FX_SWEAT:
      lv_obj_set_style_translate_y(this->sweat_, 0, 0);
      lv_obj_remove_flag(this->sweat_, LV_OBJ_FLAG_HIDDEN);
      animate(this->sweat_, exec_ty, 0, 30, 1600, 0, 0, true);
      break;
    case FX_THINK:  // eyes wander slowly from side to side
      animate(this->eyes_, exec_tx, -16, 16, 900, 900, 0, true);
      break;
    case FX_TALK:  // mouth opens and closes
      animate(this->mouth_o_, exec_height, 18, 44, 170, 170, 0, true);
      break;
    default:
      break;
  }
  this->schedule_blink_();
}

void DeskBuddyFace::set_mood(const std::string &name) {
  const MoodSpec *m = find_mood(name);
  if (m == nullptr) {
    ESP_LOGW(TAG, "Unknown mood '%s', using 'entspannt'", name.c_str());
    m = &MOODS[0];
  }
  this->restore_at_ = 0;  // an explicit mood wins over a pending flash
  this->mood_name_ = m->name;
  if (!this->created_ || this->overlay_)
    return;
  if (this->mood_ == m)
    return;
  ESP_LOGD(TAG, "Mood -> %s", m->name);
  this->apply_(*m, true);
}

void DeskBuddyFace::flash_mood(const std::string &name, uint32_t ms) {
  const MoodSpec *m = find_mood(name);
  if (m == nullptr || !this->created_ || this->overlay_)
    return;
  if (this->restore_at_ == 0)
    this->restore_name_ = this->mood_name_;
  this->apply_(*m, true);
  this->restore_at_ = millis() + ms;
}

void DeskBuddyFace::set_overlay(const std::string &name) {
  const MoodSpec *m = find_mood(name);
  if (m == nullptr || !this->created_)
    return;
  this->restore_at_ = 0;
  this->overlay_ = true;
  if (this->mood_ != m)
    this->apply_(*m, true);
}

void DeskBuddyFace::clear_overlay() {
  if (!this->overlay_)
    return;
  this->overlay_ = false;
  const MoodSpec *m = find_mood(this->mood_name_);
  this->apply_(m != nullptr ? *m : MOODS[0], true);
}

void DeskBuddyFace::blink() {
  if (!this->created_ || this->mood_ == nullptr || this->mood_->eye_h < 20)
    return;
  for (int i = 0; i < 2; i++) {
    int32_t h = this->mood_->eye_h;
    animate(this->iris_[i], exec_height, h, 6, 70, 110);
  }
}

void DeskBuddyFace::look(int16_t dx) {
  if (!this->created_ || this->mood_ == nullptr || this->mood_->fx != FX_NONE)
    return;
  animate(this->eyes_, exec_tx, 0, dx, 220, 260, 900 + random_uint32() % 900);
}

void DeskBuddyFace::schedule_blink_() {
  if (this->mood_ == nullptr || this->mood_->blink_min_ms == 0) {
    this->next_blink_ = 0;
    return;
  }
  this->next_blink_ = millis() + this->mood_->blink_min_ms + random_uint32() % 3500;
}

void DeskBuddyFace::schedule_look_() { this->next_look_ = millis() + 7000 + random_uint32() % 9000; }

void DeskBuddyFace::loop() {
  if (!this->created_ || this->mood_ == nullptr)
    return;
  const uint32_t now = millis();

  if (this->restore_at_ != 0 && (int32_t) (now - this->restore_at_) >= 0) {
    this->restore_at_ = 0;
    const MoodSpec *m = find_mood(this->restore_name_);
    this->apply_(m != nullptr ? *m : MOODS[0], true);
  }
  if (!this->idle_)
    return;

  if (this->next_blink_ != 0 && (int32_t) (now - this->next_blink_) >= 0) {
    this->blink();
    // sometimes a double blink
    if (random_uint32() % 5 == 0) {
      this->set_timeout("double_blink", 260, [this]() { this->blink(); });
    }
    this->schedule_blink_();
  }
  if ((int32_t) (now - this->next_look_) >= 0) {
    int16_t dx = (random_uint32() % 2) ? 22 : -22;
    this->look(dx);
    this->schedule_look_();
  }

  // shiver: tiny continuous jitter; shake: short burst every few seconds
  if ((int32_t) (now - this->next_fx_) >= 0) {
    if (this->mood_->fx == FX_SHIVER) {
      this->fx_phase_ = !this->fx_phase_;
      lv_obj_set_style_translate_x(this->eyes_, this->fx_phase_ ? 2 : -2, 0);
      this->next_fx_ = now + 70;
    } else if (this->mood_->fx == FX_SHAKE) {
      if (this->shake_steps_ == 0) {
        this->shake_steps_ = 10;
      }
      this->shake_steps_--;
      this->fx_phase_ = !this->fx_phase_;
      lv_obj_set_style_translate_x(this->eyes_, this->shake_steps_ == 0 ? 0 : (this->fx_phase_ ? 5 : -5), 0);
      this->next_fx_ = now + (this->shake_steps_ == 0 ? 4500 : 55);
    } else {
      this->next_fx_ = now + 1000;
    }
  }
}

void DeskBuddyFace::dump_config() {
  ESP_LOGCONFIG(TAG, "Desk Buddy Face:");
  ESP_LOGCONFIG(TAG, "  Idle animations: %s", YESNO(this->idle_));
  ESP_LOGCONFIG(TAG, "  Moods: %u", (unsigned) MOOD_COUNT);
}

}  // namespace desk_buddy_face
}  // namespace esphome
