#include "app/ui_input_internal.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "app/ui_grid.h"
#include "engine/st3_engine.h"

static bool has_printable_ascii(const char *src) {
    for (const char *p = src; p && *p; p++) {
        unsigned char ch = (unsigned char)*p;
        if (ch >= 0x20 && ch <= 0x7E) return true;
    }
    return false;
}

static bool append_ascii(char *dst, size_t max_len, const char *src) {
    size_t L = strlen(dst);
    bool changed = false;
    for (const char *p = src; p && *p && L < max_len; p++) {
        unsigned char ch = (unsigned char)*p;
        if (ch >= 0x20 && ch <= 0x7E) {
            dst[L++] = (char)ch;
            changed = true;
        }
    }
    dst[L] = '\0';
    return changed;
}

void ui_input_handle_text(const SDL_Event *e, st3_doc_t *doc, ui_t *ui) {
    if (!ui || ui->input_skip_text) return;
    if (ui->input_active) {
        int kind = ui->input_kind;
        bool digits_only = (kind == UI_INPUT_BEAT_ROWS || kind == UI_INPUT_EXCHANGE_INS ||
                            kind == UI_INPUT_SWAP_INS || kind == UI_INPUT_INS_NUM);
        size_t max_len = (kind == UI_INPUT_BEAT_ROWS || kind == UI_INPUT_EXCHANGE_INS ||
                          kind == UI_INPUT_SWAP_INS) ? 2u
                       : (kind == UI_INPUT_INS_NUM) ? 6u
                       : (kind == UI_INPUT_C4SPD_NOTE) ? 4u
                       : (kind == UI_INPUT_SETUP_CHORD_NAME) ? 10u
                       : (kind == UI_INPUT_SETUP_CHORD_NOTE) ? 3u
                       : (kind == UI_INPUT_INS_FILENAME) ? 12u
                       : (kind == UI_INPUT_SONG_NAME || kind == UI_INPUT_INS_NAME) ? 28u
                       : (sizeof(ui->input_buf) - 1u);
        size_t L = strlen(ui->input_buf);
        for (const char *p = e->text.text; *p && L < max_len; p++) {
            unsigned char ch = (unsigned char)*p;
            if (digits_only) {
                if (ch >= '0' && ch <= '9') ui->input_buf[L++] = (char)ch;
            } else if (ch >= 0x20 && ch <= 0x7E) {
                ui->input_buf[L++] = (char)ch;
            }
        }
        ui->input_buf[L] = '\0';
        return;
    }

    switch (ui_inline_field(doc, ui)) {
    case UI_INLINE_F3_NAME: {
        int sel = ui->ins_row + 1;
        if (sel < 1 || sel > ST3DOC_MAX_INS || !has_printable_ascii(e->text.text)) return;
        if (sel > (int)doc->ins_num) {
            while ((int)doc->ins_num < sel) {
                if (st3_doc_add_instrument(doc, "") < 0) break;
            }
            if (sel > (int)doc->ins_num) return;
        }
        char buf[29];
        ui_input_copy_str(buf, sizeof(buf), st3_doc_instrument_name(doc, sel));
        if (append_ascii(buf, 28u, e->text.text)) {
            st3_doc_set_instrument_name(doc, sel, buf);
            ui_input_sync_instrument(doc, sel);
        }
        break;
    }
    case UI_INLINE_F3_FILENAME: {
        int sel = ui->ins_row + 1;
        st3_ins_info_t info;
        if (st3_doc_get_instrument(doc, sel, &info) != 0 || info.type == 0u) return;
        char buf[13];
        ui_input_copy_str(buf, sizeof(buf), info.filename);
        if (append_ascii(buf, 12u, e->text.text)) {
            st3_doc_set_instrument_filename(doc, sel, buf);
            ui_input_sync_instrument(doc, sel);
        }
        break;
    }
    case UI_INLINE_F1_SONG:
        if (append_ascii(doc->name, 28u, e->text.text)) {
            st3_doc_set_header(doc);
            ui_input_sync_globals(doc);
        }
        break;
    case UI_INLINE_SETUP_INS_DIR:
        if (append_ascii(ui->cfg.ins_dir, sizeof(ui->cfg.ins_dir) - 1u, e->text.text)) {
            snprintf(ui->setup_status, sizeof(ui->setup_status), "Instrument dir updated (S to save)");
        }
        break;
    case UI_INLINE_SETUP_SONG_DIR:
        if (append_ascii(ui->cfg.song_dir, sizeof(ui->cfg.song_dir) - 1u, e->text.text)) {
            snprintf(ui->setup_status, sizeof(ui->setup_status), "Song dir updated (S to save)");
        }
        break;
    case UI_INLINE_SETUP_CHORD_NAME: {
        int row = ui->setup_chord_row;
        if (row < 0) row = 0;
        if (row >= ST3_CHORD_COUNT) row = ST3_CHORD_COUNT - 1;
        if (append_ascii(ui->cfg.chords[row].name, 10u, e->text.text)) {
            snprintf(ui->setup_status, sizeof(ui->setup_status), "Chord %d name updated (S to save)", row + 1);
        }
        break;
    }
    case UI_INLINE_NONE:
    default:
        break;
    }
}

