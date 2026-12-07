# Gehäuse für die WPS-Brücke

[English](README.md) · **Deutsch**

3D-druckbares Gehäuse für ein ESP32-DevKit (38 Pins, Micro-USB). Die
BOOT-Taste lässt sich von außen drücken, die LED leuchtet durch den Deckel, und
oben ist „WPS BRIDGE“ eingraviert. Außenmaße etwa 60 × 34 × 21 mm, dazu der
Taster.

| Datei | Inhalt |
|---|---|
| `wps-bridge-plate.stl` | alle drei Teile auf einer Platte, druckfertig |
| `wps-bridge-base.stl` | Unterschale (USB-Ausschnitt, Auflagen für die Platine, Platz für angelötete Stiftleisten) |
| `wps-bridge-lid.stl` | Deckel mit Gravur, LED-Fenster mit Lichtleiter, Loch für den Taster |
| `wps-bridge-plunger.stl` | Tastenstößel, der BOOT drückt |
| `wps-bridge-gehaeuse.scad` | OpenSCAD-Quelle, alle Maße als Parameter oben |

## Erst das Board prüfen

DevKit-Klone unterscheiden sich um einige Millimeter. Die Lage von BOOT-Taste
und LED ist für ein typisches 38-Pin-Board angenommen, also das eigene Board
nachmessen und bei Bedarf die Quelle anpassen:

- `btn_x`, `led_x`: Abstand von Taste / LED zur Mittellinie der Platine
- `btn_from_end`, `led_from_end`: Abstand zur USB-Kante der Platine
- `pcb_l`, `pcb_w`: Länge und Breite der Platine
- `btn_h`: Höhe der Taste über der Platine
- `headers = false`, wenn keine Stiftleisten angelötet sind
- sitzt BOOT auf der anderen Seite, `btn_x` negativ machen

## Drucken

- 0,2 mm Schichthöhe, 2 Wandlinien, keine Stützen, PLA oder PETG.
- Alle STL-Dateien sind bereits in Druckausrichtung. Der Deckel liegt mit der
  Außenseite auf dem Druckbett.
- Tipp: Ein Filamentwechsel nach den ersten 0,6 mm macht die Gravur zweifarbig.

## Zusammenbau

1. Platine in die Unterschale legen, USB-Buchse am Ausschnitt.
2. Den Stößel **von innen** in den Deckel stecken, der breite Kragen bleibt
   innen.
3. Deckel aufdrücken, bis er einrastet. Das Ende mit dem „W“ ist das
   Antennenende.

## Nach Änderungen neu exportieren

```bash
openscad -D 'part="plate"' -o wps-bridge-plate.stl wps-bridge-gehaeuse.scad
```

`part` kann `base`, `lid`, `plunger`, `plate` oder `assembly` (nur Ansicht) sein.
