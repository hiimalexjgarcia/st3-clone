#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#ifdef __APPLE__
#define _DARWIN_C_SOURCE 1
#endif
#endif

#include "app/ui_browser.h"
#include "app/ui_config.h"
#include "app/ui_state.h"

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
static int test_mkdir(const char *p) { return _mkdir(p); }
static int test_rmdir(const char *p) { return _rmdir(p); }
static int test_unlink(const char *p) { return _unlink(p); }
static int test_setenv(const char *k, const char *v) { return _putenv_s(k, v); }
static void test_unsetenv(const char *k) { _putenv_s(k, ""); }
#else
#include <sys/stat.h>
#include <unistd.h>
static int make_temp_dir(const char *tag, char out[260]) {
    snprintf(out, 260u, "/tmp/%s-XXXXXX", tag);
    return mkdtemp(out) ? 0 : -1;
}
static int test_mkdir(const char *p) { return mkdir(p, 0700); }
static int test_rmdir(const char *p) { return rmdir(p); }
static int test_unlink(const char *p) { return unlink(p); }
static int test_setenv(const char *k, const char *v) { return setenv(k, v, 1); }
static void test_unsetenv(const char *k) { unsetenv(k); }
#endif

static int check(int cond, const char *msg) {
    if (!cond) {
        fprintf(stderr, "FAIL: %s\n", msg);
        return 1;
    }
    return 0;
}

static int test_cell_text(void) {
    char out[16];
    st3_cell_t c = {
        .note = ST3DOC_NOTE_NONE,
        .ins = 0,
        .vol = ST3DOC_VOL_NONE,
        .cmd = 0,
        .info = 0,
    };

    ui_cell_text(&c, out);
    if (check(strcmp(out, "... .. .. .00") == 0 && strlen(out) == 13, "empty cell text")) return 1;

    c.note = ST3DOC_NOTE_CUT;
    ui_cell_text(&c, out);
    if (check(strcmp(out, "^^. .. .. .00") == 0 && strlen(out) == 13, "note cut text")) return 1;

    c.note = 0x00; /* C-0 */
    c.ins = 1;
    c.vol = 0x00;
    c.cmd = 1;     /* A */
    c.info = 0x06;
    ui_cell_text(&c, out);
    if (check(strcmp(out, "C-0 01 00 A06") == 0 && strlen(out) == 13, "C-0 vol 00 A06 text")) return 1;

    c.note = 0x4B; /* B-4 */
    c.ins = 0;
    c.vol = ST3DOC_VOL_NONE;
    c.cmd = 0;
    c.info = 0;
    ui_cell_text(&c, out);
    if (check(strcmp(out, "B-4 .. .. .00") == 0 && strlen(out) == 13, "B-4 text")) return 1;

    return 0;
}

static int test_note_key(void) {
    if (check(ui_note_key(SDLK_z, 4) == 0x40, "z -> C-4")) return 1;
    if (check(ui_note_key(SDLK_m, 4) == 0x4B, "m -> B-4")) return 1;
    if (check(ui_note_key(SDLK_q, 4) == 0x50, "q -> C-5")) return 1;
    if (check(ui_note_key(SDLK_p, 7) == 0x74, "octave clamp at 7")) return 1;
    if (check(ui_note_key(SDLK_1, 4) == ST3DOC_NOTE_NONE, "1 unmapped")) return 1;
    if (check(ui_note_key(SDLK_a, 4) == ST3DOC_NOTE_NONE, "a unmapped")) return 1;
    return 0;
}

static int test_edit_cell_and_undo(void) {
    st3_doc_t doc;
    if (check(st3_doc_new_empty(&doc) == 0, "new_empty")) return 1;

    ui_t ui;
    ui_init(&ui);
    ui.page = UI_PAGE_PATTERN;
    ui.cur_pat = 0;
    ui.cur_row = 3;
    ui.cur_ch = 2;
    ui.cur_field = 2; /* vol */

    st3_cell_t *c = st3_doc_cell(&doc, 0, 3, 2);
    if (check(c != NULL && c->vol == ST3DOC_VOL_NONE, "initial vol none")) {
        st3_doc_free(&doc);
        return 1;
    }

    /* High nibble 2, low nibble 5 from ST3DOC_VOL_NONE -> 0x20 -> 0x25 */
    ui_edit_cell(&doc, &ui, 0x2, true);
    ui_edit_cell(&doc, &ui, 0x5, false);
    if (check(c->vol == 0x25, "vol edit 2,5 -> 0x25")) { st3_doc_free(&doc); return 1; }
    if (check(ui.undo_len == 2 && ui.undo_pos == 2, "two undo records pushed")) { st3_doc_free(&doc); return 1; }

    /* Clamp volume > 64 (0x40) */
    ui_edit_cell(&doc, &ui, 0x7, true);
    if (check(c->vol == 64, "vol clamped to 64")) { st3_doc_free(&doc); return 1; }

    /* Undo all the way back to ST3DOC_VOL_NONE, then redo */
    ui.cur_pat = 0;
    ui.cur_row = 0;
    ui.cur_ch = 0;
    ui.cur_field = 0;
    if (check(ui_apply_undo(&doc, &ui, false) == U_CELL, "undo clamp returns U_CELL")) {
        st3_doc_free(&doc);
        return 1;
    }
    if (check(c->vol == 0x25 && ui.cur_row == 3 && ui.cur_ch == 2 && ui.cur_field == 2, "undo clamp restores 0x25 and cursor")) {
        st3_doc_free(&doc);
        return 1;
    }
    ui_apply_undo(&doc, &ui, false);
    ui_apply_undo(&doc, &ui, false);
    if (check(c->vol == ST3DOC_VOL_NONE, "undo restores ST3DOC_VOL_NONE")) { st3_doc_free(&doc); return 1; }
    if (check(ui_apply_undo(&doc, &ui, false) == -1, "empty undo returns -1")) { st3_doc_free(&doc); return 1; }

    ui_apply_undo(&doc, &ui, true);
    ui_apply_undo(&doc, &ui, true);
    if (check(c->vol == 0x25, "redo restores 0x25")) { st3_doc_free(&doc); return 1; }

    /* Order undo/redo updates ord_row without clobbering F2 cur_row */
    ui.cur_row = 11;
    ui.ord_row = 0;
    ui.page = UI_PAGE_ORDERS;
    uint8_t before_ord = doc.orders[0];
    undo_t u = {.kind = U_ORDER, .a = 0, .b = 0, .c = 0, .d = 0, .before = before_ord, .after = 0x05};
    ui_undo_push(&ui, u);
    doc.orders[0] = 0x05;
    ui.ord_row = 1;
    if (check(ui_apply_undo(&doc, &ui, false) == U_ORDER, "order undo returns U_ORDER")) {
        st3_doc_free(&doc);
        return 1;
    }
    if (check(doc.orders[0] == before_ord && ui.ord_row == 0 && ui.cur_row == 11, "order undo preserves cur_row")) {
        st3_doc_free(&doc);
        return 1;
    }
    if (check(ui_apply_undo(&doc, &ui, true) == U_ORDER, "order redo returns U_ORDER")) {
        st3_doc_free(&doc);
        return 1;
    }
    if (check(doc.orders[0] == 0x05 && ui.ord_row == 0 && ui.cur_row == 11, "order redo preserves cur_row")) {
        st3_doc_free(&doc);
        return 1;
    }
    if (check(ui_apply_undo(&doc, &ui, true) == -1, "empty redo returns -1")) {
        st3_doc_free(&doc);
        return 1;
    }

    st3_doc_free(&doc);
    return 0;
}

