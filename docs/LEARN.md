# Follow-Me Melody & Chord Mode (`LEARN`)

A minimal-diff, zero-heap Follow-Me song trainer compiled directly into SLOOP (`FELUCCA_LEARN=1`).
Songs live as tiny `const` arrays in [`firmware/src/learn_songs.h`](../firmware/src/learn_songs.h) — no user flash format (`FUN5`) changes, no `malloc`, and no runtime MIDI parser on the FM-1.

Each step holds **0** (rest, auto-skipped), **1** (single note), or **2–4** (chord) MIDI notes.

## Using Follow-Me Mode on the FM-1

1. Pick any synth track (tracks 1–3) and preset you like (e.g., an electric piano). Track 4 (drums) triggers drum lanes rather than pitched notes.
2. Hold **`ENV`** for 0.7 s to toggle Learn mode directly from anywhere (or hold **`HOME`** → **`LIGHTS`** → **`LEARN`** → press **`OCT+`**).
3. Press the lit key(s). Your synth preset plays normally so you hear every note and mistake live.

### Hold-Duration Countdown Bar
- Once all notes of the current step are matched, the step stays on screen highlighted (`HOLD`) while the countdown bar drains from full to empty over `hold_ms = dur_units × 15000 / learn_bpm` (at `120 BPM`, `1 unit = 125 ms`).
- Timer runs from the match hit (works cleanly on both hardware and touchscreen emulators like `fm1-emu`). When the bar hits 0, the next step lights up automatically.
- Target key LED(s) stay lit and stray note-ons are ignored while the bar drains, then advance to the next step.

### Chord Simultaneity (`KNOB 4`)
- **`SEQ`** *(default)*: sticky mode — press chord notes in any order at your own pace (ideal for learning shapes or tapping on a tablet). Re-hitting an already-matched note does not count as a mistake.
- **`400MS` / `200MS` / `100MS` / `50MS` / `25MS`**: all notes of a chord must land within the selected window of the first matched note. If too slow, the screen flashes `TOO SLOW`, increments `MISS`, and resets (or starts fresh from your late matching note).

### Controls inside `LEARN`
| Control | Action |
| --- | --- |
| **`KNOB 1`** | Select song |
| **`KNOB 2`** | Transpose (`-12` .. `+12` semitones) |
| **`KNOB 3`** | Toggle match mode: `STRICT` (exact octave) ↔ `FOLD` (any octave of pitch class) |
| **`KNOB 4`** | Chord sync strictness (`SEQ`, `400MS`, `200MS`, `100MS`, `50MS`, `25MS`) |
| **`SELECT`** | Dedicated Learn practice BPM (`40..200`, default `100`; does not modify project BPM) |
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

---

## Releasing for FM-1 Flasher

```sh
git tag v2.9-learn4
git push fork v2.9-learn4
```

Remember that `tools/build.py --release` requires single-digit `X.Y` or `X.Y-suffix` (e.g., `2.9-learn4`, not `2.8.5`).
