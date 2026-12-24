/* SPDX-License-Identifier: GPL-3.0-only */
/* Follow-Me trainer built-in song data (const flash arrays, zero heap).
 * Supports single notes (count=1), rests (count=0), and chords (count=2..4). */
#ifndef FELUCCA_LEARN_SONGS_H
#define FELUCCA_LEARN_SONGS_H

#include <stdint.h>

#define LEARN_REST 255u
#define LEARN_MAX_CHORD 4u

typedef struct {
    uint8_t notes[LEARN_MAX_CHORD]; /* 0..127 sorted low->high; unused slots = LEARN_REST */
    uint8_t count;                  /* 0 = rest, 1 = single note, 2..4 = chord */
    uint8_t dur_units;              /* compact quantized length for display only */
} LearnStep;

typedef struct {
    const char *name;          /* short LCD title */
    uint8_t base_octave_midi;  /* default lowest key pitch (e.g., F3 = 53) */
    uint16_t count;
    const LearnStep *steps;
} LearnSong;

#define LN1(a, d)             {{(a), LEARN_REST, LEARN_REST, LEARN_REST}, 1u, (d)}
#define LN2(a, b, d)          {{(a), (b), LEARN_REST, LEARN_REST}, 2u, (d)}
#define LN3(a, b, c, d)       {{(a), (b), (c), LEARN_REST}, 3u, (d)}
#define LN4(a, b, c, e, d)    {{(a), (b), (c), (e)}, 4u, (d)}
#define LNR(d)                {{LEARN_REST, LEARN_REST, LEARN_REST, LEARN_REST}, 0u, (d)}

/* Song 1: 1-octave C major scale smoke test (all white keys, C4..C5) */
static const LearnStep LEARN_SONG_0_STEPS[] = {
    LN1(60u, 4u), /* C4 */
    LN1(62u, 4u), /* D4 */
    LN1(64u, 4u), /* E4 */
    LN1(65u, 4u), /* F4 */
    LN1(67u, 4u), /* G4 */
    LN1(69u, 4u), /* A4 */
    LN1(71u, 4u), /* B4 */
    LN1(72u, 4u), /* C5 */
};

/* Song 2: Placeholder monophonic motif (white + black keys, crosses G5 -> OCT+ test) */
static const LearnStep LEARN_SONG_1_STEPS[] = {
    LN1(68u, 2u), /* G#4 / Ab4 */
    LN1(75u, 2u), /* D#5 / Eb5 */
    LN1(77u, 2u), /* F5  */
    LN1(80u, 4u), /* G#5 / Ab5 (above default G5=79: tests OCT+) */
    LN1(82u, 2u), /* A#5 / Bb5 (above default G5=79: tests OCT+) */
    LN1(80u, 2u), /* G#5 / Ab5 */
    LN1(78u, 2u), /* F#5 / Gb5 */
    LN1(77u, 2u), /* F5  */
    LN1(75u, 4u), /* D#5 / Eb5 */
    LN1(73u, 2u), /* C#5 / Db5 */
    LN1(72u, 2u), /* C5  */
    LN1(70u, 2u), /* A#4 / Bb4 */
    LN1(68u, 4u), /* G#4 / Ab4 */
    LN1(63u, 2u), /* D#4 / Eb4 */
    LN1(65u, 2u), /* F4  */
    LN1(68u, 6u), /* G#4 / Ab4 */
};

/* Song 3: Multi-note chord smoke test (triads + dyads + black keys + OCT+ chord) */
static const LearnStep LEARN_SONG_2_STEPS[] = {
    LN3(60u, 64u, 67u, 4u), /* C maj:  C4 E4 G4 */
    LN3(65u, 69u, 72u, 4u), /* F maj:  F4 A4 C5 */
    LN3(67u, 71u, 74u, 4u), /* G maj:  G4 B4 D5 */
    LN3(60u, 64u, 67u, 4u), /* C maj:  C4 E4 G4 */
    LN3(68u, 72u, 75u, 4u), /* Ab maj: G#4 C5 D#5 */
    LN3(61u, 65u, 68u, 4u), /* Db maj: C#4 F4 G#4 */
    LN2(63u, 70u, 4u),      /* Eb dyad: D#4 A#4 */
    LN3(72u, 75u, 80u, 4u), /* Ab/C:   C5 D#5 G#5 (crosses G5: tests OCT+) */
};

static const LearnSong LEARN_SONGS[] = {
    {"C MAJOR SCALE",  53u, (uint16_t)(sizeof(LEARN_SONG_0_STEPS) / sizeof(LEARN_SONG_0_STEPS[0])), LEARN_SONG_0_STEPS},
    {"LINUS HOOK",     53u, (uint16_t)(sizeof(LEARN_SONG_1_STEPS) / sizeof(LEARN_SONG_1_STEPS[0])), LEARN_SONG_1_STEPS},
    {"CHORD VOICINGS", 53u, (uint16_t)(sizeof(LEARN_SONG_2_STEPS) / sizeof(LEARN_SONG_2_STEPS[0])), LEARN_SONG_2_STEPS},
};

#define LEARN_SONG_COUNT (sizeof(LEARN_SONGS) / sizeof(LEARN_SONGS[0]))

#endif /* FELUCCA_LEARN_SONGS_H */
