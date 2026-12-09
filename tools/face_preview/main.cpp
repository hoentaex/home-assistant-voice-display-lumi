// LUMI-CUSTOM: rendert page_face auf dem Rechner, mit derselben LVGL-Version
// und demselben Animations-Code wie auf dem Geraet. Siehe preview.py.
#include <lvgl.h>

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "emotion_state.h"
#include "face_engine.h"

static constexpr int W = 466;
alignas(64) static uint8_t buffer[W * W * 4];

namespace esphome {
static uint32_t state = 20261;
static uint32_t random_uint32() {
  state ^= state << 13;
  state ^= state >> 17;
  state ^= state << 5;
  return state;
}
}  // namespace esphome

static lv_obj_t *face_eye_l, *face_eye_r, *face_mouth, *face_tongue, *face_cap_band, *face_cap_pom;
static int voice_assistant_phase = 1, result_kind = 0, lumi_emotion = 0, lumi_weather = 0;
struct Pick {
  void execute();
} lumi_pick_emotion;
#define id(x) x
#define ESP_LOGI(...)
static uint32_t now_ms = 0;
static uint32_t millis() { return now_ms; }

#include "generated.h"  // Widgets, pick_emotion() und face_tick() aus den YAML-Dateien

void Pick::execute() { pick_emotion(); }

static uint64_t flushed = 0;

static void flush(lv_display_t *d, const lv_area_t *a, uint8_t *) {
  flushed += lv_area_get_size(a);
  lv_display_flush_ready(d);
}

// Aufruf: preview <ausgabe.rgb> <phase:result_kind:wetter-emotion:takte> ...
int main(int argc, char **argv) {
  lv_init();
  lv_tick_set_cb([]() { return now_ms; });
  lv_display_t *d = lv_display_create(W, W);
  lv_display_set_color_format(d, LV_COLOR_FORMAT_XRGB8888);
  lv_display_set_buffers(d, buffer, nullptr, sizeof(buffer), LV_DISPLAY_RENDER_MODE_DIRECT);
  lv_display_set_flush_cb(d, flush);
  lv_obj_t *page = lv_screen_active();
  lv_obj_set_style_bg_color(page, lv_color_black(), 0);
  lv_obj_remove_flag(page, LV_OBJ_FLAG_SCROLLABLE);
  create_widgets(page);
  lumi::face.setup(face_eye_l, face_eye_r, face_mouth, face_tongue, face_cap_band, face_cap_pom);

  FILE *out = fopen(argv[1], "wb");
  for (int i = 2; i < argc; i++) {
    int ticks = 0;
    sscanf(argv[i], "%d:%d:%d:%d", &voice_assistant_phase, &result_kind, &lumi_weather, &ticks);
    flushed = 0;
    for (int t = 0; t < ticks; t++) {
      face_tick();
      now_ms += 33;
      lv_timer_handler();
      lv_refr_now(d);
      fwrite(buffer, 1, sizeof(buffer), out);
    }
    fprintf(stderr, "%-14s %5.1f %% der Flaeche je Takt\n", lumi::face.name(), 100.0 * flushed / ticks / (W * W));
  }
  fclose(out);
}