static int touch_file(const char *path) {
    FILE *f = fopen(path, "wb");
    if (!f) return -1;
    fputs("x", f);
    return fclose(f);
}

static int test_block_ops(void) {
    st3_doc_t doc;
    if (check(st3_doc_new_empty(&doc) == 0, "blk new_empty")) return 1;
    ui_t ui;
    ui_init(&ui);
    ui.page = UI_PAGE_PATTERN;

    st3_cell_t *c1 = st3_doc_cell(&doc, 0, 1, 0);
    st3_cell_t *c2 = st3_doc_cell(&doc, 0, 2, 0);
    st3_cell_t *c3 = st3_doc_cell(&doc, 0, 3, 0);
    st3_cell_t *cv = st3_doc_cell(&doc, 0, 2, 1);
    c1->note = 0x40; c1->ins = 1; /* C-4 */
    c2->note = 0x7B;              /* B-7 */
    c3->note = ST3DOC_NOTE_CUT;   /* ^^^ */
    cv->vol = 0x20;

    /* Reversed mark order: begin at (3,1), end at (1,0) */
    ui.cur_row = 3; ui.cur_ch = 1;
    ui_block_begin(&ui);
    ui.cur_row = 1; ui.cur_ch = 0;
    ui_block_end(&ui);
    if (check(ui_block_contains(&ui, 0, 1, 0) && ui_block_contains(&ui, 0, 3, 1) &&
              !ui_block_contains(&ui, 0, 0, 0) && !ui_block_contains(&ui, 0, 2, 2), "block bounds")) {
        st3_doc_free(&doc);
        return 1;
    }

    if (check(ui_block_copy(&doc, &ui) == 6, "block copy 6 cells")) { st3_doc_free(&doc); return 1; }

    /* Overwrite paste at (10, 0) */
    ui.cur_row = 10; ui.cur_ch = 0;
    if (check(ui_block_paste(&doc, &ui, false) > 0, "overwrite paste")) { st3_doc_free(&doc); return 1; }
    if (check(st3_doc_cell(&doc, 0, 10, 0)->note == 0x40 &&
              st3_doc_cell(&doc, 0, 10, 0)->ins == 1 &&
              st3_doc_cell(&doc, 0, 11, 0)->note == 0x7B &&
              st3_doc_cell(&doc, 0, 12, 0)->note == ST3DOC_NOTE_CUT &&
              st3_doc_cell(&doc, 0, 11, 1)->vol == 0x20, "overwrite paste contents")) {
        st3_doc_free(&doc);
        return 1;
    }

    /* Mix paste keeps existing note, fills missing ins */
    st3_doc_cell(&doc, 0, 10, 0)->note = 0x42;
    st3_doc_cell(&doc, 0, 10, 0)->ins = 0;
    ui.cur_row = 10; ui.cur_ch = 0;
    if (check(ui_block_paste(&doc, &ui, true) == 1, "mix paste fills ins only")) { st3_doc_free(&doc); return 1; }
    if (check(st3_doc_cell(&doc, 0, 10, 0)->note == 0x42 &&
              st3_doc_cell(&doc, 0, 10, 0)->ins == 1, "mix paste preserved note")) {
        st3_doc_free(&doc);
        return 1;
    }

    /* Transpose +1/-1 on block (1..3, 0..1) */
    st3_doc_cell(&doc, 0, 1, 1)->note = 0x00; /* C-0 */
    if (check(ui_block_transpose(&doc, &ui, 1) == 2, "transpose +1 changed C-4 and C-0")) { st3_doc_free(&doc); return 1; }
    if (check(c1->note == 0x41 && c2->note == 0x7B && c3->note == ST3DOC_NOTE_CUT &&
              st3_doc_cell(&doc, 0, 1, 1)->note == 0x01, "transpose +1 values/clamps/cut")) {
        st3_doc_free(&doc);
        return 1;
    }
    if (check(ui_block_transpose(&doc, &ui, -2) == 3, "transpose -2")) { st3_doc_free(&doc); return 1; }
    if (check(c1->note == 0x3B && c2->note == 0x79 && st3_doc_cell(&doc, 0, 1, 1)->note == 0x00, "transpose -2 clamp C-0")) {
        st3_doc_free(&doc);
        return 1;
    }

    /* Undo transpose (3 changed cells: c1, c2, (1,1)) */
    ui_apply_undo(&doc, &ui, false);
    ui_apply_undo(&doc, &ui, false);
    ui_apply_undo(&doc, &ui, false);
    if (check(c1->note == 0x41 && c2->note == 0x7B && st3_doc_cell(&doc, 0, 1, 1)->note == 0x01, "undo transpose")) {
        st3_doc_free(&doc);
        return 1;
    }

    /* Clear + undo */
    if (check(ui_block_clear(&doc, &ui) > 0, "block clear")) { st3_doc_free(&doc); return 1; }
    if (check(c1->note == ST3DOC_NOTE_NONE && c1->ins == 0 && cv->vol == ST3DOC_VOL_NONE, "cleared sentinels")) {
        st3_doc_free(&doc);
        return 1;
    }
    while (ui.undo_pos > 0 && c1->note == ST3DOC_NOTE_NONE) ui_apply_undo(&doc, &ui, false);
    if (check(c1->note == 0x41, "undo clear restores note")) { st3_doc_free(&doc); return 1; }

    ui_block_unmark(&ui);
    if (check(!ui.blk_active && !ui_block_contains(&ui, 0, 1, 0), "block unmark")) { st3_doc_free(&doc); return 1; }

    st3_doc_free(&doc);
    return 0;
}

