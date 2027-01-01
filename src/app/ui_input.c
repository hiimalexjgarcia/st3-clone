#include "app/ui_input_internal.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "engine/st3_engine.h"

void ui_input_copy_str(char *dst, size_t cap, const char *src) {
    if (!dst || cap == 0) return;
    if (!src) { dst[0] = '\0'; return; }
    size_t n = strlen(src);
    if (n >= cap) n = cap - 1u;
    memcpy(dst, src, n);
    dst[n] = '\0';
}

void ui_input_join_dir_file(const char *dir, const char *base, char *out, size_t cap) {
    if (!out || cap == 0) return;
    size_t dl = dir ? strlen(dir) : 0u;
    size_t bl = base ? strlen(base) : 0u;
    bool need_sep = (dl > 0u && dir[dl - 1u] != '/' && dir[dl - 1u] != '\\');
    char sep = '/';
#ifdef _WIN32
    sep = '\\';
#endif
    if (dl > 0u && dl + (need_sep ? 1u : 0u) + bl < cap) {
        memcpy(out, dir, dl);
        size_t pos = dl;
        if (need_sep) out[pos++] = sep;
        memcpy(out + pos, base, bl);
        out[pos + bl] = '\0';
    } else {
        ui_input_copy_str(out, cap, base ? base : "");
    }
}

void ui_input_default_ins_filename(const st3_doc_t *doc, int ins, bool with_header,
                                   uint8_t type, char *out, size_t cap) {
    st3_ins_info_t info;
    memset(&info, 0, sizeof(info));
    bool has = (doc && ins >= 1 && ins <= doc->ins_num && st3_doc_get_instrument(doc, ins, &info) == 0);
    const char *ext = !with_header ? ".raw" : (type >= 2u && type <= 7u) ? ".s3i" : ".smp";
    char stem[32];
    if (has && info.filename[0]) {
        ui_input_copy_str(stem, sizeof(stem), info.filename);
        char *dot = strrchr(stem, '.');
        if (dot) *dot = '\0';
        if (!stem[0]) snprintf(stem, sizeof(stem), "ins%02d", ins);
    } else {
        snprintf(stem, sizeof(stem), "ins%02d", ins);
    }
    snprintf(out, cap, "%s%s", stem, ext);
}

void ui_input_default_wav_filename(const st3_doc_t *doc, char *out, size_t cap) {
    const char *base = (doc && doc->path[0]) ? ui_path_basename(doc->path) : "";
    if (!base[0]) {
        ui_input_copy_str(out, cap, "module.wav");
        return;
    }
    size_t bl = strlen(base);
    if (bl >= 4u &&
        (base[bl - 4u] == '.') &&
        (base[bl - 3u] == 's' || base[bl - 3u] == 'S') &&
        (base[bl - 2u] == '3') &&
        (base[bl - 1u] == 'm' || base[bl - 1u] == 'M')) {
        size_t stem = bl - 4u;
        if (stem + 4u < cap) {
            memcpy(out, base, stem);
            memcpy(out + stem, ".wav", 5u);
            return;
        }
    }
    if (bl + 4u < cap) {
        memcpy(out, base, bl);
        memcpy(out + bl, ".wav", 5u);
    } else {
        ui_input_copy_str(out, cap, "module.wav");
    }
}

bool ui_input_file_exists(const char *path) {
    if (!path || !path[0]) return false;
    FILE *f = fopen(path, "rb");
    if (!f) return false;
    fclose(f);
    return true;
}

void ui_input_prompt_open(ui_t *ui, int kind, int ins, const char *prompt, const char *initial) {
    ui->input_active = true;
    ui->input_skip_text = true;
    ui->input_kind = kind;
    ui->input_ins = ins;
    ui_input_copy_str(ui->input_prompt, sizeof(ui->input_prompt), prompt);
    ui_input_copy_str(ui->input_buf, sizeof(ui->input_buf), initial);
    if (!ui->text_input_on) {
        ui->text_input_on = true;
        SDL_StartTextInput();
    }
}

void ui_input_prompt_close(ui_t *ui) {
    ui->input_active = false;
    ui->input_skip_text = true;
    ui->input_buf[0] = '\0';
}

