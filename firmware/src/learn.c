/* SPDX-License-Identifier: GPL-3.0-only */
/* Follow-Me melody trainer (minimal-diff, zero-malloc, const flash songs). */
#include "learn.h"
#include "learn_songs.h"

#ifndef UI_SMALL
#define UI_SMALL
#endif

learn_state_t learn_st;

static const char *const LEARN_NAMES[12] = {
    "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
};

/* Advance past LEARN_REST entries; mark completed if end of song reached. */
UI_SMALL static void learn_skip_rests(void)
{
    const LearnSong *sg = &LEARN_SONGS[learn_st.song_idx % LEARN_SONG_COUNT];
    while (learn_st.step_idx < sg->count && sg->notes[learn_st.step_idx].midi_note == LEARN_REST)
        learn_st.step_idx++;
    if (learn_st.step_idx >= sg->count)
        learn_st.completed = 1u;
}

UI_SMALL int learn_is_active(void) { return learn_st.active != 0u; }

UI_SMALL void learn_restart(void)
{
    learn_st.step_idx = 0;
    learn_st.mistakes = 0;
    learn_st.last_wrong_midi = LEARN_NO_WRONG;
    learn_st.completed = 0;
    learn_skip_rests();
#ifdef LEARN_WITH_UI
    ui.force = 1;
#endif
}

UI_SMALL void learn_enter(void)
{
    if (learn_st.song_idx >= LEARN_SONG_COUNT)
        learn_st.song_idx = 0;
    learn_st.active = 1u;
    learn_restart();
#ifdef LEARN_WITH_UI
    lcd_fill(0, 0, 240, 240, C_BLACK);
    ui.force = 1;
#endif
}

UI_SMALL void learn_exit(void)
{
    learn_st.active = 0u;
#ifdef LEARN_WITH_UI
    lcd_fill(0, 0, 240, 240, C_BLACK);
    ui.force = 1;
#endif
}

UI_SMALL void learn_select_song(int32_t delta)
{
    int32_t n = (int32_t)LEARN_SONG_COUNT, idx = (int32_t)learn_st.song_idx;
    if (n <= 0 || !delta)
        return;
    idx = (idx + delta) % n;
    if (idx < 0)
        idx += n;
    learn_st.song_idx = (uint8_t)idx;
    learn_restart();
}

UI_SMALL void learn_transpose(int32_t delta)
{
    int32_t t = (int32_t)learn_st.transpose_semis + delta;
    if (t < -12)
        t = -12;
    if (t > 12)
        t = 12;
    learn_st.transpose_semis = (int8_t)t;
    learn_st.last_wrong_midi = LEARN_NO_WRONG;
#ifdef LEARN_WITH_UI
    ui.force = 1;
#endif
}

UI_SMALL void learn_toggle_fold(void)
{
    learn_st.fold_octaves = (uint8_t)(learn_st.fold_octaves ? 0u : 1u);
    learn_st.last_wrong_midi = LEARN_NO_WRONG;
#ifdef LEARN_WITH_UI
    ui.force = 1;
#endif
}

UI_SMALL int learn_target_midi(void)
{
    const LearnSong *sg = &LEARN_SONGS[learn_st.song_idx % LEARN_SONG_COUNT];
    int32_t n;
    if (learn_st.completed || learn_st.step_idx >= sg->count)
        return -1;
    if (sg->notes[learn_st.step_idx].midi_note == LEARN_REST)
        return -1;
    n = (int32_t)sg->notes[learn_st.step_idx].midi_note + (int32_t)learn_st.transpose_semis;
    if (n < 0)
        n = 0;
    if (n > 127)
        n = 127;
    return (int)n;
}

