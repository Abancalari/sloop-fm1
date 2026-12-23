/* SPDX-License-Identifier: GPL-3.0-only */
/* Follow-Me trainer built-in song data (const flash arrays, zero heap). */
#ifndef FELUCCA_LEARN_SONGS_H
#define FELUCCA_LEARN_SONGS_H

#include <stdint.h>

#define LEARN_REST 255u

typedef struct {
    uint8_t midi_note;   /* 0..127, or LEARN_REST (255) for rest / phrase break */
    uint8_t dur_units;   /* compact quantized length for display only */
} LearnNote;

typedef struct {
    const char *name;          /* short LCD title */
    uint8_t base_octave_midi;  /* default lowest key pitch (e.g., F3 = 53) */
    uint16_t count;
    const LearnNote *notes;
} LearnSong;

/* Song 1: 1-octave C major scale smoke test (all white keys, C4..C5) */
static const LearnNote LEARN_SONG_0_NOTES[] = {
    {60u, 4u}, /* C4 */
    {62u, 4u}, /* D4 */
    {64u, 4u}, /* E4 */
    {65u, 4u}, /* F4 */
    {67u, 4u}, /* G4 */
    {69u, 4u}, /* A4 */
    {71u, 4u}, /* B4 */
    {72u, 4u}, /* C5 */
};

/* Song 2: Short monophonic motif spanning white + black keys and crossing G5 (OCT+ test) */
static const LearnNote LEARN_SONG_1_NOTES[] = {
    {68u, 2u}, /* Ab4 */
    {75u, 2u}, /* Eb5 */
    {77u, 2u}, /* F5  */
    {80u, 4u}, /* Ab5 (above default G5=79: tests OCT+) */
    {82u, 2u}, /* Bb5 (above default G5=79: tests OCT+) */
    {80u, 2u}, /* Ab5 */
    {78u, 2u}, /* Gb5 */
    {77u, 2u}, /* F5  */
    {75u, 4u}, /* Eb5 */
    {73u, 2u}, /* Db5 */
    {72u, 2u}, /* C5  */
    {70u, 2u}, /* Bb4 */
    {68u, 4u}, /* Ab4 */
    {63u, 2u}, /* Eb4 */
    {65u, 2u}, /* F4  */
    {68u, 6u}, /* Ab4 */
};

static const LearnSong LEARN_SONGS[] = {
    {"C MAJOR SCALE", 53u, (uint16_t)(sizeof(LEARN_SONG_0_NOTES) / sizeof(LEARN_SONG_0_NOTES[0])), LEARN_SONG_0_NOTES},
    {"LINUS HOOK",    53u, (uint16_t)(sizeof(LEARN_SONG_1_NOTES) / sizeof(LEARN_SONG_1_NOTES[0])), LEARN_SONG_1_NOTES},
};

#define LEARN_SONG_COUNT (sizeof(LEARN_SONGS) / sizeof(LEARN_SONGS[0]))

#endif /* FELUCCA_LEARN_SONGS_H */