static int test_browser(void) {
    char root[260];
    if (check(make_temp_dir("st3-br", root) == 0, "make_temp_dir")) return 1;

    char sub[320], f_z[320], f_a[320], f_w[320], f_s[320], f_i[320], f_t[320];
#ifdef _WIN32
    snprintf(sub, sizeof(sub), "%s\\sub", root);
    snprintf(f_z, sizeof(f_z), "%s\\zeta.s3m", root);
    snprintf(f_a, sizeof(f_a), "%s\\Alpha.S3M", root);
    snprintf(f_w, sizeof(f_w), "%s\\kick.wav", root);
    snprintf(f_s, sizeof(f_s), "%s\\snare.SMP", root);
    snprintf(f_i, sizeof(f_i), "%s\\bell.s3i", root);
    snprintf(f_t, sizeof(f_t), "%s\\ignore.txt", root);
#else
    snprintf(sub, sizeof(sub), "%s/sub", root);
    snprintf(f_z, sizeof(f_z), "%s/zeta.s3m", root);
    snprintf(f_a, sizeof(f_a), "%s/Alpha.S3M", root);
    snprintf(f_w, sizeof(f_w), "%s/kick.wav", root);
    snprintf(f_s, sizeof(f_s), "%s/snare.SMP", root);
    snprintf(f_i, sizeof(f_i), "%s/bell.s3i", root);
    snprintf(f_t, sizeof(f_t), "%s/ignore.txt", root);
#endif

    int rc = 0;
    if (test_mkdir(sub) != 0 || touch_file(f_z) != 0 || touch_file(f_a) != 0 ||
        touch_file(f_w) != 0 || touch_file(f_i) != 0 || touch_file(f_t) != 0) {
        fprintf(stderr, "FAIL: setup temp browser files\n");
        rc = 1;
        goto cleanup;
    }
    /* Write a minimal SCRS header into snare.SMP so header inspection is tested */
    {
        uint8_t scrs[80];
        memset(scrs, 0, sizeof(scrs));
        scrs[0] = 1u;
        scrs[28] = 48u;
        scrs[32] = 0x56u; scrs[33] = 0x41u; /* 16726 */
        memcpy(scrs + 0x30u, "Test Snare", 10u);
        memcpy(scrs + 0x4Cu, "SCRS", 4u);
        FILE *sf = fopen(f_s, "wb");
        if (!sf || fwrite(scrs, 1, sizeof(scrs), sf) != sizeof(scrs) || fclose(sf) != 0) {
            fprintf(stderr, "FAIL: write SCRS header\n");
            rc = 1;
            goto cleanup;
        }
    }

    ui_browser_t b;
    ui_browser_init(&b, UI_BROWSE_LOAD_S3M, root);
    if (check(b.count == 4 &&
              strcmp(b.entries[0].name, "..") == 0 && b.entries[0].is_dir &&
              strcmp(b.entries[1].name, "sub") == 0 && b.entries[1].is_dir &&
              strcmp(b.entries[2].name, "Alpha.S3M") == 0 && !b.entries[2].is_dir &&
              strcmp(b.entries[3].name, "zeta.s3m") == 0 && !b.entries[3].is_dir,
              "browser s3m filter and sort")) {
        rc = 1;
        goto cleanup;
    }

    char picked[UI_BROWSER_PATH_MAX];
    ui_browser_move(&b, 1, 10);
    if (check(ui_browser_enter(&b, picked, sizeof(picked)) == 0 && strcmp(b.dir, sub) == 0, "enter subdir")) {
        rc = 1;
        goto cleanup;
    }
    if (check(ui_browser_parent(&b) == 0 && strcmp(b.dir, root) == 0, "parent dir")) {
        rc = 1;
        goto cleanup;
    }

    ui_browser_init(&b, UI_BROWSE_SAMPLES, root);
    if (check(b.count == 5 &&
              strcmp(b.entries[0].name, "..") == 0 &&
              strcmp(b.entries[1].name, "sub") == 0 &&
              strcmp(b.entries[2].name, "bell.s3i") == 0 &&
              strcmp(b.entries[3].name, "kick.wav") == 0 &&
              strcmp(b.entries[4].name, "snare.SMP") == 0 &&
              b.entries[4].has_hdr && strcmp(b.entries[4].ins_title, "Test Snare") == 0 &&
              b.entries[4].ins_c2spd == 16726u,
              "browser sample filter, .s3i, SCRS inspect, and sort")) {
        rc = 1;
        goto cleanup;
    }
    ui_browser_move(&b, 3, 10);
    if (check(ui_browser_enter(&b, picked, sizeof(picked)) == 1 && strcmp(picked, f_w) == 0, "select wav file")) {
        rc = 1;
        goto cleanup;
    }
    if (check(ui_browser_chdir(&b, sub) == 0 && strcmp(b.dir, sub) == 0, "browser chdir valid")) {
        rc = 1;
        goto cleanup;
    }
    if (check(ui_browser_chdir(&b, "/nonexistent-st3-dir-xyz") == -1 && strcmp(b.dir, sub) == 0,
              "browser chdir invalid preserves dir")) {
        rc = 1;
        goto cleanup;
    }

    ui_browser_init(&b, UI_BROWSE_EXPORT_WAV, root);
    if (check(b.count == 3 &&
              strcmp(b.entries[0].name, "..") == 0 &&
              strcmp(b.entries[1].name, "sub") == 0 &&
              strcmp(b.entries[2].name, "kick.wav") == 0,
              "browser export wav filter")) {
        rc = 1;
    }

cleanup:
    test_unlink(f_z);
    test_unlink(f_a);
    test_unlink(f_w);
    test_unlink(f_s);
    test_unlink(f_i);
    test_unlink(f_t);
    test_rmdir(sub);
    test_rmdir(root);
    return rc;
}

