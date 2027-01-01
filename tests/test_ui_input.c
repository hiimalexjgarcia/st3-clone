#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#ifdef __APPLE__
#define _DARWIN_C_SOURCE 1
#endif
#endif

#include "app/ui_input.h"
#include "engine/st3_engine.h"

#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <direct.h>
#include <windows.h>
static int make_temp_dir(const char *tag, char out[260]) {
    static unsigned seq = 0;
    char base[MAX_PATH];
    DWORD n = GetTempPathA((DWORD)sizeof(base), base);
    if (n == 0 || n >= (DWORD)sizeof(base)) return -1;
    for (int i = 0; i < 64; i++) {
        snprintf(out, 260u, "%s%s-%lu-%u", base, tag, (unsigned long)GetCurrentProcessId(), ++seq);
        if (_mkdir(out) == 0) return 0;
    }
    return -1;
}
static int test_rmdir(const char *p) { return _rmdir(p); }
static int test_unlink(const char *p) { return _unlink(p); }
#else
#include <unistd.h>
static int make_temp_dir(const char *tag, char out[260]) {
    snprintf(out, 260u, "/tmp/%s-XXXXXX", tag);
    return mkdtemp(out) ? 0 : -1;
}
static int test_rmdir(const char *p) { return rmdir(p); }
static int test_unlink(const char *p) { return unlink(p); }
#endif

/* --- Deterministic SDL & Engine Mocks --- */

typedef struct {
    st3_engine_state_t state;
    char last_error[64];
    int start_text_calls;
    int stop_text_calls;

    int play_calls, last_play_order;
    int play_at_calls, last_play_at_order, last_play_at_row;
    int play_pat_calls, last_play_pat, last_play_pat_row;
    int stop_calls, pause_calls;
    int goto_calls, last_goto_order, last_goto_row;

    int load_mem_calls, load_file_calls;
    int patch_pat_calls, last_patch_pat;
    int patch_ord_calls, last_patch_ord_num;
    int patch_glob_calls;
    uint8_t last_glob_speed, last_glob_tempo, last_glob_vol;
    char last_glob_name[29];
    int patch_hdr_calls;
    uint8_t last_hdr_mvol, last_hdr_uc;
    uint16_t last_hdr_flags;
    int patch_ch_calls;
    bool last_ch_has_pan;
    uint8_t last_ch_map[32], last_ch_pan[32];
    int patch_pcm_calls, patch_adlib_calls, last_patch_ins;
    uint8_t last_adlib[12];

    int mute_calls, last_mute_ch;
    int solo_calls, last_solo_ch;
    int clear_mutes_calls;

    int audition_calls, audition_loop_calls, stop_audition_calls;
    int last_aud_ch;
    uint8_t last_aud_note, last_aud_ins, last_aud_vol;

    int render_wav_calls;
    char last_wav_path[260];

    int set_sc_calls, last_sc;
    int reinit_calls, last_reinit_rate, last_reinit_buf, last_reinit_sc;

    int set_dev_calls, reopen_calls;
    char dev_name[64];
    char set_dev_arg[64];
    bool set_dev_was_null;

    int fail_patch_pat;
} mock_t;

static mock_t g_mock;
static const char *MOCK_DEVICES[2] = {"Mock Speakers", "Mock Headphones"};

static void mock_reset(void) {
    memset(&g_mock, 0, sizeof(g_mock));
    g_mock.state.initialized = true;
    g_mock.state.module_loaded = true;
    g_mock.state.mix_rate = 44100;
    g_mock.state.mix_buffer_frames = 1024;
    strcpy(g_mock.last_error, "ok");
    strcpy(g_mock.dev_name, "default");
}

void SDLCALL SDL_StartTextInput(void) { g_mock.start_text_calls++; }
void SDLCALL SDL_StopTextInput(void) { g_mock.stop_text_calls++; }

const char *st3_engine_last_error(void) { return g_mock.last_error; }
void st3_engine_get_state(st3_engine_state_t *out) { if (out) *out = g_mock.state; }
int st3_engine_load_s3m_mem(const uint8_t *data, size_t len) {
    (void)data; (void)len;
    g_mock.load_mem_calls++;
    g_mock.state.module_loaded = true;
    return 0;
}
int st3_engine_load_s3m_file(const char *path) {
    (void)path;
    g_mock.load_file_calls++;
    g_mock.state.module_loaded = true;
    return 0;
}
void st3_engine_play(int order) {
    g_mock.play_calls++;
    g_mock.last_play_order = order;
    g_mock.state.playing = true;
    g_mock.state.pattern_loop = false;
    g_mock.state.order = order;
}
void st3_engine_play_at(int order, int row) {
    g_mock.play_at_calls++;
    g_mock.last_play_at_order = order;
    g_mock.last_play_at_row = row;
    g_mock.state.playing = true;
    g_mock.state.pattern_loop = false;
    g_mock.state.order = order;
    g_mock.state.row = row;
}
void st3_engine_play_pattern(int pattern, int row) {
    g_mock.play_pat_calls++;
    g_mock.last_play_pat = pattern;
    g_mock.last_play_pat_row = row;
    g_mock.state.playing = true;
    g_mock.state.pattern_loop = true;
    g_mock.state.pattern = pattern;
    g_mock.state.row = row;
}
void st3_engine_stop(void) {
    g_mock.stop_calls++;
    g_mock.state.playing = false;
    g_mock.state.pattern_loop = false;
    g_mock.state.auditioning = false;
}
void st3_engine_toggle_pause(void) {
    g_mock.pause_calls++;
    if (g_mock.state.auditioning) g_mock.state.auditioning = false;
}
void st3_engine_goto(int order, int row) {
    g_mock.goto_calls++;
    g_mock.last_goto_order = order;
    g_mock.last_goto_row = row;
    g_mock.state.order = order;
    g_mock.state.row = row;
}
void st3_engine_toggle_mute(int ch) { g_mock.mute_calls++; g_mock.last_mute_ch = ch; }
void st3_engine_solo_channel(int ch) { g_mock.solo_calls++; g_mock.last_solo_ch = ch; }
void st3_engine_clear_mutes(void) { g_mock.clear_mutes_calls++; }
void st3_engine_audition_note(int ch, uint8_t note, uint8_t ins, uint8_t vol) {
    g_mock.audition_calls++;
    g_mock.last_aud_ch = ch;
    g_mock.last_aud_note = note;
    g_mock.last_aud_ins = ins;
    g_mock.last_aud_vol = vol;
    g_mock.state.auditioning = true;
}
void st3_engine_audition_loop(int ch, uint8_t note, uint8_t ins, uint8_t vol) {
    g_mock.audition_loop_calls++;
    g_mock.last_aud_ch = ch;
    g_mock.last_aud_note = note;
    g_mock.last_aud_ins = ins;
    g_mock.last_aud_vol = vol;
    g_mock.state.auditioning = true;
}
void st3_engine_stop_audition(void) {
    g_mock.stop_audition_calls++;
    g_mock.state.auditioning = false;
}
int st3_engine_render_wav(const char *out_path, int rate, int max_seconds) {
    (void)rate; (void)max_seconds;
    g_mock.render_wav_calls++;
    if (out_path) {
        size_t n = strlen(out_path);
        if (n >= sizeof(g_mock.last_wav_path)) n = sizeof(g_mock.last_wav_path) - 1u;
        memcpy(g_mock.last_wav_path, out_path, n);
        g_mock.last_wav_path[n] = '\0';
    }
    strcpy(g_mock.last_error, "ok");
    return 0;
}
int st3_engine_reinit(int mix_rate, int mix_buffer_frames, int soundcard) {
    g_mock.reinit_calls++;
    g_mock.last_reinit_rate = mix_rate;
    g_mock.last_reinit_buf = mix_buffer_frames;
    g_mock.last_reinit_sc = soundcard;
    g_mock.state.mix_rate = mix_rate;
    g_mock.state.mix_buffer_frames = mix_buffer_frames;
    g_mock.state.soundcard_pref = soundcard;
    return 0;
}
void st3_engine_set_soundcard(int soundcard) {
    g_mock.set_sc_calls++;
    g_mock.last_sc = soundcard;
    g_mock.state.soundcard_pref = soundcard;
}
int st3_engine_patch_pattern(int pat, const uint8_t *packed, size_t packed_len) {
    (void)packed; (void)packed_len;
    if (g_mock.fail_patch_pat) return -1;
    g_mock.patch_pat_calls++;
    g_mock.last_patch_pat = pat;
    return 0;
}
int st3_engine_patch_orders(const uint8_t *orders, uint16_t ord_num) {
    (void)orders;
    g_mock.patch_ord_calls++;
    g_mock.last_patch_ord_num = (int)ord_num;
    return 0;
}
int st3_engine_patch_globals(uint8_t init_speed, uint8_t init_tempo, uint8_t global_vol, const char *name) {
    g_mock.patch_glob_calls++;
    g_mock.last_glob_speed = init_speed;
    g_mock.last_glob_tempo = init_tempo;
    g_mock.last_glob_vol = global_vol;
    memset(g_mock.last_glob_name, 0, sizeof(g_mock.last_glob_name));
    if (name) {
        size_t n = strlen(name);
        if (n > 28u) n = 28u;
        memcpy(g_mock.last_glob_name, name, n);
    }
    return 0;
}
int st3_engine_patch_header_opts(uint8_t master_vol, uint16_t flags, uint8_t ultraclick) {
    g_mock.patch_hdr_calls++;
    g_mock.last_hdr_mvol = master_vol;
    g_mock.last_hdr_flags = flags;
    g_mock.last_hdr_uc = ultraclick;
    g_mock.state.master_vol = (int)(master_vol & 0x7Fu);
    g_mock.state.stereo = (master_vol & 0x80u) != 0;
    g_mock.state.flags = flags;
    g_mock.state.ultraclick = (int)ultraclick;
    return 0;
}
int st3_engine_patch_channels(const uint8_t channels[32], bool has_default_pan, const uint8_t default_pan[32]) {
    g_mock.patch_ch_calls++;
    g_mock.last_ch_has_pan = has_default_pan;
    if (channels) memcpy(g_mock.last_ch_map, channels, 32);
    if (has_default_pan && default_pan) memcpy(g_mock.last_ch_pan, default_pan, 32);
    else memset(g_mock.last_ch_pan, 0, 32);
    return 0;
}
int st3_engine_patch_instrument_pcm(int ins1, uint8_t vol, uint32_t c2spd,
                                    uint32_t lbeg, uint32_t lend, uint8_t flags, const char *name) {
    (void)vol; (void)c2spd; (void)lbeg; (void)lend; (void)flags; (void)name;
    g_mock.patch_pcm_calls++;
    g_mock.last_patch_ins = ins1;
    return 0;
}
int st3_engine_patch_instrument_adlib(int ins1, uint8_t vol, uint32_t c2spd,
                                      const uint8_t d00_d0b[12], const char *name) {
    (void)vol; (void)c2spd; (void)name;
    g_mock.patch_adlib_calls++;
    g_mock.last_patch_ins = ins1;
    if (d00_d0b) memcpy(g_mock.last_adlib, d00_d0b, 12);
    return 0;
}

const char *st3_audio_device_name(void) { return g_mock.dev_name; }
const char *st3_audio_device_name_at(int i) {
    if (i < 0 || i >= 2) return NULL;
    return MOCK_DEVICES[i];
}
void st3_audio_set_device(const char *name) {
    g_mock.set_dev_calls++;
    if (!name || !name[0]) {
        g_mock.set_dev_was_null = true;
        g_mock.set_dev_arg[0] = '\0';
        strcpy(g_mock.dev_name, "default");
    } else {
        g_mock.set_dev_was_null = false;
        snprintf(g_mock.set_dev_arg, sizeof(g_mock.set_dev_arg), "%s", name);
        snprintf(g_mock.dev_name, sizeof(g_mock.dev_name), "%s", name);
    }
}
void st3_audio_reopen(void) { g_mock.reopen_calls++; }

/* --- Test Helpers --- */

static int check(int cond, const char *msg) {
    if (!cond) {
        fprintf(stderr, "FAIL: %s\n", msg);
        return 1;
    }
    return 0;
}

typedef struct {
    st3_doc_t doc;
    ui_t ui;
    char path_buf[1024];
    const char *path_ptr;
    bool running;
} harness_t;

static void harness_init(harness_t *h) {
    mock_reset();
    memset(h, 0, sizeof(*h));
    st3_doc_new_empty(&h->doc);
    ui_init(&h->ui);
    strcpy(h->path_buf, "untitled.s3m");
    h->path_ptr = h->path_buf;
    h->running = true;
}

static void harness_free(harness_t *h) {
    st3_doc_free(&h->doc);
}

static void send_key(harness_t *h, SDL_Keycode sym, SDL_Keymod mod) {
    SDL_Event e;
    memset(&e, 0, sizeof(e));
    e.type = SDL_KEYDOWN;
    e.key.keysym.sym = sym;
    e.key.keysym.mod = mod;
    ui_handle_event(&e, &h->doc, &h->ui, h->path_buf, sizeof(h->path_buf), &h->path_ptr, &h->running);
    ui_end_frame_events(&h->ui);
}

static void send_key_no_end(harness_t *h, SDL_Keycode sym, SDL_Keymod mod) {
    SDL_Event e;
    memset(&e, 0, sizeof(e));
    e.type = SDL_KEYDOWN;
    e.key.keysym.sym = sym;
    e.key.keysym.mod = mod;
    ui_handle_event(&e, &h->doc, &h->ui, h->path_buf, sizeof(h->path_buf), &h->path_ptr, &h->running);
}