void ui_input_sync_text_mode(const st3_doc_t *doc, ui_t *ui) {
    bool want = (ui->confirm_kind == UI_CONFIRM_NONE && !ui->length_modal_open) &&
                (ui->input_active || (!ui->file_dialog.open && !ui->menu_open &&
                                      ui_inline_field(doc, ui) != UI_INLINE_NONE));
    if (want && !ui->text_input_on) {
        ui->text_input_on = true;
        ui->input_skip_text = true;
        SDL_StartTextInput();
    } else if (!want && ui->text_input_on) {
        ui->text_input_on = false;
        ui->input_skip_text = false;
        SDL_StopTextInput();
    }
}

void ui_input_open_confirm(ui_t *ui, int kind, const char *msg, const char *path) {
    ui->confirm_kind = kind;
    ui->confirm_sel = 1; /* Default to No for safety */
    ui_input_copy_str(ui->confirm_msg, sizeof(ui->confirm_msg), msg);
    ui_input_copy_str(ui->confirm_path, sizeof(ui->confirm_path), path);
}

void ui_input_open_file_dialog(ui_t *ui, int mode, const char *start_dir) {
    ui_browser_init(&ui->file_dialog, mode, start_dir);
    ui->file_dialog.open = true;
}

const char *ui_input_load_dialog_start_dir(const ui_t *ui, const st3_doc_t *doc) {
    if (ui->cfg.song_dir[0]) return ui->cfg.song_dir;
    return (doc && doc->path[0]) ? doc->path : NULL;
}

void ui_input_ensure_lib_browser(ui_t *ui, const st3_doc_t *doc) {
    if (!ui->lib_browser.dir[0]) {
        const char *start = ui->cfg.ins_dir[0] ? ui->cfg.ins_dir
                          : (doc && doc->path[0]) ? doc->path : NULL;
        ui_browser_init(&ui->lib_browser, UI_BROWSE_SAMPLES, start);
    }
}

void ui_input_open_context_help(ui_t *ui) {
    ui->help_prev_page = ui->page;
    switch (ui->page) {
    case UI_PAGE_ORDERS:      ui->help_page = UI_HELP_F1; break;
    case UI_PAGE_PATTERN:     ui->help_page = UI_HELP_F2_EFFECTS; break;
    case UI_PAGE_INSTRUMENTS:
    case UI_PAGE_LIBRARY:     ui->help_page = UI_HELP_F3_F4; break;
    default:                  ui->help_page = UI_HELP_GLOBAL; break;
    }
    ui->page = UI_PAGE_HELP;
}

void ui_input_open_approx_length(st3_doc_t *doc, ui_t *ui) {
    st3_engine_stop(); /* WHATSNEW.321: Approximate Length stops playback */
    memset(&ui->length_info, 0, sizeof(ui->length_info));
    if (doc && doc->data) {
        st3_doc_approx_length(doc, &ui->length_info);
    }
    ui->length_modal_open = true;
}

void ui_input_new_empty_song(st3_doc_t *doc, ui_t *ui,
                             char *module_path_buf, size_t module_path_cap,
                             const char **module_path) {
    st3_doc_t nd = {0};
    if (st3_doc_new_empty(&nd) == 0) {
        st3_doc_free(doc);
        *doc = nd;
        st3_engine_load_s3m_mem(doc->data, doc->len);
        snprintf(module_path_buf, module_path_cap, "%s", "untitled.s3m");
        *module_path = module_path_buf;
        ui_reset_for_module(ui);
    }
}

void ui_input_reload_engine_preserve(st3_doc_t *doc, bool preserve_pos) {
    if (!doc) return;
    st3_engine_state_t st;
    st3_engine_get_state(&st);
    int ord = st.order, pat = st.pattern, row = st.row;
    bool playing = st.playing;
    bool pat_loop = st.pattern_loop;
    if (st3_doc_write_back(doc) != 0) return;
    if (st3_engine_load_s3m_mem(doc->data, doc->len) != 0) return;
    if (preserve_pos && doc->pat_num > 0) {
        if (playing && pat_loop) st3_engine_play_pattern(pat, row);
        else if (playing) st3_engine_play_at(ord, row);
        else st3_engine_goto(ord, row);
    }
}

