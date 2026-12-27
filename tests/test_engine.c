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

    /* 5. soundcard selection (SOUNDCARD_SBPRO == 1) */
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