static void send_text(harness_t *h, const char *text) {
    size_t len = strlen(text);
    size_t pos = 0;
    while (pos < len) {
        SDL_Event e;
        memset(&e, 0, sizeof(e));
        e.type = SDL_TEXTINPUT;
        size_t chunk = len - pos;
        if (chunk >= sizeof(e.text.text)) chunk = sizeof(e.text.text) - 1u;
        memcpy(e.text.text, text + pos, chunk);
        e.text.text[chunk] = '\0';
        ui_handle_event(&e, &h->doc, &h->ui, h->path_buf, sizeof(h->path_buf), &h->path_ptr, &h->running);
        pos += chunk;
    }
}

static int write_minimal_wav(const char *path) {
    uint8_t wav[44 + 8];
    memset(wav, 0, sizeof(wav));
    memcpy(wav, "RIFF", 4);
    wav[4] = 44;
    memcpy(wav + 8, "WAVEfmt ", 8);
    wav[16] = 16; /* fmt len */
    wav[20] = 1;  /* PCM */
    wav[22] = 1;  /* mono */
    wav[24] = 0xAB; wav[25] = 0x20; /* 8363 Hz */
    wav[28] = 0xAB; wav[29] = 0x20; /* byte rate */
    wav[32] = 1;  /* block align */
    wav[34] = 8;  /* 8-bit */
    memcpy(wav + 36, "data", 4);
    wav[40] = 8;
    for (int i = 0; i < 8; i++) wav[44 + i] = (uint8_t)(0x80 + i * 10);
    FILE *f = fopen(path, "wb");
    if (!f) return -1;
    size_t w = fwrite(wav, 1, sizeof(wav), f);
    return (fclose(f) == 0 && w == sizeof(wav)) ? 0 : -1;
}

/* --- Test Suites --- */

static int test_global_playback_and_nav(void) {
    harness_t h;
    harness_init(&h);
    int rc = 0;

    send_key(&h, SDLK_F2, KMOD_NONE);
    if (check(h.ui.page == UI_PAGE_PATTERN, "F2 page")) rc = 1;
    send_key(&h, SDLK_F3, KMOD_NONE);
    if (check(h.ui.page == UI_PAGE_INSTRUMENTS, "F3 page")) rc = 1;
    send_key(&h, SDLK_F4, KMOD_NONE);
    if (check(h.ui.page == UI_PAGE_LIBRARY, "F4 page")) rc = 1;
    send_key(&h, SDLK_F5, KMOD_NONE);
    if (check(h.ui.page == UI_PAGE_INFO && g_mock.play_calls == 1 && g_mock.last_play_order == 0, "F5 info + play")) rc = 1;
    send_key(&h, SDLK_F9, KMOD_NONE);
    if (check(h.ui.page == UI_PAGE_STATUS, "F9 status")) rc = 1;
    send_key(&h, SDLK_F9, KMOD_SHIFT);
    if (check(h.ui.page == UI_PAGE_SETUP, "Shift+F9 setup")) rc = 1;
    send_key(&h, SDLK_F10, KMOD_NONE);
    if (check(h.ui.page == UI_PAGE_HELP, "F10 help")) rc = 1;
    send_key(&h, SDLK_F1, KMOD_NONE);
    if (check(h.ui.page == UI_PAGE_ORDERS, "F1 orders")) rc = 1;

    send_key(&h, SDLK_F8, KMOD_NONE);
    if (check(g_mock.stop_calls == 1 && !g_mock.state.playing, "F8 stop")) rc = 1;

    h.ui.cur_pat = 0;
    send_key(&h, SDLK_F6, KMOD_NONE);
    if (check(g_mock.play_pat_calls == 1 && g_mock.last_play_pat == 0 && g_mock.state.pattern_loop, "F6 play_pattern")) rc = 1;

    h.ui.cur_row = 7;
    send_key(&h, SDLK_F7, KMOD_SHIFT);
    if (check(h.ui.mark_set && h.ui.mark_row == 7, "Shift+F7 set mark")) rc = 1;
    h.ui.cur_row = 2;
    send_key(&h, SDLK_F7, KMOD_NONE);
    if (check(g_mock.play_pat_calls == 2 && g_mock.last_play_pat_row == 7, "F7 keeps pattern_loop at mark")) rc = 1;

    send_key(&h, SDLK_F6, KMOD_SHIFT);
    if (check(g_mock.play_calls == 2 && !g_mock.state.pattern_loop, "Shift+F6 play from order")) rc = 1;

    h.ui.cur_row = 7;
    send_key(&h, SDLK_F7, KMOD_SHIFT);
    if (check(!h.ui.mark_set, "Shift+F7 clears mark")) rc = 1;
    h.ui.cur_row = 4;
    send_key(&h, SDLK_F7, KMOD_NONE);
    if (check(g_mock.play_at_calls == 1 && g_mock.last_play_at_row == 4, "F7 play_at cursor")) rc = 1;

    send_key(&h, SDLK_SPACE, KMOD_NONE);
    if (check(g_mock.pause_calls == 1, "Space toggle_pause")) rc = 1;

    h.ui.page = UI_PAGE_INFO;
    h.doc.ord_num = 5;
    for (int i = 0; i < 5; i++) h.doc.orders[i] = 0;
    g_mock.state.order = 2;
    send_key(&h, SDLK_RIGHT, KMOD_NONE);
    if (check(h.ui.info_ch_scroll == 1, "Info Right scrolls channel +1")) rc = 1;
    send_key(&h, SDLK_LEFT, KMOD_NONE);
    if (check(h.ui.info_ch_scroll == 0, "Info Left scrolls channel -1")) rc = 1;
    send_key(&h, SDLK_KP_PLUS, KMOD_NONE);
    if (check(g_mock.goto_calls == 1 && g_mock.last_goto_order == 3, "Info + seeks order +1")) rc = 1;
    send_key(&h, SDLK_KP_MINUS, KMOD_NONE);
    if (check(g_mock.goto_calls == 2 && g_mock.last_goto_order == 2, "Info - seeks order -1")) rc = 1;
    send_key(&h, SDLK_HOME, KMOD_NONE);
    if (check(g_mock.goto_calls == 3 && g_mock.last_goto_order == 0, "Info Home seeks 0")) rc = 1;

    send_key(&h, SDLK_q, KMOD_CTRL);
    if (check(!h.running, "Ctrl+Q quits")) rc = 1;

    h.running = true;
    SDL_Event qe;
    memset(&qe, 0, sizeof(qe));
    qe.type = SDL_QUIT;
    ui_handle_event(&qe, &h.doc, &h.ui, h.path_buf, sizeof(h.path_buf), &h.path_ptr, &h.running);
    if (check(!h.running, "SDL_QUIT quits")) rc = 1;

    harness_free(&h);
    return rc;
}

static int test_pattern_editing_and_guards(void) {
    harness_t h;
    harness_init(&h);
    st3_doc_init_adlib(&h.doc, 1, "Lead");
    int rc = 0;

    send_key(&h, SDLK_F2, KMOD_NONE);
    h.ui.cur_ins = 1;
    h.ui.cur_row = 0;
    h.ui.cur_ch = 0;
    h.ui.cur_field = 0;

    /* Note entry auto-fills ins, advances row, live-patches (no reload), and auditions */
    send_key(&h, SDLK_z, KMOD_NONE);
    st3_cell_t *c0 = st3_doc_cell(&h.doc, 0, 0, 0);
    if (check(c0->note == 0x40 && c0->ins == 1 && h.ui.cur_row == 1, "z enters C-4 + auto-ins + step")) rc = 1;
    if (check(g_mock.patch_pat_calls == 1 && g_mock.load_mem_calls == 0, "note entry uses patch_pattern")) rc = 1;
    if (check(g_mock.audition_calls == 1 && g_mock.last_aud_note == 0x40 && g_mock.last_aud_ins == 1, "note entry auditions")) rc = 1;

    /* Fallback to reload when patch_pattern fails ('1' enters ST3 note cut ^^.) */
    g_mock.fail_patch_pat = 1;
    send_key(&h, SDLK_1, KMOD_NONE);
    g_mock.fail_patch_pat = 0;
    if (check(st3_doc_cell(&h.doc, 0, 1, 0)->note == ST3DOC_NOTE_CUT && g_mock.load_mem_calls == 1,
              "note cut '1' + reload fallback")) rc = 1;

    /* Effect cmd A-Z on field 3 jumps to field 4 + patch_pattern */
    int prev_patch = g_mock.patch_pat_calls;
    h.ui.cur_row = 0;
    h.ui.cur_field = 3;
    send_key(&h, SDLK_a, KMOD_NONE);
    if (check(c0->cmd == 1 && h.ui.cur_field == 4 && g_mock.patch_pat_calls == prev_patch + 1,
              "A cmd jumps to field 4")) rc = 1;

    /* Volume clamp via hex edit on field 2 */
    h.ui.cur_field = 2;
    send_key(&h, SDLK_7, KMOD_NONE);
    send_key(&h, SDLK_f, KMOD_NONE);
    if (check(c0->vol == 64, "vol hex clamped to 64")) rc = 1;

    /* Ins field syncs cur_ins */
    st3_doc_init_adlib(&h.doc, 2, "Bass");
    h.ui.cur_field = 1;
    h.ui.hex_high = true;
    send_key(&h, SDLK_0, KMOD_NONE);
    send_key(&h, SDLK_2, KMOD_NONE);
    if (check(c0->ins == 2 && h.ui.cur_ins == 2, "ins field syncs cur_ins")) rc = 1;

    /* '.' clears active field (ins) */
    send_key(&h, SDLK_PERIOD, KMOD_NONE);
    if (check(c0->ins == 0, "'.' clears ins field")) rc = 1;

    /* Global Alt+F1..F8, Alt+F9, Alt+F10, Ctrl+Shift+M mute/solo/clear guards */
    h.ui.cur_field = 0;
    h.ui.cur_row = 5;
    h.ui.cur_ch = 2;
    send_key(&h, SDLK_F1, KMOD_ALT);
    send_key(&h, SDLK_F8, KMOD_ALT);
    send_key(&h, SDLK_F9, KMOD_ALT);
    send_key(&h, SDLK_F10, KMOD_ALT);
    send_key(&h, SDLK_m, (SDL_Keymod)(KMOD_CTRL | KMOD_SHIFT));
    if (check(g_mock.mute_calls == 3 && g_mock.solo_calls == 1 && g_mock.clear_mutes_calls == 1 &&
              st3_doc_cell(&h.doc, 0, 5, 2)->note == ST3DOC_NOTE_NONE && h.ui.cur_row == 5,
              "Global Alt+F1..F10 + Ctrl+Shift+M mute/solo/clear guards")) rc = 1;

    /* Block ops use live patch_pattern */
    int loads_before = g_mock.load_mem_calls;
    h.ui.cur_row = 0; h.ui.cur_ch = 0;
    send_key(&h, SDLK_b, KMOD_ALT);
    send_key(&h, SDLK_e, KMOD_ALT);
    send_key(&h, SDLK_c, KMOD_ALT);
    send_key(&h, SDLK_u, KMOD_ALT);
    h.ui.cur_row = 8;
    send_key(&h, SDLK_o, KMOD_ALT);
    if (check(st3_doc_cell(&h.doc, 0, 8, 0)->note == 0x40, "Alt+B/E/C/O copies note")) rc = 1;
    send_key(&h, SDLK_q, KMOD_ALT);
    if (check(st3_doc_cell(&h.doc, 0, 8, 0)->note == 0x41, "Alt+Q transposes +1")) rc = 1;
    send_key(&h, SDLK_a, KMOD_ALT);
    if (check(st3_doc_cell(&h.doc, 0, 8, 0)->note == 0x40, "Alt+A transposes -1")) rc = 1;
    send_key(&h, SDLK_z, KMOD_ALT); /* 1st press warns */
    if (check(st3_doc_cell(&h.doc, 0, 8, 0)->note == 0x40 && h.ui.alt_repeat_key == SDLK_z,
              "1st Alt+Z warns without erasing")) rc = 1;
    send_key(&h, SDLK_z, KMOD_ALT); /* 2nd press erases */
    if (check(st3_doc_cell(&h.doc, 0, 8, 0)->note == ST3DOC_NOTE_NONE, "2x Alt+Z clears")) rc = 1;
    send_key(&h, SDLK_m, KMOD_ALT);
    if (check(st3_doc_cell(&h.doc, 0, 8, 0)->note == 0x40, "Alt+M mix paste")) rc = 1;
    send_key(&h, SDLK_b, KMOD_ALT);
    send_key(&h, SDLK_u, KMOD_ALT);
    if (check(!h.ui.blk_active && g_mock.load_mem_calls == loads_before, "block ops patched live")) rc = 1;

    /* Undo/redo dispatch live patch_pattern without reload */
    prev_patch = g_mock.patch_pat_calls;
    send_key(&h, SDLK_z, KMOD_CTRL);
    if (check(g_mock.patch_pat_calls > prev_patch && g_mock.load_mem_calls == loads_before, "Ctrl+Z live patch")) rc = 1;
    send_key(&h, SDLK_y, KMOD_CTRL);
    if (check(g_mock.load_mem_calls == loads_before, "Ctrl+Y live patch")) rc = 1;

    /* Structural pattern ops trigger reload (Ctrl+D clones pattern in Phase 8) */
    send_key(&h, SDLK_INSERT, KMOD_CTRL);
    if (check(h.doc.pat_num == 2 && h.ui.cur_pat == 1 && g_mock.load_mem_calls == loads_before + 1, "Ctrl+Ins add pat")) rc = 1;
    send_key(&h, SDLK_d, KMOD_CTRL);
    if (check(h.doc.pat_num == 3 && h.ui.cur_pat == 2 && g_mock.load_mem_calls == loads_before + 2, "Ctrl+D clone pat")) rc = 1;
    send_key(&h, SDLK_LEFTBRACKET, KMOD_NONE);
    if (check(h.ui.cur_pat == 1, "[ switches pat")) rc = 1;
    send_key(&h, SDLK_RIGHT, KMOD_CTRL);
    if (check(h.ui.cur_pat == 2, "Ctrl+Right switches pat")) rc = 1;
    send_key(&h, SDLK_DELETE, KMOD_CTRL);
    if (check(h.doc.pat_num == 2 && h.ui.cur_pat == 1 && g_mock.load_mem_calls == loads_before + 3, "Ctrl+Del delete pat")) rc = 1;

    harness_free(&h);
    return rc;
}

