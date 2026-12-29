# HANDOFF BADUMTSSS (29.12.2026)

## Stand
- Noch kein Plugin-Code. Fertig sind Klang-Werkstatt und die spielbare Vorschau der Oberfläche.
- DRY ist abgenommen (29.12.2026, AGE auf OLD): große, stumpfe Felle ohne schiefe Kopien (`slack.py`), SAG je Trommel und AGE (`sag.py`).
- HALL, DARK, HARD, SNAP gebaut (`kits.py`: Trommeln in KITS, Raum/Kleber/SAG/Pegel in MIX). Erste Fassung, wartet auf die Hör-Abnahme.
- Die Vorschau hat alle fünf Kits, umschaltbar oben links, auch während der Groove läuft.
- Vier Toms im Klang (t14, t15, t16, t18), in der Vorschau sind nur drei gezeichnet.
- `make.py`/`mix.py` sind die saubere dritte Fassung, `slack.py` nutzt davon nur die Leser.

## Entscheidungen
- Name BADUMTSSS. 5 Kits als Presets: DRY, HALL, DARK, HARD, SNAP (Namen vorläufig).
- Oberfläche: Kritzelzeichnung, weiß auf schwarz, Trommler mit Glatze und Ziegenbart, ganzes Schlagzeug, gespieltes Teil blitzt weiß auf.
- SAG gehört zum Spielen, nicht zum Klang, und ist kein Kompressor. Jedes Teil hat seinen eigenen Regler und seine eigene Art (Tabelle P in `sag.py`): später kommen, Tonhöhe sackt, andere runterziehen, aufblühen, Hats kleben ineinander.
- Im Bild hängt jedes Teil nach seinem SAG, der Trommler wird mit dem Mittelwert müde.
- AGE: Schalter mit drei Stellungen NEW, OLD (Start), DEAD. Nimmt jeder Trommel ihre Höhen, verwischt die Anschlagkante (Allpässe), laute Höhen geben zuerst nach, der Raum wird dunkler, etwas Tape-Eiern. Nie doppelte oder verstimmte Kopien, nichts darf klappern oder rasseln. Der Trommler altert im Bild mit.
- Gesamtklang nicht hell. DRY ist der Maßstab für alle Kits.
- Alle Lagen eines Schlags auf denselben Ton stimmen, sonst schwebt es und klingt locker.
- Hats extrem breit, nicht kristallklar. Kick groß mit leichtem Tom-Charakter. Snare groß und fast assig.
- Regler: LEVEL/TUNE/DAMP/SAG je Teil, AGE, ROOM, HAUDRAUF (Druck und Dreck), VOLUME. Groove-Teil soll BUMMTSCHAK heißen (Vorschlag).
- Jedes Kit hat seinen eigenen, selbst geschriebenen Groove (`grooves.py`). Gefühl: leicht betrunken, nicht einfach Swing. Jede Trommel hat ihre eigene Uhr (Snare zu früh, Kick zwischen den Zählzeiten spät, Hats fast gerade), in jeder Runde gleich (Tabelle FEEL). Keine Grooves aus anderen Plugins übernehmen, auch nicht abgeschrieben. In öffentlichen Texten keinen Künstlernamen nennen.
- Offene Hats: Schimmer statt Bauch (`openhat` in `slack.py`), nur wenig lauter als die geschlossenen.
- Klang: nur CC0-Aufnahmen. Nichts aus anderen Plugins oder Libraries ins Repo, auch keine Referenzaufnahmen.
- Ziel: fett, tief, dunkler kurzer Raum, etwas dreckig. Snare-Grundton um 180 Hz. Hall nie hell.

## Bauen
    cd tools/kit && ./get_samples.sh && mkdir -p out && python3 slack.py && python3 sag.py    # DRY, out/BADUMTSSS_dry_kit.wav
    python3 kits.py    # die anderen vier, etwa 7 Minuten; einzeln: kits.py HARD kick
    python3 preview.py HALL    # ui/kit-hall.wav + .json, danach als mp3 (160k); einmal je Kit

## Nächster Schritt
1. Hör-Abnahme HALL, DARK, HARD, SNAP.
2. Abläufe (build, automerge, auto-release), VERSION und CHANGES.md auf main, [major] für 1.0.
3. JUCE: Sampler (Anschlagstärken, wechselnde Schläge), Raum, AGE, HAUDRAUF, Oberfläche aus ui/panel.js und ui/font.js übertragen, Einzelausgänge, GM-Noten, D4WN-Ausweis.
