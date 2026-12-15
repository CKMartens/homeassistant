# MG MGS5 EV – Ladeprotokoll

Stand 2026-12-15, live in HA als `automation.mg_s5_ev_ladevorgang_erfassen` (UI-Speicher, id `1788505237614`).

Die Automation erfasst Ladevorgänge zuhause und auswärts (SOC, Reichweite, Dauer, zuhause kWh über den Shelly) und schreibt jeden abgeschlossenen Vorgang in Google Sheets.

## Ablauf

| Trigger-ID | `sensor.mg_mgs5_ev_charging_status` wechselt auf | Wirkung |
|---|---|---|
| `start_ac` | `charging_ac` | Startwerte merken, `input_boolean.mg_laden_start` an |
| `start_dc` | `charging_dc` | wie oben, nur auswärts |
| `end_unplugged` | `unplugged` | Vorgang abschließen und protokollieren |
| `end_charging` | `charging`, 2 min lang | Vorgang abschließen und protokollieren |

Ein Start zählt nur, wenn `input_boolean.mg_laden_start` aus ist. Ein Ende zählt nur, wenn er an ist.

## Änderung 2026-12-15: neue Statusnamen

Der Sensor meldet seit dem 2026-12-07 andere Werte. Die alten Trigger konnten dadurch nicht mehr auslösen (gemeldet von Spook).

| alt | neu |
|---|---|
| `Charging (AC)` | `charging_ac` |
| `Charging (DC)` | `charging_dc` |
| `Unplugged` | `unplugged` |
| `Charging` | `charging` |

Angepasst in den vier Triggern, in der Startbedingung und in der Variable `ladeart`. Die übrige Logik ist unverändert.

Außerdem stand `input_boolean.mg_laden_start` noch auf an, mit Startzeit 2026-10-13. Er wurde zurückgesetzt, sonst wäre kein neuer Start erfasst worden. Warum er hängen geblieben ist, ist nicht geklärt.

## Stolperfallen

- Bleibt `input_boolean.mg_laden_start` an, obwohl nicht geladen wird, erfasst die Automation keine neuen Ladevorgänge. Dann von Hand ausschalten.
- Nach Updates der Integration MG SAIC die Statusnamen prüfen (Attribut `options` des Sensors).
