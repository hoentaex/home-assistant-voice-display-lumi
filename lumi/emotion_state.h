// LUMI-CUSTOM: welche Emotion gewinnt, Assist oder Home Assistant?
//
//   Zuhoeren, Nachdenken, Fehler   immer Assist
//   Antwort                        Emotion aus Home Assistant, wenn sie waehrend
//                                  dieses Gespraechs gesetzt wurde, sonst Assist
//   Ruhe                           Emotion auf Zeit, sonst die dauerhafte
//
// Die dauerhafte Emotion ueberlebt ein Gespraech. Ohne LVGL und ESPHome, damit
// tools/emotion_state_test.cpp die Regeln auf dem Rechner pruefen kann.
#pragma once

#include <cstdint>

#include "emotions.h"

namespace lumi {

enum class Stage : uint8_t { IDLE, BUSY, REPLY, ERROR };

/// Phase des Geraets (phase_* in common-substitutions.yaml)
inline Stage stage_of(int phase) {
  switch (phase) {
    case 2:  // listening
    case 3:  // thinking
      return Stage::BUSY;
    case 4:  // replying
    case 5:  // result
      return Stage::REPLY;
    case 11:
      return Stage::ERROR;
    default:
      return Stage::IDLE;
  }
}

class EmotionState {
 public:
  /// duration_s = 0: bleibt bis zur naechsten Aenderung
  void set(EmotionId emotion, int duration_s, Stage stage, uint32_t now) {
    this->emotion_ = emotion;
    this->timed_ = duration_s > 0;
    // Hoechstens ein Tag, damit die Rechnung in ms nicht ueberlaeuft
    this->duration_ = (uint32_t) (duration_s > 86400 ? 86400 : (this->timed_ ? duration_s : 0)) * 1000;
    if (!this->timed_)
      this->base_ = emotion;
    this->in_reply_ = stage == Stage::BUSY || stage == Stage::REPLY;
    // Waehrend Lumi noch nachdenkt, laeuft die Zeit erst ab der Antwort
    this->waiting_ = stage == Stage::BUSY;
    this->active_ = true;
    this->start_ = now;
  }

  /// assist: was Assist in diesem Zustand zeigen wuerde
  EmotionId pick(Stage stage, EmotionId assist, uint32_t now) {
    if (stage == Stage::BUSY && this->last_ != Stage::BUSY && !this->waiting_)
      this->in_reply_ = false;  // neues Gespraech
    this->last_ = stage;
    if (stage == Stage::ERROR && this->waiting_)
      this->active_ = this->waiting_ = this->in_reply_ = false;
    if (stage == Stage::BUSY || stage == Stage::ERROR)
      return assist;
    if (this->waiting_) {
      this->waiting_ = false;
      this->start_ = now;
    }
    if (this->active_ && this->timed_ && now - this->start_ >= this->duration_)
      this->active_ = false;
    if (stage == Stage::REPLY)
      return this->active_ && this->in_reply_ ? this->emotion_ : assist;
    return this->active_ && this->timed_ ? this->emotion_ : this->base_;
  }

  /// Gehoert die laufende Antwort einer Emotion aus Home Assistant?
  bool owns_reply() const { return this->active_ && this->in_reply_; }

 protected:
  EmotionId base_{NEUTRAL}, emotion_{NEUTRAL};
  bool active_{false}, timed_{false}, in_reply_{false}, waiting_{false};
  uint32_t start_{0}, duration_{0};
  Stage last_{Stage::IDLE};
};

inline EmotionState state;

}  // namespace lumi
