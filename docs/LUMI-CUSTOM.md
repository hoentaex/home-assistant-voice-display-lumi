# Lumi: eigene Firmware

Dieser Fork basiert auf
[mohoel/home-assistant-voice-display](https://github.com/mohoel/home-assistant-voice-display),
Stand v0.5.14. Änderungen an Original-Dateien sind mit `# LUMI-CUSTOM:` markiert:

```bash
grep -rn "LUMI-CUSTOM" --include="*.yaml" .
```

## Unterschiede zum Original

- **Keine Updates aus den Original-Releases.** `packages/update.yaml` wird in
  `lumi.yaml` nicht mehr eingebunden, sonst könnte Home Assistant die eigene
  Firmware überschreiben. Die Entität `update.*_firmware` entfällt dadurch.
- **Eigene Versionsnummer** (`0.5.14-lumi.N`), damit in Home Assistant sichtbar
  ist, welche Firmware läuft.
- **Gesicht mit Emotionen** (wenn als Standby-Seite „Face“ gewählt ist):

  | Emotion | Wann |
  |---|---|
  | `neutral` | Ruhe, mit den Marotten des Originals |
  | `listening` | Lumi hört zu |
  | `thinking` | Anfrage wird verarbeitet |
  | `talking` | Sprachausgabe läuft |
  | `happy` | Aktion erledigt (statt des grünen Gesichts) |
  | `confused` | nicht verstanden oder Fehler (statt Fragezeichen und Warndreieck) |
  | `sleepy` | kurze Antwort (bis 45 Zeichen) mit „Nacht“, mit Zipfelmütze |
  | `weather_sunny`, `weather_cloudy`, `weather_rain`, `weather_snow`, `weather_fog` | Home Assistant ruft `show_weather` auf (statt Symbol und Temperatur) |

  Ist Home Assistant nicht erreichbar, erscheint weiterhin das WLAN-Symbol.
  Für Wetterlagen ohne Gesicht, etwa eine klare Nacht, bleibt es bei Symbol und
  Temperatur. Die Zuordnung steht in `weather_emotion()` in `lumi/emotions.h`.
- **Emotion aus Home Assistant**, siehe [Steuerung](#steuerung-aus-home-assistant).
- **Nachhören:** Nach einer Antwort hört Lumi 3 Sekunden ohne Aktivierungswort
  weiter zu, siehe [Nachhören](#nachhören).
- **Größerer CPU-Cache** (`packages/lumi_performance.yaml`). Vorher verwarf die
  Aktivierungswort-Erkennung regelmäßig Audiodaten. Gemessen je 100 s nach dem
  Start, Ruhegesicht, zwei aktive Wörter:

  | | vorher | nachher |
  |---|---|---|
  | Warnungen, Display an (rund 26 s) | 55 | 1 |
  | Warnungen, Display aus (rund 67 s) | 22 | 0 |
  | Freier Heap | 161 kB | 113 kB |

  Beim Wechsel zu `sleepy` oder einem Wettergesicht kommen noch ein bis zwei
  Warnungen vor, danach nur vereinzelt. Neue Gesichter deshalb auf dem Gerät
  prüfen (Warnung „ring buffer“ im Log).
- **Korrektur:** Die Marotte „Lachen“ hatte im Original die Dauer 0 und war nie
  zu sehen.

Gerätename, Modell-IDs der Aktivierungswörter und Entitätsnamen bleiben
unverändert. Daran hängen die Entity-IDs und die im Gerät gespeicherten
Einstellungen.

## Steuerung aus Home Assistant

- **`select.*_emotion`**: dauerhafte Emotion, bleibt auch nach einem Neustart.
- **`esphome.*_set_emotion`** mit `emotion` und `duration_s`: Emotion auf Zeit,
  danach wieder die dauerhafte. `duration_s: 0` wirkt wie das Select.

| Lumi | zeigt |
|---|---|
| hört zu, denkt nach, meldet einen Fehler | immer das Gesicht von Assist |
| antwortet | die Emotion aus Home Assistant, wenn sie in diesem Gespräch gesetzt wurde, sonst das Gesicht von Assist |
| ruht | die Emotion auf Zeit, sonst die dauerhafte |

- Setzt Home Assistant die Emotion, während Lumi nachdenkt, läuft die Zeit erst
  ab der Antwort.
- Eine Emotion auf Zeit weckt das Display, höchstens für die eingestellte
  Standby-Zeit. Eine dauerhafte lässt es dunkel.
- Das gilt nur mit „Face“ als Standby-Seite.

Beispiele zum Kopieren liegen in [`docs/ha-examples/`](ha-examples).

## Nachhören

Wer innerhalb von 3 Sekunden nach der Antwort weiterspricht, braucht kein
Aktivierungswort. Sagt niemand etwas, geht Lumi ohne Ton und ohne Fehlergesicht in
die Ruhe zurück. Zum Ausschalten gibt es den Schalter „Follow-up Listening“.

- **Ende des Gesprächs:** „Danke“, „Stopp“, „Das war's“ und ähnliche Sätze
  (`is_goodbye()` in `lumi/follow_up.h`), „Gute Nacht“ oder ein Tippen. Auf „Danke“
  antwortet Lumi noch, hört danach aber nicht weiter zu.
- **Höchstens fünfmal** hintereinander (`MAX_ROUNDS`), damit ein Fernseher kein
  endloses Gespräch führt.
- **Nicht nach Ansagen** aus Home Assistant und nur mit „Wake Word Engine: On
  Device“.
- Ein angezeigter Messwert weicht nach der Antwort dem zuhörenden Gesicht.
- Endet die Antwort mit einem Fragezeichen, hört wie im Original Home Assistant
  von sich aus weiter zu. Dafür gelten die 3 Sekunden nicht.

Die Zeit steht als `lumi_follow_up_time` in `packages/lumi_follow_up.yaml`.

Home Assistant muss melden, dass jemand spricht, sonst würde die Frist mitten im Satz
abbrechen. Eine Spracherkennung, die das Satzende selbst bestimmt, meldet das nicht
(in Home Assistant 2026.12 die neue Cloud-Erkennung aus den Labs). Dann bleibt das
Nachhören aus, und im Log steht „Sprechbeginn wurde nicht gemeldet“.

Regeln prüfen, wenn sich `lumi/follow_up.h` geändert hat:

```bash
clang++ -std=c++20 -Ilumi tools/follow_up_test.cpp -o /tmp/lumi-test && /tmp/lumi-test
```

## Einrichten

ESPHome läuft in einer eigenen Umgebung, mit derselben Version wie das
Release v0.5.14 auf dem Gerät:

```bash
uv venv --python 3.13 ~/.venvs/esphome-lumi
```

```bash
uv pip install --python ~/.venvs/esphome-lumi/bin/python pip esphome==2026.10.2
```

`secrets.yaml` liegt nur lokal und steht in `.gitignore`. Sie braucht
`api_encryption_key`, `ota_password` und `ap_password`.

**Keine WLAN-Daten eintragen.** Das Gerät hat sie seit der Ersteinrichtung
gespeichert und behält sie bei einem OTA-Update. Mit einkompilierter SSID würde
ESPHome die gespeicherten Daten nicht mehr finden.

## Kompilieren

Der Build-Ordner liegt außerhalb des Projekts, weil ESP-IDF mit Leerzeichen im
Pfad nicht zuverlässig baut.

```bash
ESPHOME_DATA_DIR="$HOME/.cache/esphome-lumi" ~/.venvs/esphome-lumi/bin/esphome compile lumi.yaml
```

## Emotionen anpassen

| Datei | Inhalt |
|---|---|
| `lumi/emotions.h` | Parametersätze, Zuordnung der Wetterlagen |
| `lumi/face_deco.h` | Sonne, Wolke, Tropfen, Flocken, Nebel, Zipfelmütze |
| `lumi/face_engine.h` | Übergänge und Zeichnen |
| `lumi/emotion_state.h` | Vorrang zwischen Assist und Home Assistant |
| `packages/lumi_emotions.yaml` | welcher Zustand welche Emotion zeigt |
| `packages/lumi_control.yaml` | Select und Aktion für Home Assistant |

### Neue Emotion hinzufügen

Beispiel: ein Gesicht `weather_lightning` für Gewitter.

1. **Nummer:** in `lumi/emotions.h` in `EmotionId` direkt vor `EMOTION_COUNT`
   eintragen. Nicht dazwischen, sonst verschieben sich die Nummern in der
   Vorschau.

   ```cpp
   WEATHER_FOG,
   WEATHER_LIGHTNING,
   EMOTION_COUNT
   ```

2. **Parametersatz:** in `EMOTIONS` als letzte Zeile anfügen. Am einfachsten eine
   ähnliche Zeile kopieren und ändern. Die Bedeutung der Spalten steht darüber in
   `struct Emotion`. Den Übergang von und zu anderen Gesichtern macht die Engine.

   ```cpp
   {"weather_lightning", 0xCBB2FF, 0.92f, 0.92f, 1.00f, 1.00f, 36, 0.00f, 0, 20, 5, 50, 16, 0, -8, 0, 0.0f, 0, 2, 0, 70, true, false, false, DECO_RAIN},
   ```

3. **Auslöser**, je nach Emotion:
   - Wetter: in `weather_emotion()` die Wetterlagen aus Home Assistant zuordnen,
     hier `lightning` und `lightning-rainy`.
   - Zustand von Assist: in `packages/lumi_emotions.yaml`.
   - Nur aus Home Assistant: nichts weiter nötig.

4. **Auswahl:** in `packages/lumi_control.yaml` den Namen **hinten** an `options`
   anhängen. Das Gerät speichert die Position, nicht den Namen.

5. **Vorschau:** in `tools/face_preview/preview.py` eine Zeile in `SCENES`
   ergänzen. `5, 3` und die Nummer aus Schritt 1 (gezählt ab 0) zeigen jede
   beliebige Emotion, die letzte Zahl ist die Dauer in Takten zu 33 ms.

   ```python
   ("weather_lightning", 5, 3, 12, 110),
   ```

6. **Doku:** Tabelle oben, beide READMEs, `docs/faces` und die Listen in
   `docs/ha-examples`.

**Neues gezeichnetes Element** (zum Beispiel ein Blitz): Nummer in `DecoId`
(`lumi/emotions.h`), Farben in `begin_()` und Bewegung in `step_()`
(`lumi/face_deco.h`). Es gibt zehn runde Flächen und drei Linien, die sich alle
Elemente teilen. Runde Flächen neben dem Gesicht sind günstig. Schräge Linien und
alles, was an den Augen vorbeizieht, kosten viel Rechenzeit.

### Prüfen

**Vorschau ohne Gerät**, nach mindestens einem `esphome compile`. Sie nutzt den
echten Animations-Code und schreibt ein Video, ein Übersichtsbild und je Gesicht
ein Bild (Ordner `faces`, für die README nach `docs/faces` kopieren):

```bash
~/.venvs/esphome-lumi/bin/python tools/face_preview/preview.py ~/Desktop/lumi-vorschau
```

**Vorrangregeln**, wenn sich `lumi/emotion_state.h` geändert hat:

```bash
clang++ -std=c++20 -Ilumi tools/emotion_state_test.cpp -o /tmp/lumi-test && /tmp/lumi-test
```

**Auf dem Gerät**, nach dem Flashen. Das Skript zeigt die Gesichter nacheinander
und zählt, wie oft die Aktivierungswort-Erkennung Audiodaten verworfen hat. Ziel
ist 0, beim Wechsel sind 1 bis 2 üblich. Werden es mehr, das Gesicht vereinfachen.

```bash
~/.venvs/esphome-lumi/bin/python tools/measure_faces.py lumi-XXXXXX.local sleepy weather_snow
```

### Für später vorgemerkt

- Eigenes Gesicht für Gewitter (`lightning`, `lightning-rainy`), bisher Regen
- Eigenes Gesicht für die klare Nacht (`clear-night`), bisher Symbol und
  Temperatur

## Flashen per WLAN (OTA)

`--device` ist nötig, weil das Gerät seine MAC-Endung an den Namen hängt.
`lumi-XXXXXX.local` durch den eigenen Namen oder die IP-Adresse ersetzen.

```bash
ESPHOME_DATA_DIR="$HOME/.cache/esphome-lumi" ~/.venvs/esphome-lumi/bin/esphome upload lumi.yaml --device lumi-XXXXXX.local
```

Beim Flashen prüft das Gerät das OTA-Passwort der **laufenden** Firmware, nicht
das der neuen.

### Schlüssel wechseln

API-Key und OTA-Passwort der Original-Firmware stehen öffentlich in
`secrets.public.yaml`. Reihenfolge für eigene Werte:

1. Eigene Firmware mit den Original-Werten flashen und prüfen.
2. Neue Werte in `secrets.yaml` eintragen und kompilieren.
3. Nur für den Upload `ota_password` in `secrets.yaml` auf den **alten** Wert
   stellen und `esphome upload` ausführen (nicht `run`, das würde neu
   kompilieren). Danach den neuen Wert wieder eintragen.
4. In Home Assistant den neuen API-Key eingeben, sobald die
   ESPHome-Integration danach fragt. Das Gerät nicht löschen, dann bleiben die
   Entity-IDs erhalten.

## Zurück zur Original-Firmware

**Per WLAN:** `docs/firmware.ota.bin` ist das Original-Release. Das Image enthält
wieder den öffentlichen API-Key. Nach einem Schlüsselwechsel muss er in Home
Assistant neu eingegeben werden.

```bash
~/.venvs/esphome-lumi/bin/esphome upload lumi.yaml --file docs/firmware.ota.bin --device lumi-XXXXXX.local
```

**Per USB**, falls das Gerät nicht mehr ins WLAN kommt: den
[Web-Installer](https://mohoel.github.io/home-assistant-voice-display/) in
Chrome öffnen. Wird dabei der Speicher gelöscht, müssen WLAN und Einstellungen
neu gesetzt werden.

## Upstream übernehmen

Einmalig, falls `git remote -v` kein `upstream` zeigt:

```bash
git remote add upstream https://github.com/mohoel/home-assistant-voice-display.git
```

1. Neuen Stand holen und ansehen. Ohne Ausgabe gibt es nichts zu übernehmen.

   ```bash
   git fetch upstream
   ```

   ```bash
   git log --oneline HEAD..upstream/main
   ```

2. In einem eigenen Branch zusammenführen:

   ```bash
   git switch -c upstream-test lumi-custom
   ```

   ```bash
   git merge upstream/main
   ```

3. Bei Konflikten die mit `LUMI-CUSTOM` markierten Stellen behalten und die
   Neuerungen des Originals darum herum übernehmen. Mit `git merge --abort` geht
   es zurück zum Anfang.

4. Prüfen:
   - Sind alle Markierungen noch da (`grep` ganz oben)?
   - Ist `packages/update.yaml` in `lumi.yaml` weiterhin nicht eingebunden?
   - Versionsnummer in `lumi.yaml` anpassen, zum Beispiel `0.5.15-lumi.1`.
   - Wurde das neue Release mit einer anderen ESPHome-Version gebaut? Maßgeblich
     ist das Image, die Angabe in `release.yml` war bei v0.5.14 veraltet:

     ```bash
     strings docs/firmware.ota.bin | grep -oE '202[0-9]\.[0-9]+\.[0-9]+' | sort -u
     ```
   - Kompilieren, Vorschau ansehen, flashen und die Gesichter messen.

5. Wenn alles läuft, übernehmen:

   ```bash
   git switch lumi-custom
   ```

   ```bash
   git merge upstream-test
   ```

**Getestet am 10.12.2026:** `upstream/main` enthielt nichts Neues. Zur Probe
wurden die eigenen Änderungen deshalb auf v0.5.10, v0.5.12 und v0.5.13 gesetzt und
jeweils mit dem Stand von v0.5.14 zusammengeführt. Das ging ohne Konflikte, das
Ergebnis war jedes Mal identisch mit diesem Branch.
