// LUMI-CUSTOM: kleine gezeichnete Elemente rund ums Gesicht (Wetter, Schlafmuetze).
//
// Ein fester Vorrat an Flaechen und Linien, den jedes Element anders
// anordnet. Ein neues Element braucht eine Nummer in DecoId (emotions.h),
// einen Zweig in begin_() und einen in step_().
//
// Beim Platzieren gilt: was an den Augen vorbeizieht, kostet viel, weil deren
// Leuchten jedes Mal neu gerechnet wird. Deshalb faellt alles seitlich.
// Schraege Linien sind ebenfalls teuer, runde Flaechen nicht. Wird es zu viel,
// verwirft die Aktivierungswort-Erkennung Audiodaten (Warnung "ring buffer").
#pragma once

#include <lvgl.h>

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "emotions.h"

namespace lumi {

class FaceDeco {
 public:
  void setup(lv_obj_t *page) {
    for (auto &l : this->line_) {
      l.obj = lv_line_create(page);
      prepare_(l.obj);
      lv_obj_set_style_line_rounded(l.obj, true, LV_PART_MAIN);
    }
    for (auto &b : this->box_) {
      b.obj = lv_obj_create(page);
      prepare_(b.obj);
      lv_obj_set_style_radius(b.obj, LV_RADIUS_CIRCLE, LV_PART_MAIN);
    }
  }

  /// Einmal je Takt. Wechselt das Element, geht erst das alte hinaus.
  void draw(uint8_t want) {
    const bool leaving = want != this->kind_;
    this->in_ += ((leaving ? 0.0f : 1.0f) - this->in_) * 0.20f;
    if (leaving && (this->kind_ == DECO_NONE || this->in_ < 0.04f)) {
      for (auto &b : this->box_)
        lv_obj_add_flag(b.obj, LV_OBJ_FLAG_HIDDEN);
      for (auto &l : this->line_)
        lv_obj_add_flag(l.obj, LV_OBJ_FLAG_HIDDEN);
      this->kind_ = want;
      this->in_ = 0;
      this->ticks_ = 0;
      this->begin_();
    }
    if (this->kind_ == DECO_NONE)
      return;
    this->ticks_++;
    this->step_();
  }

 protected:
  static constexpr int CENTER = 233;  // halbe Displaybreite
  static constexpr int CLOUD = 4;     // Flaechen 0..3 sind die Wolke
  static constexpr int FALLING = 6;
  static constexpr int POINTS = 8;
  static constexpr int CAP = 7;
  static constexpr int STARS = 2;

  struct Box {
    lv_obj_t *obj{};
    int x{-9999}, y{0}, w{0}, h{0};
  };
  struct Line {
    lv_obj_t *obj{};
    lv_point_precise_t points[POINTS]{};
  };