void ui_input_inline_backspace(st3_doc_t *doc, ui_t *ui) {
    if (!ui) return;
    switch (ui_inline_field(doc, ui)) {
    case UI_INLINE_F3_NAME: {
        int sel = ui->ins_row + 1;
        if (sel < 1 || sel > (int)doc->ins_num) return;
        char buf[29];
        ui_input_copy_str(buf, sizeof(buf), st3_doc_instrument_name(doc, sel));
        size_t L = strlen(buf);
        if (L > 0) {
            buf[L - 1] = '\0';
            st3_doc_set_instrument_name(doc, sel, buf);
            ui_input_sync_instrument(doc, sel);
        }
        break;
    }
    case UI_INLINE_F3_FILENAME: {
        int sel = ui->ins_row + 1;
        st3_ins_info_t info;
        if (st3_doc_get_instrument(doc, sel, &info) != 0 || info.type == 0u) return;
        char buf[13];
        ui_input_copy_str(buf, sizeof(buf), info.filename);
        size_t L = strlen(buf);
        if (L > 0) {
            buf[L - 1] = '\0';
            st3_doc_set_instrument_filename(doc, sel, buf);
            ui_input_sync_instrument(doc, sel);
        }
        break;
    }
    case UI_INLINE_F1_SONG: {
        size_t L = strlen(doc->name);
        if (L > 0) {
            doc->name[L - 1] = '\0';
            st3_doc_set_header(doc);
            ui_input_sync_globals(doc);
        }
        break;
    }
    case UI_INLINE_SETUP_INS_DIR: {
        size_t L = strlen(ui->cfg.ins_dir);
        if (L > 0) {
            ui->cfg.ins_dir[L - 1] = '\0';
            snprintf(ui->setup_status, sizeof(ui->setup_status), "Instrument dir updated (S to save)");
        }
        break;
    }
    case UI_INLINE_SETUP_SONG_DIR: {
        size_t L = strlen(ui->cfg.song_dir);
        if (L > 0) {
            ui->cfg.song_dir[L - 1] = '\0';
            snprintf(ui->setup_status, sizeof(ui->setup_status), "Song dir updated (S to save)");
        }
        break;
    }
    case UI_INLINE_SETUP_CHORD_NAME: {
        int row = ui->setup_chord_row;
        if (row < 0) row = 0;
        if (row >= ST3_CHORD_COUNT) row = ST3_CHORD_COUNT - 1;
        size_t L = strlen(ui->cfg.chords[row].name);
        if (L > 0) {
            ui->cfg.chords[row].name[L - 1] = '\0';
            snprintf(ui->setup_status, sizeof(ui->setup_status), "Chord %d name updated (S to save)", row + 1);
        }
        break;
    }
    case UI_INLINE_NONE:
    default:
        break;
    }
}

