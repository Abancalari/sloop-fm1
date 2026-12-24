/* SPDX-License-Identifier: GPL-3.0-only */
/* Follow-Me melody & chord trainer (minimal-diff, zero-malloc). */
#ifndef FELUCCA_LEARN_H
#define FELUCCA_LEARN_H

#include <stdint.h>

#define LEARN_NO_WRONG 255u
#define LEARN_KEYS 27
#define LEARN_DIR_DN 1
#define LEARN_DIR_UP 2
#define LEARN_SYNC_LEVELS 6u
#define LEARN_BPM_MIN 40
#define LEARN_BPM_MAX 200
#define LEARN_BPM_DEF 100

typedef struct {
    uint8_t active;           /* 1 while Follow-Me mode is open */
    uint8_t song_idx;         /* current index into LEARN_SONGS[] */
    uint16_t step_idx;        /* current step index (0..count-1) */
    uint16_t mistakes;        /* wrong key presses or sync misses since start/restart */
    uint8_t last_wrong_midi;  /* LEARN_NO_WRONG = none */
    uint8_t fold_octaves;     /* 0 = STRICT (exact MIDI), 1 = FOLD (pitch class) */
    int8_t transpose_semis;   /* -12..+12 semitone offset */
    uint8_t completed;        /* 1 when final step of song was matched */
    uint8_t hit_mask;         /* bit i set once note i of current step is matched */
    uint8_t sync_level;       /* 0=SEQ (inf), 1=400, 2=200, 3=100, 4=50, 5=25 ms */
    uint8_t learn_bpm;        /* dedicated Learn practice BPM (40..200) */
    uint8_t holding;          /* 1 while matched step holds before advancing */
    uint8_t too_slow;         /* 1 to briefly display TOO SLOW after sync timeout */
    uint32_t chord_start_ms;  /* timestamp of first matched note in current chord */
    uint32_t hold_start_ms;   /* timestamp when current step completed and hold began */
} learn_state_t;

extern learn_state_t learn_st;

int learn_is_active(void);
void learn_enter(void);
void learn_exit(void);
void learn_restart(void);
void learn_select_song(int32_t delta);
void learn_transpose(int32_t delta);
void learn_toggle_fold(void);
void learn_adjust_sync(int32_t delta);
uint32_t learn_sync_ms(void);
void learn_adjust_bpm(int32_t delta);
uint32_t learn_hold_ms(void);
uint32_t learn_hold_remaining_ms(uint32_t now_ms);
int learn_target_count(void);
int learn_target_note(int idx);
int learn_target_midi(void);
void learn_on_note(uint8_t midi_note, uint32_t now_ms);
void learn_tick(uint32_t now_ms);
/* Compute out-of-range arrow bitmask (LEARN_DIR_DN / LEARN_DIR_UP) and 27-bit LED key mask
 * for all remaining unmatched notes in the current step. */
void learn_window_info_all(int32_t win_lo, int32_t win_hi, int *out_dir_mask, uint32_t *out_key_mask);
/* Single-note helper (returns -1/0/+1 dir and key 0..26 or -1). */
void learn_window_info(int32_t win_lo, int32_t win_hi, int *out_dir, int *out_led_key);
/* Format MIDI note 0..127 (e.g. "D#5", "C4"). Returns chars written (excluding NUL). */
uint32_t learn_note_name(uint8_t midi, char *buf, uint32_t bufsz);

#ifdef LEARN_WITH_UI
void learn_apply_leds(uint8_t *nl, uint8_t *dl, uint8_t *bl);
void learn_input(uint32_t pressed, uint32_t home);
void learn_draw(void);
#endif

#endif /* FELUCCA_LEARN_H */