static int test_orders_globals_and_prompt(void) {
    harness_t h;
    harness_init(&h);
    int rc = 0;

    send_key(&h, SDLK_F1, KMOD_NONE);
    send_key(&h, SDLK_INSERT, KMOD_NONE);
    if (check(h.doc.ord_num == 3 && g_mock.patch_ord_calls == 1 && g_mock.load_mem_calls == 0, "F1 Ins live patches order")) rc = 1;

    /* Zone 0: decimal entry (0..9), +/- (++/--), Del */
    h.ui.ord_row = 0;
    h.ui.hex_high = true;
    send_key(&h, SDLK_1, KMOD_NONE);
    send_key(&h, SDLK_2, KMOD_NONE);
    if (check(h.doc.orders[0] == 12 && g_mock.patch_ord_calls >= 2, "F1 decimal order entry -> 12")) rc = 1;
    send_key(&h, SDLK_MINUS, KMOD_NONE);
    if (check(h.doc.orders[0] == 255, "F1 - sets -- (255)")) rc = 1;
    send_key(&h, SDLK_PLUS, KMOD_NONE);
    if (check(h.doc.orders[0] == 254, "F1 + sets ++ (254)")) rc = 1;
    send_key(&h, SDLK_0, KMOD_NONE);
    send_key(&h, SDLK_0, KMOD_NONE);
    send_key(&h, SDLK_DELETE, KMOD_NONE);
    if (check(h.doc.ord_num == 2 && g_mock.patch_ord_calls >= 3, "F1 Del live patches order")) rc = 1;

    /* Zone 0 quick speed/tempo shortcuts */
    send_key(&h, SDLK_s, KMOD_SHIFT);
    if (check(h.doc.init_speed == 7 && g_mock.patch_glob_calls == 1 && g_mock.last_glob_speed == 7, "F1 Shift+S speed+")) rc = 1;
    send_key(&h, SDLK_t, KMOD_NONE);
    if (check(h.doc.init_tempo == 124 && g_mock.last_glob_tempo == 124, "F1 t tempo-")) rc = 1;

    /* Tab -> Zone 1 (Channels & Default Pan) */
    send_key(&h, SDLK_TAB, KMOD_NONE);
    if (check(h.ui.f1_zone == F1_ZONE_CHANNELS && !h.ui.f1_ch_pan, "Tab -> F1 Channels zone")) rc = 1;
    send_key(&h, SDLK_PLUS, KMOD_NONE); /* L1(0) -> L2(1) */
    if (check(h.doc.channels[0] == 1 && g_mock.patch_ch_calls == 1 && g_mock.load_mem_calls == 0, "F1 channel map live patch")) rc = 1;
    send_key(&h, SDLK_RIGHT, KMOD_NONE); /* pan digit */
    send_key(&h, SDLK_c, KMOD_NONE);
    if (check(h.ui.f1_ch_pan && h.doc.has_default_pan && h.doc.default_pan[0] == 0x2Cu && g_mock.patch_ch_calls == 2,
              "F1 default pan hex live patch")) rc = 1;

    /* Tab -> Zone 2 (Global Variables) */
    send_key(&h, SDLK_TAB, KMOD_NONE);
    if (check(h.ui.f1_zone == F1_ZONE_GLOBALS && h.ui.f1_var_row == 0, "Tab -> F1 Globals zone")) rc = 1;
    h.ui.f1_var_row = 2; /* GlobalVol */
    send_key(&h, SDLK_MINUS, KMOD_NONE);
    if (check(h.doc.global_vol == 63 && g_mock.last_glob_vol == 63, "F1 Globals gvol-")) rc = 1;
    int prev_g = g_mock.patch_glob_calls;
    send_key(&h, SDLK_z, KMOD_CTRL);
    if (check(h.doc.global_vol == 64 && g_mock.patch_glob_calls == prev_g + 1 && g_mock.load_mem_calls == 0,
              "Ctrl+Z global live patch")) rc = 1;

    h.ui.f1_var_row = 3; /* MasterVol */
    send_key(&h, SDLK_PLUS, KMOD_NONE);
    if (check((h.doc.master_vol & 0x7Fu) == 0x31u && g_mock.patch_hdr_calls == 1, "F1 MasterVol live patch")) rc = 1;
    h.ui.f1_var_row = 4; /* Vol0 */
    send_key(&h, SDLK_SPACE, KMOD_NONE);
    if (check((h.doc.flags & 8u) != 0 && g_mock.patch_hdr_calls == 2, "F1 Space toggles Vol0")) rc = 1;
    h.ui.f1_var_row = 5; /* Force Amiga Limits */
    send_key(&h, SDLK_RETURN, KMOD_NONE);
    if (check((h.doc.flags & 16u) != 0, "F1 Enter toggles Amiga limits")) rc = 1;
    h.ui.f1_var_row = 7; /* MOD edit mode */
    send_key(&h, SDLK_SPACE, KMOD_NONE);
    if (check(h.ui.mod_edit_mode, "F1 Space toggles mod_edit_mode")) rc = 1;
    h.ui.f1_var_row = 8; /* UltraClick 16 -> 24 (reloads) */
    int loads_before_uc = g_mock.load_mem_calls;
    send_key(&h, SDLK_PLUS, KMOD_NONE);
    if (check(h.doc.ultraclick == 24 && g_mock.load_mem_calls == loads_before_uc + 1, "F1 UltraClick cycles + reloads")) rc = 1;
    h.ui.f1_var_row = 9; /* Enable Stereo */
    send_key(&h, SDLK_SPACE, KMOD_NONE);
    if (check((h.doc.master_vol & 0x80u) != 0, "F1 Space toggles stereo")) rc = 1;

    /* Tab -> Zone 3 (Inline Song Name Box) */
    send_key_no_end(&h, SDLK_TAB, KMOD_NONE);
    send_text(&h, "X"); /* ignored while input_skip_text == true */
    ui_end_frame_events(&h.ui);
    if (check(h.ui.f1_zone == F1_ZONE_SONG && !h.ui.input_active &&
              h.ui.text_input_on && g_mock.start_text_calls == 1 &&
              strcmp(h.doc.name, "Untitled") == 0,
              "Tab -> F1 Song zone activates inline text input with input_skip_text")) rc = 1;
    /* Replace prefilled name inline via Backspace + direct text + Space (no pause/modal) */
    int pauses_before = g_mock.pause_calls;
    for (int i = 0; i < 16; i++) send_key(&h, SDLK_BACKSPACE, KMOD_NONE);
    send_text(&h, "My");
    send_key(&h, SDLK_SPACE, KMOD_NONE);
    send_text(&h, " SongZ");
    send_key(&h, SDLK_BACKSPACE, KMOD_NONE);
    if (check(!h.ui.input_active && g_mock.pause_calls == pauses_before &&
              strcmp(h.doc.name, "My Song") == 0 && strcmp(g_mock.last_glob_name, "My Song") == 0,
              "F1 Song inline typing updates live without modal/pause")) rc = 1;

    /* Tab out of Song zone stops text input */
    send_key(&h, SDLK_TAB, KMOD_NONE);
    if (check(h.ui.f1_zone == F1_ZONE_ORDERS && !h.ui.text_input_on && g_mock.stop_text_calls == 1,
              "Leaving F1 Song zone stops text input")) rc = 1;

    /* Global Ctrl+Shift+N modal still works */
    send_key_no_end(&h, SDLK_n, KMOD_CTRL | KMOD_SHIFT);
    send_text(&h, "Q");
    ui_end_frame_events(&h.ui);
    if (check(h.ui.input_active && g_mock.start_text_calls == 2 && strcmp(h.doc.name, "My Song") == 0,
              "Ctrl+Shift+N opens song name modal with input_skip_text")) rc = 1;
    for (int i = 0; i < 16; i++) send_key(&h, SDLK_BACKSPACE, KMOD_NONE);
    send_text(&h, "ModalSong");
    send_key(&h, SDLK_RETURN, KMOD_NONE);
    if (check(!h.ui.input_active && !h.ui.text_input_on && g_mock.stop_text_calls == 2 &&
              strcmp(h.doc.name, "ModalSong") == 0 && strcmp(g_mock.last_glob_name, "ModalSong") == 0,
              "song name modal applied + patched + stops text input")) rc = 1;

    /* Shift+Tab back to Orders, G opens pattern editor at order's pattern */
    h.ui.f1_zone = F1_ZONE_ORDERS;
    h.doc.orders[0] = 0;
    h.ui.ord_row = 0;
    send_key(&h, SDLK_g, KMOD_NONE);
    if (check(h.ui.page == UI_PAGE_PATTERN && h.ui.cur_pat == 0, "F1 G opens F2")) rc = 1;

    harness_free(&h);
    return rc;
}

