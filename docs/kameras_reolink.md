# Kameras: Reolink Home Hub Mini

Stand: 2026-12-04. Ersetzt motionEye (Terrasse) in HA.

## Hardware

| Kamera | Modell | Ort / Blick | HA-Gerät | Stream-Entität | Bereich |
|---|---|---|---|---|---|
| Hub | Reolink Home Hub Mini, IP `10.10.0.36` | Technik | Reolink Home Hub Mini | – | system |
| Terrasse | RLC-810A (8 MP, PoE) | Terrasse / Garten | Cam Terrasse | `camera.cam_terrasse` | garten |
| Wohnbereich | Argus MagiCam (Akku, 2 MP) | Terrassentür, Wohnbereich | Cam Wohnbereich | `camera.cam_wohnbereich` | wohnzimmer |
| Küche | Argus MagiCam (Akku, 2 MP) | Flur, Eingangstür, Bürotür | Cam Küche | `camera.cam_kueche` | kuche |

- Namen in der Reolink-App: KameraTerrasse, KameraWohnbereich, KameraKueche.
- Der Hub Mini schafft insgesamt 12 MP, mit 8 + 2 + 2 MP ist er voll.
- Speicher: nur microSD (max. 1 TB, kein USB/HDD). Aktuell 64 GB, 1-TB-Karte geplant für Februar 2027. Bis dahin speichert die Terrasse nur Ereignisse (Aufnahmeplan in der Reolink-App).

## Einrichtung in HA

1. Hub in der Reolink-App einrichten, dann in HA die Reolink-Integration mit der Hub-IP anlegen. Das Passwort tippt Carsten selbst ein.
2. **PoE-Kamera dem Hub zuordnen:** Wird die RLC-810A direkt in der App angelegt, hängt sie allein und nicht am Hub. In der App beim Hub auf „+“ und „Im LAN suchen“ bzw. aus der Geräteliste übernehmen. Danach den Einzeleintrag in der App löschen.
3. Neue Kameras erscheinen in HA erst nach `homeassistant.reload_config_entry` auf die Reolink-Integration, ein automatischer Reload kam nicht.
4. Bei den Akku-Kameras sind die Kamera-Entitäten standardmäßig deaktiviert. Aktiviert ist jeweils „Ausgewogen“ bzw. bei der RLC-810A „Standardauflösung“ (Substream), „Hochauflösung“ bleibt aus. Nach dem Aktivieren wieder ein Reload.
5. Entitäten umbenannt nach Schema `cam_<raum>_*`, z. B. `switch.cam_terrasse_aufzeichnen`, `binary_sensor.cam_terrasse_person`. Einige standardmäßig deaktivierte Einstell-Entitäten der Terrasse heißen noch `kamera_terrasse_*`.

## Aufzeichnung

- Terrasse: immer an (Nachbarschaft, Müll/Bälle im Sommer).
- Küche und Wohnbereich: [Package](../packages/kameras_reolink.yaml), `automation.kameras_aufzeichnung_nach_anwesenheit`. 06:00–21:00 nur bei leerem Haus (`zone.home` = 0), nachts immer. Geschaltet wird nur `switch.cam_*_aufzeichnen`, die Erkennung läuft weiter.

## Dashboards

- „Dashboard“ (`dashboard-dashboard`), Ansicht Sicherheit → Kameras: Terrasse, Wohnbereich, Küche, Flur (Tablet).
- Test Dashboard: Sicherheit → Kameras (gleiche Karten) und Garten (Terrassen-Karte).
- Karten: `picture-entity` mit `camera_view: auto` und dem Neon-card_mod-Stil.

## motionEye

- Integration (10.10.0.35:8765) am 2026-12-04 in HA **deaktiviert**, nicht gelöscht. `camera.terrasse` und `switch.terrasse_*` werden in keinem Dashboard und keiner Automation mehr genutzt.
- Die motionEye-VM auf Morpheus kann aus bleiben. Endgültig löschen erst nach Carstens OK.
- Kein Frigate.

## Stolperfallen

- Log-Warnung der Reolink-Integration: Das Hub-Passwort enthält ein Sonderzeichen, das die Reolink-API nicht mag. Funktioniert trotzdem, bei Login-Problemen zuerst das Passwort ohne Sonderzeichen setzen.