static int test_config(void) {
    st3_config_t cfg;
    st3_config_defaults(&cfg);
    if (check(cfg.soundcard == 0 && cfg.mix_rate == 44100 && cfg.mix_buffer_frames == 1024 &&
              cfg.palette == ST3_PALETTE_ST3_CLASSIC && !cfg.font_bold && cfg.window_scale == 1 &&
              cfg.audio_device[0] == '\0' && cfg.song_dir[0] == '\0' && cfg.ins_dir[0] == '\0' &&
              cfg.custom_rgb[2][0] == 41 && cfg.custom_rgb[2][1] == 36 && cfg.custom_rgb[2][2] == 21 &&
              strcmp(cfg.chords[0].name, "Major") == 0 && cfg.chords[0].notes[1] == 4 &&
              strcmp(cfg.chords[4].name, "Major3") == 0 && cfg.chords[4].notes[3] == 12 &&
              cfg.chords[5].notes[0] == -1, "config defaults")) {
        return 1;
    }
    if (check(strcmp(st3_chord_note_name(-1), "-") == 0 &&
              strcmp(st3_chord_note_name(0), "C") == 0 &&
              strcmp(st3_chord_note_name(3), "D#") == 0 &&
              strcmp(st3_chord_note_name(12), "C2") == 0 &&
              st3_chord_parse_note("-") == -1 &&
              st3_chord_parse_note("c#2") == 13 &&
              st3_chord_parse_note("E#") == -2 &&
              st3_chord_parse_note("Z") == -2, "chord note helpers")) {
        return 1;
    }

    char root[260];
    if (check(make_temp_dir("st3-cfg", root) == 0, "config make_temp_dir")) return 1;

    char nested[320], cfg_path[384], d1[320];
#ifdef _WIN32
    snprintf(d1, sizeof(d1), "%s\\a", root);
    snprintf(nested, sizeof(nested), "%s\\a\\b", root);
    snprintf(cfg_path, sizeof(cfg_path), "%s\\config.ini", nested);
#else
    snprintf(d1, sizeof(d1), "%s/a", root);
    snprintf(nested, sizeof(nested), "%s/a/b", root);
    snprintf(cfg_path, sizeof(cfg_path), "%s/config.ini", nested);
#endif

    int rc = 0;
    cfg.soundcard = -1;
    cfg.mix_rate = 48000;
    cfg.mix_buffer_frames = 512;
    cfg.palette = ST3_PALETTE_AMBER;
    cfg.font_bold = true;
    cfg.window_scale = 2;
    snprintf(cfg.audio_device, sizeof(cfg.audio_device), "Built-in Audio Stereo");
    snprintf(cfg.song_dir, sizeof(cfg.song_dir), "/tmp/songs");
    snprintf(cfg.ins_dir, sizeof(cfg.ins_dir), "/tmp/ins");
    cfg.custom_rgb[2][0] = 50; cfg.custom_rgb[2][1] = 40; cfg.custom_rgb[2][2] = 30;
    snprintf(cfg.chords[5].name, sizeof(cfg.chords[5].name), "Sus4");
    cfg.chords[5].notes[0] = 0; cfg.chords[5].notes[1] = 5;
    cfg.chords[5].notes[2] = 7; cfg.chords[5].notes[3] = -1;

    if (check(st3_config_save(&cfg, cfg_path) == 0, "config save creates parent dirs")) {
        rc = 1;
        goto cleanup;
    }

    st3_config_t loaded;
    if (check(st3_config_load(&loaded, cfg_path) == 0, "config load")) {
        rc = 1;
        goto cleanup;
    }
    if (check(loaded.soundcard == -1 && loaded.mix_rate == 48000 && loaded.mix_buffer_frames == 512 &&
              loaded.palette == ST3_PALETTE_AMBER && loaded.font_bold && loaded.window_scale == 2 &&
              strcmp(loaded.audio_device, "Built-in Audio Stereo") == 0 &&
              strcmp(loaded.song_dir, "/tmp/songs") == 0 &&
              strcmp(loaded.ins_dir, "/tmp/ins") == 0 &&
              loaded.custom_rgb[2][0] == 50 && loaded.custom_rgb[2][1] == 40 && loaded.custom_rgb[2][2] == 30 &&
              strcmp(loaded.chords[5].name, "Sus4") == 0 &&
              loaded.chords[5].notes[0] == 0 && loaded.chords[5].notes[1] == 5 &&
              loaded.chords[5].notes[2] == 7 && loaded.chords[5].notes[3] == -1, "config roundtrip")) {
        rc = 1;
        goto cleanup;
    }

    /* Unknown keys, comments, CRLF, and out-of-range clamping */
    FILE *f = fopen(cfg_path, "wb");
    if (!f) { rc = 1; goto cleanup; }
    fputs("# comment\r\n"
          "; semicolon\r\n"
          "unknown_key = ignored\r\n"
          "soundcard = sbpro\r\n"
          "mix_rate = 999999\r\n"
          "mix_buffer_frames = 16\r\n"
          "palette = green\r\n"
          "font_bold = false\r\n"
          "window_scale = 9\r\n"
          "audio_device =  My DAC 2  \r\n"
          "color_02 = 99, -5, 63\r\n"
          "chord_6 = Dim|C,D#,F#,A\r\n", f);
    fclose(f);

    if (check(st3_config_load(&loaded, cfg_path) == 0, "config load clamped")) {
        rc = 1;
        goto cleanup;
    }
    if (check(loaded.soundcard == 1 && loaded.mix_rate == 192000 && loaded.mix_buffer_frames == 128 &&
              loaded.palette == ST3_PALETTE_GREEN && !loaded.font_bold && loaded.window_scale == 3 &&
              strcmp(loaded.audio_device, "My DAC 2") == 0 &&
              loaded.custom_rgb[2][0] == 63 && loaded.custom_rgb[2][1] == 0 && loaded.custom_rgb[2][2] == 63 &&
              strcmp(loaded.chords[6].name, "Dim") == 0 &&
              loaded.chords[6].notes[0] == 0 && loaded.chords[6].notes[1] == 3 &&
              loaded.chords[6].notes[2] == 6 && loaded.chords[6].notes[3] == 9, "config clamp/parse tokens")) {
        rc = 1;
        goto cleanup;
    }

    /* Verify explicit st3 and st3_blue palette tokens */
    FILE *fp = fopen(cfg_path, "wb");
    if (!fp) { rc = 1; goto cleanup; }
    fputs("palette = st3\n", fp);
    fclose(fp);
    if (check(st3_config_load(&loaded, cfg_path) == 0 && loaded.palette == ST3_PALETTE_ST3_CLASSIC,
              "config parse st3 -> classic")) {
        rc = 1;
        goto cleanup;
    }

    fp = fopen(cfg_path, "wb");
    if (!fp) { rc = 1; goto cleanup; }
    fputs("palette = st3_blue\n", fp);
    fclose(fp);
    if (check(st3_config_load(&loaded, cfg_path) == 0 && loaded.palette == ST3_PALETTE_ST3_BLUE,
              "config parse st3_blue")) {
        rc = 1;
        goto cleanup;
    }

    /* ST3_CONFIG_PATH override */
    if (test_setenv("ST3_CONFIG_PATH", cfg_path) == 0) {
        char pbuf[512];
        if (check(st3_config_default_path(pbuf, sizeof(pbuf)) == 0 && strcmp(pbuf, cfg_path) == 0,
                  "ST3_CONFIG_PATH override")) {
            rc = 1;
        }
        test_unsetenv("ST3_CONFIG_PATH");
    }

cleanup:
    test_unlink(cfg_path);
    test_rmdir(nested);
    test_rmdir(d1);
    test_rmdir(root);
    return rc;
}

