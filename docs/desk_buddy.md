# Desk Buddy (Freenove FNK0104N)

Ein kleiner Schreibtisch-Kumpel: animiertes Roboter-Gesicht auf dem Freenove ESP32-S3 3,5" Touch-Display, dazu Uhrzeit und HA-Daten. Läuft mit ESPHome + LVGL, die Laune kommt aus Home Assistant.

**Stand 2026-12-31:** v1.6 läuft auf der Hardware. v2.0 (Lüftungsampel, Mikrofon, Sprachassistent) ist vorbereitet: Konfiguration geprüft, aber weder kompiliert noch geflasht noch in HA eingespielt. Reihenfolge zum Umsetzen: [v2.0 einspielen](#v20-einspielen).

Seit v1.1 im **Hochformat** (320×480, USB-C unten), damit Kevin Chromiks Gehäuse-Druckdateien passen: Gesicht oben, Uhrzeit, Innen- und Außenwerte darunter.

## Dateien

| Datei | Zweck |
|---|---|
| [`esphome/desk-buddy-builder.yaml`](../esphome/desk-buddy-builder.yaml) | Kurzer Stub für den Device Builder, zieht die eigentliche YAML aus diesem Repo |
| [`esphome/desk-buddy.yaml`](../esphome/desk-buddy.yaml) | ESPHome-Gerät: Display, Touch, Backlight, LED, Akku, HA-Sensoren, LVGL-Seiten |
| [`esphome/desk-buddy-audio.yaml`](../esphome/desk-buddy-audio.yaml) | Optionaler Zusatz: Mikrofon, Wake-Word, Sprachassistent, Lautsprecher, Geräusch-Reaktion |
| [`esphome/components/desk_buddy_face/`](../esphome/components/desk_buddy_face) | External Component: das Gesicht (Augen, Lider, Brauen, Mund, Blinzeln, Umschauen, Effekte) |
| [`esphome/components/st77922_touch/`](../esphome/components/st77922_touch) | External Component: Touch-Treiber für den ST77922 (Touch sitzt im Panel-Chip) |
| [`packages/desk_buddy.yaml`](../packages/desk_buddy.yaml) | HA: `sensor.desk_buddy_stimmung`, `sensor.desk_buddy_luftungsbedarf` + Test-Auswahl |

Die beiden Components zieht ESPHome direkt aus diesem Repo (`external_components`, `ref: main`). Kopieren musst du nur die YAML.

## Hardware (FNK0104N, aus Freenoves Treibercode und Schaltplan)

| Funktion | Pins / Daten |
|---|---|
| Display ST77922, 320×480, QSPI | CS 10, SCLK 12, D0 11, D1 13, D2 14, D3 9, Backlight 41 (PWM). Schreibfenster müssen auf 4 Pixel ausgerichtet sein (`draw_rounding: 4`, macht das ESPHome-Modell) |
| Touch (im ST77922) | I²C 0x55, SDA 38, SCL 39, RST 48, INT 47, 16-Bit-Register |
| Audio ES8311 | I²C 0x18 (gleicher Bus), I²S MCLK 17, BCLK 18, WS 21, DOUT 15, DIN 16, Verstärker-Enable GPIO1 (an bei LOW), analoges MEMS-Mikro am Codec |
| RGB-LED WS2812 | GPIO40 |
| Akku | ADC GPIO8, Teiler 1:2 |
| Taste | GPIO0 (Boot) |
| SD (SD_MMC 4-Bit) | CLK 5, CMD 4, D0 6, D1 7, D2 2, D3 3 |
| Speicher | 16 MB Flash, 8 MB PSRAM octal (ESP32-S3R8 laut Schaltplan) |

ESPHome kennt das Panel seit 2026.11 als `mipi_spi`-Modell `ES3C35P` (LCDwiki-Board mit demselben ST77922, CS ebenfalls GPIO10).

## Einrichten

1. **HA-Package**: `packages/desk_buddy.yaml` nach `/config/packages/` kopieren, Konfiguration prüfen, Template-Entitäten und Eingabe-Auswahl neu laden. Danach gibt es `sensor.desk_buddy_stimmung` und `input_select.desk_buddy_stimmung_test`.
2. **Secrets** in der ESPHome-`secrets.yaml` (Device Builder → Secrets): `wifi_ssid`, `wifi_password` (meist schon da) und `desk_buddy_api_key`. Den Schlüssel erzeugen, z. B. `openssl rand -base64 32` oder in PowerShell `[Convert]::ToBase64String((1..32 | % {Get-Random -Max 256}))`. OTA nutzt denselben Schlüssel.
3. **Gerät anlegen**: im Device Builder neues Gerät „desk-buddy“, Inhalt von `esphome/desk-buddy.yaml` reinkopieren, *Install → Manual download* (Factory-Image) und per USB-C mit [web.esphome.io](https://web.esphome.io) flashen. Ab dann OTA.
4. **In HA übernehmen**: Einstellungen → Geräte & Dienste → unter „Entdeckt“ den Desk Buddy hinzufügen und den `desk_buddy_api_key` als Verschlüsselungsschlüssel eingeben. Danach beim Gerät (Zahnrad/„Konfigurieren“) „Gerät darf Home-Assistant-Aktionen ausführen“ einschalten. **Solange das Gerät nicht in HA eingebunden ist, bekommt es keine Daten:** Uhrzeit bleibt `--:--`, Werte `– °C` / `– ppm`, Stimmung bleibt `entspannt`.

Der erste Build dauert ein paar Minuten (ESP-IDF + LVGL).

## Updates einspielen

**Empfohlen: Stub statt Kopie.** Im Device Builder `desk-buddy.yaml` öffnen, den ganzen Inhalt durch [`esphome/desk-buddy-builder.yaml`](../esphome/desk-buddy-builder.yaml) ersetzen (6 Zeilen `packages:`). Ab dann reicht nach jedem Merge ein **Install → Wirelessly**, der Builder holt YAML und Components selbst frisch von GitHub (`refresh: 0s`).

Wer lieber die volle YAML im Builder hat: nach jedem Merge den Inhalt von `esphome/desk-buddy.yaml` neu reinkopieren. Sonst baut der Builder die alte Version, und weil die Components bis v1.2 nur einmal am Tag neu geholt wurden (`refresh: 1d`), half auch kein neues Install.

**Prüfen, ob die neue Firmware drauf ist:** Beim Start steht für 8 s unten im Bild `v1.3 · Build 29.11. 13:07`, dauerhaft unten auf der Infoseite (lange drücken). In HA steht die Version in den Geräteinfos (Firmware), dazu `sensor.buro_desk_buddy_esphome_version` mit Build-Zeit. Im Log: `Firmware v… · Build …`. Bei jeder Änderung `fw_version` in den substitutions hochzählen.

## Bedienung

- **Gesicht antippen**: Buddy guckt kurz überrascht, HA bekommt das Event `esphome.desk_buddy_tap` (Daten: `stimmung`). Damit kannst du später z. B. das Schreibtischlicht schalten.
- **Infoleiste unten**: Uhrzeit, darunter Büro innen (Temperatur, Luftfeuchte), darunter außen (Wetter-Icon, Ecowitt-Temperatur, Wetter von `weather.forecast_home`). Icons aus Material Design Icons, nur die benötigten Glyphen werden eingebaut.
- **Lange drücken**: Infoseite mit Bürotemperatur, Luftfeuchte, Lüftungsbedarf, PM2.5, Außen, Wetter, Schreibtisch- und Server-Verbrauch. Antippen bringt dich zurück.
- **Boot-Taste**: kurz fröhlich.
- **Nachts** (Stimmung `schlaeft`) dimmt das Backlight auf 12 %, sonst 85 %. Das Backlight ist auch als `light.buro_desk_buddy_display` in HA.
- **Testen**: `input_select.desk_buddy_stimmung_test` auf einen Ausdruck stellen, zurück auf „Automatik“. Oder Aktion `esphome.desk_buddy_set_mood` mit `mood: lueften`.

## Farbe

`input_select.desk_buddy_farbe`: „Nach Gefühl“ nimmt die Farbe des Ausdrucks (Tabelle unten, z. B. rot beim Lüften, orange wenn genervt). Jede andere Auswahl färbt das Gesicht fest ein, die Ausdrücke bleiben. Das Package setzt dafür das Attribut `farbe` (Hex oder `auto`), das Gerät übernimmt es sofort, ohne neu zu flashen. Weitere Farben: im Package beim `input_select` und in der Tabelle `farben` ergänzen.

## Ausdrücke

| Stimmung | Wann (Package) | Aussehen |
|---|---|---|
| `schlaeft` | 23–6 Uhr | Augen zu, langsames Atmen, Display gedimmt |
| `lueften` | Lüftungsbedarf ≥ 95 % | rot, böse Brauen, Mundwinkel runter, schüttelt sich alle paar Sekunden |
| `genervt` | Lüftungsbedarf ≥ 60 % | orange, halb geschlossene Augen, böse Brauen, gerader Mund |
| `frierend` | Büro < 18 °C | eisblau, besorgte Brauen, zittert |
| `schwitzen` | Büro > 26 °C | gelb, besorgte Brauen, Schweißtropfen läuft |
| `muede` | 21–23 Uhr, 6–7 Uhr | Lider halb unten, gerader Mund |
| `froehlich` | sonnig oder Wochenende | „^^“-Augen, breites Grinsen |
| `entspannt` | sonst | runde Augen, kleines Lächeln |
| `ueberrascht` | beim Antippen, bei plötzlichem Krach | große Augen, hochgezogene Brauen, „O“-Mund |

Dazu kommen drei Gesichter, die nur der Sprachassistent zeigt: `zuhoeren` (grün, große Augen), `denken` (lila, Blick wandert), `sprechen` (Mund bewegt sich).

Die Reihenfolge oben ist die Priorität. Blinzeln (manchmal doppelt) und Umschauen laufen auf dem Gerät. Schwellen stehen im Package und lassen sich ohne neues Flashen ändern. Aussehen und neue Ausdrücke stehen in `desk_buddy_face.cpp` (Tabelle `MOODS`), Name in Package und `input_select` mitpflegen.

## Wenn's beim ersten Start hakt

| Symptom | Ursache / Abhilfe |
|---|---|
| Boot-Schleife, Log „PSRAM chip is not connected, or wrong PSRAM line mode“ | `psram: mode: quad` statt `octal` |
| Display bleibt schwarz oder Bild flackert/streifig, Log ok | Backlight: `light.buro_desk_buddy_display` an? Sonst die Init-Sequenz: Freenoves Werte weichen in ein paar Registern (0x70, 0x86, 0x90–0x97, 0xBA) von der LCDwiki-Sequenz im ESPHome-Modell ab. Dann den `display:`-Block durch die [Freenove-Variante](#fallback-display-mit-freenoves-init-sequenz) unten ersetzen |
| Farben falsch (blau/rot vertauscht, invertiert) | `color_order: bgr` bzw. `invert_colors: false` unter `display:` ergänzen |
| Bild steht auf dem Kopf | unter `lvgl:` `rotation: 180` ergänzen |
| Touch reagiert nicht, Log „Touch controller not ready“ | `reset_pin` testweise entfernen; I²C-Scan im Log prüfen (0x55 und 0x18 sollten da sein) |
| Touch an falscher Stelle | unter `touchscreen:` `transform:` mit `mirror_x`/`mirror_y`/`swap_xy` ergänzen. LVGL dreht die Touch-Koordinaten bei `rotation` schon mit |
| Umlaute oder Sonderzeichen als Kästchen | Zeichen fehlt in der Schrift. Die Fonts laden `glyphsets: [GF_Latin_Core]` (Umlaute, °, µ, ³) plus `glyphs: ["–…₂"]`. Neue Zeichen (z. B. in Sprüchen im Package) dort ergänzen. Der Standard `GF_Latin_Kernel` hat keine Umlaute (in v1 so gewesen) |

## Fallback: Display mit Freenoves Init-Sequenz

Aus `ST77922.cpp` in Freenoves TFT_eSPI-Fork übernommen, ohne die Standardbefehle (SLPOUT, DISPON, INVON, MADCTL, COLMOD), die ESPHome selbst schickt. Validiert gegen ESPHome 2026.11.1.

```yaml
display:
  - platform: mipi_spi
    id: lcd
    model: CUSTOM
    bus_mode: quad
    spi_id: display_qspi
    cs_pin: 10
    dimensions:
      width: 320
      height: 480
    draw_rounding: 4
    invert_colors: true
    auto_clear_enabled: false
    update_interval: never
    init_sequence:
      - [0xF1, 0x00]
      - [0x60, 0x00, 0x00, 0x00]
      - [0x65, 0x80]
      - [0x79, 0x06]
      - [0x7B, 0x00, 0x08, 0x08]
      - [0x80, 0x55, 0x62, 0x2F, 0x17, 0xF0, 0x52, 0x70, 0xD2, 0x52, 0x62, 0xEA]
      - [0x81, 0x26, 0x52, 0x72, 0x27]
      - [0x84, 0x92, 0x25]
      - [0x87, 0x10, 0x10, 0x58, 0x00, 0x02, 0x3A]
      - [0x88, 0x00, 0x00, 0x2C, 0x10, 0x04, 0x00, 0x00, 0x00, 0x01, 0x01, 0x01, 0x01, 0x01, 0x00, 0x06]
      - [0x89, 0x00, 0x00, 0x00]
      - [0x8A, 0x13, 0x00, 0x2C, 0x00, 0x00, 0x2C, 0x10, 0x10, 0x00, 0x3E, 0x19]
      - [0x8B, 0x15, 0xB1, 0xB1, 0x44, 0x96, 0x2C, 0x10, 0x97, 0x8E]
      - [0x8C, 0x1D, 0xB1, 0xB1, 0x44, 0x96, 0x2C, 0x10, 0x50, 0x0F, 0x01, 0xC5, 0x12, 0x09]
      - [0x8D, 0x0C]
      - [0x8E, 0x33, 0x01, 0x0C, 0x13, 0x01, 0x01]
      - [0xB3, 0x00, 0x30]
      - [0xF1, 0x00]
      - [0x71, 0xD0]
      - [0xBE, 0x26, 0x00, 0x9D]
      - [0x70, 0x01, 0xA0, 0x11, 0x40, 0xE0, 0x00, 0x11, 0x69, 0x11, 0x00, 0x00, 0x1A]
      - [0x90, 0x04, 0x04, 0x55, 0x74, 0x00, 0x40, 0x43, 0x27, 0x27]
      - [0x91, 0x04, 0x04, 0x55, 0x75, 0x00, 0x40, 0x42, 0x27, 0x27]
      - [0x92, 0x04, 0x44, 0x55, 0xC0, 0x06, 0x00, 0x07, 0x05, 0x90, 0x27]
      - [0x93, 0x04, 0x43, 0x11, 0x00, 0x00, 0x00, 0x00, 0x05, 0x90, 0x27]
      - [0x94, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00]
      - [0x95, 0x96, 0x16, 0x00, 0x00, 0xFF]
      - [0x96, 0x44, 0x53, 0x03, 0x12, 0x23, 0x24, 0x06, 0x05, 0x94, 0x27, 0x00, 0x44]
      - [0x97, 0x44, 0x53, 0x47, 0x56, 0x20, 0x20, 0x02, 0x01, 0x94, 0x27, 0x00, 0x44]
      - [0xBA, 0x55, 0x94, 0x2D, 0x94, 0x27]
      - [0x9A, 0x40, 0x00, 0x06, 0x00, 0x00, 0x00, 0x00]
      - [0x9B, 0x00, 0x00, 0x06, 0x00, 0x00, 0x00, 0x00]
      - [0x9C, 0x5C, 0x12, 0x00, 0x00, 0x10, 0x12, 0x00, 0x00, 0x10, 0x02, 0x00, 0x00, 0x00]
      - [0x9D, 0x8A, 0x51, 0x00, 0x00, 0x00, 0x80, 0x1E, 0x01]
      - [0x9E, 0x51, 0x00, 0x00, 0x00, 0x80, 0x1E, 0x01]
      - [0xB4, 0x1D, 0x1C, 0x1E, 0x0B, 0x14, 0x02, 0x13, 0x09, 0x1E, 0x00, 0x1E, 0x10]
      - [0xB5, 0x1D, 0x1C, 0x1E, 0x0A, 0x15, 0x03, 0x11, 0x08, 0x1E, 0x01, 0x1E, 0x12]
      - [0xB6, 0x77, 0x77, 0x00, 0x0A, 0xFF, 0x0A, 0xFF]
      - [0x86, 0xCD, 0x04, 0xB1, 0x02, 0x58, 0x12, 0x58, 0x0C, 0x13, 0x01, 0xA5, 0x00, 0xA5, 0xA5]
      - [0xB7, 0x07, 0x0A, 0x0E, 0x06, 0x05, 0x03, 0x2B, 0x03, 0x03, 0x42, 0x07, 0x10, 0x10, 0x2E, 0x3F, 0x0D]
      - [0xB8, 0x07, 0x0A, 0x0D, 0x05, 0x05, 0x02, 0x2B, 0x02, 0x03, 0x42, 0x06, 0x10, 0x0F, 0x2E, 0x3F, 0x0D]
      - [0xB9, 0x23, 0x23]
      - [0xBF, 0x10, 0x14, 0x14, 0x0B, 0x0B, 0x0B]
      - [0xF2, 0x00]
      - [0x73, 0x04, 0xDA, 0x12, 0x54, 0x47]
      - [0x77, 0x6B, 0x5B, 0xFD, 0xC3, 0xC5]
      - [0x7A, 0x15, 0x27]
      - [0x7B, 0x04, 0x57]
      - [0x7E, 0x01, 0x0E]
      - [0xBF, 0x36]
      - [0xE3, 0x40, 0x40]
      - [0xF0, 0x00]
      - [0xD0, 0x00]
```

## Versionen

| Version | Datum | Änderung |
|---|---|---|
| 1.0 | 2026-11-29 | erste Version, Querformat |
| 1.1 | 2026-11-29 | Hochformat 320×480 (USB-C unten) für Kevin Chromiks Gehäuse |
| 1.2 | 2026-11-29 | Umlaute und Sonderzeichen in den Schriften |
| 1.3 | 2026-11-29 | Firmware-Anzeige (Start, Infoseite, HA), Components bei jedem Build frisch, Builder-Stub |
| 1.4 | 2026-11-29 | Sprechblase oben entfernt, Gesichtsfarbe per `input_select.desk_buddy_farbe` (fest oder „Nach Gefühl“), Infoleiste mit mehr Kontrast (schwarz, Werte weiß, fett, größer) |
| 1.5 | 2026-11-29 | Infoleiste dreizeilig: Uhrzeit / innen Temperatur + Luftfeuchte / außen Wetter-Icon (MDI), Temperatur, Wetter. Dezimalkomma. CO₂ nur noch auf der Infoseite und über die Gesichtsfarbe |
| 1.6 | 2026-12-01 | CO₂, Temperatur, Luftfeuchte und PM2.5 aus dem neuen Büro-ALPSTUGA per Matter (`sensor.buro_buro_luftgutesensor_*`), Package angepasst |

| 2.0 | vorbereitet 2026-12-31 | Lüftungsampel statt CO₂, optionaler Audio-Zusatz (Sprachassistent, Geräusch-Reaktion, Lautsprecher), drei neue Gesichter |

## Lüftungsampel (statt CO₂)

Die CO₂-Werte des ALPSTUGA sind für die Laune zu ungenau, und ein zusätzlicher Sensor passt nicht mehr ins vorhandene Gehäuse. Deshalb rechnet HA einen Lüftungsbedarf aus dem, was schon da ist: `sensor.desk_buddy_luftungsbedarf`, 0 bis 100 %.

| Lage | Wirkung | Zeit |
|---|---|---|
| Fenster zu, Schreibtisch in Betrieb und jemand zuhause | steigt | 0 → 100 % in 120 min |
| Fenster offen (`binary_sensor.homeatic_ip_drehgriff_buro_…`) | sinkt | 100 → 0 % in 10 min |
| Fenster zu, niemand am Platz | sinkt langsam | 100 → 0 % in 300 min |

Ab 60 % (nach ca. 72 min) guckt der Buddy genervt, ab 95 % (ca. 114 min) will er gelüftet werden.

- **Es ist eine Schätzung, keine Messung.** Die 120 min gehen von rund 35 m³ Raum und einer Person aus (grob 20 l CO₂ pro Stunde, also etwa 500 ppm Anstieg pro Stunde ohne Luftwechsel). Andere Raumgröße: `min_voll` im gleichen Verhältnis ändern. Besuch oder eine offene Bürotür kennt die Rechnung nicht.
- **`watt_belegt` (40 W) ist geraten.** Einmal den Verbrauch `sensor.buro_schreibtisch_verbrauch_leistung` im Standby und beim Arbeiten ablesen und den Wert dazwischen setzen.
- Gekippt zählt wie offen, falls der Drehgriff das als „offen“ meldet. Kippen lüftet langsamer, dann eher `min_leer: 30`.
- Alle Werte stehen oben im Package unter `variables`. Ändern, Template-Entitäten neu laden, fertig, kein Flashen.

VOC gibt es im Büro nicht. PM2.5 vom ALPSTUGA taugt nicht als Ersatz: Feinstaub sagt nichts über verbrauchte Luft.

## Audio und Sprache

Zusatzdatei [`esphome/desk-buddy-audio.yaml`](../esphome/desk-buddy-audio.yaml), im Builder-Stub per Raute zu- und abschaltbar.

**Ablauf:** Wake-Word wird auf dem ESP32 erkannt → erst dann geht Ton an HA → Spracherkennung (HA Cloud) → Assistent → Sprachausgabe (HA Cloud) → Lautsprecher am Buddy. Das Gesicht zeigt Zuhören, Nachdenken und Sprechen. Doppelklick auf die Boot-Taste startet ohne Wake-Word.

**Zwei Wake-Words, zwei Assistenten.** „Okay Nabu“ und „Hey Jarvis“ sind eingebaut („Alexa“ nicht, im Büro steht ein Echo Dot). Im Gerät in HA lassen sich zwei Wake-Words mit je einem Assistenten belegen. Vorschlag:

| Wake-Word | Assistent | Wofür |
|---|---|---|
| Okay Nabu | Home Assistant (lokal) | Licht, Jalousie, Werte: schnell und ohne API-Kosten |
| Hey Jarvis | Claude (`conversation.claude_conversation`) | freie Fragen, Zusammenhänge |

**Claude:** Die Anthropic-Integration liefert einen Gesprächsagenten für Assist und kann freigegebene Geräte steuern ([HA-Doku](https://www.home-assistant.io/integrations/anthropic/)). Spracherkennung und Sprachausgabe kommen nicht von ihr, das macht HA Cloud. Die Pipeline „Claude“ gibt es schon. Es ist Claude über die API: Er kennt das Haus über HA, aber nicht die Chats und Threads aus dem Projekt. Jede Frage kostet API-Guthaben.

**Entitäten** (Präfix `buro_desk_buddy_`): Schalter *Wake-Word* und *Geräusch-Reaktion*, Sensor *Geräuschpegel*, Regler *Schreck-Schwelle*, Media-Player *Lautsprecher*. Sind beide Schalter aus, ist das Mikrofon aus.

**Geräusch-Reaktion:** Springt der Pegel um mehr als die Schreck-Schwelle (Standard 22 dB) über den Grundpegel, guckt der Buddy überrascht und HA bekommt `esphome.desk_buddy_geraeusch`. Nicht, solange er schläft oder selbst spricht. Der Geräuschpegel ist in dBFS (0 = Vollausschlag), keine geeichten dB(A).

**Grenzen:**
- Ein Mikro, keine Echounterdrückung: Während der Antwort hört er nicht zu. Musik im Raum stört.
- Die HA-Cloud-Spracherkennung war beim Phase-10-Abend am Tisch mit mehreren Leuten unbrauchbar. Allein am Schreibtisch sollte es besser gehen, das muss der Test zeigen.
- Der Lautsprecher muss am SPK-Anschluss des Boards hängen.

## v2.0 einspielen

In dieser Reihenfolge, jede Stufe läuft für sich:

1. **HA-Package:** `packages/desk_buddy.yaml` nach `/config/packages/`, Konfiguration prüfen, Template-Entitäten neu laden. `sensor.desk_buddy_luftungsbedarf` muss existieren. Dann `watt_belegt` anpassen.
2. **Firmware ohne Audio:** PR mergen, im Device Builder *Install → Wirelessly*. Unten steht beim Start `v2.0`, die Infoseite zeigt „Lüften“ statt „CO₂ Büro“.
3. **Audio dazu:** im Stub im Builder den Block `files:` aus [`desk-buddy-builder.yaml`](../esphome/desk-buddy-builder.yaml) übernehmen, die Raute vor `desk-buddy-audio.yaml` entfernen, neu installieren.
4. **Lautsprecher:** in HA am Media-Player eine kurze Ansage abspielen.
5. **Mikrofon:** *Geräuschpegel* beobachten: in Ruhe deutlich niedriger als beim Reden. Klatschen → überraschtes Gesicht.
6. **Sprache:** Pipelines zuweisen, „Okay Nabu, wie warm ist es im Büro?“, danach „Hey Jarvis, …“.

| Symptom | Abhilfe |
|---|---|
| Wake-Word reagiert kaum | `mic_gain` 24DB → 30DB oder 36DB |
| Aussetzer oder verzerrte Aufnahme | `mic_gain` → 18DB |
| Kein Ton, Log ok | Lautsprecher am SPK-Anschluss? GPIO1 muss beim Abspielen LOW sein |
| Neustarts oder Ruckeln mit Audio | Raute wieder vor die Audio-Datei, neu installieren, Log aufheben |

Quellen für die Audio-Werte: Freenoves `Sketch_07.2_Echo` und der [3,5"-Schaltplan](https://github.com/Freenove/Freenove_ESP32_S3_Display); dieselben Pins nutzt [ein Sprachassistent für genau dieses Board](https://github.com/Beast12/jarvis-voice-assistant-freenove) (eigene Firmware, nicht ESPHome).

## Plan v2 (Weihnachtsurlaub 2026)

Mit Carsten am 2026-12-02 abgestimmt. Stand 2026-12-31: Geräusch-Reaktion und Sprachbefehle sind in v2.0 vorbereitet (oben). **Offen:** Touch-Gesten, Husten-Erkennung, feste Blickrichtung bei Geräuschen.

### 1. Touch-Gesten

| Geste | Reaktion |
|---|---|
| 1× tippen | „Aua!“: kurz beleidigt/genervt, Augen zusammenkneifen. Wartet ~0,3 s, ob ein zweiter Tipp kommt |
| 2× tippen | Infoseite öffnen/schließen |
| Langsam übers Display streichen | Streicheln: Augen genießerisch zu, danach fröhlich |
| Lange drücken | wie bisher bzw. neu belegen |

Umsetzung: LVGL-Events auf `face_area` (`on_click` mit Zähler + Timer für Doppeltipp, `on_pressing` mit Bewegungsstrecke/-tempo für Streicheln; schnelles Wischen ≠ Streicheln). Touch-Polling ggf. von 50 auf 20–30 ms. Jede Geste zusätzlich als HA-Event (`esphome.desk_buddy_tap`, `…_double_tap`, `…_pet`).

### 2. Geräusch-Reaktion

- Mikro am ES8311 (I2S DIN GPIO16, MCLK 17, BCLK 18, WS 21), in ESPHome `i2s_audio` + `microphone` + `sound_level`-Sensor (Peak/RMS in dB)
- Laut und plötzlich (Peak deutlich über gleitendem Grundpegel) -> erschrecken: große Augen, kurzes Zusammenzucken, dann zurück zur Laune
- Grobe Unterscheidung per Heuristik: einzelner scharfer Peak = eher Tür/Knall, mehrere kurze Stöße in ~1 s = eher Husten („Gesundheit!“-Blick). Kein echter Klassifikator
- Schwellen als `number`-Entitäten in HA einstellbar, Schalter „Geräusch-Reaktion“ (z. B. nachts aus)
- **Blickrichtung:** Das Board hat nur ein Mikro (ES8311 mono), Richtung ist damit nicht messbar. Stattdessen: einstellbare feste Richtung (z. B. zur Bürotür) oder Auslöser aus HA (Türkontakt/Bewegungsmelder im Büro) -> `look()` in diese Richtung

## Ideen für später

- „Pling“ oder Ansage beim Lüften (über den Lautsprecher aus dem Audio-Zusatz)
- Kalender-Termine, Karl-Status, Ladestand der Autos
- Status-LED passend zur Stimmung
