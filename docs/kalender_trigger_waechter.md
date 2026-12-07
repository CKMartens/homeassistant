# Kalender-Trigger-Wächter

Stand: 2026-12-07

## Problem

Am Montag, 2026-12-07, liefen weder die Capri- (`automation.auto_capri_vorklimatisierung_diensttage`, 05:25) noch die MG-Vorklimatisierung (`automation.auto_mg_vorklimatisierung_burotage`, 06:45). Es gibt keinen Trace, keinen Logbuch-Eintrag und keinen Fehler im Log: der Kalender-Trigger hat einfach nicht ausgelöst. HA lief die ganze Nacht, die Termine „Dienst“ (07:00) und „Büro“ (08:00) waren da, `calendar.dienst_*` sprang pünktlich auf `on`.

Letzte Läufe beider Automationen per Kalender: Fr 2026-12-04 früh. Am selben Tag kam das Update auf 2026.12.0 mit mehreren Neustarts (10:05, dazu `calendar.dienst_*` unavailable 10:52, 11:09 und 12:09–13:11). Sa/So gab es keine Termine, der 07.12. war der erste Arbeitstag danach.

## Ursache

Bekannter HA-Fehler [core#196485](https://github.com/home-assistant/core/issues/196485): Hängt sich ein Kalender-Trigger an, während die Kalender-Entität noch fehlt oder unavailable ist, richtet er seine 15-Minuten-Abfrage nie ein. Die Automation bleibt „an“, feuert aber nie wieder, bis sie aus- und eingeschaltet oder HA neu gestartet wird. Es betrifft CalDAV genauso wie Remote Calendar und Google. Ein Fix ist (Stand 07.12.) nicht veröffentlicht.

Der Neustart am 07.12. um 09:54 hat die Trigger wieder angehängt (der Kalender war diesmal vor den Automationen geladen). Ab Di 08.12. hätten sie also wieder funktioniert, aber nur zufällig.

## Lösung

`automation.system_kalender_trigger_nach_kalender_ausfall_neu_scharf_schalten` ([Package](../packages/kalender_trigger_waechter.yaml)) schaltet die beiden Vorklimatisierungen aus und wieder an

- 1 min nachdem `calendar.dienst_elke` oder `calendar.dienst_carsten` von `unavailable` zurückkommt,
- 3 min nach jedem HA-Start.

`stop_actions: false`, damit ein laufender Vorklimatisierungs-Durchgang nicht abgebrochen wird. Am 07.12. 15:32 einmal von Hand ausgeführt.

Kommt eine weitere Automation mit Kalender-Trigger dazu, gehört sie in beide Ziel-Listen.

## Prüfen

- Traces der beiden Automationen am nächsten Dienst-/Bürotag: Trigger „calendar event state change“ um Termin − 1:35 (Capri) bzw. − 1:15 (MG).
- Logbuch des Wächters nach einem Neustart oder Kalender-Ausfall.