static int test_instruments_and_library(void) {
    char root[260];
    if (check(make_temp_dir("st3-ui-in-lib", root) == 0, "lib make_temp_dir")) return 1;
    char wav_path[320], smp_out[320], raw_out[320];
#ifdef _WIN32
    snprintf(wav_path, sizeof(wav_path), "%s\\tone.wav", root);
    snprintf(smp_out, sizeof(smp_out), "%s\\saved.smp", root);
    snprintf(raw_out, sizeof(raw_out), "%s\\saved.raw", root);
#else
    snprintf(wav_path, sizeof(wav_path), "%s/tone.wav", root);
    snprintf(smp_out, sizeof(smp_out), "%s/saved.smp", root);
    snprintf(raw_out, sizeof(raw_out), "%s/saved.raw", root);
#endif
    int rc = 0;
    if (check(write_minimal_wav(wav_path) == 0, "write_minimal_wav")) {
        test_rmdir(root);
        return 1;
    }

    harness_t h;
    harness_init(&h);
    send_key(&h, SDLK_F3, KMOD_NONE);

    /* Ins adds instrument; 'a' on Type column inits AdLib melody */
    send_key(&h, SDLK_INSERT, KMOD_NONE);
    if (check(h.doc.ins_num == 1 && g_mock.load_mem_calls == 1, "F3 Ins adds instrument")) rc = 1;
    send_key(&h, SDLK_RIGHT, KMOD_NONE); /* F3_COL_TYPE */
    send_key(&h, SDLK_a, KMOD_NONE);
    if (check(st3_doc_instrument_type(&h.doc, 1) == 2 && g_mock.load_mem_calls == 2, "F3 Type 'a' inits AdLib")) rc = 1;

    /* Audition controls (T/Shift+T/. outside TM/T, plus TM rotating channel & T fixed ch 0) */
    send_key(&h, SDLK_t, KMOD_NONE);
    if (check(g_mock.audition_calls == 1 && g_mock.last_aud_ins == 1, "F3 T auditions")) rc = 1;
    send_key(&h, SDLK_t, KMOD_SHIFT);
    if (check(g_mock.audition_loop_calls == 1, "F3 Shift+T loop auditions")) rc = 1;
    send_key(&h, SDLK_PERIOD, KMOD_NONE);
    if (check(g_mock.stop_audition_calls == 1 && !g_mock.state.auditioning, "F3 . stops audition")) rc = 1;

    /* Vol column +/- live patch */
    int loads_before = g_mock.load_mem_calls;
    send_key(&h, SDLK_RIGHT, KMOD_NONE); /* F3_COL_VOL */
    send_key(&h, SDLK_MINUS, KMOD_SHIFT); /* vol 64 -> 60 */
    st3_ins_info_t info;
    st3_doc_get_instrument(&h.doc, 1, &info);
    if (check(info.vol == 60 && g_mock.patch_adlib_calls == 1 && g_mock.load_mem_calls == loads_before,
              "F3 Vol Shift+- live patches AdLib vol")) rc = 1;

    /* C4Spd column: + (2x), - (/2), * (8363), / (note prompt) */
    send_key(&h, SDLK_RIGHT, KMOD_NONE); /* F3_COL_C4SPD */
    send_key(&h, SDLK_PLUS, KMOD_NONE);
    st3_doc_get_instrument(&h.doc, 1, &info);
    if (check(info.c2spd == 16726u, "F3 C4Spd + doubles")) rc = 1;
    send_key(&h, SDLK_MINUS, KMOD_NONE);
    st3_doc_get_instrument(&h.doc, 1, &info);
    if (check(info.c2spd == 8363u, "F3 C4Spd - halves")) rc = 1;
    send_key(&h, SDLK_PLUS, KMOD_SHIFT);
    send_key(&h, SDLK_8, KMOD_SHIFT); /* '*' resets to 8363 */
    st3_doc_get_instrument(&h.doc, 1, &info);
    if (check(info.c2spd == 8363u, "F3 C4Spd * resets 8363")) rc = 1;
    send_key(&h, SDLK_SLASH, KMOD_NONE);
    if (check(h.ui.input_active && h.ui.input_kind == 13, "F3 C4Spd / opens note prompt")) rc = 1;
    ui_end_frame_events(&h.ui);
    send_text(&h, "C-5");
    send_key(&h, SDLK_RETURN, KMOD_NONE);
    st3_doc_get_instrument(&h.doc, 1, &info);
    if (check(!h.ui.input_active && info.c2spd == 16726u, "F3 C4Spd / C-5 -> 16726")) rc = 1;

    /* TM column rotates channels 0..7; T column stays on ch 0 */
    send_key(&h, SDLK_RIGHT, KMOD_NONE); /* F3_COL_TM */
    send_key(&h, SDLK_z, KMOD_NONE);
    int ch0 = g_mock.last_aud_ch;
    send_key(&h, SDLK_x, KMOD_NONE);
    int ch1 = g_mock.last_aud_ch;
    send_key(&h, SDLK_RIGHT, KMOD_NONE); /* F3_COL_T */
    send_key(&h, SDLK_z, KMOD_NONE);
    if (check(ch0 == 0 && ch1 == 1 && g_mock.last_aud_ch == 0, "F3 TM rotates ch, T uses ch 0")) rc = 1;

    /* Tab into AdLib subwindow: edit Synth (field 1) & Attack (field 3) live (no reload) */
    int adl_patches = g_mock.patch_adlib_calls;
    send_key(&h, SDLK_TAB, KMOD_NONE);
    if (check(h.ui.f3_zone == F3_ZONE_SUBWIN, "Tab enters F3 subwindow")) rc = 1;
    send_key(&h, SDLK_DOWN, KMOD_NONE); /* field 1: Synth */
    send_key(&h, SDLK_SPACE, KMOD_NONE);
    send_key(&h, SDLK_DOWN, KMOD_NONE); /* field 2: Feedbk */
    send_key(&h, SDLK_DOWN, KMOD_NONE); /* field 3: Mod Attack */
    send_key(&h, SDLK_MINUS, KMOD_NONE);
    st3_doc_get_instrument(&h.doc, 1, &info);
    if (check((info.adlib[10] & 1u) == 1u && ui_adlib_param_get(info.adlib, 3) == 14 &&
              g_mock.patch_adlib_calls >= adl_patches + 2 && g_mock.load_mem_calls == loads_before,
              "F3 subwindow AdLib bitfield live patch")) rc = 1;
    send_key(&h, SDLK_TAB, KMOD_NONE); /* back to list */

    /* F3 -> Enter opens F4 (f4_return_to_f3=true); Alt+G changes dir; Enter loads & returns to F3 */
    ui_browser_init(&h.ui.lib_browser, UI_BROWSE_SAMPLES, root);
    h.ui.ins_row = 1; h.ui.cur_ins = 2; h.ui.f3_col = F3_COL_NAME;
    send_key(&h, SDLK_RETURN, KMOD_NONE);
    if (check(h.ui.page == UI_PAGE_LIBRARY && h.ui.f4_return_to_f3, "F3 Enter opens F4 with return flag")) rc = 1;
    send_key(&h, SDLK_g, KMOD_ALT);
    if (check(h.ui.input_active && h.ui.input_kind == 10, "F4 Alt+G opens chdir modal")) rc = 1;
    send_key(&h, SDLK_ESCAPE, KMOD_NONE);
    send_key(&h, SDLK_DOWN, KMOD_NONE); /* skip ".." to tone.wav */
    send_key(&h, SDLK_RETURN, KMOD_NONE);
    if (check(h.ui.page == UI_PAGE_INSTRUMENTS && !h.ui.f4_return_to_f3 &&
              h.doc.ins_num == 2 && st3_doc_instrument_type(&h.doc, 2) == 1,
              "F4 Enter loads WAV and returns to F3")) rc = 1;

    /* PCM Alt tools: Alt+M maximize, Alt+A flip, Alt+V text view + Esc closes without menu */
    send_key(&h, SDLK_m, KMOD_ALT);
    if (check(strncmp(h.ui.notice, "Maximized", 9) == 0, "F3 Alt+M maximizes sample")) rc = 1;
    send_key(&h, SDLK_a, KMOD_ALT);
    if (check(strncmp(h.ui.notice, "Flipped", 7) == 0, "F3 Alt+A flips sample")) rc = 1;
    send_key(&h, SDLK_v, KMOD_ALT);
    if (check(h.ui.f3_text_view, "F3 Alt+V opens text view")) rc = 1;
    send_key(&h, SDLK_ESCAPE, KMOD_NONE);
    if (check(!h.ui.f3_text_view && !h.ui.menu_open, "Esc closes text view without menu")) rc = 1;

    /* PCM Alt+O save with header & Alt+W save raw */
    send_key(&h, SDLK_o, KMOD_ALT);
    if (check(h.ui.input_active && h.ui.input_kind == 8, "F3 Alt+O opens save hdr modal")) rc = 1;
    for (int i = 0; i < 200; i++) send_key(&h, SDLK_BACKSPACE, KMOD_NONE);
    send_text(&h, smp_out);
    send_key(&h, SDLK_RETURN, KMOD_NONE);
    if (check(strncmp(h.ui.notice, "Saved instrument", 16) == 0, "F3 Alt+O saved SCRS")) rc = 1;

    send_key(&h, SDLK_w, KMOD_ALT);
    if (check(h.ui.input_active && h.ui.input_kind == 9, "F3 Alt+W opens save raw modal")) rc = 1;
    for (int i = 0; i < 200; i++) send_key(&h, SDLK_BACKSPACE, KMOD_NONE);
    send_text(&h, raw_out);
    send_key(&h, SDLK_RETURN, KMOD_NONE);
    if (check(strncmp(h.ui.notice, "Saved raw sample", 16) == 0, "F3 Alt+W saved raw")) rc = 1;

    /* PCM subwindow Loop on + Cut@LEnd */
    send_key(&h, SDLK_TAB, KMOD_NONE);
    send_key(&h, SDLK_DOWN, KMOD_NONE); /* field 1: Loop */
    send_key(&h, SDLK_SPACE, KMOD_NONE);
    send_key(&h, SDLK_DOWN, KMOD_NONE); /* field 2: LBeg */
    send_key(&h, SDLK_DOWN, KMOD_NONE); /* field 3: LEnd */
    send_key(&h, SDLK_RETURN, KMOD_NONE);
    for (int i = 0; i < 8; i++) send_key(&h, SDLK_BACKSPACE, KMOD_NONE);
    send_text(&h, "4");
    send_key(&h, SDLK_RETURN, KMOD_NONE);
    send_key(&h, SDLK_DOWN, KMOD_NONE); /* field 4: Cut@LEnd */
    send_key(&h, SDLK_SPACE, KMOD_NONE);
    st3_doc_get_instrument(&h.doc, 2, &info);
    if (check(info.length == 4u, "F3 Cut@LEnd trims sample to 4")) rc = 1;
    send_key(&h, SDLK_TAB, KMOD_NONE);

    /* Alt+X exchange & Alt+S swap */
    st3_doc_cell(&h.doc, 0, 0, 0)->ins = 1;
    send_key(&h, SDLK_x, KMOD_ALT);
    if (check(h.ui.input_active && h.ui.input_kind == 11, "F3 Alt+X opens exchange modal")) rc = 1;
    ui_end_frame_events(&h.ui);
    send_text(&h, "1");
    send_key(&h, SDLK_RETURN, KMOD_NONE);
    if (check(st3_doc_instrument_type(&h.doc, 1) == 1 && st3_doc_instrument_type(&h.doc, 2) == 2 &&
              st3_doc_cell(&h.doc, 0, 0, 0)->ins == 1, "F3 Alt+X exchanges without pattern swap")) rc = 1;
    send_key(&h, SDLK_s, KMOD_ALT);
    if (check(h.ui.input_active && h.ui.input_kind == 12, "F3 Alt+S opens swap modal")) rc = 1;
    ui_end_frame_events(&h.ui);
    send_text(&h, "1");
    send_key(&h, SDLK_RETURN, KMOD_NONE);
    if (check(st3_doc_instrument_type(&h.doc, 1) == 2 && st3_doc_instrument_type(&h.doc, 2) == 1 &&
              st3_doc_cell(&h.doc, 0, 0, 0)->ins == 2, "F3 Alt+S swaps with pattern remap")) rc = 1;

    /* Ctrl+L keeps F4 open after loading */
    send_key(&h, SDLK_l, KMOD_CTRL);
    if (check(h.ui.page == UI_PAGE_LIBRARY && !h.ui.f4_return_to_f3, "F3 Ctrl+L opens F4 directly")) rc = 1;
    send_key(&h, SDLK_F3, KMOD_NONE);

    /* Del clears slot 2, Ctrl+Del deletes down to 0 */
    h.ui.ins_row = 1;
    send_key(&h, SDLK_DELETE, KMOD_NONE);
    st3_doc_get_instrument(&h.doc, 2, &info);
    if (check(h.doc.ins_num == 2 && info.type == 0 && h.ui.notice[0] != '\0', "F3 Del clears slot + notice")) rc = 1;
    send_key(&h, SDLK_DELETE, KMOD_CTRL);
    if (check(h.doc.ins_num == 1 && h.ui.ins_row == 0, "F3 Ctrl+Del deletes slot 2")) rc = 1;
    send_key(&h, SDLK_DELETE, KMOD_CTRL);
    if (check(h.doc.ins_num == 0 && h.ui.ins_row == 0 && h.ui.cur_ins == 1, "F3 Ctrl+Del deletes down to 0")) rc = 1;

    harness_free(&h);
    test_unlink(wav_path);
    test_unlink(smp_out);
    test_unlink(raw_out);
    test_rmdir(root);
    return rc;
}

static int test_menu_save_export_and_setup(void) {
    char root[260];
    if (check(make_temp_dir("st3-ui-in-cfg", root) == 0, "cfg make_temp_dir")) return 1;
    char s3m_path[320], cfg_path[320], wav_out[320];
#ifdef _WIN32
    snprintf(s3m_path, sizeof(s3m_path), "%s\\song.s3m", root);
    snprintf(cfg_path, sizeof(cfg_path), "%s\\cfg.ini", root);
    snprintf(wav_out, sizeof(wav_out), "%s\\song.wav", root);
#else
    snprintf(s3m_path, sizeof(s3m_path), "%s/song.s3m", root);
    snprintf(cfg_path, sizeof(cfg_path), "%s/cfg.ini", root);
    snprintf(wav_out, sizeof(wav_out), "%s/song.wav", root);
#endif

    harness_t h;
    harness_init(&h);
    snprintf(h.doc.path, sizeof(h.doc.path), "%s", s3m_path);
    snprintf(h.ui.cfg_path, sizeof(h.ui.cfg_path), "%s", cfg_path);
    int rc = 0;

    /* Ctrl+S saves without reloading when module is already loaded */
    send_key(&h, SDLK_s, KMOD_CTRL);
    if (check(!h.doc.dirty && g_mock.load_mem_calls == 0, "Ctrl+S saves without reload")) rc = 1;

    /* Esc 10-item menu wrap mod 10 + E opens Export WAV dialog */
    send_key(&h, SDLK_ESCAPE, KMOD_NONE);
    if (check(h.ui.menu_open && h.ui.menu_sel == 0 && h.ui.menu_sub == UI_MENU_SUB_NONE, "Esc opens menu")) rc = 1;
    send_key(&h, SDLK_UP, KMOD_NONE);
    if (check(h.ui.menu_sel == 9, "menu Up wraps to 9")) rc = 1;
    send_key(&h, SDLK_DOWN, KMOD_NONE);
    if (check(h.ui.menu_sel == 0, "menu Down wraps to 0")) rc = 1;
    send_key(&h, SDLK_e, KMOD_NONE);
    if (check(!h.ui.menu_open && h.ui.file_dialog.open && h.ui.file_dialog.mode == UI_BROWSE_EXPORT_WAV,
              "menu E opens Export WAV dialog")) rc = 1;

    /* N pre-fills <dir>/song.wav into prompt kind 5; Enter exports WAV and sets notice */
    send_key(&h, SDLK_n, KMOD_NONE);
    if (check(h.ui.input_active && h.ui.input_kind == 5 && strcmp(h.ui.input_buf, wav_out) == 0,
              "Export WAV N prefills stem.wav")) rc = 1;
    send_key(&h, SDLK_RETURN, KMOD_NONE);
    if (check(g_mock.render_wav_calls == 1 && strcmp(g_mock.last_wav_path, wav_out) == 0 &&
              strncmp(h.ui.notice, "Exported WAV:", 13) == 0, "Export WAV Enter calls render_wav")) rc = 1;

    /* Next key clears transient notice */
    send_key(&h, SDLK_F9, KMOD_SHIFT);
    if (check(h.ui.page == UI_PAGE_SETUP && h.ui.notice[0] == '\0', "Shift+F9 clears notice")) rc = 1;

    /* Setup controls: soundcard, rate, buffer, palette, font, scale */
    send_key(&h, SDLK_RIGHT, KMOD_NONE); /* soundcard 0 -> 1 */
    if (check(h.ui.cfg.soundcard == 1 && g_mock.set_sc_calls == 1 && g_mock.last_sc == 1, "Setup soundcard")) rc = 1;
    send_key(&h, SDLK_DOWN, KMOD_NONE);
    send_key(&h, SDLK_RIGHT, KMOD_NONE); /* rate 44100 -> 48000 */
    if (check(h.ui.cfg.mix_rate == 48000 && g_mock.reinit_calls == 1, "Setup mix_rate reinit")) rc = 1;
    send_key(&h, SDLK_DOWN, KMOD_NONE);
    send_key(&h, SDLK_LEFT, KMOD_NONE); /* buffer 1024 -> 512 */
    if (check(h.ui.cfg.mix_buffer_frames == 512 && g_mock.reinit_calls == 2, "Setup buffer reinit")) rc = 1;
    send_key(&h, SDLK_DOWN, KMOD_NONE);
    send_key(&h, SDLK_RIGHT, KMOD_NONE); /* palette 0 -> 1 */
    if (check(h.ui.cfg.palette == 1, "Setup palette")) rc = 1;
    send_key(&h, SDLK_DOWN, KMOD_NONE);
    send_key(&h, SDLK_RETURN, KMOD_NONE); /* font_bold toggle */
    if (check(h.ui.cfg.font_bold, "Setup font_bold toggle")) rc = 1;
    send_key(&h, SDLK_DOWN, KMOD_NONE);
    send_key(&h, SDLK_RIGHT, KMOD_NONE); /* scale 1 -> 2 */
    if (check(h.ui.cfg.window_scale == 2 && h.ui.window_scale_dirty, "Setup window_scale dirty")) rc = 1;

    /* Audio device 1 / 0 */
    send_key(&h, SDLK_1, KMOD_NONE);
    if (check(strcmp(h.ui.cfg.audio_device, "Mock Speakers") == 0 && g_mock.reopen_calls == 1,
              "Setup device 1")) rc = 1;
    send_key(&h, SDLK_s, KMOD_NONE); /* save config */
    st3_config_t reloaded;
    if (check(st3_config_load(&reloaded, cfg_path) == 0 && reloaded.soundcard == 1 &&
              reloaded.mix_rate == 48000 && reloaded.window_scale == 2 &&
              strcmp(reloaded.audio_device, "Mock Speakers") == 0, "Setup S saves config")) rc = 1;
    send_key(&h, SDLK_0, KMOD_NONE);
    if (check(h.ui.cfg.audio_device[0] == '\0' && g_mock.set_dev_was_null, "Setup device 0 default")) rc = 1;
    send_key(&h, SDLK_r, KMOD_NONE);
    if (check(h.ui.cfg.soundcard == 0 && h.ui.cfg.mix_rate == 44100 && h.ui.cfg.window_scale == 1,
              "Setup R restores defaults")) rc = 1;

    /* Ctrl+N resets module and UI state */
    h.ui.cur_row = 12;
    send_key(&h, SDLK_n, KMOD_CTRL);
    if (check(h.ui.cur_row == 0 && strcmp(h.path_ptr, "untitled.s3m") == 0, "Ctrl+N new song resets UI")) rc = 1;

    harness_free(&h);
    test_unlink(s3m_path);
    test_unlink(cfg_path);
    test_rmdir(root);
    return rc;
}

