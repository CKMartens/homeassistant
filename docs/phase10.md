# Phase 10 in Home Assistant – Installation

Stand 18.12.2026. Dateien im Repo:

| Datei | Ziel in HA |
|---|---|
| [`packages/phase10.yaml`](../packages/phase10.yaml) | `/config/packages/phase10.yaml` |
| [`custom_sentences/de/phase10.yaml`](../custom_sentences/de/phase10.yaml) | `/config/custom_sentences/de/phase10.yaml` |
| [`dashboards/phase10.yaml`](../dashboards/phase10.yaml) | Raw-Konfiguration eines neuen Dashboards (URL `phase-10`) |
| [`docs/phase10_spielarchiv.json`](phase10_spielarchiv.json) | Altdaten (Partien 29.11. + 13.12.), stecken schon im Paket als Startwert |

KI: `ai_task.claude_ai_task` (Anthropic-Integration, geprüft 18.12.2026). TV: `media_player.chromecast4824` („Wohnzimmer“).

## 1. Vorbereitung prüfen

1. Packages aktiv? In `configuration.yaml` muss stehen:
   ```yaml
   homeassistant:
     packages: !include_dir_named packages
   ```
2. KI-Entity: Entwicklerwerkzeuge > Zustände > nach `ai_task.` filtern. Das Paket nutzt
   `ai_task.claude_ai_task`. Heißt sie anders, im Skript `phase10_kommentar` anpassen.
3. Cast: `media_player.chromecast4824` (Wohnzimmer). HA muss für den Chromecast per HTTPS mit
   gültigem Zertifikat erreichbar sein (interne URL `https://homeassistant.home.martens-heimnetz.de:8123`
   unter Einstellungen > System > Netzwerk eingetragen).

## 2. Dateien kopieren

Per Samba/File-Editor/Studio Code Server die beiden YAML-Dateien an die Zielorte legen.

## 3. Prüfen + Neustart

Entwicklerwerkzeuge > YAML > **Konfiguration prüfen**, dann **Neustart** (Packages, `intent_script`
und `custom_sentences` brauchen einen echten Neustart).

## 4. Dashboard

Einstellungen > Dashboards > Dashboard hinzufügen > „Neues Dashboard von Grund auf“,
Titel `Phase 10`, URL **`phase-10`** (muss genau so heißen, der Cast nutzt das).
Öffnen > Stift > ⋮ > Raw-Konfigurationseditor > Inhalt von `dashboards/phase10.yaml` einfügen > Speichern.

Ansichten: `eingabe` (Tablet), `tv` (Chromecast), `statistik`.

Voraussetzung: **custom:button-card** (HACS, ist installiert). Optional für die Schreibschrift „Phase 10“:
Einstellungen > Dashboards > ⋮ > Ressourcen > `https://fonts.googleapis.com/css2?family=Kaushan+Script&display=swap`
als „Stylesheet“ hinzufügen (ohne fällt es auf eine vorhandene Schreibschrift zurück).

### Look

Angelehnt an die alte Ravensburger-Ausgabe: schwarzer Grund mit grauem Punkterahmen, jeder Spieler eine weiße Karte
mit schräg angeschnittenen farbigen Eck-Laschen und weißen Antiqua-Ziffern (Farbe nach Sitzplatz: Orange `#f66c30`, Gelb `#f7c63f`,
Grün `#38b244`, Lila `#958abb`, Blau `#0ea7d8`, Rot `#e2261c`; gemessen aus einem Scan der Originalkarten), in der Mitte die aktuelle Phase
im grauen Punktekreis mit „PHASE“ oben und kopfüber unten, darunter Platz, Name, Punkte und Aufgabe der Phase. Der Führende hat einen gelben Rahmen, der Geber
eine blaue „★ gibt“-Marke (Blau wie die Sonderkarten). KI-Spruch als Sprechblase, am TV rechts letzte Runden und Statistik. Logo und Originalgrafiken
sind nicht übernommen, nur Farben und Kartenaufbau. Der Spieltisch ist ein button-card-Template (`phase10_tisch`), das auch
oben in der Tablet-Ansicht steckt (`variables: tv: false`, ohne Seitenleiste).

![TV-Vorschau mit Beispieldaten](bilder/phase10_tv_vorschau.png)

## 5. Erster Test

1. Dashboard > „Neues Spiel starten“ antippen > Spieler `Jörg, Carsten, Elke` + Geber `Jörg` > Ausführen.
   Der TV sollte die Ansicht `tv` zeigen, nach ein paar Sekunden kommt der KI-Spruch.
2. Bei einem Spieler „Hat ausgemacht“, bei den anderen Punkte (+ ggf. „Phase geschafft“) > „Runde speichern“.
3. Geber springt weiter, Runde 2, Verlauf in der Seitenleiste.
4. „Letzte Runde rückgängig“ testen.
5. „Spiel beenden“ > Partie landet im Archiv (Statistik zählt dann 3 Partien).
   Testspiel danach wieder raus: Entwicklerwerkzeuge > Ereignisse > `phase10_log` mit `typ: archiv_undo` auslösen.
   Rückgängig prüft seit 18.12. selbst, ob der letzte Archiv-Eintrag zum Undo-Puffer passt (Datum + Runden), und löscht sonst nichts.

