/* SPDX-License-Identifier: GPL-3.0-only */
/* Standalone host unit tests for Follow-Me melody & chord mode (firmware/src/learn.c). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../firmware/src/learn.c"

static uint32_t t_ms;

static void play_and_hold(uint8_t note)
{
    uint32_t dur = learn_hold_ms();
    learn_on_note(note, t_ms);
    if (dur > 0u) {
        assert(learn_st.holding == 1u);
        t_ms += dur;
        learn_tick(t_ms);
        assert(learn_st.holding == 0u);
    }
}

int main(void)
{
    int dir = 99, dir_mask = 99, key = 99;
    uint32_t kmask = 0, dur;
    char nb[16];

    t_ms = 1000u;

    /* Initial state */
    assert(!learn_is_active());
    assert(LEARN_SONG_COUNT == 4u);
    learn_enter();
    assert(learn_is_active());
    assert(learn_st.song_idx == 0);
    assert(learn_st.step_idx == 0);
    assert(learn_st.mistakes == 0);
    assert(learn_st.hit_mask == 0);
    assert(learn_st.sync_level == 0);
    assert(learn_st.learn_bpm == LEARN_BPM_DEF);
    assert(!learn_st.holding);
    assert(!learn_st.completed);

    /* Note name formatting */
    learn_note_name(60, nb, sizeof nb);
    assert(strcmp(nb, "C4") == 0);
    learn_note_name(75, nb, sizeof nb);
    assert(strcmp(nb, "D#5") == 0);

    /* Song 0: LINUS RH (Ab major double-stops, auto-skips rest at step 8) */
    assert(strcmp(LEARN_SONGS[0].name, "LINUS RH") == 0);
    assert(learn_target_count() == 2);
    learn_window_info_all(53, 79, &dir_mask, &kmask);
    assert(dir_mask == 0 && kmask == ((1u << (60 - 53)) | (1u << (68 - 53))));

    /* Out-of-order hit, re-hit ignored, wrong note increments mistakes */
    learn_on_note(68, t_ms);
    learn_on_note(68, t_ms); /* re-hit ignored */
    assert(learn_st.mistakes == 0 && learn_st.hit_mask == 2u);
    learn_on_note(66, t_ms); /* wrong note */
    assert(learn_st.mistakes == 1 && learn_st.last_wrong_midi == 66);
    learn_on_note(60, t_ms);
    assert(learn_st.holding == 1u);
    t_ms += learn_hold_ms();
    learn_tick(t_ms);
    assert(learn_st.step_idx == 1 && learn_st.hit_mask == 0);

    /* OCT- and OCT+ both flagged on split window */
    learn_restart();
    learn_window_info_all(61, 67, &dir_mask, &kmask);
    assert(dir_mask == (LEARN_DIR_DN | LEARN_DIR_UP) && kmask == 0u);

    /* FOLD mode completes double-stop from wrong octaves */
    learn_toggle_fold();
    assert(learn_st.fold_octaves == 1u);
    learn_window_info(53, 79, &dir, &key);
    assert(dir == 0 && key == (60 - 53));
    learn_on_note(72, t_ms); /* C5 folds to C4 */
    learn_on_note(56, t_ms); /* G#3 folds to G#4 */
    assert(learn_st.holding == 1u && learn_st.last_wrong_midi == LEARN_NO_WRONG);
    t_ms += learn_hold_ms();
    learn_tick(t_ms);
    assert(learn_st.step_idx == 1);
    learn_toggle_fold();
    assert(learn_st.fold_octaves == 0u);

    /* Full STRICT playthrough of LINUS RH */
    learn_restart();
    {
        const uint8_t dyads[14][2] = {
            {60, 68}, {63, 70}, {68, 72}, {68, 72},
            {63, 70}, {60, 68}, {63, 70}, {60, 68},
            {63, 68}, {63, 70}, {63, 70}, {60, 68}, {63, 70}, {63, 70},
        };
        uint32_t i;
        for (i = 0; i < 14u; i++) {
            assert(!learn_st.completed);
            assert(learn_target_note(0) == dyads[i][0] && learn_target_note(1) == dyads[i][1]);
            dur = learn_hold_ms();
            learn_on_note(dyads[i][0], t_ms);
            learn_on_note(dyads[i][1], t_ms);
            assert(learn_st.holding == 1);
            t_ms += dur;
            learn_tick(t_ms);
        }
        assert(learn_st.completed == 1 && learn_st.mistakes == 0);
    }

    /* Chord simultaneity window tests (KNOB 4) */
    learn_restart();
    assert(learn_sync_ms() == 0u);          /* 0 = SEQ */
    learn_adjust_sync(1);                   /* 1 = 400ms */
    assert(learn_sync_ms() == 400u);
    learn_adjust_sync(1);                   /* 2 = 200ms */
    learn_adjust_sync(1);                   /* 3 = 100ms */
    assert(learn_sync_ms() == 100u);

    /* Within 100ms window -> succeeds into hold; partial match shows only remaining key, hold shows both */
    learn_on_note(60, t_ms);
    assert(learn_st.hit_mask == 1u && !learn_st.holding);
    learn_window_info_all(53, 79, &dir_mask, &kmask);
    assert(dir_mask == 0 && kmask == (1u << (68 - 53)));
    t_ms += 80u;
    learn_on_note(68, t_ms);
    assert(learn_st.holding == 1u && learn_st.mistakes == 0);
    learn_window_info_all(53, 79, &dir_mask, &kmask);
    assert(dir_mask == 0 && kmask == ((1u << (60 - 53)) | (1u << (68 - 53))));
    t_ms += learn_hold_ms();
    learn_tick(t_ms);
    assert(learn_st.step_idx == 1);

    /* Exceeds 100ms window via tick -> TOO SLOW, mistake incremented, hit_mask cleared */
    learn_on_note(63, t_ms);
    assert(learn_st.hit_mask == 1u);
    t_ms += 150u;
    learn_tick(t_ms);
    assert(learn_st.hit_mask == 0u && learn_st.too_slow == 1u && learn_st.mistakes == 1);

    /* Exceeds 100ms window directly on late note -> counts miss AND starts fresh attempt with late note */
    learn_on_note(63, t_ms);
    t_ms += 200u;
    learn_on_note(70, t_ms);
    assert(learn_st.mistakes == 2 && learn_st.too_slow == 0 && learn_st.hit_mask == 2u);
    /* Complete fresh attempt immediately with 63 */
    t_ms += 20u;
    learn_on_note(63, t_ms);
    assert(learn_st.holding == 1u && learn_st.mistakes == 2);

    /* Clamp sync level at max (5 = 25ms) and min (0 = SEQ) */
    learn_adjust_sync(1);
    learn_adjust_sync(1);
    learn_adjust_sync(1);
    assert(learn_st.sync_level == 5u && learn_sync_ms() == 25u);
    while (learn_st.sync_level > 0u)
        learn_adjust_sync(-1);
    assert(learn_sync_ms() == 0u);

    /* Song 1: LA VIE EN ROSE (C major, 20 bars = 320 sixteenth units, all inside F3..G5) */
    learn_select_song(1);
    assert(learn_st.song_idx == 1 && learn_st.step_idx == 0 && !learn_st.completed);
    assert(strcmp(LEARN_SONGS[1].name, "LA VIE EN ROSE") == 0);
    assert(learn_target_midi() == 72 && learn_hold_ms() == 900u); /* dur_units=6 at 100 BPM */

    /* Wrong note + STRICT rejects wrong octave */
    learn_on_note(61, t_ms);
    assert(learn_st.step_idx == 0 && learn_st.mistakes == 1 && learn_st.last_wrong_midi == 61);
    learn_on_note(60, t_ms);
    assert(learn_st.step_idx == 0 && learn_st.mistakes == 2 && learn_st.last_wrong_midi == 60);

    /* FOLD accepts C4 for C5, enters hold bar, LED stays lit, ignores stray notes, drains, advances */
    learn_toggle_fold();
    learn_on_note(60, t_ms);
    assert(learn_st.holding == 1u && learn_st.step_idx == 0 && learn_st.last_wrong_midi == LEARN_NO_WRONG);
    learn_window_info_all(53, 79, &dir_mask, &kmask);
    assert(dir_mask == 0 && kmask == (1u << (72 - 53)));
    t_ms += 450u;
    assert(learn_hold_remaining_ms(t_ms) == 450u);
    learn_tick(t_ms);
    learn_on_note(61, t_ms);
    assert(learn_st.holding == 1u && learn_st.mistakes == 2);
    t_ms += 450u;
    learn_tick(t_ms);
    assert(learn_st.holding == 0u && learn_st.step_idx == 1);
    learn_toggle_fold();

    /* BPM scaling test: 120 BPM with dur_units=6 -> 750ms */
    learn_restart();
    learn_adjust_bpm(20);
    assert(learn_st.learn_bpm == 120 && learn_hold_ms() == 750u);
    learn_adjust_bpm(-20);
    assert(learn_st.learn_bpm == 100);

    /* Full STRICT playthrough of LA VIE EN ROSE */
    {
        uint32_t total_units = 0u, steps = 0u;
        while (!learn_st.completed) {
            int n = learn_target_midi();
            const LearnStep *st = learn_cur_step();
            assert(st != 0 && learn_target_count() == 1);
            assert(n >= 53 && n <= 79);
            learn_window_info_all(53, 79, &dir_mask, &kmask);
            assert(dir_mask == 0 && kmask == (1u << (n - 53)));
            total_units += st->dur_units;
            play_and_hold((uint8_t)n);
            steps++;
        }
        assert(steps == 99u && total_units == 320u && learn_st.mistakes == 0);
    }

    /* Song 2: PINK PANTHER (E minor, 52 steps, D4..E5, all inside F3..G5) */
    learn_select_song(1);
    assert(learn_st.song_idx == 2 && learn_st.step_idx == 0 && !learn_st.completed);
    assert(strcmp(LEARN_SONGS[2].name, "PINK PANTHER") == 0);
    {
        uint32_t steps = 0u;
        while (!learn_st.completed) {
            int n = learn_target_midi();
            assert(learn_target_count() == 1);
            assert(n >= 62 && n <= 76);
            learn_window_info_all(53, 79, &dir_mask, &kmask);
            assert(dir_mask == 0 && kmask == (1u << (n - 53)));
            play_and_hold((uint8_t)n);
            steps++;
        }
        assert(steps == 52u && learn_st.mistakes == 0);
    }

    /* Song 3: RIPPLE (G major, 30 bars, 85 steps, all white keys A3..C5 inside F3..G5) */
    learn_select_song(1);
    assert(learn_st.song_idx == 3 && learn_st.step_idx == 0 && !learn_st.completed);
    assert(strcmp(LEARN_SONGS[3].name, "RIPPLE") == 0);
    {
        uint32_t steps = 0u;
        while (!learn_st.completed) {
            int n = learn_target_midi();
            assert(learn_target_count() == 1);
            assert(n >= 57 && n <= 72);
            learn_window_info_all(53, 79, &dir_mask, &kmask);
            assert(dir_mask == 0 && kmask == (1u << (n - 53)));
            play_and_hold((uint8_t)n);
            steps++;
        }
        assert(steps == 85u && learn_st.mistakes == 0);
    }

    learn_exit();
    assert(!learn_is_active());

    printf("learn: all unit tests passed\n");
    return 0;
}