UI_SMALL void learn_on_note(uint8_t midi_note)
{
    int tgt;
    if (!learn_st.active || learn_st.completed)
        return;
    tgt = learn_target_midi();
    if (tgt < 0)
        return;
    if (learn_st.fold_octaves ? ((midi_note % 12u) == ((uint32_t)tgt % 12u))
                              : (midi_note == (uint8_t)tgt)) {
        learn_st.last_wrong_midi = LEARN_NO_WRONG;
        learn_st.step_idx++;
        learn_skip_rests();
    } else {
        if (learn_st.mistakes < 65535u)
            learn_st.mistakes++;
        learn_st.last_wrong_midi = midi_note;
    }
}

UI_SMALL void learn_window_info(int32_t win_lo, int32_t win_hi, int *out_dir, int *out_led_key)
{
    int tgt = learn_target_midi();
    *out_dir = 0;
    *out_led_key = -1;
    if (tgt < 0 || win_hi < win_lo)
        return;
    if (learn_st.fold_octaves) {
        int32_t pc = tgt % 12, k, best = -1, best_d = 999;
        for (k = 0; k <= win_hi - win_lo && k < LEARN_KEYS; k++) {
            int32_t note = win_lo + k;
            if ((note % 12) == pc) {
                int32_t d = note > tgt ? note - tgt : tgt - note;
                if (d < best_d) {
                    best_d = d;
                    best = k;
                }
            }
        }
        *out_led_key = (int)best;
        return;
    }
    if (tgt < win_lo) {
        *out_dir = -1;
        return;
    }
    if (tgt > win_hi) {
        *out_dir = 1;
        return;
    }
    *out_led_key = tgt - (int)win_lo;
}

UI_SMALL uint32_t learn_note_name(uint8_t midi, char *buf, uint32_t bufsz)
{
    const char *nm = LEARN_NAMES[midi % 12u];
    int32_t oct = (int32_t)(midi / 12u) - 1;
    uint32_t p = 0;
    if (bufsz == 0)
        return 0;
    while (nm[p] && p + 1u < bufsz) {
        buf[p] = nm[p];
        p++;
    }
    if (oct < 0 && p + 1u < bufsz) {
        buf[p++] = '-';
        oct = -oct;
    }
    if (oct >= 10 && p + 1u < bufsz)
        buf[p++] = (char)('0' + (oct / 10));
    if (p + 1u < bufsz)
        buf[p++] = (char)('0' + (oct % 10));
    buf[p] = 0;
    return p;
}

#ifdef LEARN_WITH_UI

static uint32_t learn_draw_sig;
static uint8_t learn_wrong_frames;
static uint8_t learn_wrong_seen = LEARN_NO_WRONG;

/* Resolve target key index (0..26) and OCT direction against active track's keyboard map. */
UI_SMALL static void learn_resolve_key(int *out_dir, int *out_key)
{
    const track_t *t = TSEL;
    int tgt = learn_target_midi();
    int32_t k, win_lo = 53 + 12 * song.octave, win_hi = win_lo + 26;
    *out_dir = 0;
    *out_key = -1;
    if (tgt < 0)
        return;
    if (!is_drum(t)) {
        uint32_t n0 = kb_map(t, 0), n26 = kb_map(t, 26);
        if (n0 != KB_SILENT && n26 != KB_SILENT) {
            win_lo = (int32_t)n0;
            win_hi = (int32_t)n26;
        }
        if (learn_st.fold_octaves) {
            int32_t best = -1, best_d = 999, pc = tgt % 12;
            for (k = 0; k < LEARN_KEYS; k++) {
                uint32_t nk = kb_map(t, (uint32_t)k);
                if (nk != KB_SILENT && ((int32_t)nk % 12) == pc) {
                    int32_t d = (int32_t)nk > tgt ? (int32_t)nk - tgt : tgt - (int32_t)nk;
                    if (d < best_d) {
                        best_d = d;
                        best = k;
                    }
                }
            }
            if (best >= 0) {
                *out_key = (int)best;
                return;
            }
        } else {
            for (k = 0; k < LEARN_KEYS; k++) {
                if (kb_map(t, (uint32_t)k) == (uint32_t)tgt) {
                    *out_key = (int)k;
                    return;
                }
            }
        }
    }
    learn_window_info(win_lo, win_hi, out_dir, out_key);
}

