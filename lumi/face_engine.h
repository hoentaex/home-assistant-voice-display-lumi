// LUMI-CUSTOM: Emotions-Engine fuer page_face.
//
// Kein zweites Render-System: die Original-Animation in packages/ui.yaml
// rechnet Zielwerte aus und gleitet dorthin. Die Engine haengt sich an zwei
// Stellen ein:
//   targets()  ersetzt die Zielwerte, solange eine Emotion aktiv ist
//   draw()     zeichnet, was das Original nicht kennt: Bogenaugen,
//              Kopfneigung, gebogener Mund, Baeckchen, weicher Farbwechsel
// Bei NEUTRAL laesst targets() alles stehen, die Marotten laufen weiter.
//
// Die Datei haengt nur an LVGL, damit tools/face_preview sie auf dem Rechner
// uebersetzen kann.
#pragma once

#include <lvgl.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <initializer_list>

#include "emotions.h"
#include "face_deco.h"

namespace lumi {

// Glow der Original-Widgets (face_glow). So weit muss die Wange ueberdecken.
static constexpr int GLOW = 20;
static constexpr int MOUTH_POINTS = 11;
static constexpr float EYE_RATIO = 132.0f / 82.0f;  // face_eye_h / face_eye_w

class FaceEngine {
 public:
  void setup(lv_obj_t *eye_l, lv_obj_t *eye_r, lv_obj_t *mouth, lv_obj_t *tongue, lv_obj_t *cap_band,
             lv_obj_t *cap_pom) {
    if (this->ready_)
      return;
    this->eye_[0] = eye_l;
    this->eye_[1] = eye_r;
    this->mouth_ = mouth;
    this->tongue_ = tongue;
    this->cap_[0] = cap_band;
    this->cap_[1] = cap_pom;
    lv_obj_t *page = lv_obj_get_parent(eye_l);
    for (auto &c : this->cheek_)
      c = box_(page, 0x000000);
    // Augen und Wangen ganz nach unten, sonst schneidet die Wange in den Mund
    int index = 0;
    for (lv_obj_t *o : {eye_l, eye_r, this->cheek_[0], this->cheek_[1]})
      lv_obj_move_to_index(o, index++);
    for (auto &b : this->blush_)
      b = box_(page, BLUSH_COLOR);
    this->mouth_line_ = line_(page);
    this->deco_.setup(page);
    this->ready_ = true;
  }