static int test_pattern_phase7b(void) {
    harness_t h;
    harness_init(&h);
    st3_doc_init_adlib(&h.doc, 1, "Lead");
    int rc = 0;

    send_key(&h, SDLK_F2, KMOD_NONE);
    h.ui.cur_ins = 1;
    h.ui.cur_row = 0;
    h.ui.cur_ch = 0;
    h.ui.cur_field = 0;

    /* Beat shading Ctrl+3 -> PageDown step 12, Ctrl+0 -> off, Ctrl+B modal */
    send_key(&h, SDLK_3, KMOD_CTRL);
    if (check(h.ui.beat_rows == 3, "Ctrl+3 sets beat_rows=3")) rc = 1;
    send_key(&h, SDLK_PAGEDOWN, KMOD_NONE);
    if (check(h.ui.cur_row == 12, "PageDown steps beat_rows*4 = 12")) rc = 1;
    send_key(&h, SDLK_PAGEUP, KMOD_NONE);
    if (check(h.ui.cur_row == 0, "PageUp steps back to 0")) rc = 1;
    send_key(&h, SDLK_0, KMOD_CTRL);
    if (check(h.ui.beat_rows == 0, "Ctrl+0 turns beat bars off")) rc = 1;
    send_key(&h, SDLK_b, KMOD_CTRL);
    if (check(h.ui.input_active && h.ui.input_kind == 6, "Ctrl+B opens beat modal")) rc = 1;
    ui_end_frame_events(&h.ui);
    send_text(&h, "a"); /* non-digit ignored */
    if (check(h.ui.input_buf[0] == '\0', "Ctrl+B ignores non-digits")) rc = 1;
    send_text(&h, "6");
    send_key(&h, SDLK_RETURN, KMOD_NONE);
    if (check(!h.ui.input_active && h.ui.beat_rows == 6, "Ctrl+B Enter sets beat_rows=6")) rc = 1;
    send_key(&h, SDLK_b, KMOD_CTRL);
    send_key(&h, SDLK_ESCAPE, KMOD_NONE);
    if (check(!h.ui.input_active && h.ui.beat_rows == 6, "Ctrl+B Esc preserves beat_rows=6")) rc = 1;

    /* Edit mask toggle via ',' and last_vol/last_cmd/last_info auto-fill */
    h.ui.cur_field = 1;
    send_key(&h, SDLK_COMMA, KMOD_NONE);
    if (check((h.ui.edit_mask & UI_EDIT_MASK_INS) == 0, "',' toggles INS mask off")) rc = 1;
    h.ui.cur_field = 0;
    send_key(&h, SDLK_z, KMOD_NONE);
    if (check(st3_doc_cell(&h.doc, 0, 0, 0)->note == 0x40 &&
              st3_doc_cell(&h.doc, 0, 0, 0)->ins == 0, "note with INS mask off leaves ins=0")) rc = 1;

    /* Seed last_vol (0x24) and last_cmd/info (G08) via normal edits */
    h.ui.cur_row = 2;
    h.ui.cur_field = 2;
    h.ui.hex_high = true;
    send_key(&h, SDLK_2, KMOD_NONE);
    send_key(&h, SDLK_4, KMOD_NONE);
    send_key(&h, SDLK_COMMA, KMOD_NONE); /* VOL mask on */
    h.ui.cur_field = 3;
    send_key(&h, SDLK_g, KMOD_NONE);
    send_key(&h, SDLK_0, KMOD_NONE);
    send_key(&h, SDLK_8, KMOD_NONE);
    send_key(&h, SDLK_COMMA, KMOD_NONE); /* CMD mask on */
    h.ui.cur_field = 1;
    send_key(&h, SDLK_COMMA, KMOD_NONE); /* INS mask back on */
    if (check(h.ui.edit_mask == (UI_EDIT_MASK_INS | UI_EDIT_MASK_VOL | UI_EDIT_MASK_CMD) &&
              h.ui.last_vol == 0x24 && h.ui.last_cmd == 7 && h.ui.last_info == 0x08,
              "edit mask INS|VOL|CMD and remembered values")) rc = 1;

    h.ui.cur_row = 4;
    h.ui.cur_field = 0;
    send_key(&h, SDLK_x, KMOD_NONE); /* D-4 */
    st3_cell_t *cf = st3_doc_cell(&h.doc, 0, 4, 0);
    if (check(cf->note == 0x42 && cf->ins == 1 && cf->vol == 0x24 &&
              cf->cmd == 7 && cf->info == 0x08,
              "note fills INS|VOL|CMD from edit mask")) rc = 1;

    /* Polychannel Alt+N on ch 0 and ch 2 */
    h.ui.cur_ch = 0;
    send_key(&h, SDLK_n, KMOD_ALT);
    h.ui.cur_ch = 2;
    send_key(&h, SDLK_n, KMOD_ALT);
    if (check(h.ui.poly_mask == ((1u << 0) | (1u << 2)), "Alt+N sets poly_mask ch 0 & 2")) rc = 1;
    h.ui.cur_ch = 0;
    h.ui.cur_row = 6;
    h.ui.cur_field = 0;
    send_key(&h, SDLK_z, KMOD_NONE);
    if (check(st3_doc_cell(&h.doc, 0, 6, 0)->note == 0x40 &&
              g_mock.last_aud_ch == 0 && h.ui.cur_row == 7 && h.ui.cur_ch == 2,
              "polychannel jumps ch 0 -> ch 2 and auditions ch 0")) rc = 1;
    send_key(&h, SDLK_c, KMOD_NONE);
    if (check(st3_doc_cell(&h.doc, 0, 7, 2)->note == 0x44 &&
              g_mock.last_aud_ch == 2 && h.ui.cur_row == 8 && h.ui.cur_ch == 0,
              "polychannel wraps ch 2 -> ch 0")) rc = 1;

    /* Stationary channels Alt+T / Alt+R */
    h.ui.cur_ch = 0;
    send_key(&h, SDLK_t, KMOD_ALT);
    h.ui.cur_ch = 1;
    send_key(&h, SDLK_t, KMOD_ALT);
    h.ui.cur_ch = 2;
    send_key(&h, SDLK_t, KMOD_ALT);
    h.ui.cur_ch = 3;
    send_key(&h, SDLK_t, KMOD_ALT);
    h.ui.cur_ch = 5;
    ui_sync_pattern_scroll(&h.ui);
    if (check(h.ui.stat_count == 4 && h.ui.pat_left_ch == 5, "Alt+T pins 4 channels and scrolls")) rc = 1;
    h.ui.cur_ch = 4;
    send_key(&h, SDLK_t, KMOD_ALT);
    if (check(h.ui.stat_count == 4 && h.ui.notice[0] != '\0', "5th Alt+T sets notice")) rc = 1;
    h.ui.cur_ch = 1;
    send_key(&h, SDLK_t, KMOD_ALT);
    if (check(h.ui.stat_count == 3 && h.ui.stat_ch[1] == 2, "Alt+T toggles existing pin off")) rc = 1;
    send_key(&h, SDLK_r, KMOD_ALT);
    if (check(h.ui.stat_count == 0, "Alt+R resets stationary channels")) rc = 1;

    harness_free(&h);
    return rc;
}

