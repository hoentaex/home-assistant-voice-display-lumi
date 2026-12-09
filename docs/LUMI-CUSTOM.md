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

  Ist Home Assistant nicht erreichbar, erscheint weiterhin das WLAN-Symbol.
- **Größerer CPU-Cache** (`packages/lumi_performance.yaml`). Vorher verwarf die
  Aktivierungswort-Erkennung regelmäßig Audiodaten. Gemessen je 100 s nach dem
  Start, Ruhegesicht, zwei aktive Wörter:

  | | vorher | nachher |
  |---|---|---|
  | Warnungen, Display an (rund 26 s) | 55 | 1 |
  | Warnungen, Display aus (rund 67 s) | 22 | 0 |
  | Freier Heap | 161 kB | 113 kB |

- **Korrektur:** Die Marotte „Lachen“ hatte im Original die Dauer 0 und war nie
  zu sehen.

Gerätename, Modell-IDs der Aktivierungswörter und Entitätsnamen bleiben
unverändert. Daran hängen die Entity-IDs und die im Gerät gespeicherten
Einstellungen.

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

- `lumi/emotions.h`: Parametersätze, dort steht auch, wie eine neue dazukommt
- `packages/lumi_emotions.yaml`: welcher Zustand welche Emotion zeigt
- `lumi/face_engine.h`: Übergänge und Zeichnen

Vorschau ohne Gerät, nach mindestens einem `esphome compile`. Sie nutzt den
echten Animations-Code und schreibt ein Video und ein Übersichtsbild:

```bash
~/.venvs/esphome-lumi/bin/python tools/face_preview/preview.py ~/Desktop/lumi-vorschau
```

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

```bash
git fetch upstream
```

```bash
git merge upstream/main
```

Danach die mit `LUMI-CUSTOM` markierten Stellen prüfen und neu kompilieren.
