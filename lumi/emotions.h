// LUMI-CUSTOM: Parametersaetze der Emotionen.
//
// Eine neue Emotion braucht drei Schritte:
//   1. eine Nummer in EmotionId (vor EMOTION_COUNT),
//   2. eine Zeile in EMOTIONS an derselben Stelle,
//   3. einen Ausloeser in packages/lumi_emotions.yaml.
// Alle Uebergaenge macht die Engine (lumi/face_engine.h).
#pragma once

#include <cstdint>

namespace lumi {

enum EmotionId : uint8_t {
  NEUTRAL = 0,  // Original-Animation mit ihren Marotten, unveraendert
  LISTENING,
  THINKING,
  TALKING,  // froehliche Augen, der Mund bewegt sich wie im Original
  HAPPY,
  CONFUSED,
  EMOTION_COUNT
};

struct Emotion {
  const char *name;
  uint32_t color;
  // Augen: Groesse (1 = normal), zusaetzlicher Faktor nur fuer die Hoehe
  float eye_l, eye_r;
  float open_l, open_r;
  float eye_radius;  // Eckenradius in px
  float cheek;       // Wange schiebt sich von unten ins Auge, 0..1 -> Bogenauge
  // Blick und Kopfneigung in px. Neigung: linkes Auge hoch, rechtes tief
  float look_x, look_y;
  float tilt;
  // Mund
  float mouth_w, mouth_h;
  float mouth_x;
  float curve;  // Mundwinkel in px, positiv = Laecheln
  float wave;   // schiefer, welliger Mund in px
  float blush;  // rote Baeckchen, 0..1
  // Bewegung: Hub in px und Dauer einer Schwingung in Takten (33 ms)
  float sway_x, sway_y, sway_tilt;
  uint16_t sway_ticks;
  bool mirror;       // Seite bei jedem Auftritt auslosen
  bool talk;         // Mundhoehe und -breite der Original-Animation behalten
};

// clang-format off
static const Emotion EMOTIONS[EMOTION_COUNT] = {
  // name        color     eye_l  eye_r  opL    opR    rad  cheek  lookx  looky  tilt  mw    mh   mx   curve wave  blush  sx   sy   st   ticks mirror talk
  {"neutral",   0xCFEEFF, 1.00f, 1.00f, 1.00f, 1.00f, 20,  0.00f,   0,     0,    0,   132,  18,   0,   0,    0,   0.0f,  0,   0,   0,    60, false, false},
  {"listening", 0x6FD3FF, 1.14f, 1.14f, 1.00f, 1.00f, 34,  0.00f,   0,     4,    8,    60,  16,   0,   9,    0,   0.0f,  0,   0,   5,    96, true,  false},
  {"thinking",  0xFFC46B, 1.02f, 0.94f, 0.92f, 0.78f, 28,  0.00f,  36,   -26,    4,    46,  16,  26,   0,    0,   0.0f,  9,   4,   0,    72, true,  false},
  {"talking",   0xFFE39A, 1.04f, 1.04f, 0.74f, 0.74f, 36,  0.30f,   0,     0,    0,   110,  18,   0,   0,    0,   0.7f,  0,   3,   2,    60, false, true},
  {"happy",     0xFFE39A, 1.10f, 1.10f, 0.62f, 0.62f, 44,  0.52f,   0,     0,    0,   136,  18,   0,  34,    0,   1.0f,  0,   6,   0,    40, false, false},
  {"confused",  0xCBB2FF, 1.12f, 0.74f, 1.00f, 0.80f, 28,  0.00f,  10,     0,    9,    118, 16,   0,   0,   10,   0.0f,  5,   0,   3,    48, true,  false},
};
// clang-format on

}  // namespace lumi
