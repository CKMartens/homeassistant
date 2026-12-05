# Jalousien – Cover Control Automation (CCA)

Alle RolloTron-Jalousien (Rademacher Homepilot) laufen über den Blueprint
[Cover Control Automation](https://github.com/hvorragend/ha-blueprints) von hvorragend
(`hvorragend/cover_control_automation.yaml`), eine UI-Automation je Jalousie.
Geändert werden nur die Blueprint-Eingaben, nie der Blueprint selbst.

| Automation | Jalousie | Schließen |
|---|---|---|
| `automation.jalousie_terassentur` | `cover.rollotron_terassentur` | 22:00 ([YAML](../packages/jalousie_terassentur.yaml)) |
| `automation.jalousie_essbereich` | `cover.rollotron_wohnzimmer` | 22:00, auf 20 % |
| `automation.jalousie_kuchenfenster` | `cover.rollotron_kuche` | 22:00 |
| `automation.jalousie_burofenster` | `cover.rollotron_buro` | 21:00 |
| `automation.jalousie_schlafzimmer_strassenseite` | `cover.rollotron_schlafzimmer_doppelfenster` | Helligkeit, 17:00–21:30 |
| `automation.jalousie_schlafzimmer_gartenseite` | `cover.rollotron_schlafzimmer_fenster` | Helligkeit, 17:00–21:00 |

Der Zustand jeder Instanz steht als JSON im Helfer `input_text.helfer_jalousie_*`
(`man: 1` = manuelle Übersteuerung aktiv, `ts.man` = Zeitpunkt der Handfahrt).

## Stolperfalle: manuelle Übersteuerung ohne Reset

Fährt jemand die Jalousie per Taster oder Homepilot-App, merkt CCA sich das als
„manuell“. Was danach ignoriert wird, steht in `ignore_after_manual_config`. Wie die
Übersteuerung wieder aufgehoben wird, steht in `reset_override_config`. Der Standard dort
ist **leer, also kein Reset**: Die Sperre bleibt dann für immer stehen.

Vorfall 2026-11-08 bis 2026-11-10: Die Terrassentür-Jalousie wurde am Sonntag, 08.11.,
um 13:16 und 14:41 von Hand bewegt. Danach lief die CCA jeden Abend um 22:00, meldete
im Trace aber `no movement [manual override]`. Grund: Nur diese Instanz hatte
`ignore_closing_after_manual` gesetzt, und es gab keinen Reset.

Fix 2026-11-11:
- `ignore_closing_after_manual` entfernt: Abends wird auch nach einer Handfahrt geschlossen.
- `reset_override_config: [reset_fixed_time]`, `reset_override_time: "00:01:00"`: Die
  Übersteuerung wird jede Nacht aufgehoben, Öffnen am Morgen läuft wieder normal.

Die anderen fünf Instanzen ignorieren nach einer Handfahrt nur Öffnen, Lüften und
Beschatten und schließen abends trotzdem. Laut Blueprint setzt eine Fahrt, die nicht
ignoriert wird (hier das Schließen), die Übersteuerung ebenfalls zurück. Das gilt aber
nicht, wenn die Handfahrt selbst das Schließen war: Dann bleibt `man=1` stehen und das
Öffnen am Morgen wird blockiert.

Vorfall 2026-12-05: Küche und Wohnzimmer wurden am 04.12. um 23:39 per
`cover.close_cover` aus HA geschlossen (zählt für CCA ebenfalls als Handfahrt). Am
Morgen meldete die CCA um 06:30 „no movement [manual override]“,
`base_gates.opening.override_ok: false`.

Fix 2026-12-05: `reset_override_config: [reset_fixed_time]`, `reset_override_time:
"00:01:00"` auch bei `automation.jalousie_kuchenfenster` und
`automation.jalousie_essbereich`, `automation.jalousie_burofenster` und den beiden
Schlafzimmer-Instanzen. Damit haben alle sechs CCAs den Reset um 00:01. Nur speichern, während die Jalousie offen ist: Mit
`enable_recovery: always` kann das Speichern sie sonst sofort fahren.

**Merke:** Eine Fahrt per `cover.*`-Service aus HA, aus dem Dashboard oder von Claude ist
für CCA eine Handfahrt.

## Stolperfalle: Neustart verschluckt die nächste Fahrt

Eingabe `enable_recovery` („Catch up on what a restart or an outage swallowed“). Nach
einem HA-Neustart, Reload oder Speichern behandelt CCA den **ersten Lauf, der bis zu den
Aktionen kommt**, als Recovery. Bei `outage` (und `never`) ist das nur Aufräumen am
Helfer: Der Lauf endet mit „Recovery (hygiene only, no catch-up) (restart)“ und fährt
nicht, auch wenn der Auslöser die reguläre Schließzeit war.

Vorfall 2026-12-04: HA-Update auf 2026.12.0, Neustart um 10:51. Bei Küche,
Essbereich/Wohnzimmer und Terrassentür war der erste Lauf danach der Schließ-Trigger um
22:00, die drei blieben offen. Büro und Schlafzimmer hatten vorher schon einen Lauf
(Drehgriff, Helligkeit), der die Recovery abgefangen hat, und schlossen normal. Im Trace
zu erkennen an `is_restart_run: true`, `recovery_catch_up: false`, `will_drive: false`
und `last_step` `action/12/then/3/…/default/11`.

Fix 2026-12-04: `enable_recovery: always` in allen sechs Instanzen. CCA holt dann nach
Neustart, Reload und Speichern den Soll-Zustand nach. Nebenwirkung: Direkt nach einem
Neustart oder nach dem Speichern einer CCA kann die Jalousie fahren. Vorher-Stand liegt
als ha-mcp-Backup `automation.jalousie_*.20261204_2240xx.yaml`. Blueprint-Version zu dem
Zeitpunkt: 2026.10.23 (aktuellste).

## Diagnose

1. Trace der Automation zum Zeitpunkt der erwarteten Fahrt öffnen.
2. In den Variablen `base_gates.closing.override_ok` (bzw. `opening`) prüfen.
   `false` heißt: manuelle Übersteuerung blockiert.
3. Im Helfer `input_text.helfer_jalousie_*` steht `man` und `ts.man`.
4. Endet der Trace in `action/12/…` mit „Recovery … no catch-up“, hat ein Neustart die
   Fahrt verschluckt (siehe oben), `enable_recovery` prüfen.
