<!-- © 2026 Danvion Michael Grant — all rights reserved -->

# Michael⁹ Grant's Chromatic Chord Canvas — FL Studio plugin

An instrument plugin (VST3, plus AU on macOS) built from the Chromatic Chord Canvas web app, with the **MIC – Music in Color** logo as its background.

Every key you play becomes a full chord, spelled correctly, coloured with your note-to-color map, and drawn live as tiles, an oscilloscope, a pitch-class clock and a coloured piano. The chord also goes out as MIDI, so it can drive other instruments.

## Controls

The Tunsicelody artwork is the plugin's skin: every control and readout sits on its painted counterpart.

| Painted spot | What it does |
|---|---|
| **CATEGORY** dropdown | Chord quality: all 66, grouped by family. |
| **SETTINGS** | Opens Mode (Chord trigger / Play-through), Waveform, Voicing, Blend, Tile shape, Spelling, Attack, Release, A4 tune, Built-in sound, Fifths clock and Random chord. |
| **KEY** knob | Root of the DISPLAY OUTPUT chord. The upper button shows the key; hold it to hear the chord. The lower button switches the spelling (A = auto, sharps or flats). |
| **QUALITY** knob | Sweeps through the qualities. The bars beside it are a live output meter. |
| **CHORD TYPE** | ALTER opens the alterations (flat 5 to no5, tick several); FULL keeps every stacked third in 11th and 13th chords. |
| **RAINBOW** | Your 12 note colours, lit for the chord's notes. Click it to change the blend mode. |
| **TRANSPOSE** / **OCTAVE** faders | -12 to +12 semitones, -2 to +2 octaves. |
| **STRUM** / **VOLUME** | Delay between chord notes (0-300 ms); volume of the built-in sound. |
| **HUMANIZER** | Random timing (up to 30 ms late) and velocity variation (up to 30%). Seeded, so playback repeats exactly. |
| **VELOCITY** | 100% follows how hard you play; 0% plays every note at a fixed velocity. |
| **DISPLAY OUTPUT** | The chord your KEY and QUALITY make: name, formula, blended colour, lowest frequency and note chips. |
| **CURRENT** | The chord you are playing (or played last). |
| **CHROMATIC CLOCK** | Pitch classes of the chord. Click to switch chromatic / circle of fifths. |
| **WAVE & SPECTRUM** | Each note's wave and their sum; the harmonics of each note. |
| **CHORD HISTORY** | Your last 12 chords. Click one to load its key, quality and alterations. |
| **Piano** (C3 to C6) | Shows the chord in your colours; click to play. |

**Animated character:** while FL plays, he nods on every beat in time with your project. When FL is stopped, he nods once each time you play a chord. Every chord also lifts his brush; it stays up while you hold the keys and settles when you let go. Turn it off under SETTINGS → Animate.

**Window size:** drag the bottom-right corner, or choose 50% to 200% under SETTINGS → WINDOW SIZE. The proportions stay fixed and the size is saved with your project. FL Studio's own wrapper Scaling menu (gear → Scaling) may also work, mainly on Windows.

Hover over any control for a tooltip. Everything can be automated in FL Studio and is saved with your project.

## Build

The build runs on GitHub Actions (`.github/workflows/build.yml`) for Windows and macOS. Locally:

```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target ChromaticChordCanvas_VST3
```

Tests: configure with `-DBUILD_HOST_TEST=ON`, then run `CCCEngineTests` and `CCCHostTest` (`--snapshot out.png` renders the window).

Plugin code: `Ccnv` (manufacturer `Dmgr`).

## Licensing note

Built with JUCE 8, which is available under AGPLv3 or a commercial license (with a free tier for small developers). Check juce.com before selling this plugin. VST is a trademark of Steinberg Media Technologies GmbH.

© 2026 Danvion Michael Grant — all rights reserved

<!-- © 2026 Danvion Michael Grant — all rights reserved -->
