// LUMI-CUSTOM: prueft die Vorrangregeln aus lumi/emotion_state.h.
//
//   clang++ -std=c++20 -Ilumi tools/emotion_state_test.cpp -o /tmp/t && /tmp/t
#include <cstdio>

#include "emotion_state.h"

using namespace lumi;
static int failed = 0;
#define CHECK(is, want) \
  do { \
    const int a = (is), b = (want); \
    if (a != b) { \
      printf("Zeile %d: %s statt %s\n", __LINE__, EMOTIONS[a].name, EMOTIONS[b].name); \
      failed++; \
    } \
  } while (0)

int main() {
  const Stage I = Stage::IDLE, B = Stage::BUSY, R = Stage::REPLY, X = Stage::ERROR;
  {  // dauerhaft: Assist hat Vorrang, danach kommt sleepy zurueck
    EmotionState s;
    s.set(SLEEPY, 0, I, 0);
    CHECK(s.pick(I, NEUTRAL, 1), SLEEPY);
    CHECK(s.pick(B, LISTENING, 2), LISTENING);
    CHECK(s.pick(R, TALKING, 3), TALKING);
    CHECK(s.pick(I, NEUTRAL, 4), SLEEPY);
    CHECK(s.pick(X, CONFUSED, 5), CONFUSED);
    CHECK(s.pick(I, NEUTRAL, 6), SLEEPY);
  }
  {  // auf Zeit in Ruhe, danach zurueck zur dauerhaften
    EmotionState s;
    s.set(HAPPY, 8, I, 1000);
    CHECK(s.pick(I, NEUTRAL, 8999), HAPPY);
    CHECK(s.pick(I, NEUTRAL, 9000), NEUTRAL);
    s.set(SLEEPY, 0, I, 10000);
    s.set(HAPPY, 2, I, 10000);
    CHECK(s.pick(I, NEUTRAL, 11000), HAPPY);
    CHECK(s.pick(I, NEUTRAL, 12000), SLEEPY);
  }
  {  // Wetter waehrend des Nachdenkens: Zeit laeuft ab der Antwort
    EmotionState s;
    s.pick(B, THINKING, 0);
    s.set(WEATHER_SNOW, 8, B, 100);
    CHECK(s.owns_reply(), 1);
    CHECK(s.pick(B, THINKING, 9000), THINKING);
    CHECK(s.pick(R, TALKING, 10000), WEATHER_SNOW);
    CHECK(s.pick(R, TALKING, 17999), WEATHER_SNOW);
    CHECK(s.pick(R, TALKING, 18000), TALKING);
    CHECK(s.pick(I, NEUTRAL, 19000), NEUTRAL);
  }
  {  // kurze Antwort: der Rest der Zeit laeuft in Ruhe weiter
    EmotionState s;
    s.pick(B, THINKING, 0);
    s.set(WEATHER_FOG, 8, B, 0);
    CHECK(s.pick(R, TALKING, 1000), WEATHER_FOG);
    CHECK(s.pick(I, NEUTRAL, 4000), WEATHER_FOG);
    CHECK(s.pick(B, LISTENING, 5000), LISTENING);
    CHECK(s.pick(R, TALKING, 6000), TALKING);
    CHECK(s.pick(I, NEUTRAL, 9000), NEUTRAL);
  }
  {  // "Gute Nacht": sleepy schon in der Antwort, bleibt danach
    EmotionState s;
    s.pick(B, THINKING, 0);
    s.set(SLEEPY, 0, B, 0);
    CHECK(s.pick(R, TALKING, 1000), SLEEPY);
    CHECK(s.pick(I, NEUTRAL, 5000), SLEEPY);
    CHECK(s.pick(B, LISTENING, 6000), LISTENING);
    CHECK(s.pick(R, TALKING, 7000), TALKING);
    CHECK(s.pick(I, NEUTRAL, 8000), SLEEPY);
  }
  {  // Gespraech scheitert: die geplante Emotion verfaellt
    EmotionState s;
    s.pick(B, THINKING, 0);
    s.set(WEATHER_RAIN, 8, B, 0);
    CHECK(s.pick(X, CONFUSED, 1000), CONFUSED);
    CHECK(s.pick(I, NEUTRAL, 2000), NEUTRAL);
  }
  {  // Ueberlauf von millis() nach 49 Tagen
    EmotionState s;
    s.set(HAPPY, 8, I, 0xFFFFF000u);
    CHECK(s.pick(I, NEUTRAL, 0x100u), HAPPY);
    CHECK(s.pick(I, NEUTRAL, 0x2000u), NEUTRAL);
  }
  puts(failed ? "FEHLER" : "alle Regeln ok");
  return failed != 0;
}
