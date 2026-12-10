// Prueft die Regeln fuer das Nachhoeren (lumi/follow_up.h) auf dem Rechner.
//   clang++ -std=c++20 -Ilumi tools/follow_up_test.cpp -o /tmp/lumi-test && /tmp/lumi-test
#include <cstdio>

#include "follow_up.h"

static int failed = 0;
static void check(bool ok, const char *what) {
  printf("%s %s\n", ok ? "ok    " : "FEHLER", what);
  failed += !ok;
}

static void talk(lumi::FollowUp &f, const char *request, const char *answer) {
  f.speech();
  f.heard(request);
  f.answered();
  f.reply(answer);
}

int main() {
  using lumi::is_goodbye;
  check(is_goodbye("Danke, Lumi!"), "Danke, Lumi beendet");
  check(is_goodbye("Das war's."), "Das war's beendet");
  check(is_goodbye("Tschüss"), "Tschüss beendet");
  check(is_goodbye("Lumi, gute Nacht."), "Gute Nacht beendet");
  check(!is_goodbye("Regnet es heute Nacht?"), "heute Nacht beendet nicht");
  check(!is_goodbye("Stopp die Musik"), "Stopp die Musik beendet nicht");
  check(!is_goodbye(""), "leer beendet nicht");

  {
    lumi::FollowUp f;
    f.listening(true);
    check(!f.due() && !f.waiting(), "erstes Zuhoeren ist kein Nachhoeren");
    talk(f, "Wie warm ist es?", "22 Grad");
    check(f.due(), "nach einer Antwort faellig");
    f.open();
    check(!f.due() && f.opening(), "nur einmal je Antwort");
    f.listening(false);
    check(f.waiting() && !f.opening(), "offen und wartet");
    check(f.ignores("stt-no-text-recognized"), "nichts verstanden bleibt still");
    check(!f.ignores("not-connected"), "echte Fehler nicht");
    check(!f.due(), "Stille fuehrt nicht zur naechsten Runde");
    talk(f, "Danke", "Gerne!");
    check(!f.waiting() && !f.due(), "Danke beendet das Gespraech");
  }
  {
    lumi::FollowUp f;
    f.listening(true);
    int rounds = 0;
    for (talk(f, "a", "b"); f.due() && rounds < 50; rounds++) {
      f.open();
      f.listening(false);
      talk(f, "a", "b");
    }
    check(rounds == lumi::FollowUp::MAX_ROUNDS, "Grenze der Runden");
    f.listening(true);
    talk(f, "a", "b");
    check(f.due(), "Aktivierungswort zaehlt neu");
  }
  {
    lumi::FollowUp f;
    f.reply("Die Waschmaschine ist fertig.");
    check(!f.due(), "Ansage loest nichts aus");
    f.listening(false);
    check(!f.waiting() && !f.ignores("stt-no-text-recognized"), "Rueckfrage aus Home Assistant bleibt, wie sie ist");
    f.speech();
    f.heard("ja");
    check(!f.due(), "ask_question loest nichts aus");
  }
  {
    lumi::FollowUp f;
    f.listening(true);
    f.heard("a");
    f.answered();
    f.reply("b");
    check(!f.due() && f.no_speech_event(), "ohne gemeldeten Sprechbeginn nie");
    f.listening(true);
    talk(f, "a", "b");
    f.reply("Ansage");
    check(!f.due(), "Ansage dazwischen");
    f.listening(true);
    talk(f, "a", "b");
    f.cancel();
    check(!f.due(), "Tippen beendet");
    f.listening(true);
    talk(f, "Ich gehe schlafen", "Gute Nacht, schlaf gut!");
    check(!f.due(), "Antwort Gute Nacht");
    f.listening(true);
    talk(f, "a", "b");
    f.open();
    f.listening(true);
    check(!f.waiting(), "Aktivierungswort gewinnt");
  }
  return failed != 0;
}