void ui_input_reload_engine(st3_doc_t *doc) {
    ui_input_reload_engine_preserve(doc, true);
}

void ui_input_save_and_reload(st3_doc_t *doc, const char *path) {
    if (!doc || !doc->data || !path) return;
    st3_engine_state_t st;
    st3_engine_get_state(&st);
    if (st3_doc_save_file(doc, path) == 0 && !st.module_loaded) {
        st3_engine_load_s3m_mem(doc->data, doc->len);
    }
}

void ui_input_sync_pattern(st3_doc_t *doc, int pat) {
    if (!doc || !doc->patterns || pat < 0 || pat >= doc->pat_num) return;
    uint8_t *packed = NULL;
    size_t plen = 0;
    if (st3_doc_encode_pattern(doc, pat, &packed, &plen) != 0) {
        ui_input_reload_engine(doc);
        return;
    }
    int rc = st3_engine_patch_pattern(pat, packed, plen);
    free(packed);
    if (rc != 0) ui_input_reload_engine(doc);
}

void ui_input_sync_orders(st3_doc_t *doc) {
    if (!doc || !doc->data) return;
    if (st3_engine_patch_orders(doc->orders, doc->ord_num) != 0) {
        ui_input_reload_engine(doc);
    }
}

void ui_input_sync_globals(st3_doc_t *doc) {
    if (!doc || !doc->data) return;
    if (st3_engine_patch_globals(doc->init_speed, doc->init_tempo, doc->global_vol, doc->name) != 0) {
        ui_input_reload_engine(doc);
    }
}

void ui_input_sync_header_opts(st3_doc_t *doc) {
    if (!doc || !doc->data) return;
    if (st3_engine_patch_header_opts(doc->master_vol, doc->flags, doc->ultraclick) != 0) {
        ui_input_reload_engine(doc);
    }
}

void ui_input_sync_channels(st3_doc_t *doc) {
    if (!doc || !doc->data) return;
    if (st3_engine_patch_channels(doc->channels, doc->has_default_pan, doc->default_pan) != 0) {
        ui_input_reload_engine(doc);
    }
}

void ui_input_sync_instrument(st3_doc_t *doc, int ins1) {
    if (!doc || !doc->data || ins1 < 1 || ins1 > doc->ins_num) return;
    st3_ins_info_t info;
    if (st3_doc_get_instrument(doc, ins1, &info) != 0) {
        ui_input_reload_engine(doc);
        return;
    }
    if (info.type == 0u) return;
    int rc = -1;
    if (info.type == 1) {
        rc = st3_engine_patch_instrument_pcm(ins1, info.vol, info.c2spd, info.lbeg, info.lend, info.flags, info.name);
    } else if (info.type >= 2 && info.type <= 7) {
        rc = st3_engine_patch_instrument_adlib(ins1, info.vol, info.c2spd, info.adlib, info.name);
    }
    if (rc != 0) ui_input_reload_engine(doc);
}

void ui_input_reinit_audio_and_reload(st3_doc_t *doc, ui_t *ui) {
    st3_engine_state_t st;
    st3_engine_get_state(&st);
    int ord = st.order, pat = st.pattern, row = st.row;
    bool playing = st.playing;
    bool pat_loop = st.pattern_loop;
    if (st3_engine_reinit(ui->cfg.mix_rate, ui->cfg.mix_buffer_frames, ui->cfg.soundcard) != 0) {
        snprintf(ui->setup_status, sizeof(ui->setup_status), "Audio reinit failed: %s", st3_engine_last_error());
        return;
    }
    if (doc && doc->data) {
        if (st3_doc_write_back(doc) == 0 && st3_engine_load_s3m_mem(doc->data, doc->len) == 0) {
            if (playing && pat_loop) st3_engine_play_pattern(pat, row);
            else if (playing) st3_engine_play_at(ord, row);
            else st3_engine_goto(ord, row);
        }
    }
}

