/* SPDX-License-Identifier: GPL-3.0-only */
/* Follow-Me melody trainer (minimal-diff, zero-malloc). */
#ifndef FELUCCA_LEARN_H
#define FELUCCA_LEARN_H

#include <stdint.h>

#define LEARN_NO_WRONG 255u
#define LEARN_KEYS 27

typedef struct {
    uint8_t active;           /* 1 while Follow-Me mode is open */
    uint8_t song_idx;         /* current index into LEARN_SONGS[] */
    uint16_t step_idx;        /* current step index (0..count-1) */
    uint16_t mistakes;        /* wrong key presses since song start/restart */
    uint8_t last_wrong_midi;  /* LEARN_NO_WRONG = none */
    uint8_t fold_octaves;     /* 0 = STRICT (exact MIDI), 1 = FOLD (pitch class) */
    int8_t transpose_semis;   /* -12..+12 semitone offset */
    uint8_t completed;        /* 1 when final note of song was matched */
} learn_state_t;

extern learn_state_t learn_st;

int learn_is_active(void);
void learn_enter(void);
void learn_exit(void);
void learn_restart(void);
void learn_select_song(int32_t delta);
void learn_transpose(int32_t delta);
void learn_toggle_fold(void);
int learn_target_midi(void);
void learn_on_note(uint8_t midi_note);
/* Compute out-of-range arrow (-1 = OCT-, 0 = in range, +1 = OCT+) and LED key (0..26, or -1 if none). */
void learn_window_info(int32_t win_lo, int32_t win_hi, int *out_dir, int *out_led_key);
/* Format MIDI note 0..127 (e.g. "Eb5", "C4"). Returns chars written (excluding NUL). */
uint32_t learn_note_name(uint8_t midi, char *buf, uint32_t bufsz);

#ifdef LEARN_WITH_UI
void learn_apply_leds(uint8_t *nl, uint8_t *dl, uint8_t *bl);
void learn_input(uint32_t pressed, uint32_t home);
void learn_draw(void);
#endif

#endif /* FELUCCA_LEARN_H */
