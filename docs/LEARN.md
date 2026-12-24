# Follow-Me Melody & Chord Mode (`LEARN`)

A minimal-diff, zero-heap Follow-Me song trainer compiled directly into SLOOP (`FELUCCA_LEARN=1`).
Songs live as tiny `const` arrays in [`firmware/src/learn_songs.h`](../firmware/src/learn_songs.h) — no user flash format (`FUN5`) changes, no `malloc`, and no runtime MIDI parser on the FM-1.

Each step holds **0** (rest), **1** (single note), or **2–4** (chord) MIDI notes.

## Using Follow-Me Mode on the FM-1

1. Pick any synth track (tracks 1–3) and preset you like (e.g., an electric piano). Track 4 (drums) triggers drum lanes rather than pitched notes.
2. Hold **`HOME`** to open the menu.
3. Go to **`LIGHTS`** → **`LEARN`** (4th row, below `NOTES`) and press **`OCT+`** (or turn **`KNOB 4`** clockwise).
4. Press the lit key(s). Your synth preset plays normally so you hear every note and mistake live.

### Multi-Note Chord Steps
- All remaining unmatched notes in the current chord light up simultaneously on the keybed and display on the LCD (unmatched bright, matched dim) with a `CHORD k/n` counter.
- **Sticky chord matching:** as each matching key is pressed (together as a real chord, or one finger at a time on a touch emulator like `fm1-emu`), its LED turns off and it is ticked off. Re-hitting an already-matched note in the current chord does **not** count as a mistake. Once every note in the chord is matched, the trainer advances to the next step.

### Controls inside `LEARN`
| Control | Action |
| --- | --- |
| **`KNOB 1`** | Select song |
| **`KNOB 2`** | Transpose (`-12` .. `+12` semitones) |
| **`KNOB 3`** | Toggle match mode: `STRICT` (exact octave) ↔ `FOLD` (any octave of pitch class) |
| **`OCT-` / `OCT+`** | Shift keyboard octave window (`-3` .. `+3`; press both to reset to `0`) |
| **`EDIT`** | Restart current song |
| **`HOME`** | Exit Learn mode back to SLOOP without changing presets or sequencer state |

### Out-of-Range & Match Modes
- **`STRICT`**: lights every target key inside the active 27-key window. If any unmatched note lies outside the window, the LCD shows `<<< OCT-`, `OCT+ >>>`, or `OCT-  OCT+` and the matching `OCT-` / `OCT+` button LED(s) light up.
- **`FOLD`**: lights the closest matching pitch class inside the active window and accepts any octave of each note.

---

## Adding Your Own Songs (`tools/melody_to_learn.py`)

Zero third-party Python dependencies are required. Feed one or more `.mid` files or plain-text note/chord lists (e.g., `Ab4 Eb5 R C4+E4+G4 [Ab4 C5 Eb5]`):

```sh
# Right-hand chords (up to 4 simultaneous notes per step)
python3 tools/melody_to_learn.py my_song.mid:MY_SONG --split-note 60 --chords --window-ms 40 --min-ms 80 --auto-transpose

# Monophonic top-note melody (skyline)
python3 tools/melody_to_learn.py my_song.mid:MY_SONG --split-note 60 --skyline --window-ms 40 --min-ms 80 --auto-transpose
```

Flags:
- `--track N`: extract a single MIDI track.
- `--split-note N` (default `60` / C4): drop bass / left-hand notes below pitch `N`.
- `--chords`: group notes hitting within `--window-ms` into 2–4 note chord steps (keeps top 4 pitches if denser).
- `--skyline`: keep only the highest note when chord notes hit within `--window-ms`.
- `--window-ms MS` (default `40`): onset grouping window.
- `--min-ms 80`: drop short grace notes / glitches.
- `--max-chord N` (default `4`): cap notes per chord step.
- `--transpose N` / `--auto-transpose`: shift song into the FM-1's default `F3..G5` (`53..79`) span.
- `--out`: output header path (default `firmware/src/learn_songs.h`).

Each run prints step count, chord count, estimated flash bytes (`~6 B` per step), pitch span, out-of-range note count, and a suggested `--transpose` value.

### Optional Upstream Audio-to-MIDI Workflow
When starting from an audio recording instead of a clean MIDI file:
1. Isolate the lead/piano stem (e.g., using **Demucs**).
2. Transcribe the isolated stem to `.mid` using **Spotify Basic Pitch**.
3. Pass the `.mid` through `tools/melody_to_learn.py` with `--chords` (for right-hand voicings) or `--skyline` (for single-note melody).
4. Commit the updated `learn_songs.h` and trigger the **Build & Release SLOOP Firmware** GitHub Actions workflow (or push a `v*` tag like `v2.9-learn2`).

---

## Releasing for FM-1 Flasher

```sh
git tag v2.9-learn2
git push fork v2.9-learn2
```

Remember that `tools/build.py --release` requires single-digit `X.Y` or `X.Y-suffix` (e.g., `2.9-learn2`, not `2.8.5`).
