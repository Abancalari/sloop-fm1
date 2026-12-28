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

/* Song 2: Linus and Lucy right-hand A-section rocking double-stops (Ab major).
 * Hand position: 1=C4(60), 2=Eb4(63), 3=Ab4(68), 4=Bb4(70), 5=C5(72).
 * Note: FM-1 FONT_L displays sharps (G#=Ab, A#=Bb, D#=Eb). */
static const LearnStep LEARN_SONG_1_STEPS[] = {
    /* Main cycle: 1 -> 2 -> 3 -> 3 -> 2 -> 1 -> 2 -> 1 */
    LN2(60u, 68u, 2u), /* Pos 1: C4  + Ab4 (G#4) */
    LN2(63u, 70u, 2u), /* Pos 2: Eb4 + Bb4 (D#4 A#4) */
    LN2(68u, 72u, 2u), /* Pos 3: Ab4 + C5  (G#4 C5) */
    LN2(68u, 72u, 2u), /* Pos 3: Ab4 + C5  (G#4 C5) */
    LN2(63u, 70u, 2u), /* Pos 2: Eb4 + Bb4 (D#4 A#4) */
    LN2(60u, 68u, 2u), /* Pos 1: C4  + Ab4 (G#4) */
    LN2(63u, 70u, 2u), /* Pos 2: Eb4 + Bb4 (D#4 A#4) */
    LN2(60u, 68u, 4u), /* Pos 1: C4  + Ab4 (G#4) */
    LNR(2u),           /* brief rest before turnaround */
    /* Turnaround: (Eb+Ab) -> (Eb+Bb)x2 -> (C+Ab) -> (Eb+Bb)x2 */
    LN2(63u, 68u, 2u), /* Eb4 + Ab4 (D#4 G#4) */
    LN2(63u, 70u, 2u), /* Eb4 + Bb4 (D#4 A#4) */
    LN2(63u, 70u, 2u), /* Eb4 + Bb4 (D#4 A#4) */
    LN2(60u, 68u, 2u), /* C4  + Ab4 (C4  G#4) */
    LN2(63u, 70u, 2u), /* Eb4 + Bb4 (D#4 A#4) */
    LN2(63u, 70u, 4u), /* Eb4 + Bb4 (D#4 A#4) */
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

/* Song 4: La Vie en Rose right-hand (C major, 4/4, ♩ = 76 Swing, 20 bars).
 * 1 dur_unit = 1 sixteenth note (16 units/bar). Range: B3(59)..E5(76),
 * fits default F3(53)..G5(79) with no octave shifts needed.
 * Note: Bar 16 last two notes and Bar 20 whole note have fermatas on sheet. */
static const LearnStep LEARN_SONG_3_STEPS[] = {
    /* Bar 1: C5. B4 A4 G4 E4 C5 */
    LN1(72u, 6u), LN1(71u, 2u), LN1(69u, 2u), LN1(67u, 2u), LN1(64u, 2u), LN1(72u, 2u),
    /* Bar 2: B4. A4 G4 E4 C4 B4 */
    LN1(71u, 6u), LN1(69u, 2u), LN1(67u, 2u), LN1(64u, 2u), LN1(60u, 2u), LN1(71u, 2u),
    /* Bar 3: A4. G4 E4 B3 C4 B4 */
    LN1(69u, 6u), LN1(67u, 2u), LN1(64u, 2u), LN1(59u, 2u), LN1(60u, 2u), LN1(71u, 2u),
    /* Bar 4: A4 G4 (half notes) */
    LN1(69u, 8u), LN1(67u, 8u),
    /* Bar 5: C5. B4 A4 G4 F4 C5 */
    LN1(72u, 6u), LN1(71u, 2u), LN1(69u, 2u), LN1(67u, 2u), LN1(65u, 2u), LN1(72u, 2u),
    /* Bar 6: B4. A4 G4 F4 D4 B4 */
    LN1(71u, 6u), LN1(69u, 2u), LN1(67u, 2u), LN1(65u, 2u), LN1(62u, 2u), LN1(71u, 2u),
    /* Bar 7: A4. G4 F4 C#4 D4 B4 */
    LN1(69u, 6u), LN1(67u, 2u), LN1(65u, 2u), LN1(61u, 2u), LN1(62u, 2u), LN1(71u, 2u),
    /* Bar 8: A4 G4 (half notes) */
    LN1(69u, 8u), LN1(67u, 8u),
    /* Bar 9: C5. B4 A4 G4 E4 C5 */
    LN1(72u, 6u), LN1(71u, 2u), LN1(69u, 2u), LN1(67u, 2u), LN1(64u, 2u), LN1(72u, 2u),
    /* Bar 10: B4. A4 G4 E4 C4 B4 */
    LN1(71u, 6u), LN1(69u, 2u), LN1(67u, 2u), LN1(64u, 2u), LN1(60u, 2u), LN1(71u, 2u),
    /* Bar 11: A4. G4 E4 B3 C4 C4 */
    LN1(69u, 6u), LN1(67u, 2u), LN1(64u, 2u), LN1(59u, 2u), LN1(60u, 2u), LN1(60u, 2u),
    /* Bar 12: C5 C5 (half notes) */
    LN1(72u, 8u), LN1(72u, 8u),
    /* Bar 13: D5(8) D5(4) C5(8) D5(4~8) D5(16) C5(16) */
    LN1(74u, 2u), LN1(74u, 4u), LN1(72u, 2u), LN1(74u, 6u), LN1(74u, 1u), LN1(72u, 1u),
    /* Bar 14: D5(4) D5(16) C5(16) G4(8~2) */
    LN1(74u, 4u), LN1(74u, 1u), LN1(72u, 1u), LN1(67u, 10u),
    /* Bar 15: D5(8) D5(4) C5(8) D5(4~8) D5(16) C5(16) */
    LN1(74u, 2u), LN1(74u, 4u), LN1(72u, 2u), LN1(74u, 6u), LN1(74u, 1u), LN1(72u, 1u),
    /* Bar 16: D5(8) C5(8) A4(8) C5(8) E5(4, fermata) D5(4, fermata) */
    LN1(74u, 2u), LN1(72u, 2u), LN1(69u, 2u), LN1(72u, 2u), LN1(76u, 4u), LN1(74u, 4u),
    /* Bar 17: C5. B4 A4 G4 E4 C5 */
    LN1(72u, 6u), LN1(71u, 2u), LN1(69u, 2u), LN1(67u, 2u), LN1(64u, 2u), LN1(72u, 2u),
    /* Bar 18: B4. A4 G4 E4 C4 B4 */
    LN1(71u, 6u), LN1(69u, 2u), LN1(67u, 2u), LN1(64u, 2u), LN1(60u, 2u), LN1(71u, 2u),
    /* Bar 19: A4 G4 A4 B4 (quarters) */
    LN1(69u, 4u), LN1(67u, 4u), LN1(69u, 4u), LN1(71u, 4u),
    /* Bar 20: C5 (whole note, fermata) */
    LN1(72u, 16u),
};

/* Song 5: The Pink Panther Theme main melody (E minor, 4/4 swing, ~116 BPM).
 * 1 dur_unit = 1 sixteenth note. Range: D4(62)..E5(76), fits default
 * F3(53)..G5(79) with no octave shifts needed.
 * Note: FM-1 FONT_L displays sharps (A#4 = Bb4, D# = Eb). */
static const LearnStep LEARN_SONG_4_STEPS[] = {
    /* Phrase 1: D#4 E4, F#4 G4 */
    LN1(63u, 2u), LN1(64u, 6u), LN1(66u, 2u), LN1(67u, 6u),
    /* Phrase 2: D#4 E4 F#4 G4 C5 B4 E4 G4 B4 A#4(Bb4), A4 G4 E4 D4 E4 */
    LN1(63u, 2u), LN1(64u, 2u), LN1(66u, 2u), LN1(67u, 2u),
    LN1(72u, 2u), LN1(71u, 2u), LN1(64u, 2u), LN1(67u, 2u),
    LN1(71u, 2u), LN1(70u, 10u),
    LN1(69u, 2u), LN1(67u, 2u), LN1(64u, 2u), LN1(62u, 2u), LN1(64u, 8u),
    /* Phrase 3: D#4 E4, F#4 G4 */
    LN1(63u, 2u), LN1(64u, 6u), LN1(66u, 2u), LN1(67u, 6u),
    /* Phrase 4: D#4 E4 F#4 G4 C5 B4 G4 B4 E5 D#5 */
    LN1(63u, 2u), LN1(64u, 2u), LN1(66u, 2u), LN1(67u, 2u),
    LN1(72u, 2u), LN1(71u, 2u), LN1(67u, 2u), LN1(71u, 2u),
    LN1(76u, 2u), LN1(75u, 12u),
    /* Phrase 5 (reprise resolving to E4) */
    LN1(63u, 2u), LN1(64u, 6u), LN1(66u, 2u), LN1(67u, 6u),
    LN1(63u, 2u), LN1(64u, 2u), LN1(66u, 2u), LN1(67u, 2u),
    LN1(72u, 2u), LN1(71u, 2u), LN1(64u, 2u), LN1(67u, 2u),
    LN1(71u, 2u), LN1(70u, 10u),
    LN1(69u, 2u), LN1(67u, 2u), LN1(64u, 2u), LN1(62u, 2u), LN1(64u, 8u),
};

static const LearnSong LEARN_SONGS[] = {
    {"C MAJOR SCALE",  53u, (uint16_t)(sizeof(LEARN_SONG_0_STEPS) / sizeof(LEARN_SONG_0_STEPS[0])), LEARN_SONG_0_STEPS},
    {"LINUS RH",       53u, (uint16_t)(sizeof(LEARN_SONG_1_STEPS) / sizeof(LEARN_SONG_1_STEPS[0])), LEARN_SONG_1_STEPS},
    {"CHORD VOICINGS", 53u, (uint16_t)(sizeof(LEARN_SONG_2_STEPS) / sizeof(LEARN_SONG_2_STEPS[0])), LEARN_SONG_2_STEPS},
    {"LA VIE EN ROSE", 53u, (uint16_t)(sizeof(LEARN_SONG_3_STEPS) / sizeof(LEARN_SONG_3_STEPS[0])), LEARN_SONG_3_STEPS},
    {"PINK PANTHER",   53u, (uint16_t)(sizeof(LEARN_SONG_4_STEPS) / sizeof(LEARN_SONG_4_STEPS[0])), LEARN_SONG_4_STEPS},
};

#define LEARN_SONG_COUNT (sizeof(LEARN_SONGS) / sizeof(LEARN_SONGS[0]))

#endif /* FELUCCA_LEARN_SONGS_H */