void ui_input_handle_confirm_key(SDL_Keycode k, st3_doc_t *doc, ui_t *ui,
                                 char *module_path_buf, size_t module_path_cap,
                                 const char **module_path, bool *running) {
    if (k == SDLK_LEFT || k == SDLK_RIGHT || k == SDLK_TAB) {
        ui->confirm_sel ^= 1;
        return;
    }
    bool yes = (k == SDLK_y) || ((k == SDLK_RETURN || k == SDLK_KP_ENTER) && ui->confirm_sel == 0);
    bool no = (k == SDLK_n || k == SDLK_ESCAPE) || ((k == SDLK_RETURN || k == SDLK_KP_ENTER) && ui->confirm_sel != 0);
    if (!yes && !no) return;

    int kind = ui->confirm_kind;
    char path[UI_BROWSER_PATH_MAX];
    ui_input_copy_str(path, sizeof(path), ui->confirm_path);
    ui->confirm_kind = UI_CONFIRM_NONE;
    ui->confirm_path[0] = '\0';
    if (!yes) return;

    switch (kind) {
    case UI_CONFIRM_QUIT_DIRTY:
        *running = false;
        break;
    case UI_CONFIRM_NEW_DIRTY:
        ui_input_new_empty_song(doc, ui, module_path_buf, module_path_cap, module_path);
        break;
    case UI_CONFIRM_LOAD_DIRTY:
        ui_input_open_file_dialog(ui, UI_BROWSE_LOAD_S3M, ui_input_load_dialog_start_dir(ui, doc));
        break;
    case UI_CONFIRM_OVERWRITE_S3M:
        if (doc->data) {
            ui_input_save_and_reload(doc, path);
            if (doc->path[0]) {
                snprintf(module_path_buf, module_path_cap, "%s", doc->path);
                *module_path = module_path_buf;
            }
        }
        break;
    case UI_CONFIRM_OVERWRITE_WAV:
        if (doc->data) ui_input_export_wav_path(doc, ui, path);
        break;
    default:
        break;
    }
}

