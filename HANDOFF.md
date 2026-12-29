# HANDOFF BADUMTSSS (29.12.2026)

## Stand
- Noch kein Plugin-Code. Fertig sind Klang-Werkstatt (DRY-Kit, dritte Fassung) und die spielbare Vorschau der Oberfläche.
- DRY wartet auf die Hör-Abnahme.

## Entscheidungen
- Name BADUMTSSS. 5 Kits als Presets: DRY, HALL, DARK, HARD, SNAP (Namen vorläufig).
- Oberfläche: Kritzelzeichnung, weiß auf schwarz, Trommler mit Glatze und Ziegenbart, ganzes Schlagzeug, gespieltes Teil blitzt weiß auf.
- Regler: LEVEL/TUNE/DAMP je Teil, ROOM, HAUDRAUF (Druck und Dreck), VOLUME. Groove-Teil soll BUMMTSCHAK heißen (Vorschlag).
- Klang: nur CC0-Aufnahmen. Nichts aus anderen Plugins oder Libraries ins Repo, auch keine Referenzaufnahmen.
- Ziel: fett, tief, dunkler kurzer Raum, etwas dreckig. Snare-Grundton um 180 Hz. Hall nie hell.

## Bauen
    cd tools/kit && ./get_samples.sh && mkdir -p out && python3 make.py && python3 mix.py    # out/BADUMTSSS_dry_kit.wav
    python3 preview.py    # ui/kit.wav + kit.json, danach als mp3 (160k) nach ui/kit.mp3

## Nächster Schritt
1. Hör-Abnahme DRY, dann HALL, DARK, HARD, SNAP mit derselben Werkstatt (andere Snares: Frankensnare, Unruly s13).
2. Abläufe (build, automerge, auto-release), VERSION und CHANGES.md auf main, [major] für 1.0.
3. JUCE: Sampler (Anschlagstärken, wechselnde Schläge), Raum, HAUDRAUF, Oberfläche aus ui/panel.js und ui/font.js übertragen, Einzelausgänge, GM-Noten, D4WN-Ausweis.
