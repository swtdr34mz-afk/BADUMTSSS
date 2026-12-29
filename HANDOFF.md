# HANDOFF BADUMTSSS

**Stand 29.12.2026:** 1.0 ist draußen. Auf dem Branch `hands` liegen die neuen Arme des Trommlers (Testversion, Labels `test` und `hold`).
**Nächster Schritt:** nach dem Okay `test` und `hold` weg, dann Release. Vorher im Homepage-Repo den Entwurfs-PR mit dem neuen Bild (`img/badumtsss.jpg`, Manual) und den Discord-Text in die Warteschlange legen. In einer echten DAW noch nicht ausprobiert: das Ziehen des Wortes GROOVE in die Spur.

**Entscheidungen**
- Kritzelzeichnung weiß auf schwarz, Trommler mit Glatze und Ziegenbart, ganzes Schlagzeug, Gespieltes blitzt auf. HAUDRAUF = der große Regler.
- SAG gehört zum Spielen, nicht zum Klang, ist kein Kompressor. Jede Trommel hat ihren eigenen Regler und ihre eigene Art (Tabelle in `dsp/tables.h`).
- AGE: NEW, OLD (Start), DEAD. Nie doppelte oder verstimmte Kopien, nichts darf klappern oder rasseln. Gesamtklang nicht hell, DRY ist der Maßstab.
- PROMILLE 0.0 bis 3.0, Start 1.0 = der abgenommene Groove. Kein Swing: Snare früh, Kick spät, Hats fast gerade, in jeder Runde gleich. Weil nichts vor seiner Zeit klingen kann, steht die früheste Snare auf dem Schlag und alles andere dahinter. Gilt für den eigenen Groove und die Noten im laufenden Song, nicht für das, was man bei stehendem Song von Hand spielt.
- Trommler: Rechtshänder. Seine rechte Hand (im Bild links angewachsen) spielt Hat, Ride und Crash und kreuzt über die linke, die linke spielt die Snare, Fills gehen von Hand zu Hand. HAUDRAUF sieht man in den Armen: Er holt bis über den Kopf aus.
- Nur eigene Grooves und nur CC0-Aufnahmen. Nichts aus anderen Plugins oder Libraries ins Repo, auch keine Referenzaufnahmen. In öffentlichen Texten keine Künstlernamen.
- Offene Hats: Schimmer statt Bauch, nur wenig lauter als die geschlossenen. Hats extrem breit. Kick groß mit leichtem Tom-Charakter. Snare groß.

**Code**
- `dsp/tables.h`: alle Zahlen (SAG, AGE, Räume, Grooves), gleich wie in `tools/kit` (`sag.py`, `kits.py`, `grooves.py`): beide ändern. `dsp/engine.h`: der Trommler (`strike`, `walk`) und das Kit. `dsp/dsp.h`: Filter, Band, Raum.
- `res/kits/`: die Schläge als OGG, von `tools/kit/pack.py`. `src/Kits.h` packt sie einmal je Kit für alle Fenster aus.
- `src/draw/`: `ink.h` malt Linien selbst (schnell, überall gleich), `band.h` ist die ganze Zeichnung (aus `ui/panel.js` übertragen), In `band.h` verteilt `price` die Schläge auf die Hände (`plan` sucht den besten Weg durch den ganzen Groove), `pose` bewegt einen Arm. `alphabet.h` kommt aus `ui/font.js` (`node tools/alphabet.js`).
- `ui/` ist die alte Browser-Vorschau.

**Prüfen**
- `cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DBD_TOOLS=ON -DBD_FORMATS=VST3 -DSWTD_STANDARD=ON`, Ziele `bd_test` (`xvfb-run -a bd_test shots`, `bd_test OUT.wav KIT SEKUNDEN promille=2`) und `StandardTest` (frisches HOME).
- Ohne JUCE: `tests/render.cpp` (Klang), `tests/picture.cpp` (Bild).

**Kits neu bauen:** `cd tools/kit && ./get_samples.sh && mkdir -p out && python3 slack.py && python3 kits.py && python3 pack.py`