static void submit_prompt(int kind, int ins, const char *val, st3_doc_t *doc, ui_t *ui,
                          char *module_path_buf, size_t module_path_cap,
                          const char **module_path) {
    switch ((ui_input_kind_t)kind) {
    case UI_INPUT_SAVE_AS:
        if (doc->data) ui_input_request_save_as(doc, ui, val, module_path_buf, module_path_cap, module_path);
        break;
    case UI_INPUT_SONG_NAME:
        if (doc->data) {
            memset(doc->name, 0, sizeof(doc->name));
            snprintf(doc->name, sizeof(doc->name), "%.28s", val);
            st3_doc_set_header(doc);
            ui_input_sync_globals(doc);
        }
        break;
    case UI_INPUT_INS_NAME:
        if (doc->data) {
            st3_doc_set_instrument_name(doc, ins, val);
            ui_input_sync_instrument(doc, ins);
        }
        break;
    case UI_INPUT_LOAD:
        ui_input_load_module_path(val, doc, ui, module_path_buf, module_path_cap, module_path);
        break;
    case UI_INPUT_EXPORT_WAV:
        if (doc->data) ui_input_request_export_wav(doc, ui, val);
        break;
    case UI_INPUT_BEAT_ROWS:
        if (val[0] != '\0') {
            int v = atoi(val);
            if (v < 0) v = 0;
            if (v > 64) v = 64;
            ui->beat_rows = v;
            if (v == 0) ui_input_copy_str(ui->notice, sizeof(ui->notice), "Beat bars: off");
            else snprintf(ui->notice, sizeof(ui->notice), "Beat bars: every %d / %d rows", v, v * 4);
        }
        break;
    case UI_INPUT_INS_FILENAME:
        if (doc->data) {
            st3_doc_set_instrument_filename(doc, ins, val);
            ui_input_sync_instrument(doc, ins);
        }
        break;
    case UI_INPUT_SAVE_INS_HDR:
        if (doc->data) {
            if (st3_doc_save_sample_file(doc, ins, val, true) == 0) {
                snprintf(ui->notice, sizeof(ui->notice), "Saved instrument %02d", ins);
                if (ui->lib_browser.dir[0]) ui_browser_refresh(&ui->lib_browser);
            } else {
                snprintf(ui->notice, sizeof(ui->notice), "Failed to save instrument %02d", ins);
            }
        }
        break;
    case UI_INPUT_SAVE_INS_RAW:
        if (doc->data) {
            if (st3_doc_save_sample_file(doc, ins, val, false) == 0) {
                snprintf(ui->notice, sizeof(ui->notice), "Saved raw sample %02d", ins);
                if (ui->lib_browser.dir[0]) ui_browser_refresh(&ui->lib_browser);
            } else {
                snprintf(ui->notice, sizeof(ui->notice), "Failed to save raw sample %02d", ins);
            }
        }
        break;
    case UI_INPUT_LIB_CHDIR:
        if (ui_browser_chdir(&ui->lib_browser, val) == 0) {
            snprintf(ui->notice, sizeof(ui->notice), "Dir: %.60s", ui->lib_browser.dir);
        } else {
            ui_input_copy_str(ui->notice, sizeof(ui->notice), "Directory not found");
        }
        break;
    case UI_INPUT_EXCHANGE_INS:
    case UI_INPUT_SWAP_INS:
        if (doc->data) {
            int target = atoi(val);
            bool swap_pat = (kind == UI_INPUT_SWAP_INS);
            if (target >= 1 && target <= ST3DOC_MAX_INS &&
                st3_doc_exchange_instruments(doc, ins, target, swap_pat) == 0) {
                ui_input_reload_engine(doc);
                snprintf(ui->notice, sizeof(ui->notice), "%s ins %02d <-> %02d",
                         swap_pat ? "Swapped" : "Exchanged", ins, target);
            } else {
                ui_input_copy_str(ui->notice, sizeof(ui->notice), "Invalid target instrument (1..99)");
            }
        }
        break;
    case UI_INPUT_C4SPD_NOTE:
        if (doc->data) {
            uint8_t note = ui_parse_note_text(val);
            st3_ins_info_t info;
            if (note != ST3DOC_NOTE_NONE && st3_doc_get_instrument(doc, ins, &info) == 0 && info.type != 0u) {
                uint32_t ns = st3_doc_c2spd_for_note(info.c2spd, note);
                st3_doc_set_instrument_params(doc, ins, info.vol, ns, info.lbeg, info.lend, info.flags);
                ui_input_sync_instrument(doc, ins);
                snprintf(ui->notice, sizeof(ui->notice), "C4Spd -> %u", (unsigned)ns);
            } else {
                ui_input_copy_str(ui->notice, sizeof(ui->notice), "Invalid note (e.g. A-4, C#5)");
            }
        }
        break;
    case UI_INPUT_INS_NUM:
        if (doc->data) {
            st3_ins_info_t info;
            if (val[0] != '\0' && st3_doc_get_instrument(doc, ins, &info) == 0 && info.type != 0u) {
                uint32_t v = (uint32_t)strtoul(val, NULL, 10);
                if (ui->input_sub == UI_INS_NUM_VOL) {
                    if (v > 64u) v = 64u;
                    info.vol = (uint8_t)v;
                } else if (ui->input_sub == UI_INS_NUM_C2SPD) {
                    if (v < 1000u) v = 1000u;
                    if (v > 65535u) v = 65535u;
                    info.c2spd = v;
                } else if (ui->input_sub == UI_INS_NUM_LBEG) {
                    if (v > info.lend) v = info.lend;
                    info.lbeg = v;
                } else if (ui->input_sub == UI_INS_NUM_LEND) {
                    if (v > info.length) v = info.length;
                    info.lend = v;
                    if (info.lbeg > info.lend) info.lbeg = info.lend;
                }
                st3_doc_set_instrument_params(doc, ins, info.vol, info.c2spd, info.lbeg, info.lend, info.flags);
                ui_input_sync_instrument(doc, ins);
            }
        }
        break;
    case UI_INPUT_SETUP_INS_DIR:
        ui_input_copy_str(ui->cfg.ins_dir, sizeof(ui->cfg.ins_dir), val);
        if (val[0] && ui->lib_browser.dir[0]) ui_browser_chdir(&ui->lib_browser, val);
        snprintf(ui->setup_status, sizeof(ui->setup_status), "Instrument dir updated (S to save)");
        break;
    case UI_INPUT_SETUP_SONG_DIR:
        ui_input_copy_str(ui->cfg.song_dir, sizeof(ui->cfg.song_dir), val);
        snprintf(ui->setup_status, sizeof(ui->setup_status), "Song dir updated (S to save)");
        break;
    case UI_INPUT_SETUP_CHORD_NAME:
        if (ins >= 0 && ins < ST3_CHORD_COUNT) {
            ui_input_copy_str(ui->cfg.chords[ins].name, sizeof(ui->cfg.chords[ins].name), val);
            snprintf(ui->setup_status, sizeof(ui->setup_status), "Chord %d name updated (S to save)", ins + 1);
        }
        break;
    case UI_INPUT_SETUP_CHORD_NOTE: {
        int row = ins;
        int col = ui->input_sub;
        if (row >= 0 && row < ST3_CHORD_COUNT && col >= 0 && col < ST3_CHORD_NOTES) {
            int8_t semi = st3_chord_parse_note(val);
            if (semi >= -1 && semi <= 23) {
                ui->cfg.chords[row].notes[col] = semi;
                snprintf(ui->setup_status, sizeof(ui->setup_status),
                         "Chord %d note %d -> %s", row + 1, col + 1, st3_chord_note_name(semi));
            } else {
                ui_input_copy_str(ui->setup_status, sizeof(ui->setup_status),
                                  "Invalid chord note (C..B, C2..B2, or -)");
            }
        }
        break;
    }
    case UI_INPUT_NONE:
    default:
        break;
    }
}