## Bedienung per Sprache (HA Assist, z. B. HA-App am Handy/Tablet)

- „Elke 35 Punkte Phase geschafft“ / „Jörg 50 Punkte“
- „Carsten hat ausgemacht“
- „Runde speichern“ / „Letzte Runde rückgängig“
- „Wer gibt?“ / „Phase zehn Stand“ / „Phase zehn auf den Fernseher“

Alexa kann keine freien Zahlen an HA übergeben, darum läuft die Punkte-Eingabe über Assist.

## Wie es funktioniert

- 6 Spielerplätze (Helper), Sitzreihenfolge = Geberreihenfolge.
- `phase10_phase_X` = Phase, an der der Spieler gerade arbeitet (11 = alle 10 geschafft).
- Spielende automatisch, sobald jemand Phase 10 schafft; Wertung: höchste Phase, dann wenigste Punkte.
  „Spiel beenden“ wertet genauso (für abgebrochene Abende).
- `sensor.phase10` (Trigger-Template, Event `phase10_log`) hält Rundenverlauf, Archiv (max. 80 Partien)
  und den KI-Kommentar. Er überlebt Neustarts (Restore) und ist in jedem HA-Backup enthalten.
- TV-Anzeige wird alle 9 Minuten neu gecastet, solange ein Spiel läuft (Chromecast schließt sonst nach ~10 min).

- `sensor.phase10` ist im Paket vom Recorder ausgeschlossen (`recorder: exclude:`), damit das Archiv nicht bei jeder Runde in der DB landet. Packages hängen das an eine vorhandene `recorder:`-Konfiguration an.

## Rückgängig

- Während des Spiels: nimmt die letzte gespeicherte Runde zurück (Punkte, Phasen, Geber, Runde).
- Hat diese Runde das Spiel beendet (jemand hat Phase 10 geschafft): Archiv-Eintrag raus, Spiel wieder offen, Runde zurück.
- Nach „Spiel beenden“ von Hand: Archiv-Eintrag raus, Spiel wieder offen, die Runden bleiben stehen. Ein zweites Rückgängig nimmt dann die letzte Runde zurück.
- War die TV-Anzeige an, läuft sie nach dem Wiederöffnen weiter.

## Korrektur

Eingabe-Ansicht > Knopf **Korrektur** (`input_boolean.phase10_korrektur`) blendet einen Bereich ein: Runde, Geber und pro Spieler
Gesamtpunkte und aktuelle Phase zum direkten Ändern, z. B. wenn „Phase geschafft“ in einer früheren Runde vergessen wurde (Phase + 1).
Der Rundenverlauf bleibt, wie gespeichert. Ein „Letzte Runde rückgängig“ danach nimmt die Korrektur mit zurück.

## Änderungen

- 20.12.2026 (nach dem ersten Spieleabend): Sprechblase bricht um, max. 3 Zeilen mit „…“, durchgehend weiß (button-card vererbte `white-space: nowrap`, dadurch lief Text raus und die rechte Spalte wurde abgeschnitten). KI bekommt die fertige Rangliste und den Hinweis „weniger Punkte = besser“ (sie hatte den Letzten als führend bezeichnet), höchstens 2 kurze Sätze. Neuer Korrektur-Bereich.

- 19.12.2026: Assist-Punkte-Eingabe ging nicht: der Platzhalter `{name}` ist in HA für Geräte/Entitäten reserviert, HA suchte ein Gerät „Elke“. Jetzt `{spieler}`. Namen werden tolerant verglichen (Karsten = Carsten, ä = ae, y = i), unbekannter Name nennt die Mitspieler. Die Intents haben Beschreibungen, damit Claude auch freie Sätze wie „Elke hat gewonnen, Carsten 15 Punkte“ auf mehrere Aufrufe verteilt. Tipp: lieber einen Spieler pro Satz.

- 18.12.2026 (nach Testspiel): Rückgängig nimmt einen Archiv-Eintrag nur zurück, wenn er zum Undo-Puffer passt (Datum + Runden); vorher hätte es nach manuellem Aufräumen eine alte Partie löschen können. Testspiel lief durch, Assist-Sätze greifen.
- 18.12.2026 (nach Testspiel, Teil 1): Rückgängig scheiterte mit „from_json got invalid input“, weil HA den Undo-Text in der Skript-Variable schon selbst in ein Dict umwandelt, jetzt abgefangen. KI-Spruch kennt den Anlass „abbruch“ (vorher schrieb sie bei Abbruch „diesmal bis zum Schluss“).
- 18.12.2026: TV- und Tablet-Spieltisch im Look der alten Ravensburger-Ausgabe (button-card).
- 18.12.2026: Undo-Puffer wird als JSON gespeichert (vorher Python-Darstellung, Rückgängig wäre gescheitert). Rückgängig nach „Spiel beenden“ öffnet nur wieder und schaltet die TV-Anzeige wieder ein. Altpartien-Startwert nur noch beim allerersten Start, nicht mehr bei leerem Archiv. Recorder-Ausschluss im Paket.
- 16.12.2026: erste Fassung.
