/* SPDX-License-Identifier: GPL-3.0-only */
/* Standalone host unit tests for Follow-Me melody & chord mode (firmware/src/learn.c). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../firmware/src/learn.c"

int main(void)
{
    int dir = 99, dir_mask = 99, key = 99;
    uint32_t kmask = 0;
    char nb[16];

    /* Initial state */
    assert(!learn_is_active());
    learn_enter();
    assert(learn_is_active());
    assert(learn_st.song_idx == 0);
    assert(learn_st.step_idx == 0);
    assert(learn_st.mistakes == 0);
    assert(learn_st.hit_mask == 0);
    assert(!learn_st.completed);

    /* Song 0: C MAJOR SCALE (C4..C5 = 60..72) */
    assert(learn_target_count() == 1);
    assert(learn_target_midi() == 60);
    learn_note_name(60, nb, sizeof nb);
    assert(strcmp(nb, "C4") == 0);
    learn_note_name(75, nb, sizeof nb);
    assert(strcmp(nb, "D#5") == 0);

    /* Exact match advances; wrong note holds and increments mistakes */
    learn_on_note(61);
    assert(learn_st.step_idx == 0);
    assert(learn_st.mistakes == 1);
    assert(learn_st.last_wrong_midi == 61);

    /* STRICT mode rejects wrong octave */
    learn_on_note(72);
    assert(learn_st.step_idx == 0);
    assert(learn_st.mistakes == 2);
    assert(learn_st.last_wrong_midi == 72);

    /* FOLD mode accepts same pitch class in any octave */
    learn_toggle_fold();
    assert(learn_st.fold_octaves == 1);
    learn_window_info(53, 79, &dir, &key);
    assert(dir == 0 && key == (60 - 53));
    learn_on_note(72);
    assert(learn_st.step_idx == 1);
    assert(learn_st.last_wrong_midi == LEARN_NO_WRONG);
    learn_toggle_fold();
    assert(learn_st.fold_octaves == 0);

    /* Complete C major scale */
    learn_restart();
    assert(learn_st.step_idx == 0 && learn_st.mistakes == 0 && !learn_st.completed);
    {
        const uint8_t seq[8] = {60, 62, 64, 65, 67, 69, 71, 72};
        uint32_t i;
        for (i = 0; i < 8u; i++) {
            assert(learn_target_midi() == seq[i]);
            learn_on_note(seq[i]);
        }
    }
    assert(learn_st.completed == 1);
    assert(learn_target_midi() == -1);

    /* Song 1: LINUS HOOK (single-note placeholder, crosses G5 -> OCT+) */
    learn_select_song(1);
    assert(learn_st.song_idx == 1);
    assert(learn_st.step_idx == 0 && learn_st.mistakes == 0 && !learn_st.completed);
    assert(learn_target_midi() == 68);
    learn_window_info(53, 79, &dir, &key);
    assert(dir == 0 && key == (68 - 53));
    learn_on_note(68);
    learn_on_note(75);
    learn_on_note(77);
    assert(learn_target_midi() == 80);
    learn_window_info(53, 79, &dir, &key);
    assert(dir == 1 && key == -1);

    /* Transpose down shifts target into window */
    learn_transpose(-1);
    assert(learn_target_midi() == 79);
    learn_window_info(53, 79, &dir, &key);
    assert(dir == 0 && key == 26);
    learn_window_info(81, 107, &dir, &key);
    assert(dir == -1 && key == -1);

    /* Song 2: CHORD VOICINGS (multi-note chords) */
    learn_transpose(1); /* back to 0 */
    learn_select_song(1);
    assert(learn_st.song_idx == 2 && learn_st.step_idx == 0 && learn_st.hit_mask == 0);
    assert(learn_target_count() == 3);

    /* Step 0 = C major triad: C4(60), E4(64), G4(67) -> all 3 LEDs lit */
    learn_window_info_all(53, 79, &dir_mask, &kmask);
    assert(dir_mask == 0);
    assert(kmask == ((1u << (60 - 53)) | (1u << (64 - 53)) | (1u << (67 - 53))));

    /* Hit E4 first (out of order): stays on step 0, only C4 + G4 remain lit */
    learn_on_note(64);
    assert(learn_st.step_idx == 0 && learn_st.mistakes == 0);
    learn_window_info_all(53, 79, &dir_mask, &kmask);
    assert(kmask == ((1u << (60 - 53)) | (1u << (67 - 53))));

    /* Re-hitting E4 must NOT count as a mistake */
    learn_on_note(64);
    assert(learn_st.step_idx == 0 && learn_st.mistakes == 0);

    /* Wrong note (F#4=66) counts as a mistake and keeps C4 + G4 lit */
    learn_on_note(66);
    assert(learn_st.step_idx == 0 && learn_st.mistakes == 1 && learn_st.last_wrong_midi == 66);

    /* Complete chord with C4 and G4 -> advances to step 1 (F major) and clears hit_mask */
    learn_on_note(60);
    assert(learn_st.step_idx == 0);
    learn_on_note(67);
    assert(learn_st.step_idx == 1 && learn_st.hit_mask == 0 && learn_st.last_wrong_midi == LEARN_NO_WRONG);

    /* Jump to step 7: Ab/C = C5(72), Eb5(75), Ab5(80) -> C5+Eb5 lit AND OCT+ flagged! */
    learn_st.step_idx = 7;
    learn_st.hit_mask = 0;
    learn_window_info_all(53, 79, &dir_mask, &kmask);
    assert(dir_mask == LEARN_DIR_UP);
    assert(kmask == ((1u << (72 - 53)) | (1u << (75 - 53))));

    /* Match the two in-range notes -> only Ab5 remains unhit, so kmask=0 and OCT+ stays lit */
    learn_on_note(72);
    learn_on_note(75);
    learn_window_info_all(53, 79, &dir_mask, &kmask);
    assert(dir_mask == LEARN_DIR_UP && kmask == 0u);

    /* Both OCT- and OCT+ flagged simultaneously if window splits chord */
    learn_st.hit_mask = 0;
    learn_window_info_all(74, 78, &dir_mask, &kmask);
    assert(dir_mask == (LEARN_DIR_DN | LEARN_DIR_UP));
    assert(kmask == (1u << (75 - 74)));

    /* FOLD mode lights pitch-class keys inside window with no OCT arrows and completes chord */
    learn_toggle_fold();
    learn_window_info_all(53, 79, &dir_mask, &kmask);
    assert(dir_mask == 0 && kmask != 0u);
    learn_on_note(60); /* C4 folds to C5 */
    learn_on_note(63); /* Eb4 folds to Eb5 */
    learn_on_note(68); /* Ab4 folds to Ab5 */
    assert(learn_st.completed == 1);

    /* Exit leaves active=0 cleanly */
    learn_exit();
    assert(!learn_is_active());

    printf("learn: all unit tests passed\n");
    return 0;
}