  /// Zielwerte der aktiven Emotion einsetzen. rnd ist eine beliebige Zufallszahl.
  void targets(uint8_t emotion, uint32_t rnd, float &tx, float &ty, float &scale_l, float &scale_r, float &lid_l,
               float &lid_r, float &mouth_w, float &mouth_h, float &mouth_y, int32_t &mouth_radius, bool &tongue,
               uint8_t &quirk) {
    if (emotion >= EMOTION_COUNT)
      emotion = NEUTRAL;
    const Emotion &e = EMOTIONS[emotion];
    if (emotion != this->emotion_) {
      this->emotion_ = emotion;
      this->ticks_ = 0;
      this->side_ = (e.mirror && (rnd & 1)) ? -1.0f : 1.0f;
      this->blink_at_ = 45 + (rnd >> 8) % 60;
    }
    this->ticks_++;

    // Schwingung beginnt bei 0, damit der Auftritt nicht ruckt
    const float a = 6.2831853f * this->ticks_ / e.sway_ticks;
    const float s = sinf(a);
    const float s2 = sinf(a * 0.5f);

    const float k = 0.20f;  // 90 % des Weges nach rund 340 ms
    this->cheek_v_ += (e.cheek - this->cheek_v_) * k;
    this->tilt_v_ += ((e.tilt + e.sway_tilt * s2) * this->side_ - this->tilt_v_) * k;
    this->curve_v_ += (e.curve - this->curve_v_) * k;
    this->wave_v_ += (e.wave * this->side_ - this->wave_v_) * k;
    this->mouth_x_v_ += (e.mouth_x * this->side_ - this->mouth_x_v_) * k;
    this->blush_v_ += (e.blush - this->blush_v_) * k;
    this->radius_v_ += (e.eye_radius - this->radius_v_) * k;
    this->drowsy_v_ += ((e.drowsy ? 1.0f : 0.0f) - this->drowsy_v_) * k;
    for (int i = 0; i < 3; i++) {
      const float target = (e.color >> (16 - 8 * i)) & 0xFF;
      this->rgb_[i] += (target - this->rgb_[i]) * k;
      if (fabsf(target - this->rgb_[i]) < 2.0f)
        this->rgb_[i] = target;
    }

    if (emotion == NEUTRAL)
      return;

    quirk = 0;
    tongue = false;
    tx = (e.look_x + e.sway_x * s) * this->side_;
    ty = e.look_y + e.sway_y * s;
    const bool swap = this->side_ < 0;
    scale_l = swap ? e.eye_r : e.eye_l;
    scale_r = swap ? e.eye_l : e.eye_r;
    lid_l = swap ? e.open_r : e.open_l;
    lid_r = swap ? e.open_l : e.open_r;
    if (e.drowsy) {
      lid_l = lid_r = drowsy_lid_(this->ticks_);
      // Bogenaugen blinzeln nicht, sie sind schon fast geschlossen
    } else if (e.cheek < 0.1f && this->ticks_ >= this->blink_at_) {
      lid_l = lid_r = 0.08f;
      if (this->ticks_ >= this->blink_at_ + 4)
        this->blink_at_ = this->ticks_ + 75 + (rnd >> 8) % 70;
    }
    if (!e.talk) {
      mouth_w = e.mouth_w;
      mouth_h = e.mouth_h;
      mouth_radius = (int32_t) (e.mouth_h / 2);
    }
    (void) mouth_y;
  }

  /// Nach dem Schreiben der Original-Widgets aufrufen. Schreibt nur Aenderungen.
  void draw(int px, int py, int eye_dx, int eye_dy, int wl, int hl, int wr, int hr, int mouth_w, int mouth_h,
            int mouth_x, int mouth_y) {
    if (!this->ready_)
      return;
    this->draw_color_();
    this->draw_eye_(0, px - eye_dx, py - eye_dy, wl, hl);
    this->draw_eye_(1, px + eye_dx, py - eye_dy, wr, hr);
    this->draw_blush_();
    this->draw_mouth_(mouth_w, mouth_h, mouth_x, mouth_y);
    // Das Original blendet bei "Gute Nacht" seine Muetze ein. Hier zeichnet
    // FaceDeco eine eigene.
    for (lv_obj_t *o : this->cap_)
      show_(o, false);
    this->deco_.draw(EMOTIONS[this->emotion_].deco);
  }

  const char *name() const { return EMOTIONS[this->emotion_].name; }

 protected:
  static constexpr uint32_t BLUSH_COLOR = 0xFF7F9C;

  struct Rect {
    int x{-9999}, y{0}, w{0}, h{0};
    bool operator!=(const Rect &o) const { return x != o.x || y != o.y || w != o.w || h != o.h; }
  };

  // Lider fallen in rund 4 s zu, bleiben kurz unten und gehen traege wieder
  // auf. Nach dem ersten Mal nur noch halb.
  static float drowsy_lid_(uint32_t ticks) {
    static constexpr uint32_t FALL = 120, REST = 24, RISE = 36;
    const uint32_t t = ticks % (FALL + REST + RISE);
    const float shut = 0.09f;
    const bool first = ticks < FALL + REST + RISE;
    float u, open;
    if (t < FALL) {
      u = 1.0f - (float) t / FALL;
      open = first ? 0.95f : 0.50f;
    } else {
      u = t < FALL + REST ? 0.0f : (float) (t - FALL - REST) / RISE;
      open = 0.50f;
    }
    return shut + (open - shut) * u * u * (3.0f - 2.0f * u);
  }