static int test_phase7d_setup_help_menu_and_confirms(void) {
    char root[260];
    if (check(make_temp_dir("st3-ui-p7d", root) == 0, "p7d make_temp_dir")) return 1;
    char cfg_path[320], existing_s3m[320], existing_wav[320];
#ifdef _WIN32
    snprintf(cfg_path, sizeof(cfg_path), "%s\\cfg.ini", root);
    snprintf(existing_s3m, sizeof(existing_s3m), "%s\\other.s3m", root);
    snprintf(existing_wav, sizeof(existing_wav), "%s\\out.wav", root);
#else
    snprintf(cfg_path, sizeof(cfg_path), "%s/cfg.ini", root);
    snprintf(existing_s3m, sizeof(existing_s3m), "%s/other.s3m", root);
    snprintf(existing_wav, sizeof(existing_wav), "%s/out.wav", root);
#endif
    FILE *ef = fopen(existing_s3m, "wb");
    if (ef) { fputs("x", ef); fclose(ef); }
    ef = fopen(existing_wav, "wb");
    if (ef) { fputs("x", ef); fclose(ef); }

    harness_t h;
    harness_init(&h);
    snprintf(h.ui.cfg_path, sizeof(h.ui.cfg_path), "%s", cfg_path);
    int rc = 0;

    /* Shift+F9: Tab through SETTINGS -> COLORS -> DIRS -> CHORDS */
    send_key(&h, SDLK_F9, KMOD_SHIFT);
    send_key(&h, SDLK_TAB, KMOD_NONE);
    if (check(h.ui.setup_zone == SETUP_ZONE_COLORS, "Setup Tab -> COLORS")) rc = 1;
    h.ui.setup_color_row = 2; /* panel tan (41,36,21) */
    h.ui.setup_color_chan = 0;
    h.ui.hex_high = true;
    send_key(&h, SDLK_5, KMOD_NONE);
    send_key(&h, SDLK_0, KMOD_NONE);
    if (check(h.ui.cfg.custom_rgb[2][0] == 50, "Setup RGB decimal entry -> 50")) rc = 1;
    send_key(&h, SDLK_PLUS, KMOD_NONE);
    if (check(h.ui.cfg.custom_rgb[2][0] == 51 && h.ui.cfg.custom_rgb[2][1] == 37 &&
              h.ui.cfg.custom_rgb[2][2] == 22, "Setup + brightens RGB triplet")) rc = 1;
    send_key(&h, SDLK_d, KMOD_NONE);
    if (check(h.ui.cfg.custom_rgb[2][0] == 41 && h.ui.cfg.custom_rgb[2][1] == 36 &&
              h.ui.cfg.custom_rgb[2][2] == 21, "Setup D restores default colors")) rc = 1;
    send_key(&h, SDLK_PLUS, KMOD_NONE); /* modify again to verify INI save */

    send_key(&h, SDLK_TAB, KMOD_NONE);
    if (check(h.ui.setup_zone == SETUP_ZONE_DIRS && h.ui.text_input_on && g_mock.start_text_calls == 1,
              "Setup Tab -> DIRS starts inline text input")) rc = 1;
    int step_before = h.ui.edit_step;
    send_key(&h, SDLK_s, KMOD_NONE);
    send_text(&h, "srd+- ");
    send_key(&h, SDLK_r, KMOD_NONE);
    send_key(&h, SDLK_d, KMOD_NONE);
    send_key(&h, SDLK_PLUS, KMOD_NONE);
    send_key(&h, SDLK_MINUS, KMOD_NONE);
    if (check(!h.ui.input_active && strcmp(h.ui.cfg.ins_dir, "srd+- ") == 0 &&
              h.ui.edit_step == step_before && h.ui.cfg.custom_rgb[2][0] == 42,
              "Setup ins_dir inline ignores s/r/d/+/- shortcuts")) rc = 1;
    FILE *probe_cfg = fopen(cfg_path, "rb");
    if (check(probe_cfg == NULL, "Setup ins_dir 's' did not save config")) rc = 1;
    if (probe_cfg) fclose(probe_cfg);
    send_key(&h, SDLK_BACKSPACE, KMOD_NONE);
    if (check(strcmp(h.ui.cfg.ins_dir, "srd+-") == 0, "Setup ins_dir Backspace pops last char")) rc = 1;
    send_key(&h, SDLK_DELETE, KMOD_NONE);
    if (check(h.ui.cfg.ins_dir[0] == '\0', "Setup ins_dir Del clears field")) rc = 1;
    send_text(&h, root);
    send_key(&h, SDLK_DOWN, KMOD_NONE);
    send_key(&h, SDLK_DELETE, KMOD_NONE);
    send_text(&h, root);
    if (check(strcmp(h.ui.cfg.ins_dir, root) == 0 && strcmp(h.ui.cfg.song_dir, root) == 0,
              "Setup dirs inline updated")) rc = 1;

    send_key(&h, SDLK_TAB, KMOD_NONE);
    if (check(h.ui.setup_zone == SETUP_ZONE_CHORDS && h.ui.text_input_on, "Setup Tab -> CHORDS col 0 inline")) rc = 1;
    h.ui.setup_chord_row = 5;
    h.ui.setup_chord_col = 0;
    send_key(&h, SDLK_DELETE, KMOD_NONE);
    send_text(&h, "Sus4+");
    send_key(&h, SDLK_s, KMOD_NONE);
    send_key(&h, SDLK_r, KMOD_NONE);
    send_key(&h, SDLK_d, KMOD_NONE);
    send_key(&h, SDLK_PLUS, KMOD_NONE);
    send_key(&h, SDLK_MINUS, KMOD_NONE);
    send_key(&h, SDLK_BACKSPACE, KMOD_NONE);
    if (check(!h.ui.input_active && strcmp(h.ui.cfg.chords[5].name, "Sus4") == 0 &&
              h.ui.edit_step == step_before,
              "Setup chord name inline editing + shortcut guard")) rc = 1;
    send_key(&h, SDLK_RIGHT, KMOD_NONE); /* note 0 */
    if (check(!h.ui.text_input_on && g_mock.stop_text_calls == 1, "Setup chord note col stops text input")) rc = 1;
    send_key(&h, SDLK_RETURN, KMOD_NONE);
    if (check(h.ui.input_active && h.ui.input_kind == 18, "Setup chord note prompt")) rc = 1;
    ui_end_frame_events(&h.ui);
    send_key(&h, SDLK_BACKSPACE, KMOD_NONE);
    send_text(&h, "F");
    send_key(&h, SDLK_RETURN, KMOD_NONE);
    if (check(strcmp(h.ui.cfg.chords[5].name, "Sus4") == 0 && h.ui.cfg.chords[5].notes[0] == 5,
              "Setup chord edited")) rc = 1;

    send_key(&h, SDLK_s, KMOD_NONE);
    st3_config_t saved;
    if (check(st3_config_load(&saved, cfg_path) == 0 && saved.custom_rgb[2][0] == 42 &&
              strcmp(saved.ins_dir, root) == 0 && strcmp(saved.song_dir, root) == 0 &&
              strcmp(saved.chords[5].name, "Sus4") == 0 && saved.chords[5].notes[0] == 5,
              "Setup S persists RGB/dirs/chords")) rc = 1;

    /* Context-sensitive F10 Quickhelp */
    send_key(&h, SDLK_F1, KMOD_NONE);
    send_key(&h, SDLK_F10, KMOD_NONE);
    if (check(h.ui.page == UI_PAGE_HELP && h.ui.help_page == UI_HELP_F1 &&
              h.ui.help_prev_page == UI_PAGE_ORDERS, "F1 -> F10 opens F1 help")) rc = 1;
    send_key(&h, SDLK_ESCAPE, KMOD_NONE);
    if (check(h.ui.page == UI_PAGE_ORDERS && !h.ui.menu_open, "Esc returns from F10 without menu")) rc = 1;

    send_key(&h, SDLK_F2, KMOD_NONE);
    send_key(&h, SDLK_F10, KMOD_NONE);
    if (check(h.ui.help_page == UI_HELP_F2_EFFECTS, "F2 -> F10 1/3")) rc = 1;
    send_key(&h, SDLK_F10, KMOD_NONE);
    if (check(h.ui.help_page == UI_HELP_F2_KEYS1, "F2 -> F10 2/3")) rc = 1;
    send_key(&h, SDLK_F10, KMOD_NONE);
    if (check(h.ui.help_page == UI_HELP_F2_KEYS2, "F2 -> F10 3/3")) rc = 1;
    send_key(&h, SDLK_F10, KMOD_NONE);
    if (check(h.ui.page == UI_PAGE_PATTERN, "F2 -> F10 4th press closes")) rc = 1;

    send_key(&h, SDLK_F3, KMOD_NONE);
    send_key(&h, SDLK_F10, KMOD_NONE);
    if (check(h.ui.help_page == UI_HELP_F3_F4, "F3 -> F10 opens F3/F4 help")) rc = 1;
    send_key(&h, SDLK_PAGEDOWN, KMOD_NONE);
    if (check(h.ui.help_page == UI_HELP_GLOBAL, "F10 PgDn wraps to Global")) rc = 1;
    send_key(&h, SDLK_LEFT, KMOD_NONE);
    if (check(h.ui.help_page == UI_HELP_F3_F4, "F10 Left wraps back to F3/F4")) rc = 1;
    send_key(&h, SDLK_ESCAPE, KMOD_NONE);
    if (check(h.ui.page == UI_PAGE_INSTRUMENTS, "Esc returns to F3")) rc = 1;

    /* Shift+F8 reloads sounds */
    int loads_sf8 = g_mock.load_mem_calls;
    send_key(&h, SDLK_F8, KMOD_SHIFT);
    if (check(g_mock.load_mem_calls == loads_sf8 + 1 &&
              strcmp(h.ui.notice, "Reloaded sounds") == 0, "Shift+F8 reloads sounds")) rc = 1;

    /* Ctrl+P stops playback and opens approx length modal */
    g_mock.state.playing = true;
    int stops_before = g_mock.stop_calls;
    send_key(&h, SDLK_p, KMOD_CTRL);
    if (check(!g_mock.state.playing && g_mock.stop_calls == stops_before + 1 &&
              h.ui.length_modal_open, "Ctrl+P stops playback and opens length modal")) rc = 1;
    send_key(&h, SDLK_RETURN, KMOD_NONE);
    if (check(!h.ui.length_modal_open, "Enter closes length modal")) rc = 1;

    /* 10-item Esc menu + submenus (File, Play, Misc) */
    send_key(&h, SDLK_ESCAPE, KMOD_NONE);
    send_key(&h, SDLK_DOWN, KMOD_NONE); /* Play... */
    send_key(&h, SDLK_RETURN, KMOD_NONE);
    if (check(h.ui.menu_open && h.ui.menu_sub == UI_MENU_SUB_PLAY, "Menu Play submenu")) rc = 1;
    send_key(&h, SDLK_DOWN, KMOD_NONE); /* Play Song */
    send_key(&h, SDLK_RETURN, KMOD_NONE);
    if (check(!h.ui.menu_open && g_mock.state.playing, "Menu Play Song starts playback")) rc = 1;

    send_key(&h, SDLK_ESCAPE, KMOD_NONE);
    send_key(&h, SDLK_DOWN, KMOD_NONE);
    send_key(&h, SDLK_DOWN, KMOD_NONE); /* Misc... */
    send_key(&h, SDLK_RIGHT, KMOD_NONE);
    if (check(h.ui.menu_sub == UI_MENU_SUB_MISC, "Menu Right opens Misc submenu")) rc = 1;
    send_key(&h, SDLK_LEFT, KMOD_NONE);
    if (check(h.ui.menu_sub == UI_MENU_SUB_NONE, "Menu Left closes submenu")) rc = 1;
    send_key(&h, SDLK_RETURN, KMOD_NONE); /* reopen Misc */
    send_key(&h, SDLK_DOWN, KMOD_NONE); /* Approximate Length */
    send_key(&h, SDLK_RETURN, KMOD_NONE);
    if (check(!g_mock.state.playing && h.ui.length_modal_open, "Misc -> Approx Length stops + opens modal")) rc = 1;
    send_key(&h, SDLK_ESCAPE, KMOD_NONE);

    /* Dirty confirmations: Ctrl+Q, Ctrl+N, Ctrl+R */
    h.doc.dirty = true;
    send_key(&h, SDLK_q, KMOD_CTRL);
    if (check(h.running && h.ui.confirm_kind == UI_CONFIRM_QUIT_DIRTY && h.ui.confirm_sel == 1,
              "Dirty Ctrl+Q opens confirm defaulting to No")) rc = 1;
    send_key(&h, SDLK_RETURN, KMOD_NONE);
    if (check(h.running && h.ui.confirm_kind == UI_CONFIRM_NONE, "Dirty Ctrl+Q Enter on No cancels")) rc = 1;

    send_key(&h, SDLK_n, KMOD_CTRL);
    if (check(h.ui.confirm_kind == UI_CONFIRM_NEW_DIRTY && h.doc.dirty, "Dirty Ctrl+N opens confirm")) rc = 1;
    send_key(&h, SDLK_y, KMOD_NONE);
    if (check(!h.doc.dirty && h.ui.confirm_kind == UI_CONFIRM_NONE, "Dirty Ctrl+N Y clears song")) rc = 1;

    h.doc.dirty = true;
    send_key(&h, SDLK_r, KMOD_CTRL);
    if (check(h.ui.confirm_kind == UI_CONFIRM_LOAD_DIRTY, "Dirty Ctrl+R opens confirm")) rc = 1;
    send_key(&h, SDLK_n, KMOD_NONE);
    if (check(!h.ui.file_dialog.open && h.ui.confirm_kind == UI_CONFIRM_NONE, "Dirty Ctrl+R N cancels")) rc = 1;
    send_key(&h, SDLK_r, KMOD_CTRL);
    send_key(&h, SDLK_y, KMOD_NONE);
    if (check(h.ui.file_dialog.open && h.ui.file_dialog.mode == UI_BROWSE_LOAD_S3M,
              "Dirty Ctrl+R Y opens load dialog")) rc = 1;
    send_key(&h, SDLK_ESCAPE, KMOD_NONE);

    /* Overwrite confirmations: Save As existing different file & Export WAV existing file */
    send_key(&h, SDLK_w, KMOD_CTRL);
    send_key(&h, SDLK_t, KMOD_NONE);
    ui_end_frame_events(&h.ui);
    for (int i = 0; i < 64; i++) send_key(&h, SDLK_BACKSPACE, KMOD_NONE);
    send_text(&h, existing_s3m);
    send_key(&h, SDLK_RETURN, KMOD_NONE);
    if (check(h.ui.confirm_kind == UI_CONFIRM_OVERWRITE_S3M, "Save As existing triggers overwrite confirm")) rc = 1;
    send_key(&h, SDLK_ESCAPE, KMOD_NONE);

    send_key(&h, SDLK_e, KMOD_CTRL);
    send_key(&h, SDLK_t, KMOD_NONE);
    ui_end_frame_events(&h.ui);
    for (int i = 0; i < 200; i++) send_key(&h, SDLK_BACKSPACE, KMOD_NONE);
    send_text(&h, existing_wav);
    send_key(&h, SDLK_RETURN, KMOD_NONE);
    if (check(h.ui.confirm_kind == UI_CONFIRM_OVERWRITE_WAV && g_mock.render_wav_calls == 0,
              "Export WAV existing triggers overwrite confirm")) rc = 1;
    send_key(&h, SDLK_y, KMOD_NONE);
    if (check(g_mock.render_wav_calls == 1, "Overwrite WAV Y exports")) rc = 1;

    /* F3 Alt+L cuts sample to loop end */
    uint8_t pcm[16];
    memset(pcm, 0x80, sizeof(pcm));
    st3_doc_load_pcm_mem(&h.doc, 1, pcm, sizeof(pcm), 8363u, "CutMe");
    st3_doc_set_instrument_params(&h.doc, 1, 64u, 8363u, 2u, 8u, 1u);
    send_key(&h, SDLK_F3, KMOD_NONE);
    h.ui.ins_row = 0;
    send_key(&h, SDLK_l, KMOD_ALT);
    st3_ins_info_t info;
    st3_doc_get_instrument(&h.doc, 1, &info);
    if (check(info.length == 8u, "F3 Alt+L cuts sample to loop end")) rc = 1;

    harness_free(&h);
    test_unlink(existing_s3m);
    test_unlink(existing_wav);
    test_unlink(cfg_path);
    test_rmdir(root);
    return rc;
}

