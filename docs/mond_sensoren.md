# Mondaufgang und Monduntergang

Stand 2026-12-15. `sensor.nachster_mondaufgang` und `sensor.nachster_monduntergang` stehen im Abschnitt `template:` der `configuration.yaml` und formen die Zeitstempel der Integration Lunar Phase in eine Uhrzeit um.

## Problem

Beide Sensoren waren `unavailable`. Das alte Template gab `as_timestamp` das ganze Zustandsobjekt (`states.sensor.untersiemau_moon_rise`) statt des Werts, HA lehnt das mit „invalid input“ ab.

## Neuer Block

```yaml
      - name: "Nächster Mondaufgang"
        unique_id: "next_moonrise"
        availability: "{{ has_value('sensor.untersiemau_moon_rise') }}"
        state: "{{ as_timestamp(states('sensor.untersiemau_moon_rise')) | timestamp_custom('%H:%M Uhr') | regex_replace('^0', '') }}"
        icon: mdi:weather-moonset-up

      - name: "Nächster Monduntergang"
        unique_id: "next_moonset"
        availability: "{{ has_value('sensor.untersiemau_moon_set') }}"
        state: "{{ as_timestamp(states('sensor.untersiemau_moon_set')) | timestamp_custom('%H:%M Uhr') | regex_replace('^0', '') }}"
        icon: mdi:weather-moonset-down
```

Danach die Template-Entitäten neu laden, ein Neustart ist nicht nötig. Ohne Wert der Quelle sind die Sensoren `unavailable`, ohne Fehler im Log.