void ui_input_export_wav_path(st3_doc_t *doc, ui_t *ui, const char *path) {
    if (!doc || !doc->data || !path || !path[0]) {
        ui_input_copy_str(ui->notice, sizeof(ui->notice), "WAV export cancelled (invalid path)");
        return;
    }
    st3_engine_state_t st;
    st3_engine_get_state(&st);
    if (!st.module_loaded) {
        if (st3_doc_write_back(doc) != 0 || st3_engine_load_s3m_mem(doc->data, doc->len) != 0) {
            ui_input_copy_str(ui->notice, sizeof(ui->notice), "WAV export failed: module load error");
            return;
        }
        st3_engine_get_state(&st);
    }
    int rate = st.mix_rate > 0 ? st.mix_rate : 44100;
    if (st3_engine_render_wav(path, rate, 300) == 0) {
        char msg[128];
        snprintf(msg, sizeof(msg), "Exported WAV: %.48s (%.32s)",
                 ui_path_basename(path), st3_engine_last_error());
        ui_input_copy_str(ui->notice, sizeof(ui->notice), msg);
    } else {
        char msg[128];
        snprintf(msg, sizeof(msg), "WAV export failed: %.64s", st3_engine_last_error());
        ui_input_copy_str(ui->notice, sizeof(ui->notice), msg);
    }
}

void ui_input_load_module_path(const char *val, st3_doc_t *doc, ui_t *ui,
                               char *module_path_buf, size_t module_path_cap,
                               const char **module_path) {
    if (!val || !val[0]) return;
    st3_doc_t nd = {0};
    if (st3_doc_load_file(&nd, val) == 0 && st3_engine_load_s3m_file(val) == 0) {
        st3_doc_free(doc);
        *doc = nd;
        snprintf(module_path_buf, module_path_cap, "%s", val);
        *module_path = module_path_buf;
        ui_reset_for_module(ui);
    } else {
        st3_doc_free(&nd);
    }
}

void ui_input_request_quit(const st3_doc_t *doc, ui_t *ui, bool *running) {
    if (doc && doc->dirty) ui_input_open_confirm(ui, UI_CONFIRM_QUIT_DIRTY, "Quit without saving changes?", "");
    else *running = false;
}

void ui_input_request_new(st3_doc_t *doc, ui_t *ui,
                          char *module_path_buf, size_t module_path_cap,
                          const char **module_path) {
    if (doc && doc->dirty) {
        ui_input_open_confirm(ui, UI_CONFIRM_NEW_DIRTY, "Clear song (discard unsaved changes)?", "");
    } else {
        ui_input_new_empty_song(doc, ui, module_path_buf, module_path_cap, module_path);
    }
}

void ui_input_request_load(const st3_doc_t *doc, ui_t *ui) {
    if (doc && doc->dirty) {
        ui_input_open_confirm(ui, UI_CONFIRM_LOAD_DIRTY, "Load module (discard unsaved changes)?", "");
    } else {
        ui_input_open_file_dialog(ui, UI_BROWSE_LOAD_S3M, ui_input_load_dialog_start_dir(ui, doc));
    }
}

void ui_input_request_save_as(st3_doc_t *doc, ui_t *ui, const char *path,
                              char *module_path_buf, size_t module_path_cap,
                              const char **module_path) {
    if (!doc || !doc->data || !path || !path[0]) return;
    if (ui_input_file_exists(path) && strcmp(path, doc->path) != 0) {
        ui_input_open_confirm(ui, UI_CONFIRM_OVERWRITE_S3M, "Overwrite existing S3M file?", path);
        return;
    }
    ui_input_save_and_reload(doc, path);
    if (doc->path[0]) {
        snprintf(module_path_buf, module_path_cap, "%s", doc->path);
        *module_path = module_path_buf;
    }
}

void ui_input_request_export_wav(st3_doc_t *doc, ui_t *ui, const char *path) {
    if (!doc || !doc->data || !path || !path[0]) return;
    if (ui_input_file_exists(path)) {
        ui_input_open_confirm(ui, UI_CONFIRM_OVERWRITE_WAV, "Overwrite existing WAV file?", path);
        return;
    }
    ui_input_export_wav_path(doc, ui, path);
}