static int test_phase8_pattern_bindings(void) {
    harness_t h;
    harness_init(&h);
    st3_doc_init_adlib(&h.doc, 1, "Lead");
    st3_doc_init_adlib(&h.doc, 2, "Bass");
    int rc = 0;

    /* Global Alt+F1..F8 from F1 screen */
    send_key(&h, SDLK_F1, KMOD_NONE);
    send_key(&h, SDLK_F2, KMOD_ALT);
    if (check(g_mock.mute_calls == 1 && g_mock.last_mute_ch == 1 && h.ui.page == UI_PAGE_ORDERS,
              "Global Alt+F2 toggles ch 2 mute from F1")) rc = 1;

    send_key(&h, SDLK_F2, KMOD_NONE);
    h.ui.cur_pat = 0; h.ui.cur_row = 0; h.ui.cur_ch = 0; h.ui.cur_field = 0;

    /* Edit mask '.' clears note + masked ins/vol */
    st3_cell_t *c0 = st3_doc_cell(&h.doc, 0, 0, 0);
    c0->note = 0x40; c0->ins = 1; c0->vol = 20; c0->cmd = 1; c0->info = 6;
    h.ui.edit_mask = UI_EDIT_MASK_INS | UI_EDIT_MASK_VOL;
    send_key(&h, SDLK_PERIOD, KMOD_NONE);
    if (check(c0->note == ST3DOC_NOTE_NONE && c0->ins == 0 && c0->vol == ST3DOC_VOL_NONE &&
              c0->cmd == 1 && c0->info == 6 && h.ui.cur_row == 1,
              "'.' clears masked fields and keeps unmasked cmd")) rc = 1;

    /* Octave * / /, instrument < / >, speed { / } */
    h.ui.base_oct = 4;
    send_key(&h, SDLK_KP_MULTIPLY, KMOD_NONE);
    if (check(h.ui.base_oct == 5, "* raises base_oct")) rc = 1;
    send_key(&h, SDLK_SLASH, KMOD_NONE);
    if (check(h.ui.base_oct == 4, "/ lowers base_oct")) rc = 1;
    h.ui.cur_ins = 1;
    send_key(&h, SDLK_PERIOD, KMOD_SHIFT); /* > */
    if (check(h.ui.cur_ins == 2, "> increments cur_ins")) rc = 1;
    send_key(&h, SDLK_COMMA, KMOD_SHIFT); /* < */
    if (check(h.ui.cur_ins == 1, "< decrements cur_ins")) rc = 1;
    send_key(&h, SDLK_RIGHTBRACKET, KMOD_SHIFT); /* } */
    if (check(h.doc.init_speed == 7, "} increments speed")) rc = 1;
    send_key(&h, SDLK_LEFTBRACKET, KMOD_SHIFT); /* { */
    if (check(h.doc.init_speed == 6, "{ decrements speed")) rc = 1;

    /* KP_PLUS/MINUS (+/-4 with Shift) pattern switch */
    for (int i = 0; i < 5; i++) st3_doc_add_pattern(&h.doc); /* 6 patterns */
    h.ui.cur_pat = 0;
    send_key(&h, SDLK_KP_PLUS, KMOD_NONE);
    if (check(h.ui.cur_pat == 1, "KP_PLUS +1 pattern")) rc = 1;
    send_key(&h, SDLK_KP_PLUS, KMOD_SHIFT);
    if (check(h.ui.cur_pat == 5, "Shift+KP_PLUS +4 pattern")) rc = 1;
    send_key(&h, SDLK_KP_MINUS, KMOD_SHIFT);
    if (check(h.ui.cur_pat == 1, "Shift+KP_MINUS -4 pattern")) rc = 1;
    send_key(&h, SDLK_KP_MINUS, KMOD_NONE);
    if (check(h.ui.cur_pat == 0, "KP_MINUS -1 pattern")) rc = 1;

    /* Alt+0..8 skip affects Up/Down; Ctrl+Home/End move 1 row ignoring skip */
    send_key(&h, SDLK_3, KMOD_ALT);
    if (check(h.ui.edit_step == 3, "Alt+3 sets skip=3")) rc = 1;
    h.ui.cur_row = 0;
    send_key(&h, SDLK_DOWN, KMOD_NONE);
    if (check(h.ui.cur_row == 3, "Down moves by skip=3")) rc = 1;
    send_key(&h, SDLK_END, KMOD_CTRL);
    if (check(h.ui.cur_row == 4, "Ctrl+End moves 1 row down")) rc = 1;
    send_key(&h, SDLK_HOME, KMOD_CTRL);
    if (check(h.ui.cur_row == 3, "Ctrl+Home moves 1 row up")) rc = 1;
    send_key(&h, SDLK_UP, KMOD_NONE);
    if (check(h.ui.cur_row == 0, "Up moves by skip=3")) rc = 1;
    send_key(&h, SDLK_1, KMOD_ALT);

    /* 3-stage Home and End */
    h.ui.cur_ch = 2; h.ui.cur_row = 5; h.ui.cur_field = 2;
    send_key(&h, SDLK_HOME, KMOD_NONE);
    if (check(h.ui.cur_field == 0 && h.ui.cur_row == 5 && h.ui.cur_ch == 2, "Home stage 1 -> field 0")) rc = 1;
    send_key(&h, SDLK_HOME, KMOD_NONE);
    if (check(h.ui.cur_field == 0 && h.ui.cur_row == 0 && h.ui.cur_ch == 2, "Home stage 2 -> row 0")) rc = 1;
    send_key(&h, SDLK_HOME, KMOD_NONE);
    if (check(h.ui.cur_field == 0 && h.ui.cur_row == 0 && h.ui.cur_ch == 0, "Home stage 3 -> ch 0")) rc = 1;

    send_key(&h, SDLK_END, KMOD_NONE);
    if (check(h.ui.cur_field == 4 && h.ui.cur_row == 0 && h.ui.cur_ch == 0, "End stage 1 -> field 4")) rc = 1;
    send_key(&h, SDLK_END, KMOD_NONE);
    if (check(h.ui.cur_field == 4 && h.ui.cur_row == 63 && h.ui.cur_ch == 0, "End stage 2 -> row 63")) rc = 1;
    send_key(&h, SDLK_END, KMOD_NONE);
    if (check(h.ui.cur_field == 4 && h.ui.cur_row == 63 && h.ui.cur_ch == 15, "End stage 3 -> last defined ch 15")) rc = 1;

    /* Backspace reverses in polychannel mode */
    h.ui.poly_mask = (1u << 0) | (1u << 2);
    h.ui.cur_ch = 2; h.ui.cur_row = 5; h.ui.edit_step = 1;
    send_key(&h, SDLK_BACKSPACE, KMOD_NONE);
    if (check(h.ui.cur_ch == 0 && h.ui.cur_row == 4, "Backspace steps back in polychannel")) rc = 1;
    h.ui.poly_mask = 0;

    /* Enter pick-up, 4 note audition, 8 row audition */
    h.ui.cur_ch = 0; h.ui.cur_row = 10; h.ui.cur_field = 0;
    st3_cell_t *cp = st3_doc_cell(&h.doc, 0, 10, 0);
    cp->note = 0x52; cp->ins = 2; cp->vol = 33; cp->cmd = 7; cp->info = 0x11;
    st3_doc_cell(&h.doc, 0, 10, 1)->note = 0x55;
    st3_doc_cell(&h.doc, 0, 10, 1)->ins = 1;
    send_key(&h, SDLK_RETURN, KMOD_NONE);
    if (check(h.ui.last_note == 0x52 && h.ui.cur_ins == 2 && h.ui.last_vol == 33 &&
              h.ui.last_cmd == 7 && h.ui.last_info == 0x11, "Enter picks up defaults")) rc = 1;
    int aud0 = g_mock.audition_calls;
    send_key(&h, SDLK_4, KMOD_NONE);
    if (check(g_mock.audition_calls == aud0 + 1 && h.ui.cur_row == 11, "4 auditions note and steps")) rc = 1;
    h.ui.cur_row = 10;
    aud0 = g_mock.audition_calls;
    send_key(&h, SDLK_8, KMOD_NONE);
    if (check(g_mock.audition_calls == aud0 + 2 && h.ui.cur_row == 11, "8 auditions row and steps")) rc = 1;

    /* Default note playing Shift+Q..L */
    h.ui.cur_row = 12; h.ui.cur_ch = 0; h.ui.cur_field = 0;
    h.ui.last_note = 0x45;
    h.ui.edit_mask = UI_EDIT_MASK_INS;
    send_key(&h, SDLK_w, KMOD_SHIFT); /* ins 2 */
    if (check(st3_doc_cell(&h.doc, 0, 12, 0)->note == 0x45 &&
              st3_doc_cell(&h.doc, 0, 12, 0)->ins == 2 && h.ui.cur_row == 13,
              "Shift+W enters last_note with ins 2")) rc = 1;

    /* Chord mode Shift+Z (Major: C, E, G) + Ins/Del + ':' disable */
    h.ui.cur_row = 20; h.ui.cur_ch = 0; h.ui.cur_field = 0;
    send_key(&h, SDLK_z, KMOD_SHIFT);
    if (check(h.ui.chord_idx == 0, "Shift+Z selects Major chord")) rc = 1;
    send_key(&h, SDLK_z, KMOD_NONE); /* C-4 -> C-4, E-4, G-4 on ch 0,1,2 */
    if (check(st3_doc_cell(&h.doc, 0, 20, 0)->note == 0x40 &&
              st3_doc_cell(&h.doc, 0, 20, 1)->note == 0x44 &&
              st3_doc_cell(&h.doc, 0, 20, 2)->note == 0x47,
              "Chord mode enters C-4/E-4/G-4 across 3 channels")) rc = 1;
    h.ui.cur_row = 20;
    send_key(&h, SDLK_INSERT, KMOD_NONE);
    if (check(st3_doc_cell(&h.doc, 0, 20, 0)->note == ST3DOC_NOTE_NONE &&
              st3_doc_cell(&h.doc, 0, 21, 0)->note == 0x40 &&
              st3_doc_cell(&h.doc, 0, 21, 2)->note == 0x47,
              "Ins in chord mode shifts all chord channels")) rc = 1;
    send_key(&h, SDLK_DELETE, KMOD_NONE);
    if (check(st3_doc_cell(&h.doc, 0, 20, 0)->note == 0x40 &&
              st3_doc_cell(&h.doc, 0, 20, 2)->note == 0x47,
              "Del in chord mode pulls all chord channels")) rc = 1;
    send_key(&h, SDLK_SEMICOLON, KMOD_SHIFT); /* ':' */
    if (check(h.ui.chord_idx == -1, "':' disables chord mode")) rc = 1;

    /* Shift+Ins / Shift+Del affect all channels */
    st3_doc_cell(&h.doc, 0, 20, 7)->note = 0x49;
    h.ui.cur_row = 20;
    send_key(&h, SDLK_INSERT, KMOD_SHIFT);
    if (check(st3_doc_cell(&h.doc, 0, 21, 7)->note == 0x49, "Shift+Ins inserts all channels")) rc = 1;
    send_key(&h, SDLK_DELETE, KMOD_SHIFT);
    if (check(st3_doc_cell(&h.doc, 0, 20, 7)->note == 0x49, "Shift+Del deletes all channels")) rc = 1;

    /* Pattern snapshot undo Ctrl+Enter / Ctrl+Backspace */
    h.ui.cur_row = 30; h.ui.cur_ch = 0;
    st3_doc_cell(&h.doc, 0, 30, 0)->note = 0x40;
    send_key(&h, SDLK_RETURN, KMOD_CTRL);
    st3_doc_cell(&h.doc, 0, 30, 0)->note = 0x5B;
    send_key(&h, SDLK_BACKSPACE, KMOD_CTRL);
    if (check(st3_doc_cell(&h.doc, 0, 30, 0)->note == 0x40, "Ctrl+Enter/Ctrl+Bksp snapshot undo")) rc = 1;

    /* Quick area select Alt+D (16/32/64), Alt+L (ch -> pat), 2x Alt+U, 2x Alt+X */
    h.ui.beat_rows = 4; h.ui.cur_row = 0; h.ui.cur_ch = 0;
    send_key(&h, SDLK_d, KMOD_ALT);
    if (check(h.ui.blk_active && h.ui.blk_r0 == 0 && h.ui.blk_r1 == 15, "Alt+D selects 16 rows")) rc = 1;
    send_key(&h, SDLK_d, KMOD_ALT);
    if (check(h.ui.blk_r1 == 31, "2x Alt+D selects 32 rows")) rc = 1;
    send_key(&h, SDLK_d, KMOD_ALT);
    if (check(h.ui.blk_r1 == 63, "3x Alt+D selects 64 rows")) rc = 1;
    send_key(&h, SDLK_u, KMOD_ALT); /* clear before testing Alt+L ch -> pat */
    send_key(&h, SDLK_l, KMOD_ALT);
    if (check(h.ui.blk_r0 == 0 && h.ui.blk_r1 == 63 && h.ui.blk_c0 == 0 && h.ui.blk_c1 == 0,
              "Alt+L selects whole channel")) rc = 1;
    send_key(&h, SDLK_l, KMOD_ALT);
    if (check(h.ui.blk_c0 == 0 && h.ui.blk_c1 == 31, "2x Alt+L selects whole pattern")) rc = 1;
    send_key(&h, SDLK_c, KMOD_ALT);
    send_key(&h, SDLK_u, KMOD_ALT);
    if (check(!h.ui.blk_active && h.ui.clip_valid, "1st Alt+U unmarks area")) rc = 1;
    send_key(&h, SDLK_u, KMOD_ALT);
    if (check(!h.ui.clip_valid, "2nd Alt+U empties clipboard")) rc = 1;

    st3_doc_cell(&h.doc, 0, 30, 0)->cmd = 7; st3_doc_cell(&h.doc, 0, 30, 0)->info = 0x22;
    h.ui.cur_row = 30; h.ui.cur_ch = 0;
    send_key(&h, SDLK_x, KMOD_ALT);
    if (check(st3_doc_cell(&h.doc, 0, 30, 0)->cmd == 7, "1st Alt+X warns without erasing")) rc = 1;
    send_key(&h, SDLK_x, KMOD_ALT);
    if (check(st3_doc_cell(&h.doc, 0, 30, 0)->cmd == 0 &&
              st3_doc_cell(&h.doc, 0, 30, 0)->info == 0, "2nd Alt+X clears cmd/info")) rc = 1;
    /* Area command auto-saved snapshot: Ctrl+Backspace restores cmd */
    send_key(&h, SDLK_BACKSPACE, KMOD_CTRL);
    if (check(st3_doc_cell(&h.doc, 0, 30, 0)->cmd == 7, "area cmd auto-snapshot restores")) rc = 1;

    harness_free(&h);
    return rc;
}