static int test_pattern_layout_helpers(void) {
    ui_t ui;
    ui_init(&ui);
    if (check(ui.beat_rows == 4 && ui.edit_mask == UI_EDIT_MASK_INS &&
              ui.last_vol == ST3DOC_VOL_NONE && ui.stat_count == 0 && ui.poly_mask == 0,
              "phase 7b ui_init defaults")) return 1;

    /* Stationary channel toggle + scroll math for vis = 4, 3, 2, 1 */
    ui.cur_ch = 0;
    if (check(ui_toggle_stationary(&ui) == 1 && ui.stat_count == 1 && ui.stat_ch[0] == 0, "pin ch 0")) return 1;
    ui.cur_ch = 5;
    ui_sync_pattern_scroll(&ui);
    if (check(ui.pat_left_ch == 2, "scroll vis=4 ch=5 -> left=2")) return 1;

    ui.cur_ch = 1;
    if (check(ui_toggle_stationary(&ui) == 1 && ui.stat_count == 2, "pin ch 1")) return 1;
    ui.cur_ch = 6;
    ui_sync_pattern_scroll(&ui);
    if (check(ui.pat_left_ch == 4, "scroll vis=3 ch=6 -> left=4")) return 1;

    ui.cur_ch = 2;
    if (check(ui_toggle_stationary(&ui) == 1 && ui.stat_count == 3, "pin ch 2")) return 1;
    ui.cur_ch = 7;
    ui_sync_pattern_scroll(&ui);
    if (check(ui.pat_left_ch == 6, "scroll vis=2 ch=7 -> left=6")) return 1;

    ui.cur_ch = 3;
    if (check(ui_toggle_stationary(&ui) == 1 && ui.stat_count == 4, "pin ch 3")) return 1;
    ui.cur_ch = 8;
    ui_sync_pattern_scroll(&ui);
    if (check(ui.pat_left_ch == 8, "scroll vis=1 ch=8 -> left=8")) return 1;

    /* 5th pin rejected */
    ui.cur_ch = 4;
    if (check(ui_toggle_stationary(&ui) == -1 && ui.stat_count == 4, "reject 5th stationary")) return 1;

    /* Unpin middle preserves order [0, 2, 3] */
    ui.cur_ch = 1;
    if (check(ui_toggle_stationary(&ui) == 0 && ui.stat_count == 3 &&
              ui.stat_ch[0] == 0 && ui.stat_ch[1] == 2 && ui.stat_ch[2] == 3,
              "unpin ch 1 preserves order")) return 1;

    /* Clamp left scroll at upper bound when ch=31 */
    ui.cur_ch = 31;
    ui_sync_pattern_scroll(&ui);
    if (check(ui.pat_left_ch == 30, "scroll vis=2 ch=31 -> left=30")) return 1;

    ui_reset_stationary(&ui);
    if (check(ui.stat_count == 0 && ui.pat_left_ch == 27, "reset stationary vis=5 clamp")) return 1;

    /* MOD edit mode per-subfield warning flags (matched against ST3.EXE) */
    st3_cell_t c = {ST3DOC_NOTE_NONE, 0, ST3DOC_VOL_NONE, 0, 0};
    if (check(ui_cell_mod_warn(&c) == 0, "empty mod warn 0")) return 1;

    c.note = 0x20; /* C-2 */
    if (check(ui_cell_mod_warn(&c) == UI_MOD_WARN_NOTE, "C-2 note warn")) return 1;
    c.note = 0x2B; /* B-2 */
    if (check(ui_cell_mod_warn(&c) == UI_MOD_WARN_NOTE, "B-2 note warn")) return 1;
    c.note = 0x60; /* C-6 */
    if (check(ui_cell_mod_warn(&c) == UI_MOD_WARN_NOTE, "C-6 note warn")) return 1;
    c.note = 0x30; /* C-3 */
    if (check(ui_cell_mod_warn(&c) == 0, "C-3 ok")) return 1;
    c.note = 0x5B; /* B-5 */
    if (check(ui_cell_mod_warn(&c) == 0, "B-5 ok")) return 1;
    c.note = ST3DOC_NOTE_CUT; /* ^^. */
    if (check(ui_cell_mod_warn(&c) == 0, "note cut ok")) return 1;

    c.note = ST3DOC_NOTE_NONE;
    c.ins = 31;
    if (check(ui_cell_mod_warn(&c) == 0, "ins 31 ok")) return 1;
    c.ins = 32;
    if (check(ui_cell_mod_warn(&c) == UI_MOD_WARN_INS, "ins 32 warn")) return 1;

    c.ins = 0;
    c.vol = 32; c.cmd = 0;
    if (check(ui_cell_mod_warn(&c) == 0, "vol alone ok")) return 1;
    c.cmd = 1; c.info = 0x06; /* A06 + vol */
    if (check(ui_cell_mod_warn(&c) == UI_MOD_WARN_VOL, "vol + cmd warn")) return 1;

    c.vol = ST3DOC_VOL_NONE;
    const struct { uint8_t cmd, info; uint8_t expect; const char *name; } cmds[] = {
        {5,  0xE1, UI_MOD_WARN_CMD, "EE1 warn"},
        {6,  0xE1, UI_MOD_WARN_CMD, "FE1 warn"},
        {9,  0x22, UI_MOD_WARN_CMD, "I22 warn"},
        {17, 0x13, UI_MOD_WARN_CMD, "Q13 warn"},
        {20, 0x1F, UI_MOD_WARN_CMD, "T1F warn"},
        {21, 0x44, UI_MOD_WARN_CMD, "U44 warn"},
        {22, 0x40, UI_MOD_WARN_CMD, "V40 warn"},
        {5,  0x10, 0, "E10 ok"},
        {5,  0xF1, 0, "EF1 ok"},
        {17, 0x03, 0, "Q03 ok"},
        {20, 0x7D, 0, "T7D ok"},
        {1,  0x06, 0, "A06 ok"},
        {1,  0x20, 0, "A20 ok"},
        {19, 0x88, 0, "S88 ok"},
        {24, 0x80, 0, "X80 ok"},
    };
    for (size_t i = 0; i < sizeof(cmds) / sizeof(cmds[0]); i++) {
        c.cmd = cmds[i].cmd;
        c.info = cmds[i].info;
        if (check(ui_cell_mod_warn(&c) == cmds[i].expect, cmds[i].name)) return 1;
    }

    return 0;
}