  static lv_obj_t *box_(lv_obj_t *parent, uint32_t color) {
    lv_obj_t *o = lv_obj_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_set_style_bg_color(o, lv_color_hex(color), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_radius(o, LV_RADIUS_CIRCLE, LV_PART_MAIN);
    passive_(o);
    return o;
  }

  static lv_obj_t *line_(lv_obj_t *parent) {
    lv_obj_t *o = lv_line_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_set_style_line_rounded(o, true, LV_PART_MAIN);
    passive_(o);
    return o;
  }

  // Beruehrungen muessen bei der Seite ankommen (Tap-to-cancel)
  static void passive_(lv_obj_t *o) {
    lv_obj_remove_flag(o, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(o, LV_OBJ_FLAG_HIDDEN);
  }

  static void show_(lv_obj_t *o, bool visible) {
    if (visible == lv_obj_has_flag(o, LV_OBJ_FLAG_HIDDEN)) {
      if (visible)
        lv_obj_remove_flag(o, LV_OBJ_FLAG_HIDDEN);
      else
        lv_obj_add_flag(o, LV_OBJ_FLAG_HIDDEN);
    }
  }

  static void place_(lv_obj_t *o, Rect &last, const Rect &now) {
    if (now != last) {
      last = now;
      lv_obj_set_size(o, now.w, now.h);
      lv_obj_align(o, LV_ALIGN_CENTER, now.x, now.y);
    }
  }

  void draw_color_() {
    const lv_color_t c = lv_color_make((uint8_t) this->rgb_[0], (uint8_t) this->rgb_[1], (uint8_t) this->rgb_[2]);
    // Gegen das Widget vergleichen, nicht gegen einen Merker: das Original
    // setzt beim Phasenwechsel seine eigene Farbe.
    if (lv_color_eq(lv_obj_get_style_bg_color(this->eye_[0], LV_PART_MAIN), c))
      return;
    for (lv_obj_t *o : {this->eye_[0], this->eye_[1], this->mouth_, this->tongue_}) {
      lv_obj_set_style_bg_color(o, c, LV_PART_MAIN);
      lv_obj_set_style_shadow_color(o, c, LV_PART_MAIN);
    }
    lv_obj_set_style_line_color(this->mouth_line_, c, LV_PART_MAIN);
  }

  void draw_eye_(int i, int x, int y, int w, int h) {
    // Muede: das Lid kommt von oben, die Unterkante des Auges bleibt stehen
    const float drop = this->drowsy_v_ * std::max(0.0f, w * EYE_RATIO - h) * 0.5f;
    const int dy = (int) lroundf((i == 0 ? -this->tilt_v_ : this->tilt_v_) + drop);
    if (dy != this->last_dy_[i]) {
      this->last_dy_[i] = dy;
      lv_obj_set_style_translate_y(this->eye_[i], dy, LV_PART_MAIN);
    }
    const int radius = (int) lroundf(this->radius_v_);
    if (radius != this->last_radius_[i]) {
      this->last_radius_[i] = radius;
      lv_obj_set_style_radius(this->eye_[i], radius, LV_PART_MAIN);
    }
    const bool visible = this->cheek_v_ > 0.02f;
    if (visible) {
      // Knapp halten: jede Bewegung zeichnet die ganze Flaeche neu
      const int d = w + GLOW;
      const float rise = this->cheek_v_ * h - (1.0f - this->cheek_v_) * GLOW * 0.5f;
      const int top = (int) lroundf(y + dy + h * 0.5f - rise);
      place_(this->cheek_[i], this->last_cheek_[i], Rect{x, top + d / 2, d, d});
    }
    show_(this->cheek_[i], visible);
  }

  // Die Baeckchen stehen still, das spart das Neuzeichnen beim Wippen
  void draw_blush_() {
    const int w = (int) lroundf(44 * this->blush_v_);
    const int h = (int) lroundf(28 * this->blush_v_);
    const bool visible = h >= 3;
    for (int i = 0; i < 2; i++) {
      if (visible) {
        const int side = i == 0 ? -1 : 1;
        place_(this->blush_[i], this->last_blush_[i], Rect{side * 128, 34, w, h});
      }
      show_(this->blush_[i], visible);
    }
  }

  void draw_mouth_(int w, int h, int x, int y) {
    const int mx = x + (int) lroundf(this->mouth_x_v_);
    const int curve = (int) lroundf(this->curve_v_);
    const int wave = (int) lroundf(this->wave_v_);
    // Gerade ist die Linie deckungsgleich mit dem Original-Mund. Deshalb
    // faellt der Wechsel zwischen beiden nicht auf.
    const bool bent = curve != 0 || wave != 0;
    if (mx != this->last_mx_) {
      this->last_mx_ = mx;
      lv_obj_set_style_translate_x(this->mouth_, mx - x, LV_PART_MAIN);
    }
    if (bent) {
      const Rect now{mx, y, w, h};
      if (now != this->last_mouth_ || curve != this->last_curve_ || wave != this->last_wave_) {
        this->last_mouth_ = now;
        this->last_curve_ = curve;
        this->last_wave_ = wave;
        const float half = (w - h) * 0.5f;
        float dy[MOUTH_POINTS], lo = 0, hi = 0;
        for (int i = 0; i < MOUTH_POINTS; i++) {
          const float u = 2.0f * i / (MOUTH_POINTS - 1) - 1.0f;  // -1..1
          dy[i] = curve * (0.5f - powf(fabsf(u), 2.4f)) + wave * sinf(u * 3.6f);
          lo = std::min(lo, dy[i]);
          hi = std::max(hi, dy[i]);
        }
        // Widget so klein wie die Kurve. Die Strichstaerke rechnet LVGL dazu.
        const int top = (int) floorf(lo);
        const int box_w = (int) ceilf(2 * half) + 1;
        const int box_h = (int) ceilf(hi) - top + 1;
        for (int i = 0; i < MOUTH_POINTS; i++) {
          this->points_[i].x = (lv_value_precise_t) (2 * half * i / (MOUTH_POINTS - 1));
          this->points_[i].y = (lv_value_precise_t) (dy[i] - top);
        }
        lv_obj_set_size(this->mouth_line_, box_w, box_h);
        lv_obj_align(this->mouth_line_, LV_ALIGN_CENTER, mx, y + top + box_h / 2);
        lv_line_set_points(this->mouth_line_, this->points_, MOUTH_POINTS);
        if (h != this->last_line_w_) {
          this->last_line_w_ = h;
          lv_obj_set_style_line_width(this->mouth_line_, h, LV_PART_MAIN);
        }
      }
    }
    show_(this->mouth_line_, bent);
    show_(this->mouth_, !bent);
  }

  bool ready_{false};
  uint8_t emotion_{NEUTRAL};
  uint32_t ticks_{0};
  uint32_t blink_at_{0};
  float side_{1.0f};
  float cheek_v_{0}, tilt_v_{0}, curve_v_{0}, wave_v_{0}, mouth_x_v_{0}, blush_v_{0}, radius_v_{20}, drowsy_v_{0};
  float rgb_[3]{0xCF, 0xEE, 0xFF};

  lv_obj_t *eye_[2]{}, *cheek_[2]{}, *blush_[2]{}, *cap_[2]{};
  FaceDeco deco_;
  lv_obj_t *mouth_{}, *tongue_{}, *mouth_line_{};
  lv_point_precise_t points_[MOUTH_POINTS]{};
  Rect last_cheek_[2], last_blush_[2], last_mouth_;
  int last_dy_[2]{0, 0}, last_radius_[2]{20, 20};
  int last_mx_{0}, last_curve_{0}, last_wave_{0}, last_line_w_{0};
};

inline FaceEngine face;

}  // namespace lumi
