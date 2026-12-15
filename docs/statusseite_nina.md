# Statusseite: NINA-Warnungstext

Stand 2026-12-15. `sensor.statusseite_nina_warnungen_text` steht im Abschnitt `template:` der `configuration.yaml` und füttert die NINA-Karte auf dem Dashboard.

## Problem

Der Text zeigte „Keine aktiven NINA-Warnungen“, obwohl eine Hochwasserwarnung aktiv war.

1. Die NINA-Warnsensoren haben kein Attribut `headline` mehr. Die Überschrift steht jetzt in eigenen Sensoren: `sensor.<ort>_uberschrift_<nr>`.
2. Die Warnungen wurden in einer `for`-Schleife mit `{% set %}` gesammelt. Das wirkt in Jinja nur innerhalb der Schleife, die Liste blieb also immer leer. Nötig ist ein `namespace`.

## Neuer Block

Ersetzt den ersten Eintrag „Statusseite NINA Warnungen Text“. Prüft alle 15 Plätze je Ort, gleiche Überschriften erscheinen nur einmal.

```yaml
      - name: "Statusseite NINA Warnungen Text"
        unique_id: statusseite_nina_warnungen_text
        state: >
          {% set ns = namespace(texte=[]) %}
          {% for ort in ['untersiemau_coburg_bayern', 'kronach_st_kronach_bayern', 'coburg'] %}
            {% for nr in range(1, 16) %}
              {% if is_state('binary_sensor.nina_warning_' ~ ort ~ '_' ~ nr, 'on') %}
                {% set titel = states('sensor.' ~ ort ~ '_uberschrift_' ~ nr) %}
                {% if titel in ['unknown', 'unavailable', ''] %}
                  {% set titel = 'Warnung ohne Titel' %}
                {% endif %}
                {% if titel not in ns.texte %}
                  {% set ns.texte = ns.texte + [titel] %}
                {% endif %}
              {% endif %}
            {% endfor %}
          {% endfor %}
          {{ (ns.texte | join(' • ') or 'Keine aktiven NINA-Warnungen') | truncate(250, true) }}
```

Danach die Template-Entitäten neu laden, ein Neustart ist nicht nötig.

## Stolperfalle

In der `configuration.yaml` sind mehrere Statusseiten-Sensoren doppelt definiert, mit gleicher `unique_id`. HA nimmt den ersten Eintrag und ignoriert den zweiten (Fehler im Log: „already exists – ignoring“). Änderungen also immer am ersten Eintrag machen.
