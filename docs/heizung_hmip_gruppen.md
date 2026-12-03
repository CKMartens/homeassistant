# Heizung: HmIP-Wandthermostat + HmIP-eTRV-2 als Heizungsgruppe

Stand 2026-12-02, live in Schlafzimmer, Büro (seit 2026-10-15), Bad und Küche/Wohnbereich (seit 2026-12-02). Damit ist tado komplett abgelöst.
YAML: [`packages/heizung_hmip_gruppen.yaml`](../packages/heizung_hmip_gruppen.yaml),
Blueprint: [`blueprints/automation/heizplan_flex_plus.yaml`](../blueprints/automation/heizplan_flex_plus.yaml) (ab v1.4-plus)

Dieses Muster ist die Vorlage für alle Räume, die auf Homematic-IP-Heizkörperthermostate umgestellt werden.

## Aufbau

| Ebene | Wer macht was |
|---|---|
| OpenCCU-Heizungsgruppe (WTH-2 + eTRV-2 + HmIP-Drehgriffkontakte) | Sollwert am Wandthermostat → Ventil, Boost, Fensterabsenkung, Regelung auf die Raumtemperatur des WTH-2, Entkalkung. Läuft funkdirekt, auch ohne HA. |
| HA: Heizplan Flex Plus | Zeitplan (Komfort/ECO), Abwesenheit, Heizsaison. Steuert **nur die Gruppen-Entität**, nie eTRV oder WTH einzeln. |

Eine Einstellung am Wandthermostat gilt bis zum nächsten Programmlauf von Flex Plus
(Zeitplanwechsel, Anwesenheitswechsel, Heizsaison an, HA-Neustart).

## Räume

| Raum | Gruppe (HA) | Geräte | Automation |
|---|---|---|---|
| Schlafzimmer | `climate.heizgruppe_schlafzimmer_int0000007` | HmIP-WTH-2, HmIP-eTRV-2, 2 Drehgriffkontakte | `automation.heizplan_schlafzimmer` |
| Büro | `climate.heizgruppe_buro_int0000006` | HmIP-WTH-2, HmIP-eTRV-2, 1 Drehgriffkontakt | `automation.heizplan_buro` |
| Bad | `climate.heizgruppe_bad` (INT0000008) | HmIP-WTH-3 (005E25A99E93FF), HmIP-eTRV-2 (003965A9944AAE), kein Fensterkontakt (Bad ist fensterlos) | `automation.heizplan_bad` |
| Küche + Ess-/Wohnbereich (ein offener Raum) | `climate.heizgruppe_kuche_wohnbereich` (INT0000009) | HmIP-WTH-3 Essbereich/Raumteiler (005E25A99E93EB), HmIP-eTRV-2 Essbereich (003965A9947EAA), HmIP-eTRV-2 Küche (003965A99445E4) | `automation.heizplan_kuche_wohnbereich` |

## Einstellungen in der OpenCCU (je Gruppe)

| Parameter | Wert |
|---|---|
| Betriebsart | Manu (setzt Flex Plus ab v1.4 selbst) |
| Boost-Dauer | 10 min |
| Fensterkontakte | in der Gruppe (HmIP-Drehgriffkontakte) |
| Fenster-auf-Temperatur | 12 °C |
| Wochenprogramm | ungenutzt |

## Einstellungen in Flex Plus

- `climate_entity`: nur die Gruppen-Entität
- `window_activ: false` (Fenster macht die Gruppe)
- `descale_activ: false` (Entkalkung macht das eTRV-2)

## Checkliste für den nächsten Raum

1. Backup HA + OpenCCU.
2. eTRV-2 (und ggf. WTH-2) an der OpenCCU anlernen, Raum zuordnen.
3. Altes Gerät ablernen. **Danach HA einmal neu starten** (siehe Stolperfallen).
4. In HA nach Verweisen auf alte Entitäten suchen (Automationen, CCA, Fensterüberwachung, Dashboards) und ersetzen.
5. OpenCCU: Heizungsgruppe anlegen (Einstellungen siehe oben).
6. In HA erscheint die Gruppe als `climate.heizgruppe_<raum>_int000000x`.
7. Flex Plus des Raums auf die Gruppe umstellen, `window_activ`/`descale_activ` aus, Beschreibung anpassen.
8. Automation einmal ausführen, Trace prüfen: Gruppe auf `heat` (Manu) mit Planwert.
9. Praxistest: Drehrad, Boost, Fenster auf/zu.