static bool handle_global_ctrl_key(SDL_Keycode k, bool shift, st3_doc_t *doc, ui_t *ui,
                                   char *module_path_buf, size_t module_path_cap,
                                   const char **module_path) {
    if (shift && k == SDLK_m) {
        st3_engine_clear_mutes();
        ui_input_copy_str(ui->notice, sizeof(ui->notice), "All channels unmuted");
        return true;
    }
    if (ui->page == UI_PAGE_PATTERN && doc->data) {
        if (!shift && k == SDLK_d) {
            int np = st3_doc_clone_pattern(doc, ui->cur_pat);
            if (np >= 0) {
                ui->cur_pat = np;
                ui->cur_row = 0;
                ui->top_row = 0;
                ui->blk_active = false;
                ui_input_reload_engine(doc);
                ui_input_copy_str(ui->notice, sizeof(ui->notice), "Cloned pattern");
            }
            return true;
        }
        if (!shift && (k == SDLK_RETURN || k == SDLK_KP_ENTER)) {
            ui_pattern_snapshot_save(doc, ui);
            ui_input_copy_str(ui->notice, sizeof(ui->notice), "Stored pattern to undo buffer");
            return true;
        }
        if (!shift && k == SDLK_BACKSPACE) {
            if (ui_pattern_snapshot_restore(doc, ui) == 0) {
                ui_input_sync_pattern(doc, ui->cur_pat);
                ui_input_copy_str(ui->notice, sizeof(ui->notice), "Restored pattern from undo buffer");
            } else {
                ui_input_copy_str(ui->notice, sizeof(ui->notice), "Undo buffer empty");
            }
            return true;
        }
    }
    if (k == SDLK_w) {
        if (doc->data) ui_input_open_file_dialog(ui, UI_BROWSE_SAVE_S3M, doc->path);
        return true;
    }
    if (k == SDLK_e) {
        if (doc->data) ui_input_open_file_dialog(ui, UI_BROWSE_EXPORT_WAV, doc->path);
        return true;
    }
    if (k == SDLK_r) {
        ui_input_request_load(doc, ui);
        return true;
    }
    if (k == SDLK_n && !shift) {
        ui_input_request_new(doc, ui, module_path_buf, module_path_cap, module_path);
        return true;
    }
    if (k == SDLK_n && shift) {
        if (doc->data) ui_input_prompt_open(ui, UI_INPUT_SONG_NAME, 0, "Song name", doc->name);
        return true;
    }
    if (k == SDLK_p) {
        ui_input_open_approx_length(doc, ui);
        return true;
    }
    if (k == SDLK_t && !shift) {
        if (ui->info_bottom_mode == UI_INFO_BOTTOM_TRACK5) ui->info_bottom_mode = UI_INFO_BOTTOM_TRACK8;
        else if (ui->info_bottom_mode == UI_INFO_BOTTOM_TRACK8) ui->info_bottom_mode = UI_INFO_BOTTOM_TRACK18;
        else ui->info_bottom_mode = UI_INFO_BOTTOM_TRACK5;
        return true;
    }
    if (shift && k == SDLK_s) {
        if (doc->data) ui_input_open_file_dialog(ui, UI_BROWSE_SAVE_S3M, doc->path);
        return true;
    }
    if (k == SDLK_s) {
        if (doc->data) ui_input_save_and_reload(doc, doc->path);
        return true;
    }
    if (k == SDLK_z && !shift) {
        int uk = ui_apply_undo(doc, ui, false);
        if (uk == U_CELL) ui_input_sync_pattern(doc, ui->cur_pat);
        else if (uk == U_ORDER) ui_input_sync_orders(doc);
        else if (uk == U_GLOB) ui_input_sync_globals(doc);
        return true;
    }
    if (k == SDLK_y || (shift && k == SDLK_z)) {
        int uk = ui_apply_undo(doc, ui, true);
        if (uk == U_CELL) ui_input_sync_pattern(doc, ui->cur_pat);
        else if (uk == U_ORDER) ui_input_sync_orders(doc);
        else if (uk == U_GLOB) ui_input_sync_globals(doc);
        return true;
    }
    return false;
}