UI_SMALL void learn_apply_leds(uint8_t *nl, uint8_t *dl, uint8_t *bl)
{
    int dir = 0, key = -1;
    (void)dl;
    (void)bl;
    learn_resolve_key(&dir, &key);
    if (key >= 0 && key < LEARN_KEYS)
        led_put(nl, 14u + (uint32_t)key, 1);
    led_put(nl, panel.btn[B_OCTDN], dir < 0);
    led_put(nl, panel.btn[B_OCTUP], dir > 0);
}

UI_SMALL void learn_input(uint32_t pressed, uint32_t home)
{
    int32_t s;
    uint32_t both = (1u << panel.btn[B_OCTDN]) | (1u << panel.btn[B_OCTUP]);
    if (home == BT_TAP) {
        learn_exit();
        return;
    }
    if ((s = panel_enc(EN_K1)) != 0)
        learn_select_song(s > 0 ? 1 : -1);
    if ((s = panel_enc(EN_K2)) != 0)
        learn_transpose(s);
    if ((s = panel_enc(EN_K3)) != 0)
        learn_toggle_fold();
    panel_enc(EN_K4);
    panel_enc(EN_SELECT);
    panel_enc(EN_ALGO);
    panel_enc(EN_PRESET);
    if ((pressed >> panel.btn[B_EDIT]) & 1u)
        learn_restart();
    if ((pressed & both) != 0u) {
        if ((fm1_in.buttons & both) == both)
            song.octave = 0;
        else if ((pressed >> panel.btn[B_OCTDN]) & 1u)
            song.octave = (int8_t)(song.octave > -3 ? song.octave - 1 : song.octave);
        else if ((pressed >> panel.btn[B_OCTUP]) & 1u)
            song.octave = (int8_t)(song.octave < 3 ? song.octave + 1 : song.octave);
        ui.force = 1;
    }
}

