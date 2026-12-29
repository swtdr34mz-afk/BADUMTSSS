/* the offline manual of BADUMTSSS */
#pragma once
#include "SwtdHelp.h"

static const swtd::ManLine kManual[] = {
    { 'P', "A drum kit, and somebody who plays it. Five kits, recorded strokes, no copy sounds like the one before.", "" },
    { 'H', "Playing", "" },
    { 'P', "Click the drums, or play notes: the usual General MIDI drum map. 36 kick, 38 snare, 40 rimshot, 37 stick on the rim, 42 closed hi-hat, 46 open, 44 foot, 60 half open, 50 and 48 high tom, 47 and 45 mid tom, 43 low tom, 41 floor tom, 49 crash, 51 ride, 53 bell, 52 china. Pressure on a cymbal's key chokes it.", "" },
    { 'P', "Hit a drum and the four knobs in the middle belong to it.", "" },
    { 'H', "SAG", "" },
    { 'P', "Not a compressor: it is how he plays and how the skin answers. Every drum has its own SAG. The stroke lands a little late, the head starts sharp and sinks, the sound swells behind it, and a hard kick drags the hats down for a moment. In the picture the cymbals hang.", "" },
    { 'H', "PROMILLE", "" },
    { 'P', "At 0.0 he plays what is written. At 1.0 every drum runs on its own clock: the snare comes early, the kick late, the hats walk almost straight. That is no swing knob, the kick and the snare go different ways. Above 1.5 the sticks no longer agree, and in his own groove a soft stroke gets lost.", "" },
    { 'P', "It works on his own groove and on the notes in your song. What you play by hand while the song stands still stays as you play it.", "" },
    { 'H', "GROOVE", "" },
    { 'P', "Every kit has one. With the song standing still he plays in the kit's tempo, with the song running he follows it. The faster it is, the bigger his show: from 100 BPM he starts to play around, at 170 there is no holding him. Below 84 BPM he gets tired and plays on in his sleep. Drag the word GROOVE into your song, or click the kit's name and choose \"Groove as a MIDI file\": the notes lie on the grid, PROMILLE does the rest.", "" },
    { 'H', "AGE, ROOM, HAUDRAUF", "" },
    { 'R', "AGE", "NEW, OLD or DEAD: worn heads, greasy cymbals, a tape machine that has seen better days. The older, the darker." },
    { 'R', "ROOM", "The room of the kit. HALL has the big one." },
    { 'R', "HAUDRAUF", "The whole kit into the tape. The level stays, everything else does not. You can see it, too: the further up, the higher he swings." },
    { 'H', "Outputs", "" },
    { 'P', "Click the kit's name, OUTPUTS, SPLIT: every drum and the room go to outputs of their own, as far as your DAW has switched them on. The rest stays in the mix.", "" },
    { 'H', "Your own kits", "" },
    { 'P', "Click the kit's name, \"Save as...\". They lie in Documents/swtdr34mz/BADUMTSSS/Presets and stay through every update.", "" },
    { 'H', "Right-click", "" },
    { 'P', "On any knob: MIDI Learn and your DAW's own menu. Double-click a knob: back to its start value.", "" },
    { 'H', "Where the strokes come from", "" },
    { 'P', "The recordings are free samples (CC0) by Karoryfer: Unruly Drums, Big Rusty Drums and Frankensnare. Thank you. Everything that makes them sag, age and drink is made here.", "" },
    { 0, nullptr, nullptr },
};
