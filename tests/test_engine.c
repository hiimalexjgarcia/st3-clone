#include "engine/st3_doc.h"
#include "engine/st3_engine.h"

#include <SDL2/SDL.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int check(int cond, const char *msg) {
    if (!cond) {
        fprintf(stderr, "FAIL: %s (last_err=%s)\n", msg, st3_engine_last_error());
        return 1;
    }
    return 0;
}

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "usage: test_engine note.s3m\n");
        return 2;
    }
    const char *note_path = argv[1];

#ifdef SDL_MAIN_HANDLED
    SDL_SetMainReady();
#endif
    SDL_setenv("SDL_AUDIODRIVER", "dummy", 1);

    /* 1. Device-name ownership & reopen */
    char dev_buf[64];
    snprintf(dev_buf, sizeof(dev_buf), "nonexistent-st3-device-xyz");
    st3_audio_set_device(dev_buf);
    memset(dev_buf, 'A', sizeof(dev_buf) - 1);
    dev_buf[sizeof(dev_buf) - 1] = '\0';

    if (check(st3_engine_init(44100, 1024, 0) == 0, "init GUS")) return 1;
    if (check(strcmp(st3_audio_device_name(), "default") == 0, "fallback device name is default")) return 1;

    st3_engine_state_t st;
    st3_engine_get_state(&st);
    if (check(st.initialized && !st.module_loaded && !st.playing && !st.paused, "initial state idle")) return 1;

    st3_audio_reopen();
    if (check(strcmp(st3_audio_device_name(), "default") == 0, "reopen preserves default device")) return 1;

    /* 2. Repeated reloads while playing + load-failure recovery */
    if (check(st3_engine_load_s3m_file(note_path) == 0, "load note.s3m")) return 1;
    st3_engine_play(0);
    for (int i = 0; i < 5; i++) {
        if (check(st3_engine_load_s3m_file(note_path) == 0, "reload note.s3m")) return 1;
        st3_engine_play(0);
    }

    uint8_t bad[16];
    memset(bad, 0xAA, sizeof(bad));
    if (check(st3_engine_load_s3m_mem(bad, sizeof(bad)) == -1, "invalid load fails")) return 1;
    st3_engine_get_state(&st);
    if (check(st.initialized && !st.module_loaded && !st.playing && !st.paused, "post-failure recovery state")) return 1;

    if (check(st3_engine_load_s3m_file(note_path) == 0, "reload after failure")) return 1;
    st3_engine_play_at(0, 0);

    int16_t pcm[1024 * 2];
    memset(pcm, 0, sizeof(pcm));
    st3_engine_lock();
    st3_engine_render(pcm, 1024);
    st3_engine_unlock();
    int max_abs = 0;
    for (int i = 0; i < 1024 * 2; i++) {
        int v = pcm[i] < 0 ? -pcm[i] : pcm[i];
        if (v > max_abs) max_abs = v;
    }
    if (check(max_abs > 100, "rendered audio non-silent")) return 1;

    /* 3. play_at, 0-based order, tick-0 pause, and stopped goto */
    st3_engine_play_at(0, 24);
    st3_engine_get_state(&st);
    if (check(st.playing && !st.paused && st.order == 0 && st.pattern == 0 && st.row == 24, "play_at(0,24) state")) return 1;

    st3_engine_toggle_pause();
    st3_engine_get_state(&st);
    if (check(!st.playing && st.paused, "pause on tick 0")) return 1;

    st3_engine_toggle_pause();
    st3_engine_get_state(&st);
    if (check(st.playing && !st.paused, "resume from pause")) return 1;

    st3_engine_stop();
    st3_engine_get_state(&st);
    if (check(!st.playing && !st.paused, "stop clears playing and paused")) return 1;

    st3_engine_toggle_pause();
    st3_engine_get_state(&st);
    if (check(!st.playing && !st.paused, "toggle_pause while stopped stays stopped")) return 1;

    st3_engine_goto(0, 12);
    st3_engine_get_state(&st);
    if (check(!st.playing && !st.paused && st.order == 0 && st.row == 12, "goto while stopped stays stopped at row 12")) return 1;

    /* 4. st3_doc_new_empty loads and plays cleanly */
    st3_doc_t empty_doc;
    if (check(st3_doc_new_empty(&empty_doc) == 0, "st3_doc_new_empty")) return 1;
    if (check(st3_engine_load_s3m_mem(empty_doc.data, empty_doc.len) == 0, "load empty_doc")) {
        st3_doc_free(&empty_doc);
        return 1;
    }
    st3_doc_free(&empty_doc);
    st3_engine_play_at(0, 0);
    st3_engine_get_state(&st);
    if (check(st.playing && !st.paused && st.order == 0 && st.row == 0, "empty_doc plays at (0,0)")) return 1;

    /* 5. Pattern-only loop (F6) + order restoration */
    {
        st3_doc_t doc;
        if (check(st3_doc_new_empty(&doc) == 0, "loop doc new_empty")) return 1;
        uint8_t sine[64];
        for (int i = 0; i < 64; i++) {
            int v = (i < 32) ? (128 + i * 3) : (128 + (63 - i) * 3 - 96);
            sine[i] = (uint8_t)v;
        }
        if (check(st3_doc_load_pcm_mem(&doc, 1, sine, sizeof(sine), 8363u, "Sine") == 0, "loop doc load pcm")) {
            st3_doc_free(&doc); return 1;
        }
        if (check(st3_doc_set_instrument_params(&doc, 1, 64, 8363u, 0, 64, 1) == 0, "loop doc loop on")) {
            st3_doc_free(&doc); return 1;
        }
        if (check(st3_doc_init_adlib(&doc, 2, "Synth") == 0, "loop doc init adlib")) {
            st3_doc_free(&doc); return 1;
        }
        int p1 = st3_doc_add_pattern(&doc);
        if (check(p1 == 1, "loop doc add pattern 1")) { st3_doc_free(&doc); return 1; }
        st3_cell_t *n = st3_doc_cell(&doc, 1, 0, 0);
        n->note = 0x40; n->ins = 1; n->vol = 64;
        if (check(st3_doc_write_back(&doc) == 0, "loop doc write_back")) { st3_doc_free(&doc); return 1; }
        if (check(st3_engine_load_s3m_mem(doc.data, doc.len) == 0, "loop doc load engine")) {
            st3_doc_free(&doc); return 1;
        }
        st3_doc_free(&doc);

        /* Play pattern 1 exclusively (order[0] is still pattern 0) */
        st3_engine_play_pattern(1, 0);
        bool saw_high_row = false, wrapped = false;
        for (int blk = 0; blk < 400; blk++) {
            st3_engine_lock();
            st3_engine_render(pcm, 1024);
            st3_engine_unlock();
            st3_engine_get_state(&st);
            if (check(st.playing && st.pattern_loop && st.pattern == 1, "pattern_loop stayed on pat 1")) return 1;
            if (st.row >= 55) saw_high_row = true;
            if (saw_high_row && st.row < 10) { wrapped = true; break; }
        }
        if (check(wrapped, "pattern_loop wrapped past row 63")) return 1;

        st3_engine_play(0);
        st3_engine_get_state(&st);
        if (check(!st.pattern_loop && st.pattern == 0 && st.order == 0, "play(0) restored order list")) return 1;

        /* 6. Live audition while stopped (PCM & AdLib) without advancing row/playing */
        st3_engine_stop();
        st3_engine_goto(0, 17);
        st3_engine_get_state(&st);
        int row_before = st.row;
        if (check(!st.playing && row_before == 17, "stopped at row 17 before audition")) return 1;

        st3_engine_audition_note(0, 0x40, 1, 64);
        int aud_pcm_max = 0;
        for (int blk = 0; blk < 4; blk++) {
            st3_engine_lock();
            st3_engine_render(pcm, 1024);
            st3_engine_unlock();
            for (int i = 0; i < 1024 * 2; i++) {
                int v = pcm[i] < 0 ? -pcm[i] : pcm[i];
                if (v > aud_pcm_max) aud_pcm_max = v;
            }
        }
        st3_engine_get_state(&st);
        if (check(aud_pcm_max > 100, "PCM audition non-silent")) return 1;
        if (check(!st.playing && st.row == row_before, "PCM audition kept stopped state and row")) return 1;

        st3_engine_stop();
        st3_engine_goto(0, 17);
        st3_engine_audition_note(0, 0x40, 2, 64);
        int aud_opl_max = 0;
        for (int blk = 0; blk < 8; blk++) {
            st3_engine_lock();
            st3_engine_render(pcm, 1024);
            st3_engine_unlock();
            for (int i = 0; i < 1024 * 2; i++) {
                int v = pcm[i] < 0 ? -pcm[i] : pcm[i];
                if (v > aud_opl_max) aud_opl_max = v;
            }
        }
        st3_engine_get_state(&st);
        if (check(aud_opl_max > 50, "AdLib audition non-silent")) return 1;
        if (check(!st.playing && st.row == row_before, "AdLib audition kept stopped state and row")) return 1;
    }

    /* 7. Mute / Solo / Clear mutes */
    if (check(st3_engine_load_s3m_file(note_path) == 0, "load note.s3m for mute test")) return 1;
    st3_engine_toggle_mute(0);
    if (check((st3_engine_mute_mask() & 1u) == 1u, "toggle_mute sets bit 0")) return 1;
    st3_engine_play_at(0, 0);
    int muted_max = 0;
    for (int blk = 0; blk < 2; blk++) {
        st3_engine_lock();
        st3_engine_render(pcm, 1024);
        st3_engine_unlock();
        for (int i = 0; i < 1024 * 2; i++) {
            int v = pcm[i] < 0 ? -pcm[i] : pcm[i];
            if (v > muted_max) muted_max = v;
        }
    }
    if (check(muted_max <= 2, "muted ch 0 outputs silence")) return 1;

    st3_engine_clear_mutes();
    if (check(st3_engine_mute_mask() == 0u, "clear_mutes zeroes mask")) return 1;
    st3_engine_solo_channel(0);
    uint32_t solo_mask = st3_engine_mute_mask();
    if (check((solo_mask & 1u) == 0u, "solo keeps ch 0 unmuted")) return 1;
    st3_engine_solo_channel(0);
    if (check(st3_engine_mute_mask() == 0u, "second solo clears mutes")) return 1;

    /* 8. Live in-memory patching while playing */
    {
        st3_doc_t doc;
        if (check(st3_doc_new_empty(&doc) == 0, "patch doc new_empty")) return 1;
        uint8_t sine[64];
        for (int i = 0; i < 64; i++) {
            int v = (i < 32) ? (128 + i * 3) : (128 + (63 - i) * 3 - 96);
            sine[i] = (uint8_t)v;
        }
        if (check(st3_doc_load_pcm_mem(&doc, 1, sine, sizeof(sine), 8363u, "Sine") == 0, "patch doc pcm")) {
            st3_doc_free(&doc); return 1;
        }
        if (check(st3_doc_set_instrument_params(&doc, 1, 64, 8363u, 0, 64, 1) == 0, "patch doc loop on")) {
            st3_doc_free(&doc); return 1;
        }
        if (check(st3_doc_init_adlib(&doc, 2, "Synth") == 0, "patch doc adlib")) {
            st3_doc_free(&doc); return 1;
        }
        int p1 = st3_doc_add_pattern(&doc);
        if (check(p1 == 1, "patch doc add pat 1")) { st3_doc_free(&doc); return 1; }
        if (check(st3_doc_write_back(&doc) == 0, "patch doc wb")) { st3_doc_free(&doc); return 1; }
        if (check(st3_engine_load_s3m_mem(doc.data, doc.len) == 0, "patch doc load")) {
            st3_doc_free(&doc); return 1;
        }

        /* Start playing empty pattern 0 */
        st3_engine_play_at(0, 0);
        st3_engine_get_state(&st);
        if (check(st.playing && st.row == 0 && st.pattern == 0, "playing empty pat 0")) {
            st3_doc_free(&doc); return 1;
        }

        /* Patch note at row 4 ch 0 while playing */
        st3_cell_t *c = st3_doc_cell(&doc, 0, 4, 0);
        c->note = 0x40; c->ins = 1; c->vol = 64;
        uint8_t *packed = NULL;
        size_t plen = 0;
        if (check(st3_doc_encode_pattern(&doc, 0, &packed, &plen) == 0, "encode patched pat")) {
            st3_doc_free(&doc); return 1;
        }
        int prc = st3_engine_patch_pattern(0, packed, plen);
        free(packed);
        if (check(prc == 0, "st3_engine_patch_pattern ok")) { st3_doc_free(&doc); return 1; }

        st3_engine_get_state(&st);
        if (check(st.playing && st.row == 0 && st.pattern == 0, "patch kept playback position")) {
            st3_doc_free(&doc); return 1;
        }

        int patch_max = 0;
        for (int blk = 0; blk < 40; blk++) {
            st3_engine_lock();
            st3_engine_render(pcm, 1024);
            st3_engine_unlock();
            for (int i = 0; i < 1024 * 2; i++) {
                int v = pcm[i] < 0 ? -pcm[i] : pcm[i];
                if (v > patch_max) patch_max = v;
            }
        }
        if (check(patch_max > 100, "live patched note rendered audio")) {
            st3_doc_free(&doc); return 1;
        }

        /* Live globals patch */
        if (check(st3_engine_patch_globals(3, 140, 48, "LiveName") == 0, "patch_globals ok")) {
            st3_doc_free(&doc); return 1;
        }
        st3_engine_get_state(&st);
        if (check(st.speed == 3 && st.tempo == 140 && st.global_volume == 48 &&
                  strcmp(st.module_name, "LiveName") == 0, "patch_globals state updated")) {
            st3_doc_free(&doc); return 1;
        }

        /* Live orders patch (normal + while pattern_loop active) */
        st3_engine_play_pattern(0, 0);
        uint8_t new_ord[2] = {1, 255};
        if (check(st3_engine_patch_orders(new_ord, 2) == 0, "patch_orders during loop")) {
            st3_doc_free(&doc); return 1;
        }
        st3_engine_get_state(&st);
        if (check(st.pattern_loop && st.pattern == 0, "pattern_loop stayed on pat 0")) {
            st3_doc_free(&doc); return 1;
        }
        st3_engine_play(0);
        st3_engine_get_state(&st);
        if (check(!st.pattern_loop && st.pattern == 1, "patched order active after leaving loop")) {
            st3_doc_free(&doc); return 1;
        }

        /* Live PCM instrument patch: loop toggle off, adjust params, re-enable */
        if (check(st3_engine_patch_instrument_pcm(1, 50, 12000u, 4, 60, 0, "SineOff") == 0, "patch pcm loop off")) {
            st3_doc_free(&doc); return 1;
        }
        if (check(st3_engine_patch_instrument_pcm(1, 64, 8363u, 0, 64, 1, "SineOn") == 0, "patch pcm loop on")) {
            st3_doc_free(&doc); return 1;
        }
        st3_engine_stop();
        st3_engine_audition_note(0, 0x40, 1, 64);
        int pcm_after = 0;
        for (int blk = 0; blk < 4; blk++) {
            st3_engine_lock();
            st3_engine_render(pcm, 1024);
            st3_engine_unlock();
            for (int i = 0; i < 1024 * 2; i++) {
                int v = pcm[i] < 0 ? -pcm[i] : pcm[i];
                if (v > pcm_after) pcm_after = v;
            }
        }
        if (check(pcm_after > 100, "patched PCM audition non-silent")) {
            st3_doc_free(&doc); return 1;
        }

        /* Live AdLib patch + audition */
        uint8_t adl_patch[12] = {0x01, 0x01, 0x08, 0x00, 0xF1, 0xF2, 0x22, 0x35, 0x00, 0x00, 0x02, 0x00};
        if (check(st3_engine_patch_instrument_adlib(2, 60, 8363u, adl_patch, "Lead2") == 0, "patch adlib ok")) {
            st3_doc_free(&doc); return 1;
        }
        st3_engine_stop();
        st3_engine_audition_note(0, 0x40, 2, 60);
        int opl_after = 0;
        for (int blk = 0; blk < 8; blk++) {
            st3_engine_lock();
            st3_engine_render(pcm, 1024);
            st3_engine_unlock();
            for (int i = 0; i < 1024 * 2; i++) {
                int v = pcm[i] < 0 ? -pcm[i] : pcm[i];
                if (v > opl_after) opl_after = v;
            }
        }
        if (check(opl_after > 50, "patched AdLib audition non-silent")) {
            st3_doc_free(&doc); return 1;
        }

        /* Soundcard preference & reinit preserving mute_mask */
        st3_engine_set_soundcard(-1);
        if (check(st3_engine_soundcard_pref() == -1, "soundcard_pref auto")) {
            st3_doc_free(&doc); return 1;
        }
        st3_engine_set_soundcard(1);
        if (check(st3_engine_soundcard_pref() == 1, "soundcard_pref sbpro")) {
            st3_doc_free(&doc); return 1;
        }
        st3_engine_toggle_mute(2);
        uint32_t m_before = st3_engine_mute_mask();
        if (check(st3_engine_reinit(48000, 512, 1) == 0, "reinit 48000/512/SBPRO")) {
            st3_doc_free(&doc); return 1;
        }
        if (check(st3_engine_mute_mask() == m_before, "reinit preserves mute_mask")) {
            st3_doc_free(&doc); return 1;
        }
        if (check(st3_engine_load_s3m_mem(doc.data, doc.len) == 0, "load after reinit")) {
            st3_doc_free(&doc); return 1;
        }
        st3_doc_free(&doc);
        st3_engine_get_state(&st);
        if (check(st.soundcard == 1 && st.soundcard_pref == 1 && st.mix_rate == 48000, "reinit state updated")) return 1;
        st3_engine_play_at(0, 0);
        st3_engine_get_state(&st);
        if (check(st.playing, "plays after reinit")) return 1;
    }

    /* 9. soundcard selection (SOUNDCARD_SBPRO == 1) */
    st3_engine_shutdown();
    if (check(st3_engine_init(44100, 1024, 1) == 0, "init SBPRO")) return 1;
    if (check(st3_engine_load_s3m_file(note_path) == 0, "load note.s3m SBPRO")) return 1;
    st3_engine_get_state(&st);
    if (check(st.soundcard == 1, "soundcard honored as SBPRO")) return 1;

    st3_engine_shutdown();
    SDL_Quit();
    printf("ok\n");
    return 0;
}
