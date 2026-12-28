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

    /* Song 0: C MAJOR SCALE (C4..C5 = 60..72, dur_units=4 -> 600ms at 100 BPM) */
    assert(learn_target_count() == 1);
    assert(learn_target_midi() == 60);
    assert(learn_hold_ms() == 600u);
    learn_note_name(60, nb, sizeof nb);
    assert(strcmp(nb, "C4") == 0);
    learn_note_name(75, nb, sizeof nb);
    assert(strcmp(nb, "D#5") == 0);

    /* Exact match holds then advances; wrong note holds and increments mistakes */
    learn_on_note(61, t_ms);
    assert(learn_st.step_idx == 0 && learn_st.mistakes == 1 && learn_st.last_wrong_midi == 61);

    /* STRICT mode rejects wrong octave */
    learn_on_note(72, t_ms);
    assert(learn_st.step_idx == 0 && learn_st.mistakes == 2 && learn_st.last_wrong_midi == 72);

    /* FOLD mode accepts same pitch class, enters hold bar, drains, then advances */
    learn_toggle_fold();
    assert(learn_st.fold_octaves == 1);
    learn_window_info(53, 79, &dir, &key);
    assert(dir == 0 && key == (60 - 53));
    learn_on_note(72, t_ms);
    assert(learn_st.holding == 1 && learn_st.step_idx == 0);
    assert(learn_st.last_wrong_midi == LEARN_NO_WRONG);
    /* LEDs clear during hold */
    learn_window_info_all(53, 79, &dir_mask, &kmask);
    assert(dir_mask == 0 && kmask == 0u);
    /* Halfway through hold: remaining is 300ms, still on step 0, note-ons ignored */
    t_ms += 300u;
    assert(learn_hold_remaining_ms(t_ms) == 300u);
    learn_tick(t_ms);
    assert(learn_st.holding == 1 && learn_st.step_idx == 0);
    learn_on_note(61, t_ms);
    assert(learn_st.mistakes == 2); /* no mistake during hold */
    /* Finish hold -> advances to step 1 */
    t_ms += 300u;
    learn_tick(t_ms);
    assert(learn_st.holding == 0 && learn_st.step_idx == 1);
    learn_toggle_fold();

    /* BPM scaling test: 120 BPM with dur_units=4 -> 500ms */
    learn_adjust_bpm(20);
    assert(learn_st.learn_bpm == 120);
    assert(learn_hold_ms() == 500u);
    learn_adjust_bpm(-20);
    assert(learn_st.learn_bpm == 100);

    /* Complete C major scale with hold-then-advance */
    learn_restart();
    {
        const uint8_t seq[8] = {60, 62, 64, 65, 67, 69, 71, 72};
        uint32_t i;
        for (i = 0; i < 8u; i++) {
            assert(learn_target_midi() == seq[i]);
            play_and_hold(seq[i]);
        }
    }
    assert(learn_st.completed == 1 && learn_target_midi() == -1);

    /* Song 1: LINUS RH (Ab major double-stops, auto-skips rest at step 8) */
    learn_select_song(1);
    assert(learn_st.song_idx == 1 && learn_st.step_idx == 0 && learn_target_count() == 2);
    learn_window_info_all(53, 79, &dir_mask, &kmask);
    assert(dir_mask == 0 && kmask == ((1u << (60 - 53)) | (1u << (68 - 53))));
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

    /* Within 100ms window -> succeeds into hold */
    learn_on_note(60, t_ms);
    assert(learn_st.hit_mask == 1u && !learn_st.holding);
    t_ms += 80u;
    learn_on_note(68, t_ms);
    assert(learn_st.holding == 1u && learn_st.mistakes == 0);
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

    /* Song 2: CHORD VOICINGS (multi-note chords, out-of-order, re-hit ignored, OCT+/-, FOLD) */
    learn_select_song(1);
    assert(learn_st.song_idx == 2 && learn_st.step_idx == 0 && learn_st.hit_mask == 0);
    assert(learn_target_count() == 3);
    learn_on_note(64, t_ms);
    learn_on_note(64, t_ms); /* re-hit ignored */
    assert(learn_st.mistakes == 0);
    learn_on_note(66, t_ms); /* wrong note */
    assert(learn_st.mistakes == 1 && learn_st.last_wrong_midi == 66);
    learn_on_note(60, t_ms);
    learn_on_note(67, t_ms);
    assert(learn_st.holding == 1u);
    t_ms += learn_hold_ms();
    learn_tick(t_ms);
    assert(learn_st.step_idx == 1 && learn_st.hit_mask == 0);

    /* OCT- and OCT+ both flagged on split chord */
    learn_st.step_idx = 7;
    learn_clear_step_state();
    learn_window_info_all(74, 78, &dir_mask, &kmask);
    assert(dir_mask == (LEARN_DIR_DN | LEARN_DIR_UP) && kmask == (1u << (75 - 74)));

    /* FOLD mode completes chord */
    learn_toggle_fold();
    learn_on_note(60, t_ms);
    learn_on_note(63, t_ms);
    learn_on_note(68, t_ms);
    assert(learn_st.holding == 1u);
    t_ms += learn_hold_ms();
    learn_tick(t_ms);
    assert(learn_st.completed == 1);

    /* Song 3: LA VIE EN ROSE (C major, 20 bars = 320 sixteenth units, all inside F3..G5) */
    learn_toggle_fold();
    assert(learn_st.fold_octaves == 0u);
    assert(LEARN_SONG_COUNT == 5u);
    learn_select_song(1);
    assert(learn_st.song_idx == 3 && learn_st.step_idx == 0 && !learn_st.completed);
    assert(strcmp(LEARN_SONGS[3].name, "LA VIE EN ROSE") == 0);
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

    /* Song 4: PINK PANTHER (E minor, 52 steps, D4..E5, all inside F3..G5) */
    learn_select_song(1);
    assert(learn_st.song_idx == 4 && learn_st.step_idx == 0 && !learn_st.completed);
    assert(strcmp(LEARN_SONGS[4].name, "PINK PANTHER") == 0);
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

    learn_exit();
    assert(!learn_is_active());

    printf("learn: all unit tests passed\n");
    return 0;
}