static bool handle_global_fkey(SDL_Keycode k, bool ctrl, bool alt, bool shift, st3_doc_t *doc, ui_t *ui) {
    switch (k) {
    case SDLK_F1:
        if (alt && !ctrl) st3_engine_toggle_mute(0);
        else ui->page = UI_PAGE_ORDERS;
        return true;
    case SDLK_F2:
        if (alt && !ctrl) st3_engine_toggle_mute(1);
        else ui->page = UI_PAGE_PATTERN;
        return true;
    case SDLK_F3:
        if (alt && !ctrl) st3_engine_toggle_mute(2);
        else ui->page = UI_PAGE_INSTRUMENTS;
        return true;
    case SDLK_F4:
        if (alt && !ctrl) { st3_engine_toggle_mute(3); return true; }
        ui->f4_return_to_f3 = false;
        ui_input_ensure_lib_browser(ui, doc);
        ui->page = UI_PAGE_LIBRARY;
        return true;
    case SDLK_F5:
        if (alt && !ctrl) { st3_engine_toggle_mute(4); return true; }
        ui->page = UI_PAGE_INFO;
        {
            st3_engine_state_t t;
            st3_engine_get_state(&t);
            if (shift || !t.playing) st3_engine_play(0);
        }
        return true;
    case SDLK_F6: {
        if (alt && !ctrl) { st3_engine_toggle_mute(5); return true; }
        st3_engine_state_t t;
        st3_engine_get_state(&t);
        if (shift) st3_engine_play(t.order);
        else st3_engine_play_pattern(ui->cur_pat, 0);
        return true;
    }
    case SDLK_F7:
        if (alt && !ctrl) { st3_engine_toggle_mute(6); return true; }
        if (shift) {
            if (ui->mark_set && ui->mark_row == ui->cur_row && ui->mark_pat == ui->cur_pat) ui->mark_set = false;
            else { ui->mark_row = ui->cur_row; ui->mark_pat = ui->cur_pat; ui->mark_set = true; }
        } else {
            st3_engine_state_t t;
            st3_engine_get_state(&t);
            int row = ui->mark_set ? ui->mark_row : ui->cur_row;
            if (t.pattern_loop) st3_engine_play_pattern(ui->cur_pat, row);
            else st3_engine_play_at(t.order, row);
        }
        return true;
    case SDLK_F8:
        if (alt && !ctrl) {
            st3_engine_toggle_mute(7);
        } else if (shift) {
            ui_input_reload_engine(doc);
            ui_input_copy_str(ui->notice, sizeof(ui->notice), "Reloaded sounds");
        } else {
            st3_engine_stop();
        }
        return true;
    case SDLK_F9:
        if (alt && !ctrl) st3_engine_toggle_mute(ui->cur_ch);
        else ui->page = shift ? UI_PAGE_SETUP : UI_PAGE_STATUS;
        return true;
    case SDLK_F10:
        if (alt && !ctrl) st3_engine_solo_channel(ui->cur_ch);
        else if (ui->page == UI_PAGE_HELP) {
            if (ui->help_page == UI_HELP_F2_EFFECTS) ui->help_page = UI_HELP_F2_KEYS1;
            else if (ui->help_page == UI_HELP_F2_KEYS1) ui->help_page = UI_HELP_F2_KEYS2;
            else ui->page = ui->help_prev_page;
        } else {
            ui_input_open_context_help(ui);
        }
        return true;
    case SDLK_F11:
        if (ui->base_oct > 0) ui->base_oct--;
        return true;
    case SDLK_F12:
        if (ui->base_oct < 7) ui->base_oct++;
        return true;
    default:
        return false;
    }
}

