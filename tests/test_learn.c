/* SPDX-License-Identifier: GPL-3.0-only */
/* Standalone host unit tests for Follow-Me mode (firmware/src/learn.c). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../firmware/src/learn.c"

int main(void)
{
    int dir = 99, key = 99;
    char nb[16];

    /* Initial state */
    assert(!learn_is_active());
    learn_enter();
    assert(learn_is_active());
    assert(learn_st.song_idx == 0);
    assert(learn_st.step_idx == 0);
    assert(learn_st.mistakes == 0);
    assert(!learn_st.completed);

    /* Song 0: C MAJOR SCALE (C4..C5 = 60..72) */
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
    learn_on_note(72); /* C5 instead of C4 */
    assert(learn_st.step_idx == 0);
    assert(learn_st.mistakes == 2);
    assert(learn_st.last_wrong_midi == 72);

    /* FOLD mode accepts same pitch class in any octave */
    learn_toggle_fold();
    assert(learn_st.fold_octaves == 1);
    learn_window_info(53, 79, &dir, &key);
    assert(dir == 0 && key == (60 - 53));
    learn_on_note(72); /* C5 matches C4 pitch class */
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

    /* Song switch resets state cleanly */
    learn_select_song(1);
    assert(learn_st.song_idx == 1);
    assert(learn_st.step_idx == 0 && learn_st.mistakes == 0 && !learn_st.completed);

    /* LINUS HOOK starts at Ab4 (68), then Eb5 (75), F5 (77), Ab5 (80 -> OCT+ in F3..G5) */
    assert(learn_target_midi() == 68);
    learn_window_info(53, 79, &dir, &key);
    assert(dir == 0 && key == (68 - 53));
    learn_on_note(68);
    learn_on_note(75);
    learn_on_note(77);
    assert(learn_target_midi() == 80);
    learn_window_info(53, 79, &dir, &key);
    assert(dir == 1 && key == -1); /* OCT+ */

    /* Transpose down shifts target into window */
    learn_transpose(-1);
    assert(learn_target_midi() == 79);
    learn_window_info(53, 79, &dir, &key);
    assert(dir == 0 && key == 26);

    /* Low out-of-range check (OCT-) */
    learn_window_info(81, 107, &dir, &key);
    assert(dir == -1 && key == -1);

    /* Exit leaves active=0 cleanly */
    learn_exit();
    assert(!learn_is_active());

    printf("learn: all unit tests passed\n");
    return 0;
}