static int test_f3_helpers(void) {
    if (check(ui_parse_note_text("C-4") == 0x40, "parse C-4")) return 1;
    if (check(ui_parse_note_text("c#5") == 0x51, "parse c#5")) return 1;
    if (check(ui_parse_note_text("A4") == 0x49, "parse A4")) return 1;
    if (check(ui_parse_note_text("B-7") == 0x7B, "parse B-7")) return 1;
    if (check(ui_parse_note_text("E#4") == ST3DOC_NOTE_NONE &&
              ui_parse_note_text("B#4") == ST3DOC_NOTE_NONE &&
              ui_parse_note_text("C-9") == ST3DOC_NOTE_NONE &&
              ui_parse_note_text("xyz") == ST3DOC_NOTE_NONE, "reject invalid notes")) return 1;

    uint8_t d[12];
    memset(d, 0, sizeof(d));
    for (int f = 1; f <= 26; f++) {
        int before = ui_adlib_param_get(d, f);
        ui_adlib_param_adjust(d, f, 1);
        int after = ui_adlib_param_get(d, f);
        if (f == 7 || f == 8) { /* Sustain starts at 15 (inverted) */
            if (check(before == 15 && after == 15, "sustain clamped at 15")) return 1;
            ui_adlib_param_adjust(d, f, -3);
            if (check(ui_adlib_param_get(d, f) == 12, "sustain dec to 12")) return 1;
        } else if (f == 11 || f == 12) { /* Volume starts at 63 (inverted) */
            if (check(before == 63 && after == 63, "volume clamped at 63")) return 1;
            ui_adlib_param_adjust(d, f, -10);
            if (check(ui_adlib_param_get(d, f) == 53, "volume dec to 53")) return 1;
        } else {
            if (check(after != before, "adlib param changed")) return 1;
        }
    }
    /* Verify KSL bit-swap (0, 1 -> 0x80, 2 -> 0x40, 3 -> 0xC0) */
    memset(d, 0, sizeof(d));
    ui_adlib_param_adjust(d, 13, 1);
    if (check(ui_adlib_param_get(d, 13) == 1 && (d[2] & 0xC0u) == 0x80u, "KSL 1 -> bit7")) return 1;
    ui_adlib_param_adjust(d, 13, 1);
    if (check(ui_adlib_param_get(d, 13) == 2 && (d[2] & 0xC0u) == 0x40u, "KSL 2 -> bit6")) return 1;
    ui_adlib_param_adjust(d, 13, 1);
    if (check(ui_adlib_param_get(d, 13) == 3 && (d[2] & 0xC0u) == 0xC0u, "KSL 3 -> bit7|6")) return 1;
    return 0;
}

