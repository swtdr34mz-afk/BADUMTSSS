# BADUMTSSS

A drum kit, and somebody who plays it. The whole window is one pen drawing: hit a drum and it lights up, press GROOVE and he plays. The faster the song, the bigger his show, and a slow one sends him to sleep.

- Five kits: DRY, HALL, DARK, HARD, SNAP
- **SAG** for every drum: the stroke lands late, the skin starts sharp and sinks, a hard kick drags the hats down. Not a compressor
- **PROMILLE**: how much he has had. At 0.0 everything sits on the grid, at 1.0 every drum has its own clock, above that he staggers. Works on his own grooves and on the drum notes in your song
- **AGE**: NEW, OLD or DEAD heads, cymbals and tape
- **HAUDRAUF**: the whole kit into the tape
- LEVEL, TUNE, DAMP for every drum, one ROOM per kit, a groove per kit that you can drag into your song as MIDI
- General MIDI notes, one output for each drum if you like

Windows: VST3. Mac: VST3, AU and app. Linux: VST3, LV2 and app.

## Installing

- **Windows:** copy `BADUMTSSS.vst3` to `C:\Program Files\Common Files\VST3`, then let your DAW look for new plugins.
- **Mac:** open the `.pkg`.
- **Linux:** copy `BADUMTSSS.vst3` to `~/.vst3`.

## The sounds

Made from CC0 recordings: Unruly Drums, Big Rusty Drums and Frankensnare by Karoryfer Samples. `tools/kit/` is the workshop that turns them into the five kits.

## Building

    git clone --recursive https://github.com/swtdr34mz-afk/BADUMTSSS
    cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --config Release
