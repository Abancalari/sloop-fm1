# Follow-Me Melody Mode (`LEARN`)

A minimal-diff, zero-heap Follow-Me song trainer compiled directly into SLOOP (`FELUCCA_LEARN=1`).
Songs live as tiny `const` arrays in [`firmware/src/learn_songs.h`](../firmware/src/learn_songs.h) — no user flash format (`FUN5`) changes, no `malloc`, and no runtime MIDI parser on the FM-1.

## Using Follow-Me Mode on the FM-1

1. Pick any synth track (tracks 1–3) and preset you like (e.g., an electric piano). Track 4 (drums) triggers drum lanes rather than pitched notes.
2. Hold **`HOME`** to open the menu.
3. Go to **`LIGHTS`** → **`LEARN`** (4th row, below `NOTES`) and press **`OCT+`** (or turn **`KNOB 4`** clockwise).
4. Press the lit key. Your synth preset plays normally so you hear every note and mistake live.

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
- **`STRICT`**: lights the exact target key inside the active 27-key window. If the target lies outside the window, no key is lit and the LCD shows `<<< OCT-` or `OCT+ >>>` while the matching `OCT-` / `OCT+` button LED lights up.
- **`FOLD`**: lights the closest key matching the target pitch class inside the active window and accepts any octave of that note.

---

## Adding Your Own Songs (`tools/melody_to_learn.py`)

Zero third-party Python dependencies are required. Feed one or more `.mid` files or plain-text note lists (e.g., `Ab4 Eb5 Eb5 F5 R Ab5`):

```sh
python3 tools/melody_to_learn.py my_song.mid:MY_SONG --split-note 60 --skyline --window-ms 40 --min-ms 80 --auto-transpose
```

Flags:
- `--track N`: extract a single MIDI track.
- `--split-note N` (default `60` / C4): drop bass / left-hand notes below pitch `N`.
- `--skyline` + `--window-ms 40`: keep only the highest note when chord notes hit within 40 ms.
- `--min-ms 80`: drop short grace notes / glitches.
- `--transpose N` / `--auto-transpose`: shift song into the FM-1's default `F3..G5` (`53..79`) span.
- `--out`: output header path (default `firmware/src/learn_songs.h`).

Each run prints note count, estimated flash bytes, pitch span, out-of-range note count, and a suggested `--transpose` value. Keep total songs small to stay well inside the FM-1's 1 MiB flash budget (`APP_SLOT = 581,564` B).

### Optional Upstream Audio-to-MIDI Workflow
When starting from an audio recording instead of a clean MIDI file:
1. Isolate the lead melody (or hum the melody cleanly), e.g., using **Demucs** to separate vocals/lead from drums and bass.
2. Transcribe the isolated monophonic stem to `.mid` using **Spotify Basic Pitch**.
3. Pass the resulting `.mid` through `tools/melody_to_learn.py --skyline --split-note 60 --min-ms 80 --auto-transpose` to strip stray harmonies and glitches and emit `firmware/src/learn_songs.h`.
4. Commit the updated `learn_songs.h` and trigger the **Build & Release SLOOP Firmware** GitHub Actions workflow (or push a `v*` tag like `v2.9-learn2`) to build a flashable `.fwsc` for FM-1 Flasher.

---

## Releasing for FM-1 Flasher

```sh
git tag v2.9-learn2
git push fork v2.9-learn2
```

Remember that `tools/build.py --release` requires single-digit `X.Y` or `X.Y-suffix` (e.g., `2.9-learn2`, not `2.8.5`).