void ui_input_handle_prompt_key(SDL_Keycode k, st3_doc_t *doc, ui_t *ui,
                                char *module_path_buf, size_t module_path_cap,
                                const char **module_path) {
    if (k == SDLK_ESCAPE) {
        ui_input_prompt_close(ui);
        return;
    }
    if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
        int kind = ui->input_kind;
        int ins = ui->input_ins;
        char val[256];
        snprintf(val, sizeof(val), "%s", ui->input_buf);
        ui_input_prompt_close(ui);
        submit_prompt(kind, ins, val, doc, ui, module_path_buf, module_path_cap, module_path);
        return;
    }
    if (k == SDLK_BACKSPACE) {
        size_t L = strlen(ui->input_buf);
        if (L) ui->input_buf[L - 1] = 0;
    }
}

void ui_input_handle_file_dialog_key(SDL_Keycode k, st3_doc_t *doc, ui_t *ui,
                                     char *module_path_buf, size_t module_path_cap,
                                     const char **module_path) {
    ui_browser_t *b = &ui->file_dialog;
    if (k == SDLK_ESCAPE) { b->open = false; return; }
    if (k == SDLK_UP) { ui_browser_move(b, -1, UI_DIALOG_VISIBLE_ROWS); return; }
    if (k == SDLK_DOWN) { ui_browser_move(b, 1, UI_DIALOG_VISIBLE_ROWS); return; }
    if (k == SDLK_PAGEUP) { ui_browser_move(b, -UI_DIALOG_VISIBLE_ROWS, UI_DIALOG_VISIBLE_ROWS); return; }
    if (k == SDLK_PAGEDOWN) { ui_browser_move(b, UI_DIALOG_VISIBLE_ROWS, UI_DIALOG_VISIBLE_ROWS); return; }
    if (k == SDLK_HOME) { ui_browser_move(b, -UI_BROWSER_MAX_ENTRIES, UI_DIALOG_VISIBLE_ROWS); return; }
    if (k == SDLK_END) { ui_browser_move(b, UI_BROWSER_MAX_ENTRIES, UI_DIALOG_VISIBLE_ROWS); return; }
    if (k == SDLK_BACKSPACE) { ui_browser_parent(b); return; }
    if (k == SDLK_r) { ui_browser_refresh(b); return; }
    if (k == SDLK_t) {
        int mode = b->mode;
        b->open = false;
        if (mode == UI_BROWSE_SAVE_S3M && doc->data) {
            ui_input_prompt_open(ui, UI_INPUT_SAVE_AS, 0, "Save module as",
                                 doc->path[0] ? doc->path : "module.s3m");
        } else if (mode == UI_BROWSE_EXPORT_WAV && doc->data) {
            char wav_name[128], init[256];
            ui_input_default_wav_filename(doc, wav_name, sizeof(wav_name));
            ui_input_join_dir_file(b->dir, wav_name, init, sizeof(init));
            ui_input_prompt_open(ui, UI_INPUT_EXPORT_WAV, 0, "Export WAV to", init);
        } else {
            ui_input_prompt_open(ui, UI_INPUT_LOAD, 0, "Load module", "");
        }
        return;
    }
    if (k == SDLK_n && (b->mode == UI_BROWSE_SAVE_S3M || b->mode == UI_BROWSE_EXPORT_WAV) && doc->data) {
        char init[256];
        if (b->mode == UI_BROWSE_EXPORT_WAV) {
            char wav_name[128];
            ui_input_default_wav_filename(doc, wav_name, sizeof(wav_name));
            ui_input_join_dir_file(b->dir, wav_name, init, sizeof(init));
            b->open = false;
            ui_input_prompt_open(ui, UI_INPUT_EXPORT_WAV, 0, "Export WAV to", init);
        } else {
            const char *base = doc->path[0] ? ui_path_basename(doc->path) : "module.s3m";
            ui_input_join_dir_file(b->dir, base, init, sizeof(init));
            b->open = false;
            ui_input_prompt_open(ui, UI_INPUT_SAVE_AS, 0, "Save module as", init);
        }
        return;
    }
    if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
        char picked[UI_BROWSER_PATH_MAX];
        if (ui_browser_enter(b, picked, sizeof(picked)) == 1) {
            int mode = b->mode;
            b->open = false;
            if (mode == UI_BROWSE_LOAD_S3M) {
                ui_input_load_module_path(picked, doc, ui, module_path_buf, module_path_cap, module_path);
            } else if (mode == UI_BROWSE_SAVE_S3M && doc->data) {
                ui_input_request_save_as(doc, ui, picked, module_path_buf, module_path_cap, module_path);
            } else if (mode == UI_BROWSE_EXPORT_WAV && doc->data) {
                ui_input_request_export_wav(doc, ui, picked);
            }
        }
    }
}