static int test_phase9_infopage_bindings(void) {
    harness_t h;
    harness_init(&h);
    int rc = 0;

    /* Global Ctrl+T cycles Track-5 -> Track-8 -> Track-18 -> Track-5 from F2 */
    h.ui.page = UI_PAGE_PATTERN;
    h.ui.info_bottom_mode = UI_INFO_BOTTOM_NONE;
    send_key(&h, SDLK_t, KMOD_CTRL);
    if (check(h.ui.info_bottom_mode == UI_INFO_BOTTOM_TRACK5, "Ctrl+T from F2 -> Track-5")) rc = 1;
    send_key(&h, SDLK_t, KMOD_CTRL);
    if (check(h.ui.info_bottom_mode == UI_INFO_BOTTOM_TRACK8, "2x Ctrl+T -> Track-8")) rc = 1;
    send_key(&h, SDLK_t, KMOD_CTRL);
    if (check(h.ui.info_bottom_mode == UI_INFO_BOTTOM_TRACK18, "3x Ctrl+T -> Track-18")) rc = 1;
    send_key(&h, SDLK_t, KMOD_CTRL);
    if (check(h.ui.info_bottom_mode == UI_INFO_BOTTOM_TRACK5, "4x Ctrl+T -> Track-5")) rc = 1;

    /* Switch to F5 InfoPage */
    send_key(&h, SDLK_F5, KMOD_NONE);
    if (check(h.ui.page == UI_PAGE_INFO, "F5 enters InfoPage")) rc = 1;

    /* 4/8/6 presets and Up/Down clamping [4,16] */
    send_key(&h, SDLK_4, KMOD_NONE);
    if (check(h.ui.info_eq_channels == 4, "4 sets EQ=4")) rc = 1;
    send_key(&h, SDLK_UP, KMOD_NONE);
    if (check(h.ui.info_eq_channels == 4, "Up clamps EQ at 4")) rc = 1;
    send_key(&h, SDLK_6, KMOD_NONE);
    if (check(h.ui.info_eq_channels == 16, "6 sets EQ=16")) rc = 1;
    send_key(&h, SDLK_DOWN, KMOD_NONE);
    if (check(h.ui.info_eq_channels == 16, "Down clamps EQ at 16")) rc = 1;
    send_key(&h, SDLK_8, KMOD_NONE);
    if (check(h.ui.info_eq_channels == 8, "8 sets EQ=8")) rc = 1;
    send_key(&h, SDLK_DOWN, KMOD_NONE);
    if (check(h.ui.info_eq_channels == 9, "Down increments EQ to 9")) rc = 1;
    send_key(&h, SDLK_UP, KMOD_NONE);
    if (check(h.ui.info_eq_channels == 8, "Up decrements EQ to 8")) rc = 1;

    /* PgUp/PgDn clamping [0, UI_INFO_BOTTOM_COUNT-1] */
    h.ui.info_bottom_mode = 0;
    send_key(&h, SDLK_PAGEUP, KMOD_NONE);
    if (check(h.ui.info_bottom_mode == 0, "PgUp clamps mode at 0")) rc = 1;
    for (int i = 0; i < 12; i++) send_key(&h, SDLK_PAGEDOWN, KMOD_NONE);
    if (check(h.ui.info_bottom_mode == UI_INFO_BOTTOM_COUNT - 1, "PgDn clamps mode at Values")) rc = 1;

    /* Left/Right channel scroll clamping [0, 31] */
    h.ui.info_ch_scroll = 0;
    send_key(&h, SDLK_LEFT, KMOD_NONE);
    if (check(h.ui.info_ch_scroll == 0, "Left clamps ch_scroll at 0")) rc = 1;
    send_key(&h, SDLK_RIGHT, KMOD_NONE);
    if (check(h.ui.info_ch_scroll == 1, "Right increments ch_scroll")) rc = 1;

    /* +/- order seek respects active orders */
    h.doc.ord_num = 3;
    h.doc.orders[0] = 0; h.doc.orders[1] = 0; h.doc.orders[2] = 0;
    g_mock.state.order = 0;
    g_mock.goto_calls = 0;
    send_key(&h, SDLK_PLUS, KMOD_NONE);
    if (check(g_mock.goto_calls == 1 && g_mock.last_goto_order == 1, "+ seeks order +1")) rc = 1;
    send_key(&h, SDLK_MINUS, KMOD_NONE);
    if (check(g_mock.goto_calls == 2 && g_mock.last_goto_order == 0, "- seeks order -1")) rc = 1;
    send_key(&h, SDLK_HOME, KMOD_NONE);
    if (check(g_mock.goto_calls == 3 && g_mock.last_goto_order == 0, "Home restarts order 0")) rc = 1;

    /* Alt+S toggles stereo bit and live-patches header opts */
    uint8_t mv_before = h.doc.master_vol;
    int hdr_calls = g_mock.patch_hdr_calls;
    send_key(&h, SDLK_s, KMOD_ALT);
    if (check(h.doc.master_vol == (uint8_t)(mv_before ^ 0x80u) &&
              g_mock.patch_hdr_calls == hdr_calls + 1, "Alt+S toggles stereo and patches header")) rc = 1;

    harness_free(&h);
    return rc;
}

static int test_inline_text_editing(void) {
    harness_t h;
    harness_init(&h);
    int rc = 0;

    /* F3 Name inline on empty slot 4 auto-allocates slots 1..4 without reloading engine */
    send_key_no_end(&h, SDLK_F3, KMOD_NONE);
    send_text(&h, "X"); /* ignored by input_skip_text */
    ui_end_frame_events(&h.ui);
    if (check(h.ui.text_input_on && g_mock.start_text_calls == 1 && h.doc.ins_num == 0,
              "F3 starts inline text input and skips same-frame char")) rc = 1;

    h.ui.ins_row = 3; /* slot 4 */
    h.ui.cur_ins = 4;
    int loads_before = g_mock.load_mem_calls;
    int aud_before = g_mock.audition_calls;
    int stop_aud_before = g_mock.stop_audition_calls;
    int pause_before = g_mock.pause_calls;

    send_text(&h, "Kick +t.");
    send_key(&h, SDLK_t, KMOD_NONE);
    send_key(&h, SDLK_PERIOD, KMOD_NONE);
    send_key(&h, SDLK_SPACE, KMOD_NONE);
    send_text(&h, "Z");
    send_key(&h, SDLK_BACKSPACE, KMOD_NONE);
    if (check(h.doc.ins_num == 4 && st3_doc_instrument_type(&h.doc, 4) == 0 &&
              strcmp(st3_doc_instrument_name(&h.doc, 4), "Kick +t.") == 0 &&
              g_mock.load_mem_calls == loads_before &&
              g_mock.audition_calls == aud_before &&
              g_mock.stop_audition_calls == stop_aud_before &&
              g_mock.pause_calls == pause_before,
              "F3 Name auto-allocates and edits inline without reload/audition/pause")) rc = 1;

    /* 28-char cap */
    send_text(&h, "123456789012345678901234567890");
    if (check(strlen(st3_doc_instrument_name(&h.doc, 4)) == 28u, "F3 Name capped at 28 chars")) rc = 1;

    /* Right leaves Name -> stops text input; Left returns -> restarts */
    send_key(&h, SDLK_RIGHT, KMOD_NONE);
    if (check(h.ui.f3_col == F3_COL_TYPE && !h.ui.text_input_on && g_mock.stop_text_calls == 1,
              "F3 Right stops text input")) rc = 1;
    send_key(&h, SDLK_LEFT, KMOD_NONE);
    if (check(h.ui.f3_col == F3_COL_NAME && h.ui.text_input_on && g_mock.start_text_calls == 2,
              "F3 Left restarts text input")) rc = 1;

    /* Alt+M shortcut sets input_skip_text so same-frame 'm' does not leak */
    send_key(&h, SDLK_BACKSPACE, KMOD_NONE);
    const char *before_altm = "Kick +t.1234567890123456789";
    if (check(strcmp(st3_doc_instrument_name(&h.doc, 4), before_altm) == 0,
              "F3 Name Backspace popped 28th char")) rc = 1;
    send_key_no_end(&h, SDLK_m, KMOD_ALT);
    send_text(&h, "m");
    ui_end_frame_events(&h.ui);
    if (check(strcmp(st3_doc_instrument_name(&h.doc, 4), before_altm) == 0,
              "F3 Alt+M skips same-frame text input")) rc = 1;

    /* Shift+Enter on empty slot 6 auto-allocates and opens modal fallback */
    h.ui.ins_row = 5;
    h.ui.cur_ins = 6;
    send_key(&h, SDLK_RETURN, KMOD_SHIFT);
    if (check(h.ui.input_active && h.ui.input_kind == UI_INPUT_INS_NAME && h.doc.ins_num == 6,
              "F3 Shift+Enter auto-allocates and opens modal fallback")) rc = 1;
    send_key(&h, SDLK_ESCAPE, KMOD_NONE);
    if (check(!h.ui.input_active && h.ui.text_input_on,
              "Closing modal over inline F3 Name keeps text input on")) rc = 1;

    /* Empty slot subwindow field 0 does not enable inline filename typing */
    send_key(&h, SDLK_TAB, KMOD_NONE);
    if (check(h.ui.f3_zone == F3_ZONE_SUBWIN && !h.ui.text_input_on,
              "F3 empty slot subwin disables text input")) rc = 1;
    send_text(&h, "nope");
    st3_ins_info_t info;
    st3_doc_get_instrument(&h.doc, 6, &info);
    if (check(info.filename[0] == '\0', "F3 empty slot ignores inline filename text")) rc = 1;

    /* AdLib & PCM slot subwindow Filename inline editing + 12-char cap */
    st3_doc_init_adlib(&h.doc, 1, "Mel");
    uint8_t pcm[8] = {128, 128, 128, 128, 128, 128, 128, 128};
    st3_doc_load_pcm_mem(&h.doc, 2, pcm, sizeof(pcm), 8363u, "Pcm");
    h.ui.ins_row = 0;
    h.ui.cur_ins = 1;
    send_key(&h, SDLK_TAB, KMOD_NONE); /* list */
    send_key(&h, SDLK_TAB, KMOD_NONE); /* subwin field 0 on AdLib slot 1 */
    if (check(h.ui.text_input_on, "F3 AdLib subwin field 0 starts text input")) rc = 1;
    int adl_patches = g_mock.patch_adlib_calls;
    loads_before = g_mock.load_mem_calls;
    send_text(&h, "fm t.");
    send_key(&h, SDLK_t, KMOD_NONE);
    send_key(&h, SDLK_PERIOD, KMOD_NONE);
    send_key(&h, SDLK_SPACE, KMOD_NONE);
    send_text(&h, " ");
    send_key(&h, SDLK_BACKSPACE, KMOD_NONE);
    st3_doc_get_instrument(&h.doc, 1, &info);
    if (check(strcmp(info.filename, "fm t.") == 0 &&
              g_mock.patch_adlib_calls > adl_patches &&
              g_mock.load_mem_calls == loads_before &&
              g_mock.audition_calls == aud_before &&
              g_mock.stop_audition_calls == stop_aud_before &&
              g_mock.pause_calls == pause_before,
              "F3 AdLib Filename inline updates live without reload/audition")) rc = 1;
    send_text(&h, "123456789012345");
    st3_doc_get_instrument(&h.doc, 1, &info);
    if (check(strlen(info.filename) == 12u, "F3 Filename capped at 12 chars")) rc = 1;

    send_key(&h, SDLK_TAB, KMOD_NONE); /* list */
    h.ui.ins_row = 1;
    h.ui.cur_ins = 2;
    send_key(&h, SDLK_TAB, KMOD_NONE); /* subwin field 0 on PCM slot 2 (prefilled "Pcm") */
    for (int i = 0; i < 4; i++) send_key(&h, SDLK_BACKSPACE, KMOD_NONE);
    send_text(&h, "kick.smp");
    send_key(&h, SDLK_BACKSPACE, KMOD_NONE);
    st3_doc_get_instrument(&h.doc, 2, &info);
    if (check(strcmp(info.filename, "kick.sm") == 0, "F3 PCM Filename inline + Backspace")) rc = 1;

    /* Enter on F3 Name still opens F4 Library and stops text input */
    send_key(&h, SDLK_TAB, KMOD_NONE); /* back to list Name */
    send_key(&h, SDLK_RETURN, KMOD_NONE);
    if (check(h.ui.page == UI_PAGE_LIBRARY && h.ui.f4_return_to_f3 && !h.ui.text_input_on,
              "F3 Name Enter opens F4 and stops text input")) rc = 1;

    harness_free(&h);
    return rc;
}

int main(void) {
    if (test_global_playback_and_nav() != 0) return 1;
    if (test_pattern_editing_and_guards() != 0) return 1;
    if (test_pattern_phase7b() != 0) return 1;
    if (test_orders_globals_and_prompt() != 0) return 1;
    if (test_instruments_and_library() != 0) return 1;
    if (test_inline_text_editing() != 0) return 1;
    if (test_menu_save_export_and_setup() != 0) return 1;
    if (test_phase7d_setup_help_menu_and_confirms() != 0) return 1;
    if (test_phase8_pattern_bindings() != 0) return 1;
    if (test_phase9_infopage_bindings() != 0) return 1;
    printf("ok\n");
    return 0;
}