## Stolperfallen

- **`hvac_mode` in `set_temperature` wird von Homematic(IP) Local ignoriert.** Die Gruppe blieb auf Auto mit Werks-Wochenprogramm. Behoben in Flex Plus v1.4-plus durch ein eigenes `climate.set_hvac_mode: heat` (nur für Thermostate, die nicht schon auf `heat` stehen).
- **Nach dem Ablernen eines Geräts hingen Entitäten fest.** Am 14.10. gegen 20:10 (Ablernen des alten HM-TC-IT-WM-W-EU) meldete HA `Platform homematicip_local does not generate unique IDs … already exists`. Danach waren Gruppe, eTRV, Badsensor und mehrere Sensoren eingefroren bzw. `unavailable`. Ein Reload der Integration half nicht, erst ein **HA-Neustart**.
- **BidCos und HmIP lassen sich nicht verknüpfen.** Der alte Funk-Wandthermostat (HM-TC-IT-WM-W-EU) kann kein HmIP-eTRV-2 steuern, deshalb wurde er durch einen HmIP-WTH-2 ersetzt.

## Bad (2026-12-02)

- Statt WTH-2 ein **HmIP-WTH-3**. Für die Gruppe verhält er sich wie der WTH-2 (Sollwert, Drehrad, Boost, Ist-Temperatur und Feuchte). Laut eQ-3-Vergleich kann nur der WTH-2 Stand-alone ohne Zentrale laufen, das spielt mit OpenCCU keine Rolle. Die OpenCCU zeigte beide Geräte zuerst unter „Reparaturen“ als unbekannt; nach dem Übernehmen in HA waren sie normal da.
- Die Integration legte dabei einen neuen Bereich **„Badezimmer“** an (Raumname aus der OpenCCU). Geräte und Gruppe in HA auf den Bereich **Bad** umgehängt. Den leeren Bereich „Badezimmer“ danach gelöscht.
- Die Gruppen-Entität heißt hier `climate.heizgruppe_bad` (ohne `_int000000x`). Direkt nach dem Anlegen stand sie auf `unknown` (`value_state: not valid`), nach dem ersten Lauf von Flex Plus kamen Werte.
- Flex Plus: `climate_entity` auf die Gruppe, `descale_activ: false`, `window_activ: false`.
- Der Lüfter (`automation.bad_lufter_nach_prasenz_und_feuchte`) nimmt jetzt die Feuchte vom WTH-3, der alte HmIP-STHD ist abgebaut.
- `automation.nachtmodus_aktivieren` setzt das Bad nicht mehr auf 18 °C (Nachtabsenkung macht Flex Plus). Seit dem Umbau Küche/Wohnbereich setzt der Nachtmodus gar keine Heizung mehr.
- tado im Bad: Ventil VA0473239040 und Zone „Bad“ in HA deaktiviert (wie Schlafzimmer/Büro), nicht gelöscht. Verwaiste Statistiken (STHD Bad, tado Bad, alter Büro-Luftgütesensor) per `recorder/clear_statistics` gelöscht.

## Küche + Ess-/Wohnbereich (2026-12-02)

- Ein offener Raum, deshalb **eine** Gruppe „Heizgruppe Küche & Wohnbereich“ mit 2× eTRV-2 und **einem** HmIP-WTH-3 am Raumteiler. HmIP-STHD in der Küche nur als Kontrollfühler.
- Kontrollfühler Küche ist der alte HmIP-STHD aus dem Bad (000E9A4995C512), **nicht** in der Heizgruppe. Nach dem Neu-Anlernen kam er mit den alten Bad-entity_ids zurück; umbenannt auf `sensor.kuche_temperatursensor_temperatur`, `sensor.kuche_temperatursensor_rel_luftfeuchte`, `climate.kuche_temperatursensor` (nicht steuern, nur messen), Bereich Küche.
- Neue Automation `automation.heizplan_kuche_wohnbereich` mit `schedule.heizplan_kuche` (war identisch mit `schedule.heizplan_essbereich`), Komfort 21 °C, ECO 18 °C, Abwesend 15 °C, `descale_activ: false`.
- Die alten `automation.heizplan_kuche` und `automation.heizplan_essbereich` sind **deaktiviert**, nicht gelöscht.
- Fenster: zuerst `window_activ: true` mit Küchenfenster, Terrassentür, Wohnzimmerfenster und Haustür, wie in den alten tado-Plänen. Seit 2026-12-03 `false`, siehe unten.
- Die Integration legte wieder eigene Bereiche an („Wohnzimmer“ `wohnzimmer_2`, „Esszimmer“); Geräte und Gruppe in HA auf **Essbereich** bzw. **Küche** umgehängt.
- tado: Ventile VA2728462080 (Küche), VA1978359552 (Essbereich) und die Zonen Küche und Wohnzimmer in HA deaktiviert.
- Bereiche „Wohnzimmer“/„Esszimmer“ danach gelöscht, verwaiste Statistiken (tado Küche/Wohnzimmer, alter Funk-Wandthermostat) gelöscht.
- Der alte BidCos-Funk-Wandthermostat Wohnbereich ist abgelernt. Er war Temperaturfühler in `automation.fensteruberwachung_wohnbereich` und in den CCAs `automation.jalousie_essbereich` und `automation.jalousie_terassentur` (Beschattung ab 24 °C). Alle drei nehmen jetzt `sensor.wohnzimmer_essbereich_wandthermostat_temperatur` vom WTH-3.