void ui_input_handle_menu_key(SDL_Keycode k, st3_doc_t *doc, ui_t *ui,
                              char *module_path_buf, size_t module_path_cap,
                              const char **module_path, bool *running) {
    if (ui->menu_sub == UI_MENU_SUB_FILE) {
        if (k == SDLK_ESCAPE || k == SDLK_LEFT) { ui->menu_sub = UI_MENU_SUB_NONE; return; }
        if (k == SDLK_UP) { ui->menu_sub_sel = (ui->menu_sub_sel + 5) % 6; return; }
        if (k == SDLK_DOWN) { ui->menu_sub_sel = (ui->menu_sub_sel + 1) % 6; return; }
        if (k == SDLK_l || (k == SDLK_RETURN && ui->menu_sub_sel == 0)) {
            ui->menu_open = false; ui->menu_sub = UI_MENU_SUB_NONE;
            ui_input_request_load(doc, ui); return;
        }
        if (k == SDLK_n || (k == SDLK_RETURN && ui->menu_sub_sel == 1)) {
            ui->menu_open = false; ui->menu_sub = UI_MENU_SUB_NONE;
            ui_input_request_new(doc, ui, module_path_buf, module_path_cap, module_path); return;
        }
        if (k == SDLK_w || (k == SDLK_RETURN && ui->menu_sub_sel == 2)) {
            ui->menu_open = false; ui->menu_sub = UI_MENU_SUB_NONE;
            if (doc->data) ui_input_open_file_dialog(ui, UI_BROWSE_SAVE_S3M, doc->path);
            return;
        }
        if (k == SDLK_s || (k == SDLK_RETURN && ui->menu_sub_sel == 3)) {
            ui->menu_open = false; ui->menu_sub = UI_MENU_SUB_NONE;
            if (doc->data) ui_input_save_and_reload(doc, doc->path);
            return;
        }
        if (k == SDLK_e || (k == SDLK_RETURN && ui->menu_sub_sel == 4)) {
            ui->menu_open = false; ui->menu_sub = UI_MENU_SUB_NONE;
            if (doc->data) ui_input_open_file_dialog(ui, UI_BROWSE_EXPORT_WAV, doc->path);
            return;
        }
        if (k == SDLK_q || (k == SDLK_RETURN && ui->menu_sub_sel == 5)) {
            ui->menu_open = false; ui->menu_sub = UI_MENU_SUB_NONE;
            ui_input_request_quit(doc, ui, running); return;
        }
        return;
    }
    if (ui->menu_sub == UI_MENU_SUB_PLAY) {
        if (k == SDLK_ESCAPE || k == SDLK_LEFT) { ui->menu_sub = UI_MENU_SUB_NONE; return; }
        if (k == SDLK_UP) { ui->menu_sub_sel = (ui->menu_sub_sel + 6) % 7; return; }
        if (k == SDLK_DOWN) { ui->menu_sub_sel = (ui->menu_sub_sel + 1) % 7; return; }
        if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
            int sel = ui->menu_sub_sel;
            ui->menu_open = false; ui->menu_sub = UI_MENU_SUB_NONE;
            st3_engine_state_t t;
            st3_engine_get_state(&t);
            switch (sel) {
            case 0: ui->page = UI_PAGE_INFO; if (!t.playing) st3_engine_play(0); break;
            case 1: st3_engine_play(0); break;
            case 2: st3_engine_stop(); break;
            case 3: st3_engine_play_pattern(ui->cur_pat, 0); break;
            case 4: st3_engine_play(t.order); break;
            case 5: {
                int row = ui->mark_set ? ui->mark_row : ui->cur_row;
                if (t.pattern_loop) st3_engine_play_pattern(ui->cur_pat, row);
                else st3_engine_play_at(t.order, row);
                break;
            }
            case 6:
                if (ui->mark_set && ui->mark_row == ui->cur_row && ui->mark_pat == ui->cur_pat) ui->mark_set = false;
                else { ui->mark_row = ui->cur_row; ui->mark_pat = ui->cur_pat; ui->mark_set = true; }
                break;
            default: break;
            }
        }
        return;
    }
    if (ui->menu_sub == UI_MENU_SUB_MISC) {
        if (k == SDLK_ESCAPE || k == SDLK_LEFT) { ui->menu_sub = UI_MENU_SUB_NONE; return; }
        if (k == SDLK_UP) { ui->menu_sub_sel = (ui->menu_sub_sel + 3) % 4; return; }
        if (k == SDLK_DOWN) { ui->menu_sub_sel = (ui->menu_sub_sel + 1) % 4; return; }
        if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
            int sel = ui->menu_sub_sel;
            ui->menu_open = false; ui->menu_sub = UI_MENU_SUB_NONE;
            switch (sel) {
            case 0:
                ui_input_reload_engine(doc);
                ui_input_copy_str(ui->notice, sizeof(ui->notice), "Reloaded sounds");
                break;
            case 1:
                ui_input_open_approx_length(doc, ui);
                break;
            case 2:
                if (doc->data) ui_input_prompt_open(ui, UI_INPUT_SONG_NAME, 0, "Song name", doc->name);
                break;
            case 3:
                if (doc->data) {
                    doc->master_vol ^= 0x80u;
                    st3_doc_set_header(doc);
                    ui_input_sync_header_opts(doc);
                }
                break;
            default: break;
            }
        }
        return;
    }

    if (k == SDLK_ESCAPE) { ui->menu_open = false; ui->menu_sub = UI_MENU_SUB_NONE; return; }
    if (k == SDLK_UP) { ui->menu_sel = (ui->menu_sel + 9) % 10; return; }
    if (k == SDLK_DOWN) { ui->menu_sel = (ui->menu_sel + 1) % 10; return; }
    if (k == SDLK_RIGHT && ui->menu_sel >= 0 && ui->menu_sel <= 2) {
        ui->menu_sub = ui->menu_sel + 1;
        ui->menu_sub_sel = 0;
        return;
    }
    /* Preserved quick-letter QoL hotkeys from main menu */
    if (k == SDLK_n) { ui->menu_open = false; ui_input_request_new(doc, ui, module_path_buf, module_path_cap, module_path); return; }
    if (k == SDLK_l) { ui->menu_open = false; ui_input_request_load(doc, ui); return; }
    if (k == SDLK_s) { ui->menu_open = false; if (doc->data) ui_input_save_and_reload(doc, doc->path); return; }
    if (k == SDLK_w) { ui->menu_open = false; if (doc->data) ui_input_open_file_dialog(ui, UI_BROWSE_SAVE_S3M, doc->path); return; }
    if (k == SDLK_e) { ui->menu_open = false; if (doc->data) ui_input_open_file_dialog(ui, UI_BROWSE_EXPORT_WAV, doc->path); return; }
    if (k == SDLK_q) { ui->menu_open = false; ui_input_request_quit(doc, ui, running); return; }

    if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
        switch (ui->menu_sel) {
        case 0: ui->menu_sub = UI_MENU_SUB_FILE; ui->menu_sub_sel = 0; break;
        case 1: ui->menu_sub = UI_MENU_SUB_PLAY; ui->menu_sub_sel = 0; break;
        case 2: ui->menu_sub = UI_MENU_SUB_MISC; ui->menu_sub_sel = 0; break;
        case 3: ui->menu_open = false; ui->page = UI_PAGE_STATUS; break;
        case 4: ui->menu_open = false; ui->page = UI_PAGE_SETUP; break;
        case 5: ui->menu_open = false; ui->page = UI_PAGE_ORDERS; break;
        case 6: ui->menu_open = false; ui->page = UI_PAGE_PATTERN; break;
        case 7: ui->menu_open = false; ui->page = UI_PAGE_INSTRUMENTS; break;
        case 8:
            ui->menu_open = false;
            ui->f4_return_to_f3 = false;
            ui_input_ensure_lib_browser(ui, doc);
            ui->page = UI_PAGE_LIBRARY;
            break;
        case 9:
            ui->menu_open = false;
            ui_input_open_context_help(ui);
            break;
        default: break;
        }
    }
}