static int test_phase8_pattern_and_area_ops(void) {
    st3_doc_t doc;
    if (check(st3_doc_new_empty(&doc) == 0, "p8 new_empty")) return 1;
    st3_doc_init_adlib(&doc, 1, "Lead");
    st3_doc_set_instrument_params(&doc, 1, 40u, 8363u, 0u, 0u, 0u);
    ui_t ui;
    ui_init(&ui);
    ui.page = UI_PAGE_PATTERN;

    int rc = 0;
    /* Key helper lookups */
    if (check(ui_default_note_ins_key(SDLK_q) == 1 && ui_default_note_ins_key(SDLK_p) == 10 &&
              ui_default_note_ins_key(SDLK_a) == 11 && ui_default_note_ins_key(SDLK_l) == 19 &&
              ui_default_note_ins_key(SDLK_z) == 0, "default note ins keys")) rc = 1;
    if (check(ui_chord_select_key(SDLK_z) == 0 && ui_chord_select_key(SDLK_m) == 6 &&
              ui_chord_select_key(SDLK_q) == -1, "chord select keys")) rc = 1;

    ui.chord_idx = 0; /* Major: 0, 4, 7, -1 */
    ui.cur_ch = 2;
    if (check(ui_chord_channel_mask(&ui) == ((1u << 2) | (1u << 3) | (1u << 4)),
              "chord channel mask Major at ch 2")) rc = 1;
    ui.chord_idx = -1;
    ui.cur_ch = 0;

    /* Snapshot save/restore */
    st3_doc_cell(&doc, 0, 0, 0)->note = 0x40;
    st3_doc_cell(&doc, 0, 0, 0)->ins = 1;
    ui_pattern_snapshot_save(&doc, &ui);
    st3_doc_cell(&doc, 0, 0, 0)->note = 0x55;
    if (check(ui_pattern_snapshot_restore(&doc, &ui) == 0 &&
              st3_doc_cell(&doc, 0, 0, 0)->note == 0x40, "pattern snapshot restore")) rc = 1;

    /* Paste modes: PASTE, OVERWRITE, MIX, NOTES_ONLY + whole-ch / whole-pat */
    st3_cell_t *src = st3_doc_cell(&doc, 0, 0, 0);
    src->note = 0x40; src->ins = 1; src->vol = 30; src->cmd = 1; src->info = 6;
    ui.blk_active = true; ui.blk_pat = 0; ui.blk_r0 = 0; ui.blk_r1 = 0; ui.blk_c0 = 0; ui.blk_c1 = 0;
    ui_block_copy(&doc, &ui);
    ui.blk_active = false;

    st3_cell_t *d1 = st3_doc_cell(&doc, 0, 2, 0);
    d1->note = 0x50; d1->ins = 2; d1->vol = 50; d1->cmd = 7; d1->info = 8;
    ui.cur_row = 2; ui.cur_ch = 0;
    if (check(ui_block_paste_mode(&doc, &ui, UI_PASTE_NOTES_ONLY) == 1 &&
              d1->note == 0x40 && d1->ins == 1 && d1->vol == 50 && d1->cmd == 7 && d1->info == 8,
              "UI_PASTE_NOTES_ONLY preserves vol/cmd")) rc = 1;

    d1->vol = 10;
    if (check(ui_block_paste_mode(&doc, &ui, UI_PASTE_PASTE) == 1 &&
              d1->note == 0x40 && d1->vol == 30 && d1->cmd == 1 && d1->info == 6,
              "UI_PASTE_PASTE overwrites non-empty fields")) rc = 1;

    /* Clear cmd only */
    ui.blk_active = true; ui.blk_r0 = 2; ui.blk_r1 = 2; ui.blk_c0 = 0; ui.blk_c1 = 0;
    if (check(ui_block_clear_cmd(&doc, &ui) == 1 && d1->note == 0x40 && d1->cmd == 0 && d1->info == 0,
              "ui_block_clear_cmd keeps note")) rc = 1;

    /* Whole channel copy/overwrite starts at row 0 */
    ui.blk_r0 = 0; ui.blk_r1 = 63; ui.blk_c0 = 0; ui.blk_c1 = 0;
    ui_block_copy(&doc, &ui);
    if (check(ui.clip_whole_ch && !ui.clip_whole_pat, "clip_whole_ch set")) rc = 1;
    ui.cur_row = 10; ui.cur_ch = 1;
    ui_block_paste_mode(&doc, &ui, UI_PASTE_OVERWRITE);
    if (check(st3_doc_cell(&doc, 0, 0, 1)->note == 0x40, "whole-ch overwrite aligned to row 0")) rc = 1;

    /* Whole pattern copy/paste starts at (0,0) */
    ui.blk_r0 = 0; ui.blk_r1 = 63; ui.blk_c0 = 0; ui.blk_c1 = 31;
    ui_block_copy(&doc, &ui);
    if (check(ui.clip_whole_pat, "clip_whole_pat set")) rc = 1;
    st3_doc_cell(&doc, 0, 0, 0)->note = 0x60;
    ui.cur_row = 5; ui.cur_ch = 5;
    ui_block_paste_mode(&doc, &ui, UI_PASTE_PASTE);
    if (check(st3_doc_cell(&doc, 0, 0, 0)->note == 0x40, "whole-pat paste aligned to (0,0)")) rc = 1;

    /* Swap overlapping rectangles */
    st3_doc_cell(&doc, 0, 4, 2)->note = 0x30;
    st3_doc_cell(&doc, 0, 5, 2)->note = 0x32;
    st3_doc_cell(&doc, 0, 6, 2)->note = 0x34;
    ui.blk_active = true; ui.blk_r0 = 4; ui.blk_r1 = 5; ui.blk_c0 = 2; ui.blk_c1 = 2;
    ui.cur_row = 5; ui.cur_ch = 2;
    if (check(ui_block_swap(&doc, &ui) > 0 &&
              st3_doc_cell(&doc, 0, 4, 2)->note == 0x32 &&
              st3_doc_cell(&doc, 0, 5, 2)->note == 0x30 &&
              st3_doc_cell(&doc, 0, 6, 2)->note == 0x32, "overlapping ui_block_swap")) rc = 1;

    /* Set vol (all vs notes_only), set ins, scale vol (with ins default fallback) */
    st3_doc_cell(&doc, 0, 10, 3)->note = 0x40;
    st3_doc_cell(&doc, 0, 10, 3)->ins = 1;
    st3_doc_cell(&doc, 0, 10, 3)->vol = ST3DOC_VOL_NONE;
    st3_doc_cell(&doc, 0, 11, 3)->note = ST3DOC_NOTE_NONE;
    st3_doc_cell(&doc, 0, 11, 3)->vol = 12;
    ui.blk_r0 = 10; ui.blk_r1 = 11; ui.blk_c0 = 3; ui.blk_c1 = 3;
    ui_block_set_vol(&doc, &ui, 20, true);
    if (check(st3_doc_cell(&doc, 0, 10, 3)->vol == 20 &&
              st3_doc_cell(&doc, 0, 11, 3)->vol == 12, "set_vol notes_only")) rc = 1;
    ui_block_set_vol(&doc, &ui, 30, false);
    if (check(st3_doc_cell(&doc, 0, 11, 3)->vol == 30, "set_vol all")) rc = 1;
    ui_block_set_ins(&doc, &ui, 5);
    if (check(st3_doc_cell(&doc, 0, 10, 3)->ins == 5 &&
              st3_doc_cell(&doc, 0, 11, 3)->ins == 0, "set_ins notes/existing only")) rc = 1;
    st3_doc_cell(&doc, 0, 10, 3)->ins = 1;
    st3_doc_cell(&doc, 0, 10, 3)->vol = ST3DOC_VOL_NONE; /* ins 1 default vol = 40 */
    ui_block_scale_vol(&doc, &ui, 3, 2);
    if (check(st3_doc_cell(&doc, 0, 10, 3)->vol == 60 &&
              st3_doc_cell(&doc, 0, 11, 3)->vol == 45, "scale_vol 3/2 uses ins default vol")) rc = 1;
    ui_block_scale_vol(&doc, &ui, 2, 3);
    if (check(st3_doc_cell(&doc, 0, 10, 3)->vol == 40 &&
              st3_doc_cell(&doc, 0, 11, 3)->vol == 30, "scale_vol 2/3")) rc = 1;

    /* Slide vol across rows 10..14 (0 -> 64) */
    st3_doc_cell(&doc, 0, 10, 4)->vol = 0;
    st3_doc_cell(&doc, 0, 14, 4)->vol = 64;
    ui.blk_r0 = 10; ui.blk_r1 = 14; ui.blk_c0 = 4; ui.blk_c1 = 4;
    ui_block_slide_vol(&doc, &ui);
    if (check(st3_doc_cell(&doc, 0, 10, 4)->vol == 0 &&
              st3_doc_cell(&doc, 0, 12, 4)->vol == 32 &&
              st3_doc_cell(&doc, 0, 14, 4)->vol == 64, "slide_vol 0..64")) rc = 1;

    /* Double & halve length */
    st3_doc_cell(&doc, 0, 20, 5)->note = 0x40;
    st3_doc_cell(&doc, 0, 21, 5)->note = 0x42;
    ui.blk_r0 = 20; ui.blk_r1 = 21; ui.blk_c0 = 5; ui.blk_c1 = 5;
    ui_block_double_len(&doc, &ui);
    if (check(st3_doc_cell(&doc, 0, 20, 5)->note == 0x40 &&
              st3_doc_cell(&doc, 0, 21, 5)->note == ST3DOC_NOTE_NONE &&
              st3_doc_cell(&doc, 0, 22, 5)->note == 0x42 && ui.blk_r1 == 22,
              "block double_len")) rc = 1;
    ui_block_halve_len(&doc, &ui);
    if (check(st3_doc_cell(&doc, 0, 20, 5)->note == 0x40 &&
              st3_doc_cell(&doc, 0, 21, 5)->note == 0x42, "block halve_len")) rc = 1;

    /* Insert / delete row */
    st3_doc_cell(&doc, 0, 30, 6)->note = 0x47;
    ui_pattern_insert_row(&doc, &ui, 0, 30, (1u << 6));
    if (check(st3_doc_cell(&doc, 0, 30, 6)->note == ST3DOC_NOTE_NONE &&
              st3_doc_cell(&doc, 0, 31, 6)->note == 0x47, "pattern insert_row")) rc = 1;
    ui_pattern_delete_row(&doc, &ui, 0, 30, (1u << 6));
    if (check(st3_doc_cell(&doc, 0, 30, 6)->note == 0x47 &&
              st3_doc_cell(&doc, 0, 31, 6)->note == ST3DOC_NOTE_NONE, "pattern delete_row")) rc = 1;

    st3_doc_free(&doc);
    return rc;
}

