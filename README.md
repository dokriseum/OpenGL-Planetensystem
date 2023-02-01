# Planetensystem in OpenGL

Sonne, acht Planeten, Pluto und Erdmond in C++ mit OpenGL 3.3. Die Positionen werden für ein echtes Datum berechnet; beim Start ist das die aktuelle Systemzeit.

## Was physikalisch stimmt

Bahnen: Keplerellipsen aus den Bahnelementen von JPL („Keplerian Elements for Approximate Positions of the Major Planets“, Tabelle 1, gültig 1800 bis 2050) samt ihren Änderungen pro Jahrhundert. Die Erde läuft dabei um den Schwerpunkt Erde-Mond. Der Mond nutzt die Näherungsformeln des Astronomical Almanac mit Evektion, Variation und jährlicher Gleichung (etwa 0,3° genau).

Rotation: Pollage und Nullmeridian jedes Körpers nach IAU. Damit stimmen Achsneigung, Drehsinn (Venus und Uranus rückläufig), Tageslänge und die Jahreszeiten. Der Subsolarpunkt der Erde liegt am 21.06.2026 um 12:00 UTC bei 23,44° N.

Form: Jupiter, Saturn, Uranus, Neptun, Mars und Erde sind abgeplattet, Saturn zum Beispiel um knapp 10 %.

Licht: Die Sonne im Ursprung ist die einzige Lichtquelle. Die Lichtrichtung wird pro Pixel berechnet, die Nachtseiten sind schwarz. Die Bestrahlung fällt mit 1/r² ab; die Kamera belichtet für den gerade betrachteten Körper nach, sonst wäre Neptun 900-mal dunkler als die Erde. Gerechnet wird in linearem Licht mit sRGB-Texturen und Tonemapping.

Schatten: Sonnen- und Mondfinsternisse entstehen aus der Überdeckung von Sonnenscheibe und Körperscheibe, also mit Kern- und Halbschatten. Im Erdschatten bekommt der Mond schwaches rotes Licht. Saturn wirft seinen Schatten auf die Ringe, die Ringe werfen ihren auf Saturn.

Saturnringe: C-, B- und A-Ring, Cassinische Teilung, Encke-Teilung und F-Ring an ihren echten Radien. Die Deckkraft folgt aus der optischen Dicke. Von der unbeleuchteten Seite erscheint der dichte B-Ring dunkel und der dünne C-Ring hell, so wie auf Cassini-Aufnahmen.

Hintergrund: Zufällige Sterne, dazu ein dichteres Band in der echten Lage der Milchstraßenebene. Die einzelnen Sterne stammen aus keinem Katalog.

## Was vereinfacht ist

Im Anschauungsmaßstab (Vorgabe) sind die Planeten 200-fach und die Sonne 30-fach vergrößert, die Abstände zur Sonne bleiben echt. Den Abstand Erde-Mond streckt das Programm nur so weit, dass der vergrößerte Mond nicht in der vergrößerten Erde steckt. Dadurch ist sein Schatten auf der Erde größer und Finsternisse treten öfter auf als in Wirklichkeit. Mit `M` oder `--echt` schaltet man auf den echten Maßstab um; dann stimmen auch die Finsternisse.

Störungen der Planeten untereinander, Präzession der Erdachse und die Monde von Mars bis Neptun fehlen.

Texturen: `erde.bmp` liegt um 180° gedreht in der Datei und wird beim Laden gedreht. `pluto.bmp` enthält das Mandrill-Testbild; Pluto bekommt deshalb die Merkur-Karte, getönt auf Plutos Farbe. Auch der Mond hat keine eigene Textur und nutzt die Merkur-Karte in Graustufen. Für Venus liegt die Radarkarte der Oberfläche bei, darüber kommt eine Wolkenschicht. Wer bessere Karten hat (equirektangular, 2:1, Nullmeridian in der Bildmitte, Norden oben, 24-Bit-BMP), legt sie einfach in `src/resources` ab.

## Bauen

Voraussetzungen: CMake ab 3.10 und ein C++17-Compiler. GLFW und GLM liegen in `lib/`. Der OpenGL-Loader glad kommt aus `lib/glfw/deps`.

Debian, Ubuntu, Linux Mint:

```
sudo apt install build-essential cmake libgl1-mesa-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libxkbcommon-dev libwayland-dev wayland-protocols
cmake -S . -B build
cmake --build build -j
./build/Planetensystem
```

GLFW 3.4 baut standardmäßig auch die Wayland-Unterstützung. Ohne die Wayland-Pakete geht es mit `cmake -S . -B build -DGLFW_BUILD_WAYLAND=OFF`.

macOS: genauso mit CMake, ohne die apt-Pakete. Windows: den Ordner in Visual Studio öffnen und das Ziel `Planetensystem.exe` wählen.

## Steuerung

| Taste | Wirkung |
|---|---|
| linke Maustaste ziehen, Pfeil links/rechts | Kamera um den Körper drehen |
| Mausrad, W/S | zoomen |
| 0 bis 9 | Sonne, Merkur, Venus, Erde, Mars, Jupiter, Saturn, Uranus, Neptun, Pluto |
| Tab, Umschalt+Tab | nächster oder vorheriger Körper (mit Mond) |
| Pfeil hoch/runter | Zeitraffer von Echtzeit bis 1 Jahr pro Sekunde |
| Leertaste | Pause |
| R | Zeit rückwärts |
| J | zurück zum aktuellen Datum |
| M | echter Maßstab ein/aus |
| O | Bahnen und Positionsmarken ein/aus |
| L | Lichtabfall mit 1/r² ein/aus |
| A | schwaches Restlicht auf den Nachtseiten |
| P | Bildschirmfoto als PNG |
| Esc | beenden |

Datum, Zeitraffer und Fokus stehen in der Titelleiste.

## Startoptionen

```
--datum JJJJ-MM-TT[THH:MM]   Startzeit in UTC
--fokus NAME|NR              sonne, merkur, ..., pluto, mond oder 0 bis 10
--abstand R                  Kameraabstand in Radien des Körpers
--winkel GRAD                Winkel zwischen Kamera und Sonne, vom Körper aus
--hoehe GRAD                 Kamerahöhe über der Ekliptik
--echt                       echter Maßstab
--pause                      angehalten starten
--bild DATEI.png             ein Bild rendern, speichern, beenden
```

Beispiel, die totale Sonnenfinsternis vom 12. August 2026:

```
./build/Planetensystem --datum 2026-08-12T17:46 --fokus erde --winkel -40 --hoehe 40 --abstand 5 --pause
```

## Aufbau

- `src/cpp/Ephemeriden.*`: Kepler-Gleichung, Bahnelemente, IAU-Rotation, Datum
- `src/cpp/Universumskoerper.*`: Daten aller Körper und ihre Position zu einem Zeitpunkt
- `src/cpp/Applikation.*`: Fenster, Eingabe, Kamera, Zeichnen
- `src/cpp/Geometrie.*`: Kugel, Ring, Quadrat
- `src/shader/`: Planeten, Sonne, Ringe, Bahnen, Sterne, Lichthof

Gerechnet wird in doppelter Genauigkeit mit 1 Einheit = 1 Million km. Vor dem Zeichnen zieht das Programm die Kameraposition ab, damit `float` im Shader auch bei Pluto in 6 Milliarden km Entfernung genau genug bleibt. Ein logarithmischer Tiefenpuffer deckt Abstände von 1 km bis 10¹² km ab.
