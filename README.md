# esphome-time-schedule

ESPHome external component: `binary_sensor`, který se řídí týdenním rozvrhem
dodaným jako JSON – typicky ze shared atributu ThingsBoard.

## Formát rozvrhu

```json
{
  "mon": [["11:30", "14:00", 1]],
  "tue": [["11:30", "14:00", 1]],
  "sat": [["22:00", "06:00", 0]]
}
```

- Klíče `mon`–`sun`, hodnota je pole intervalů.
- Interval: `["HH:MM", "HH:MM", enable]`.
- Třetí prvek je **enable intervalu** – intervaly s `0` se ignorují.
- Konec intervalu je exkluzivní (`< end`).
- `end < start` znamená interval přes půlnoc (např. `22:00`–`06:00` platí
  daný den večer a následující den ráno).
- Senzor je `on`, pokud aktuální čas spadá do libovolného povoleného
  intervalu, jinak drží `default_state`.

## Použití

```yaml
external_components:
  - source: github://filipek92/esphome-time-schedule
    components: [ time_schedule ]

time:
  - platform: homeassistant
    id: ha_time

binary_sensor:
  - platform: time_schedule
    name: "Kalendář TB"
    id: tb_kalendar
    time_id: ha_time
    default_state: false
    update_interval: 10s
```

Napojení na ThingsBoard shared atribut:

```yaml
thingsboard:
  on_attribute:
    then:
      - lambda: |-
          if (key == "schedule") {
            id(tb_kalendar).set_schedule(value);
          }
```

## Konfigurace

| Volba             | Výchozí | Popis                                        |
|-------------------|---------|----------------------------------------------|
| `time_id`         | –       | ID zdroje času (`time:` komponenta)          |
| `default_state`   | `false` | Stav mimo všechny povolené intervaly         |
| `update_interval` | `10s`   | Perioda vyhodnocení rozvrhu                  |

## Poznámky

- Rozvrh se drží pouze v RAM; po restartu se načte při prvním push
  shared atributů z ThingsBoard.
- Nevalidní JSON je zalogován a předchozí rozvrh zůstává v platnosti.
- Před synchronizací času se rozvrh nevyhodnocuje; po bootu se publikuje
  `default_state`, aby entita nebyla `unknown`.
- Stav se publikuje pouze při změně.

Kompletní ukázka konfigurace: [`example.yaml`](example.yaml).