static int test_phase9_info_state(void) {
    ui_t ui;
    ui_init(&ui);
    int rc = 0;
    if (check(ui.info_eq_channels == 8, "default info_eq_channels == 8")) rc = 1;
    if (check(ui.info_bottom_mode == UI_INFO_BOTTOM_NONE, "default info_bottom_mode == None")) rc = 1;
    if (check(ui.info_ch_scroll == 0, "default info_ch_scroll == 0")) rc = 1;
    ui.info_eq_channels = 16;
    ui.info_bottom_mode = UI_INFO_BOTTOM_VALUES;
    ui.info_ch_scroll = 5;
    ui_reset_for_module(&ui);
    if (check(ui.info_ch_scroll == 0, "reset_for_module resets info_ch_scroll")) rc = 1;
    if (check(ui.info_eq_channels == 16 && ui.info_bottom_mode == UI_INFO_BOTTOM_VALUES,
              "reset_for_module preserves user InfoPage layout")) rc = 1;
    return rc;
}

static int test_inline_field_detection(void) {
    st3_doc_t doc;
    if (check(st3_doc_new_empty(&doc) == 0, "inline new_empty")) return 1;
    ui_t ui;
    ui_init(&ui);
    int rc = 0;

    /* F1 Song inline */
    ui.page = UI_PAGE_ORDERS;
    ui.f1_zone = F1_ZONE_ORDERS;
    if (check(ui_inline_field(&doc, &ui) == UI_INLINE_NONE, "F1 Orders not inline")) rc = 1;
    ui.f1_zone = F1_ZONE_SONG;
    if (check(ui_inline_field(&doc, &ui) == UI_INLINE_F1_SONG, "F1 Song is inline")) rc = 1;
    ui.menu_open = true;
    if (check(ui_inline_field(&doc, &ui) == UI_INLINE_NONE, "menu_open suppresses inline")) rc = 1;
    ui.menu_open = false;
    ui.input_active = true;
    if (check(ui_inline_field(&doc, &ui) == UI_INLINE_NONE, "input_active suppresses inline")) rc = 1;
    ui.input_active = false;
    ui.confirm_kind = UI_CONFIRM_QUIT_DIRTY;
    if (check(ui_inline_field(&doc, &ui) == UI_INLINE_NONE, "confirm suppresses inline")) rc = 1;
    ui.confirm_kind = UI_CONFIRM_NONE;
    ui.length_modal_open = true;
    if (check(ui_inline_field(&doc, &ui) == UI_INLINE_NONE, "length_modal suppresses inline")) rc = 1;
    ui.length_modal_open = false;
    ui.file_dialog.open = true;
    if (check(ui_inline_field(&doc, &ui) == UI_INLINE_NONE, "file_dialog suppresses inline")) rc = 1;
    ui.file_dialog.open = false;

    /* F3 Name & Filename (empty vs loaded) */
    ui.page = UI_PAGE_INSTRUMENTS;
    ui.f3_zone = F3_ZONE_LIST;
    ui.f3_col = F3_COL_NAME;
    ui.ins_row = 0;
    if (check(ui_inline_field(&doc, &ui) == UI_INLINE_F3_NAME, "F3 Name is inline")) rc = 1;
    ui.f3_text_view = true;
    if (check(ui_inline_field(&doc, &ui) == UI_INLINE_NONE, "f3_text_view suppresses inline")) rc = 1;
    ui.f3_text_view = false;
    ui.f3_col = F3_COL_TYPE;
    if (check(ui_inline_field(&doc, &ui) == UI_INLINE_NONE, "F3 Type not inline")) rc = 1;
    ui.f3_zone = F3_ZONE_SUBWIN;
    ui.ins_field = 0;
    if (check(ui_inline_field(&doc, &ui) == UI_INLINE_NONE, "F3 empty slot Filename not inline")) rc = 1;
    st3_doc_add_instrument(&doc, "Empty");
    if (check(ui_inline_field(&doc, &ui) == UI_INLINE_NONE, "F3 type 0 Filename not inline")) rc = 1;
    st3_doc_init_adlib(&doc, 1, "Mel");
    if (check(ui_inline_field(&doc, &ui) == UI_INLINE_F3_FILENAME, "F3 loaded Filename is inline")) rc = 1;
    ui.ins_field = 1;
    if (check(ui_inline_field(&doc, &ui) == UI_INLINE_NONE, "F3 subwin field 1 not inline")) rc = 1;

    /* Shift+F9 Setup dirs & chord name */
    ui.page = UI_PAGE_SETUP;
    ui.setup_zone = SETUP_ZONE_DIRS;
    ui.setup_dir_row = 0;
    if (check(ui_inline_field(NULL, &ui) == UI_INLINE_SETUP_INS_DIR, "Setup ins_dir inline")) rc = 1;
    ui.setup_dir_row = 1;
    if (check(ui_inline_field(NULL, &ui) == UI_INLINE_SETUP_SONG_DIR, "Setup song_dir inline")) rc = 1;
    ui.setup_zone = SETUP_ZONE_CHORDS;
    ui.setup_chord_col = 0;
    if (check(ui_inline_field(NULL, &ui) == UI_INLINE_SETUP_CHORD_NAME, "Setup chord name inline")) rc = 1;
    ui.setup_chord_col = 1;
    if (check(ui_inline_field(NULL, &ui) == UI_INLINE_NONE, "Setup chord note col not inline")) rc = 1;

    st3_doc_free(&doc);
    return rc;
}

int main(void) {
    if (test_cell_text() != 0) return 1;
    if (test_note_key() != 0) return 1;
    if (test_edit_cell_and_undo() != 0) return 1;
    if (test_block_ops() != 0) return 1;
    if (test_browser() != 0) return 1;
    if (test_config() != 0) return 1;
    if (test_pattern_layout_helpers() != 0) return 1;
    if (test_f3_helpers() != 0) return 1;
    if (test_phase8_pattern_and_area_ops() != 0) return 1;
    if (test_phase9_info_state() != 0) return 1;
    if (test_inline_field_detection() != 0) return 1;
    printf("ok\n");
    return 0;
}