  static void prepare_(lv_obj_t *o) {
    lv_obj_remove_style_all(o);
    // Beruehrungen muessen bei der Seite ankommen (Tap-to-cancel)
    lv_obj_remove_flag(o, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(o, LV_OBJ_FLAG_HIDDEN);
  }

  void color_box_(int i, uint32_t color, lv_opa_t opa = LV_OPA_COVER) {
    lv_obj_set_style_bg_color(this->box_[i].obj, lv_color_hex(color), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(this->box_[i].obj, opa, LV_PART_MAIN);
  }

  void color_line_(int i, uint32_t color, int width) {
    lv_obj_set_style_line_color(this->line_[i].obj, lv_color_hex(color), LV_PART_MAIN);
    lv_obj_set_style_line_width(this->line_[i].obj, width, LV_PART_MAIN);
  }

  static void show_(lv_obj_t *o, bool visible) {
    if (visible != lv_obj_has_flag(o, LV_OBJ_FLAG_HIDDEN))
      return;
    if (visible)
      lv_obj_remove_flag(o, LV_OBJ_FLAG_HIDDEN);
    else
      lv_obj_add_flag(o, LV_OBJ_FLAG_HIDDEN);
  }

  // x, y sind die Mitte, gemessen von der Displaymitte
  void place_(int i, float x, float y, float w, float h) {
    Box &b = this->box_[i];
    const int iw = (int) lroundf(w), ih = (int) lroundf(h);
    const int ix = CENTER + (int) lroundf(x) - iw / 2, iy = CENTER + (int) lroundf(y) - ih / 2;
    const bool visible = iw >= 2 && ih >= 2;
    if (visible && (ix != b.x || iy != b.y || iw != b.w || ih != b.h)) {
      b.x = ix;
      b.y = iy;
      b.w = iw;
      b.h = ih;
      lv_obj_set_pos(b.obj, ix, iy);
      lv_obj_set_size(b.obj, iw, ih);
    }
    show_(b.obj, visible);
  }

  // Punkte gemessen von der Displaymitte. Das Widget wird so klein wie noetig.
  void polyline_(int i, const float (*p)[2], int n) {
    Line &l = this->line_[i];
    float x0 = p[0][0], x1 = x0, y0 = p[0][1], y1 = y0;
    for (int k = 1; k < n; k++) {
      x0 = std::min(x0, p[k][0]);
      x1 = std::max(x1, p[k][0]);
      y0 = std::min(y0, p[k][1]);
      y1 = std::max(y1, p[k][1]);
    }
    const int left = (int) floorf(x0), top = (int) floorf(y0);
    for (int k = 0; k < n; k++) {
      l.points[k].x = (lv_value_precise_t) (p[k][0] - left);
      l.points[k].y = (lv_value_precise_t) (p[k][1] - top);
    }
    lv_obj_set_pos(l.obj, CENTER + left, CENTER + top);
    lv_obj_set_size(l.obj, (int) ceilf(x1) - left + 1, (int) ceilf(y1) - top + 1);
    lv_line_set_points(l.obj, l.points, n);
    show_(l.obj, true);
  }

  void begin_() {
    switch (this->kind_) {
      case DECO_SUN:
        for (int i = 0; i < 9; i++)
          this->color_box_(i, 0xFFC93C);
        break;
      case DECO_CLOUD:
      case DECO_RAIN:
      case DECO_SNOW: {
        const uint32_t c = this->kind_ == DECO_RAIN ? 0x7F93A8 : 0xB4C6D6;
        for (int i = 0; i < CLOUD; i++)
          this->color_box_(i, c);
        for (int i = 0; i < FALLING; i++) {
          this->color_box_(CLOUD + i, this->kind_ == DECO_RAIN ? 0x4FB4FF : 0xFFFFFF);
          if (i < STARS)
            this->color_line_(i, 0xFFFFFF, 3);
        }
        break;
      }
      case DECO_FOG:
        for (int i = 0; i < 4; i++)
          this->color_box_(i, 0x8C9CAA, 190);
        break;
      case DECO_NIGHT: {
        for (int i = 0; i < 3; i++)
          this->color_line_(i, 0xA9B4FF, 5);
        for (int i = 0; i < CAP; i++)
          this->color_box_(i, i < CAP - 2 ? 0x5B68D8 : 0xE6EAFF);
        break;
      }
    }
  }

  void step_() {
    const float t = this->ticks_;
    switch (this->kind_) {
      case DECO_SUN: {
        const float out = (1.0f - this->in_) * 120.0f;
        const float x = 112 + out, y = -140 - out;
        this->place_(0, x, y, 52, 52);
        // Strahlen als Perlen, je Takt nur jede vierte
        for (int i = 0; i < 8; i++) {
          if ((this->ticks_ + i) % 4 && this->in_ > 0.98f)
            continue;
          const float a = t * 0.012f + i * 0.7853982f;
          const float d = i % 2 ? 9 : 13;
          this->place_(1 + i, x + 42 * cosf(a), y + 42 * sinf(a), d, d);
        }
        break;
      }
      case DECO_CLOUD:
        this->cloud_(26 * sinf(t * 0.025f));
        break;
      // Je Takt faellt nur jedes zweite Teil, sonst verliert die
      // Aktivierungswort-Erkennung Audiodaten
      case DECO_RAIN:
        this->cloud_(5 * sinf(t * 0.03f));
        for (int i = 0; i < FALLING; i++) {
          if ((this->ticks_ + i) % 2)
            continue;
          const Fall f = this->fall_(i, 5.0f);
          this->place_(CLOUD + i, f.x, f.y, 9 * f.size, 24 * f.size);
        }
        break;
      case DECO_SNOW:
        this->cloud_(5 * sinf(t * 0.03f));
        for (int i = 0; i < FALLING; i++) {
          const bool star = i < STARS;
          if ((this->ticks_ + i) % (star ? 4 : 2))
            continue;
          const Fall f = this->fall_(i, star ? 1.2f : 1.8f);
          const float x = f.x + 7 * sinf(t * 0.05f + i * 2);
          if (!star) {
            const float d = (i % 2 ? 11 : 15) * f.size;
            this->place_(CLOUD + i, x, f.y, d, d);
            continue;
          }
          // Drei Striche durch die Mitte, in einem Zug gezeichnet
          const float r = 11 * f.size;
          if (r < 2) {
            show_(this->line_[i].obj, false);
            continue;
          }
          float p[POINTS][2];
          int n = 0;
          for (int k = 0; k < 3; k++) {
            const float a = 0.5236f + k * 1.0472f;
            const float dx = r * cosf(a), dy = r * sinf(a);
            if (k) {
              p[n][0] = x;
              p[n++][1] = f.y;
            }
            p[n][0] = x - dx;
            p[n++][1] = f.y - dy;
            p[n][0] = x + dx;
            p[n++][1] = f.y + dy;
          }
          this->polyline_(i, p, n);
        }
        break;
      case DECO_FOG: {
        static const float F[4][4] = {{-34, -124, 190, 20}, {40, -58, 250, 13}, {-30, -14, 290, 24}, {44, 44, 200, 16}};
        for (int i = 0; i < 4; i++) {
          const float dir = i % 2 ? -1.0f : 1.0f;
          this->place_(i, F[i][0] + dir * 24 * sinf(t * 0.03f + i), F[i][1], F[i][2] * this->in_, F[i][3]);
        }
        break;
      }
      case DECO_NIGHT: {
        // Zipfelmuetze: immer kleinere Flaechen, dann Rand und Bommel
        static const int C[CAP][4] = {{-6, -150, 132, 72}, {28, -162, 84, 60}, {60, -160, 58, 46}, {84, -150, 40, 36},
                                      {100, -138, 28, 28}, {0, -124, 158, 32}, {114, -124, 34, 34}};
        const float out = (1.0f - this->in_) * 130.0f;
        for (int i = 0; i < CAP; i++)
          this->place_(i, C[i][0], C[i][1] - out, C[i][2], C[i][3]);
        for (int i = 0; i < 3; i++) {
          if ((this->ticks_ + i) % 3)
            continue;
          // Steigt nach rechts oben und wird dabei groesser
          const float u = fmodf(t / 120.0f + i / 3.0f, 1.0f);
          const float s = (6 + 9 * u) * std::min(1.0f, std::min(u, 1.0f - u) * 7) * this->in_;
          if (s < 2) {
            show_(this->line_[i].obj, false);
            continue;
          }
          const float x = 132 + 40 * u + 5 * sinf(u * 9), y = -8 - 100 * u;
          const float p[4][2] = {{x - s, y - s}, {x + s, y - s}, {x - s, y + s}, {x + s, y + s}};
          this->polyline_(i, p, 4);
        }
        break;
      }
    }
  }

  void cloud_(float dx) {
    static const int C[CLOUD][4] = {{0, -148, 176, 46}, {-40, -166, 66, 66}, {16, -176, 86, 86}, {56, -160, 54, 54}};
    const float out = (1.0f - this->in_) * 120.0f;
    for (int i = 0; i < CLOUD; i++)
      this->place_(i, C[i][0] + dx, C[i][1] - out, C[i][2], C[i][3]);
  }

  struct Fall {
    float x, y, size;
  };

  // Bahn i: neben dem Gesicht nach unten, an beiden Enden klein
  Fall fall_(int i, float speed) const {
    static const int LANE[FALLING] = {-136, 138, -172, 170, -152, 154};
    static const int START[FALLING] = {0, 115, 170, 45, 85, 200};
    const float way = 230;
    const float s = fmodf(this->ticks_ * speed + START[i], way);
    const float edge = std::min(1.0f, std::min(s, way - s) / 24.0f);
    return Fall{(float) LANE[i], -108 + s, edge * this->in_};
  }

  uint8_t kind_{DECO_NONE};
  float in_{0};  // 0 = draussen, 1 = da
  uint32_t ticks_{0};
  Box box_[CLOUD + FALLING];
  Line line_[3];
};

}  // namespace lumi