## Küche + Ess-/Wohnbereich: Gruppe hing auf „Fenster offen“ (2026-12-03)

- Symptom: Gruppe heizte seit der Anlage am 2.12. praktisch nicht. Jeder Sollwert (Flex Plus 21 °C oder manuell) sprang nach 2–30 s auf 12 °C zurück, Raum bei ca. 19,3 °C.
- Ursache: Gruppe, WTH-3 und beide eTRV-2 meldeten `WINDOW_STATE = 1` und hielten `TEMPERATURE_WINDOW_OPEN` (12 °C). Mit in der Gruppe steckte der alte Fensterkontakt Terrassentür (HmIP-SWDO 0000DA498D6515, raspimatic01), der seit 29.11. immer wieder unerreichbar war und ab 3.12. 00:51 ganz ausfiel. In HA waren alle Kontakte zu.
- Lösung: Carsten hat den SWDO in der OpenCCU aus der Heizgruppe genommen (die Terrassentür ist über den Drehgriffkontakt abgedeckt). Der WTH-3 war sofort „zu“, die beiden eTRV erst nachdem ein Fenster einmal auf und zu ging.
- Danach `window_activ: false` in `automation.heizplan_kuche_wohnbereich`, weil Küchenfenster, beide Drehgriffe und die Haustür in der Gruppe stecken (Absenkung 12 °C). Die zusätzliche 5-°C-Absenkung durch Flex Plus war doppelt.
- Diagnose ohne CCU-Weboberfläche: `homematicip_local.get_paramset` (VALUES von `INT0000009:1`), `get_device_value` (`WINDOW_STATE` je Gerät) und `get_link_peers` (Fensterkanal `:4` des WTH-3 bzw. der eTRV) mit `return_response`. Alles nur lesend.
- Offen: Der SWDO ist in der OpenCCU noch angelernt und hat selbst noch die alten Verknüpfungen gespeichert (unerreichbar, deshalb nicht löschbar). Ablernen oder Batterie tauschen, wenn er weiter gebraucht wird.

## tado entfernt (2026-12-02)

- Carsten hat alle Geräte aus der tado-App gelöscht. Danach wurde die tado-Integration (Eintrag „Casa Martens“) in HA gelöscht, damit sind alle tado-Geräte und -Entitäten weg.
- Der ignorierte HomeKit-Fund der tado-Bridge bleibt stehen, er verhindert nur, dass HA die Bridge erneut anbietet.
- Test Dashboard: Raumkarten und Mushroom-Klimakarten zeigen jetzt die Heizgruppen statt `climate.bad`, `climate.kuche`, `climate.wohnzimmer`, `climate.schlafzimmer`, `climate.buro`. Das Haupt-Dashboard hatte keine Klima-Karten.
- Noch auf tado-Entitäten verweisen nur deaktivierte Altlasten: `automation.heizplan_kuche`, `automation.heizplan_essbereich` und die AHC-Automationen `heizungssteuerung_*` / `heizung_wohnbereich`.
- Verwaiste Statistiken der tado-Home-Sensoren (Solarprozentsatz, Außentemperatur) gelöscht.
- Neonplan3D: Die Zuordnung der Thermostate im 3D-Plan steckt in der Integration selbst und ist per ha-mcp nicht lesbar. Sie muss im Neonplan-Editor auf die `climate.heizgruppe_*` umgestellt werden.
