// LUMI-CUSTOM: Parametersaetze der Emotionen.
//
// Eine neue Emotion braucht drei Schritte:
//   1. eine Nummer in EmotionId (vor EMOTION_COUNT),
//   2. eine Zeile in EMOTIONS an derselben Stelle,
//   3. einen Ausloeser in packages/lumi_emotions.yaml.
// Gezeichnete Elemente rund ums Gesicht stehen in lumi/face_deco.h.
// Alle Uebergaenge macht die Engine (lumi/face_engine.h).
#pragma once

#include <cstdint>
#include <cstring>

namespace lumi {

enum EmotionId : uint8_t {
  NEUTRAL = 0,  // Original-Animation mit ihren Marotten, unveraendert
  LISTENING,
  THINKING,
  TALKING,  // froehliche Augen, der Mund bewegt sich wie im Original
  HAPPY,
  CONFUSED,
  SLEEPY,
  WEATHER_SUNNY,
  WEATHER_CLOUDY,
  WEATHER_RAIN,
  WEATHER_SNOW,
  WEATHER_FOG,
  EMOTION_COUNT
};

enum DecoId : uint8_t { DECO_NONE = 0, DECO_SUN, DECO_CLOUD, DECO_RAIN, DECO_SNOW, DECO_FOG, DECO_NIGHT };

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
  bool drowsy{false};       // Lider sinken langsam
  uint8_t deco{DECO_NONE};  // gezeichnetes Element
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
  {"sleepy",    0xA9B4FF, 0.90f, 0.90f, 1.00f, 1.00f, 30,  0.00f,   0,    28,    0,    44,  14,   0,   7,    0,   0.6f,  0,   3,   0,   150, false, false, true, DECO_NIGHT},
  {"weather_sunny",  0xFFE39A, 0.96f, 0.96f, 0.66f, 0.66f, 42, 0.50f, -20, 28, 0, 136,  18,   0,  32,    0,   1.0f,  0,   4,   0,    60, false, false, false, DECO_SUN},
  {"weather_cloudy", 0xCFEEFF, 0.90f, 0.90f, 0.92f, 0.92f, 30, 0.00f,   0, 20, 0,  84,  16,   0,   9,    0,   0.0f, 12,   0,   0,   251, false, false, false, DECO_CLOUD},
  {"weather_rain",   0x9CCBFF, 0.90f, 0.90f, 0.86f, 0.86f, 34, 0.00f,   0, 20, 5,  64,  16,   0, -12,    0,   0.0f,  0,   2,   0,    90, true,  false, false, DECO_RAIN},
  {"weather_snow",   0xE6F6FF, 0.94f, 0.94f, 0.94f, 0.94f, 36, 0.00f,   0, 22, 4, 100,  18,   0,  24,    0,   0.9f,  6,   2,   0,   110, true,  false, false, DECO_SNOW},
  {"weather_fog",    0xB9CBD8, 0.96f, 0.96f, 0.62f, 0.62f, 28, 0.00f,   0,  8, 0,  70,  16,   0,   0,    5,   0.0f, 14,   0,   0,   140, false, false, false, DECO_FOG},
};
// clang-format on

/// Nummer zum Namen, -1 = unbekannt
inline int emotion_by_name(const char *name) {
  for (int i = 0; i < EMOTION_COUNT; i++)
    if (strcmp(name, EMOTIONS[i].name) == 0)
      return i;
  return -1;
}

/// Wetterlage aus Home Assistant -> Emotion. NEUTRAL heisst: kein passendes
/// Gesicht (z. B. klare Nacht), dann bleibt es bei Symbol und Temperatur.
inline EmotionId weather_emotion(const char *condition) {
  static const struct {
    const char *ha;
    EmotionId emotion;
  } MAP[] = {
      {"sunny", WEATHER_SUNNY},         {"cloudy", WEATHER_CLOUDY},   {"partlycloudy", WEATHER_CLOUDY},
      {"windy", WEATHER_CLOUDY},        {"windy-variant", WEATHER_CLOUDY}, {"rainy", WEATHER_RAIN},
      {"pouring", WEATHER_RAIN},        {"hail", WEATHER_RAIN},       {"lightning", WEATHER_RAIN},
      {"lightning-rainy", WEATHER_RAIN}, {"snowy", WEATHER_SNOW},     {"snowy-rainy", WEATHER_SNOW},
      {"fog", WEATHER_FOG}};
  for (const auto &m : MAP)
    if (strcmp(condition, m.ha) == 0)
      return m.emotion;
  return NEUTRAL;
}

}  // namespace lumi