UI_SMALL void learn_draw(void)
{
    const LearnSong *sg = &LEARN_SONGS[learn_st.song_idx % LEARN_SONG_COUNT];
    int dir = 0, key = -1, tgt = learn_target_midi();
    uint32_t pass, sig;
    char tb[24], nb[8], wb[8];
    if (learn_st.last_wrong_midi != learn_wrong_seen) {
        learn_wrong_seen = learn_st.last_wrong_midi;
        learn_wrong_frames = learn_wrong_seen == LEARN_NO_WRONG ? 0u : 50u;
    } else if (learn_wrong_frames) {
        learn_wrong_frames--;
        if (!learn_wrong_frames) {
            learn_st.last_wrong_midi = LEARN_NO_WRONG;
            learn_wrong_seen = LEARN_NO_WRONG;
        }
    }
    learn_resolve_key(&dir, &key);
    sig = ((uint32_t)learn_st.song_idx << 24) ^ ((uint32_t)learn_st.step_idx << 12) ^
          ((uint32_t)learn_st.mistakes << 4) ^ ((uint32_t)learn_st.completed << 2) ^
          ((uint32_t)learn_st.fold_octaves << 1) ^ (uint32_t)(uint8_t)learn_st.transpose_semis ^
          ((uint32_t)learn_st.last_wrong_midi << 8) ^ ((uint32_t)(dir + 2) << 18) ^
          ((uint32_t)(song.octave + 4) << 20);
    if (!ui.force && sig == learn_draw_sig)
        return;
    learn_draw_sig = sig;
    for (pass = 0; pass < 2u; pass++) {
        cv_begin(240, 120, C_BLACK);
        cv_oy = pass ? -120 : 0;
        /* Header bar */
        cv_text(4, 2, &FONT_S, "LEARN", C_HI);
        str_cpy(tb, learn_st.fold_octaves ? "FOLD" : "STRICT", sizeof tb);
        cv_text(104, 2, &FONT_S, tb, C_AMB);
        str_cpy(tb, "TR ", sizeof tb);
        if (learn_st.transpose_semis > 0)
            str_cpy(tb + str_len(tb), "+", 2);
        fmt_int(tb + str_len(tb), learn_st.transpose_semis);
        cv_text(236 - text_w(&FONT_S, tb), 2, &FONT_S, tb, C_GRAY);
        cv_rect(0, 20, 240, 1, C_LINE);
        /* Song name */
        cv_text(4, 28, &FONT_S, sg->name, C_WHITE);
        /* Large target note / completion */
        if (learn_st.completed) {
            cv_text((240 - text_w(&FONT_L, "DONE")) / 2, 62, &FONT_L, "DONE", C_HI);
            str_cpy(tb, "MISTAKES: ", sizeof tb);
            fmt_int(tb + str_len(tb), (int32_t)learn_st.mistakes);
            cv_text((240 - text_w(&FONT_S, tb)) / 2, 102, &FONT_S, tb, C_AMB);
        } else {
            if (tgt >= 0)
                learn_note_name((uint8_t)tgt, nb, sizeof nb);
            else
                str_cpy(nb, "--", sizeof nb);
            cv_text((240 - text_w(&FONT_L, nb)) / 2, 58, &FONT_L, nb, C_WHITE);
            if (dir < 0)
                cv_text((240 - text_w(&FONT_S, "<<< OCT-")) / 2, 98, &FONT_S, "<<< OCT-", C_AMB);
            else if (dir > 0)
                cv_text((240 - text_w(&FONT_S, "OCT+ >>>")) / 2, 98, &FONT_S, "OCT+ >>>", C_AMB);
            else if (learn_st.last_wrong_midi != LEARN_NO_WRONG) {
                learn_note_name(learn_st.last_wrong_midi, wb, sizeof wb);
                str_cpy(tb, "GOT ", sizeof tb);
                str_cpy(tb + str_len(tb), wb, sizeof tb - str_len(tb));
                str_cpy(tb + str_len(tb), "  EXP ", sizeof tb - str_len(tb));
                str_cpy(tb + str_len(tb), nb, sizeof tb - str_len(tb));
                cv_text((240 - text_w(&FONT_S, tb)) / 2, 98, &FONT_S, tb, C_AMB);
            } else {
                cv_text((240 - text_w(&FONT_S, "PLAY LIT KEY")) / 2, 98, &FONT_S, "PLAY LIT KEY", C_DIM);
            }
        }
        /* Progress bar and counter */
        {
            uint32_t done = learn_st.step_idx > sg->count ? sg->count : learn_st.step_idx;
            int32_t fw = sg->count ? (int32_t)(done * 224u / sg->count) : 0;
            cv_rect(8, 130, 224, 10, C_LINE);
            if (fw > 0)
                cv_rect(8, 130, fw, 10, C_HI);
            fmt_int(tb, (int32_t)done);
            str_cpy(tb + str_len(tb), " / ", 4);
            fmt_int(tb + str_len(tb), (int32_t)sg->count);
            cv_text(8, 146, &FONT_S, tb, C_GRAY);
            str_cpy(tb, "MISS ", sizeof tb);
            fmt_int(tb + str_len(tb), (int32_t)learn_st.mistakes);
            cv_text(232 - text_w(&FONT_S, tb), 146, &FONT_S, tb, C_DIM);
        }
        /* Bottom control legend */
        cv_rect(0, 186, 240, 1, C_LINE);
        cv_text(4, 194, &FONT_S, "K1 SONG  K2 TRN  K3 MODE", C_DIM);
        cv_text(4, 214, &FONT_S, "EDIT RESET   HOME EXIT", C_DIM);
        cv_oy = 0;
        cv_blit(0, pass * 120u);
    }
}

#endif /* LEARN_WITH_UI */
