# Nuki Opener

Stand: 2026-12-15

## Aufbau

- Integration `nuki_ng` (HACS), Nuki Bridge `10.10.0.48` (Firmware 2.18.0), Opener 1.12.4.
- `automation.nuki_opener_haustur_offnen_nach_heimkehr_und_klingeln` ([Package](../packages/nuki_opener.yaml)): Kommt Carsten oder Elke nach Hause, merkt sie die Zeit in `input_datetime.letzte_heimkehr`. Wird innerhalb von 15 min geklingelt und ist jemand zu Hause, öffnet sie per `lock.open` und schickt eine Pushover-Meldung.
- Klingeln erfährt HA über den Bridge-Callback auf den Webhook `nuki_callback` (`ringactionState: true`) und, seit 2026-12-07, zusätzlich über den gepollten Sensor `binary_sensor.nuki_opener_ring_action` (`off` → `on`).
- Unabhängig davon setzt die Nuki-App bei Heimkehr selbst Ring to Open (`sensor.nuki_opener_state` = `rto active`, ca. 20 min). Klingeln öffnet dann ohne HA.

## Öffner betätigt 5- bis 6-mal pro Klingeln (behoben 2026-12-15)

Im 15-min-Fenster nach der Heimkehr kam das Klingeln als Serie an, außerhalb nur einzeln:

| Zeit | Klingel-Meldungen | Abstand |
| --- | --- | --- |
| 08.12. 15:58:38 bis 15:59:07 | 6 | 5 bis 6 s |
| 08.12. 17:29:02 bis 17:29:30 | 6 | 5 bis 6 s |
| 12.12. 09:05:46 bis 09:06:14 | 6 | 5 bis 6 s |

Das Protokoll der Nuki-App zeigt am 12.12. um 09:05 und 09:06 mindestens fünf Einträge „Nuki Bridge: Geöffnet“. Die Öffnungen kamen also über die Bridge, das passt zu `lock.open` aus HA. Wahrscheinliche Ursache: Nach `lock.open` meldet der Opener erneut ein Klingeln, und die Automation öffnet wieder. Am 08.12. um 17:28 lief außerdem Ring to Open, dort öffneten also Opener und HA.

Lösung:

- `timer.nuki_opener_offnungssperre` (30 s) startet beim ersten gültigen Klingeln. Solange er läuft, wird jedes weitere Klingeln ignoriert. Die Heimkehr wird weiter gemerkt.
- Steht der Opener auf `rto active`, `opening` oder `open`, öffnet HA nicht zusätzlich. In dem Fall kommt auch keine Pushover-Meldung.
- Der Dauermodus wird bewusst nicht abgefragt: Am 15.12. zeigte HA ihn als an, die Nuki-App als aus. Mit einem falschen „an“ würde HA nie öffnen. Ist er wirklich an, öffnen Opener und HA je einmal.

Test am 15.12.: drei Klingel-Callbacks im Abstand von 5 s. Der erste startete den Timer, die beiden anderen endeten an der Sperre. Ein `lock.open` ging dabei nicht raus, weil der Dauermodus zu dem Zeitpunkt noch abgefragt wurde; ein echtes Klingeln mit Öffnung steht noch aus.

## Problem seit 2026-11-23: Callbacks kommen nicht an (behoben 2026-12-07)

Die Bridge kann Callbacks nur per **HTTP** schicken, HTTPS kann sie nicht ([HA-Doku](https://www.home-assistant.io/integrations/nuki/), [Nuki-Forum](https://developer.nuki.io/t/allow-https-in-a-callback-url/1774)). HA spricht seit dem Umstieg auf HTTPS (2026-11-22/23) auf Port 8123 nur noch HTTPS. Die eingetragenen Callbacks

```
http://10.10.0.29:8123/api/webhook/nuki_ng_bridge_hook_01KPZDP933Q9CM2VMHMY2M4X3R   (nuki_ng)
http://10.10.0.29:8123/api/webhook/nuki_callback                                     (Automation)
```

laufen also ins Leere (`curl http://10.10.0.29:8123` → keine Antwort, `https://…` → 401). Der Klingel-Zweig der Automation hat seitdem nie ausgelöst. nuki_ng selbst lebt vom Polling weiter.

## Lösung

Wie bei Ecowitt ([Ecowitt über Proxy64](ecowitt_proxy64.md)): Proxy64 auf kronos nimmt HTTP an und reicht per HTTPS an HA weiter. Der Proxy-Host `ecowitt.home.martens-heimnetz.de` leitet alle Pfade weiter, also auch `/api/webhook/…`. Test am 07.12.:

```
curl -X POST -H "Content-Type: application/json" \
  -d '{"deviceType":2,"ringactionState":false}' \
  http://ecowitt.home.martens-heimnetz.de/api/webhook/nuki_callback
# → 200, Trace der Automation: Trigger webhook, Abbruch an der ringactionState-Bedingung
```

`local_only` greift weiter, weil kronos (`10.10.0.11`) Trusted Proxy ist bzw. selbst im LAN liegt.

Die Callbacks wurden am 2026-12-07 in der Bridge neu gesetzt; am 2026-12-08 kam das erste echte Klingeln per Webhook an. So geht es (Bridge-API, Token aus der Nuki-App unter Bridge > Manage > HTTP-API; den Token nicht ins Repo):

```
http://10.10.0.48:8080/callback/list?token=TOKEN
http://10.10.0.48:8080/callback/add?url=http%3A%2F%2Fecowitt.home.martens-heimnetz.de%2Fapi%2Fwebhook%2Fnuki_callback&token=TOKEN
http://10.10.0.48:8080/callback/add?url=http%3A%2F%2Fecowitt.home.martens-heimnetz.de%2Fapi%2Fwebhook%2Fnuki_ng_bridge_hook_01KPZDP933Q9CM2VMHMY2M4X3R&token=TOKEN
http://10.10.0.48:8080/callback/remove?id=<alte ID>&token=TOKEN
```

Die Bridge hält höchstens 3 Callbacks, also erst die alten `http://10.10.0.29:8123/…` entfernen (geht auch in HA: `nuki_ng.bridge_delete_callback`). Löst die Bridge den Namen nicht auf, bleibt `callback/list` leer oder es kommt nichts an; dann braucht es in Proxy64 einen Host, der auf die IP `10.10.0.11` hört.

Schöner wäre ein eigener Name (z. B. `callback.home.martens-heimnetz.de`) als zweiter Name am Proxy-Host, statt `ecowitt`. Geht nur über die Node64-REST-API bzw. die Node64-UI.

## Prüfen

- `binary_sensor.nuki_bridge_bridge_callback_set`, Attribute `callback#…`: neue URLs stehen drin.
- Klingeln: Trace der Automation mit Trigger `webhook`, `trigger.json.ringactionState: true`.