static void handle_keydown_event(const SDL_Event *e, st3_doc_t *doc, ui_t *ui,
                                 char *module_path_buf, size_t module_path_cap,
                                 const char **module_path, bool *running) {
    ui->notice[0] = '\0';

    SDL_Keymod mod = e->key.keysym.mod;
    bool ctrl = (mod & KMOD_CTRL) != 0;
    bool alt = (mod & KMOD_ALT) != 0;
    bool shift = (mod & KMOD_SHIFT) != 0;
    SDL_Keycode k = e->key.keysym.sym;
    int nib = ui_hex_nibble(k, mod);
    if (!(ui->page == UI_PAGE_PATTERN && alt && !ctrl && (k == SDLK_z || k == SDLK_x))) {
        ui->alt_repeat_key = 0;
    }

    if (ui->confirm_kind != UI_CONFIRM_NONE) {
        ui_input_handle_confirm_key(k, doc, ui, module_path_buf, module_path_cap, module_path, running);
        return;
    }
    if (ui->length_modal_open) {
        if (k == SDLK_ESCAPE || k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) {
            ui->length_modal_open = false;
        }
        return;
    }
    if (ctrl && k == SDLK_q) {
        ui_input_request_quit(doc, ui, running);
        return;
    }
    if (ui->input_active) {
        ui_input_handle_prompt_key(k, doc, ui, module_path_buf, module_path_cap, module_path);
        return;
    }
    if (ui->file_dialog.open) {
        ui_input_handle_file_dialog_key(k, doc, ui, module_path_buf, module_path_cap, module_path);
        return;
    }
    if (ctrl && !alt && handle_global_ctrl_key(k, shift, doc, ui, module_path_buf, module_path_cap, module_path)) {
        ui->input_skip_text = true;
        return;
    }
    if (ui->page == UI_PAGE_INSTRUMENTS && ui->f3_text_view) {
        ui_input_handle_instruments_text_view_key(k, ctrl, alt, doc, ui);
        return;
    }
    if (ui->menu_open) {
        ui_input_handle_menu_key(k, doc, ui, module_path_buf, module_path_cap, module_path, running);
        return;
    }
    if (k == SDLK_ESCAPE) {
        if (ui->page == UI_PAGE_HELP) {
            ui->page = ui->help_prev_page;
            return;
        }
        ui->menu_open = true;
        ui->menu_sel = 0;
        ui->menu_sub = UI_MENU_SUB_NONE;
        ui->menu_sub_sel = 0;
        return;
    }
    if (handle_global_fkey(k, ctrl, alt, shift, doc, ui)) {
        ui->input_skip_text = true;
        return;
    }

    switch (ui->page) {
    case UI_PAGE_ORDERS:      ui_input_handle_orders_key(k, ctrl, alt, shift, nib, doc, ui); break;
    case UI_PAGE_PATTERN:     ui_input_handle_pattern_key(k, ctrl, alt, shift, nib, doc, ui); break;
    case UI_PAGE_INSTRUMENTS: ui_input_handle_instruments_key(k, ctrl, alt, shift, nib, doc, ui); break;
    case UI_PAGE_LIBRARY:     ui_input_handle_library_key(k, ctrl, alt, shift, doc, ui); break;
    case UI_PAGE_INFO:        ui_input_handle_info_key(k, ctrl, alt, shift, doc, ui); break;
    case UI_PAGE_SETUP:       ui_input_handle_setup_key(k, ctrl, alt, shift, doc, ui); break;
    case UI_PAGE_STATUS:      ui_input_handle_status_key(k, ctrl, alt, shift, doc, ui); break;
    case UI_PAGE_HELP:        ui_input_handle_help_key(k, ctrl, alt, shift, doc, ui); break;
    default: break;
    }
}

void ui_handle_event(const SDL_Event *e, st3_doc_t *doc, ui_t *ui,
                     char *module_path_buf, size_t module_path_cap,
                     const char **module_path, bool *running) {
    if (e->type == SDL_QUIT) {
        *running = false;
        return;
    }
    if (e->type == SDL_TEXTINPUT) {
        ui_input_handle_text(e, doc, ui);
        return;
    }
    if (e->type != SDL_KEYDOWN) return;
    handle_keydown_event(e, doc, ui, module_path_buf, module_path_cap, module_path, running);
    ui_input_sync_text_mode(doc, ui);
}

void ui_end_frame_events(ui_t *ui) {
    ui->input_skip_text = false;
}
