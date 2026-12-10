// LUMI-CUSTOM: wann hoert Lumi nach einer Antwort ohne Aktivierungswort weiter?
//
// Nur die Regeln, der Ablauf steht in packages/lumi_follow_up.yaml. Ohne ESPHome,
// damit tools/follow_up_test.cpp sie auf dem Rechner pruefen kann.
#pragma once

#include <cstdint>
#include <string>

namespace lumi {

/// Klein, ohne Satzzeichen und ohne "Lumi". Umlaute bleiben, wie sie sind.
inline std::string plain_words(const std::string &text) {
  std::string out, word;
  auto flush = [&]() {
    if (!word.empty() && word != "lumi")
      out += (out.empty() ? "" : " ") + word;
    word.clear();
  };
  for (char c : text) {
    if (c >= 'A' && c <= 'Z')
      c += 32;
    if (c == ' ') {
      flush();
    } else if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || (c & 0x80)) {
      word += c;
    }
  }
  flush();
  return out;
}

/// Beendet dieser Satz das Gespraech?
inline bool is_goodbye(const std::string &text) {
  const std::string t = plain_words(text);
  if (t.find("gute nacht") != std::string::npos)
    return true;
  // Nur als ganzer Satz: "Stopp die Musik" ist ein Befehl
  static const char *const WORDS[] = {
      "danke",     "danke schön", "dankeschön", "vielen dank", "danke das wars", "nein",
      "nein danke", "stopp",      "stop",       "ende",        "das wars",       "das war es",
      "das war alles", "tschüss", "tschüß",     "vergiss es",  "abbrechen",      "ruhe",
      "sei still", "sei leise"};
  for (const char *w : WORDS)
    if (t == w)
      return true;
  return false;
}

class FollowUp {
 public:
  /// Hoechstens so oft hintereinander, dann braucht es wieder das Aktivierungswort
  static constexpr uint8_t MAX_ROUNDS = 5;

  /// Home Assistant nimmt auf
  void listening(bool wake_word) {
    this->ours_ = this->opening_ && !wake_word;
    if (wake_word)
      this->rounds_ = 0;
    this->opening_ = this->speech_ = this->answered_ = this->replied_ = this->goodbye_ = false;
  }
  void speech() { this->speech_ = true; }
  void heard(const std::string &text) { this->goodbye_ = is_goodbye(text); }
  /// Feuert bei Ansagen und ask_question nicht, anders als der Beginn der Antwort
  void answered() { this->answered_ = true; }
  void reply(const std::string &text) {
    // Eine zweite Antwort ist eine Ansage, die dazwischenkam
    if (this->replied_ || is_goodbye(text))
      this->goodbye_ = true;
    this->replied_ = true;
  }

  /// speech_: Ohne gemeldeten Sprechbeginn wuerde die Frist mitten im Satz
  /// abbrechen. Nicht jede Spracherkennung in Home Assistant meldet ihn.
  bool due() const {
    return this->answered_ && this->speech_ && !this->goodbye_ && this->rounds_ < MAX_ROUNDS;
  }
  bool no_speech_event() const { return this->answered_ && !this->speech_; }

  void open() {
    this->answered_ = false;
    this->opening_ = true;
    this->rounds_++;
  }
  bool opening() const { return this->opening_; }
  /// Abgebrochen oder nicht faellig
  void cancel() { this->opening_ = this->answered_ = false; }

  /// Offen, aber noch hat niemand gesprochen
  bool waiting() const { return this->ours_ && !this->speech_; }
  /// Geraeusch statt Sprache: still beenden statt Fragezeichen
  bool ignores(const std::string &code) const {
    return this->ours_ && code == "stt-no-text-recognized";
  }
  uint8_t round() const { return this->rounds_; }

 protected:
  bool opening_{false}, ours_{false}, speech_{false};
  bool answered_{false}, replied_{false}, goodbye_{false};
  uint8_t rounds_{0};
};

inline FollowUp follow_up;

}  // namespace lumi
