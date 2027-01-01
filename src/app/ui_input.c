#include "app/ui_input.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "app/ui_grid.h"
#include "engine/st3_engine.h"

static void copy_str_trunc(char *dst, size_t cap, const char *src) {
    if (!dst || cap == 0) return;
    if (!src) { dst[0] = '\0'; return; }
    size_t n = strlen(src);
    if (n >= cap) n = cap - 1u;
    memcpy(dst, src, n);
    dst[n] = '\0';
}

static void prompt_open(ui_t *ui, int kind, int ins, const char *prompt, const char *initial) {
    ui->input_active = true;
    ui->input_skip_text = true;
    ui->input_kind = kind;
    ui->input_ins = ins;
    copy_str_trunc(ui->input_prompt, sizeof(ui->input_prompt), prompt);
    copy_str_trunc(ui->input_buf, sizeof(ui->input_buf), initial);
    SDL_StartTextInput();
}

static void prompt_close(ui_t *ui) {
    ui->input_active = false;
    ui->input_skip_text = false;
    ui->input_buf[0] = '\0';
    SDL_StopTextInput();
}

static void open_file_dialog(ui_t *ui, int mode, const char *start_dir) {
    ui_browser_init(&ui->file_dialog, mode, start_dir);
    ui->file_dialog.open = true;
}

static void ensure_lib_browser(ui_t *ui, const st3_doc_t *doc) {
    if (!ui->lib_browser.dir[0]) {
        ui_browser_init(&ui->lib_browser, UI_BROWSE_SAMPLES,
                        (doc && doc->path[0]) ? doc->path : NULL);
    }
}

static void new_empty_song(st3_doc_t *doc, ui_t *ui,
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

static void reload_engine_preserve(st3_doc_t *doc, bool preserve_pos) {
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

static void reload_engine(st3_doc_t *doc) {
    reload_engine_preserve(doc, true);
}

static void save_and_reload(st3_doc_t *doc, const char *path) {
    if (!doc || !doc->data || !path) return;
    st3_engine_state_t st;
    st3_engine_get_state(&st);
    if (st3_doc_save_file(doc, path) == 0 && !st.module_loaded) {
        st3_engine_load_s3m_mem(doc->data, doc->len);
    }
}

static void sync_pattern(st3_doc_t *doc, int pat) {
    if (!doc || !doc->patterns || pat < 0 || pat >= doc->pat_num) return;
    uint8_t *packed = NULL;
    size_t plen = 0;
    if (st3_doc_encode_pattern(doc, pat, &packed, &plen) != 0) {
        reload_engine(doc);
        return;
    }
    int rc = st3_engine_patch_pattern(pat, packed, plen);
    free(packed);
    if (rc != 0) reload_engine(doc);
}

static void sync_orders(st3_doc_t *doc) {
    if (!doc || !doc->data) return;
    if (st3_engine_patch_orders(doc->orders, doc->ord_num) != 0) {
        reload_engine(doc);
    }
}

static void sync_globals(st3_doc_t *doc) {
    if (!doc || !doc->data) return;
    if (st3_engine_patch_globals(doc->init_speed, doc->init_tempo, doc->global_vol, doc->name) != 0) {
        reload_engine(doc);
    }
}

static void sync_header_opts(st3_doc_t *doc) {
    if (!doc || !doc->data) return;
    if (st3_engine_patch_header_opts(doc->master_vol, doc->flags, doc->ultraclick) != 0) {
        reload_engine(doc);
    }
}

static void sync_channels(st3_doc_t *doc) {
    if (!doc || !doc->data) return;
    if (st3_engine_patch_channels(doc->channels, doc->has_default_pan, doc->default_pan) != 0) {
        reload_engine(doc);
    }
}

static uint8_t cycle_st3_channel(uint8_t cur, int dir) {
    static const uint8_t VALID[26] = {
        255,
        0, 1, 2, 3, 4, 5, 6, 7,
        8, 9, 10, 11, 12, 13, 14, 15,
        16, 17, 18, 19, 20, 21, 22, 23, 24,
    };
    int idx = 0;
    for (int i = 0; i < 26; i++) {
        if (VALID[i] == cur) { idx = i; break; }
    }
    idx = (idx + dir + 26) % 26;
    return VALID[idx];
}

static void adjust_f1_value(st3_doc_t *doc, ui_t *ui, int dir) {
    if (!doc || !doc->data) return;
    if (ui->f1_zone == F1_ZONE_ORDERS) {
        if (ui->ord_row < 0 || ui->ord_row >= doc->ord_num) return;
        uint8_t before = doc->orders[ui->ord_row];
        uint8_t after = (dir < 0) ? 255u : 254u;
        if (before != after) {
            undo_t u = {.kind = U_ORDER, .a = ui->ord_row, .b = 0, .c = 0, .d = 0, .before = before, .after = after};
            ui_undo_push(ui, u);
            doc->orders[ui->ord_row] = after;
            doc->dirty = true;
            sync_orders(doc);
        }
        return;
    }
    if (ui->f1_zone == F1_ZONE_CHANNELS) {
        int ch = ui->f1_ch_row;
        if (ch < 0 || ch >= 32) return;
        if (!ui->f1_ch_pan) {
            doc->channels[ch] = cycle_st3_channel(doc->channels[ch], dir);
            st3_doc_set_header(doc);
            sync_channels(doc);
        } else {
            int p = (doc->has_default_pan && (doc->default_pan[ch] & 0x20u))
                  ? (int)(doc->default_pan[ch] & 0x0Fu) : 7;
            p += dir;
            if (p < 0) p = 0;
            if (p > 15) p = 15;
            doc->has_default_pan = true;
            doc->default_pan[ch] = (uint8_t)(0x20u | (uint8_t)p);
            doc->dirty = true;
            sync_channels(doc);
        }
        return;
    }
    if (ui->f1_zone == F1_ZONE_GLOBALS) {
        switch (ui->f1_var_row) {
        case 0: { /* Tempo */
            uint8_t before = doc->init_tempo;
            int v = (int)before + dir;
            if (v < 32) v = 32;
            if (v > 255) v = 255;
            if ((uint8_t)v != before) {
                undo_t u = {.kind = U_GLOB, .a = 1, .b = 0, .c = 0, .d = 0, .before = before, .after = (uint8_t)v};
                ui_undo_push(ui, u);
                doc->init_tempo = (uint8_t)v;
                st3_doc_set_header(doc);
                sync_globals(doc);
            }
            break;
        }
        case 1: { /* Speed */
            uint8_t before = doc->init_speed;
            int v = (int)before + dir;
            if (v < 1) v = 1;
            if (v > 255) v = 255;
            if ((uint8_t)v != before) {
                undo_t u = {.kind = U_GLOB, .a = 0, .b = 0, .c = 0, .d = 0, .before = before, .after = (uint8_t)v};
                ui_undo_push(ui, u);
                doc->init_speed = (uint8_t)v;
                st3_doc_set_header(doc);
                sync_globals(doc);
            }
            break;
        }
        case 2: { /* GlobalVol */
            uint8_t before = doc->global_vol;
            int v = (int)before + dir;
            if (v < 0) v = 0;
            if (v > 64) v = 64;
            if ((uint8_t)v != before) {
                undo_t u = {.kind = U_GLOB, .a = 2, .b = 0, .c = 0, .d = 0, .before = before, .after = (uint8_t)v};
                ui_undo_push(ui, u);
                doc->global_vol = (uint8_t)v;
                st3_doc_set_header(doc);
                sync_globals(doc);
            }
            break;
        }
        case 3: { /* MasterVol (0x10..0x7F preserving stereo bit 0x80) */
            int mv = (int)(doc->master_vol & 0x7Fu) + dir;
            if (mv < 0x10) mv = 0x10;
            if (mv > 0x7F) mv = 0x7F;
            doc->master_vol = (uint8_t)((doc->master_vol & 0x80u) | (uint8_t)mv);
            st3_doc_set_header(doc);
            sync_header_opts(doc);
            break;
        }
        case 4: doc->flags ^= 8u;  st3_doc_set_header(doc); sync_header_opts(doc); break;
        case 5: doc->flags ^= 16u; st3_doc_set_header(doc); sync_header_opts(doc); break;
        case 6: doc->flags ^= 64u; st3_doc_set_header(doc); sync_header_opts(doc); break;
        case 7: ui->mod_edit_mode = !ui->mod_edit_mode; break;
        case 8: { /* UltraClick 16 -> 24 -> 32 */
            int idx = (doc->ultraclick == 24) ? 1 : (doc->ultraclick == 32) ? 2 : 0;
            idx = (idx + dir + 3) % 3;
            doc->ultraclick = (uint8_t)(idx == 0 ? 16 : idx == 1 ? 24 : 32);
            st3_doc_set_header(doc);
            reload_engine(doc);
            break;
        }
        case 9:
            doc->master_vol ^= 0x80u;
            st3_doc_set_header(doc);
            sync_header_opts(doc);
            break;
        default:
            break;
        }
    }
}

static void sync_instrument(st3_doc_t *doc, int ins1) {
    if (!doc || !doc->data || ins1 < 1 || ins1 > doc->ins_num) return;
    st3_ins_info_t info;
    if (st3_doc_get_instrument(doc, ins1, &info) != 0) {
        reload_engine(doc);
        return;
    }
    int rc = -1;
    if (info.type == 1) {
        rc = st3_engine_patch_instrument_pcm(ins1, info.vol, info.c2spd, info.lbeg, info.lend, info.flags, info.name);
    } else if (info.type >= 2 && info.type <= 7) {
        rc = st3_engine_patch_instrument_adlib(ins1, info.vol, info.c2spd, info.adlib, info.name);
    }
    if (rc != 0) reload_engine(doc);
}

static void reinit_audio_and_reload(st3_doc_t *doc, ui_t *ui) {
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

static void apply_setup_change(st3_doc_t *doc, ui_t *ui, int dir) {
    static const int RATES[] = {22050, 44100, 48000};
    static const int BUFS[] = {256, 512, 1024, 2048, 4096};
    switch (ui->setup_row) {
    case 0: {
        static const int CARDS[] = {0, 1, -1};
        int idx = 0;
        for (int i = 0; i < 3; i++) if (CARDS[i] == ui->cfg.soundcard) { idx = i; break; }
        idx = (idx + dir + 3) % 3;
        ui->cfg.soundcard = CARDS[idx];
        st3_engine_set_soundcard(ui->cfg.soundcard);
        reload_engine(doc);
        snprintf(ui->setup_status, sizeof(ui->setup_status), "Soundcard: %s", st3_config_soundcard_name(ui->cfg.soundcard));
        break;
    }
    case 1: {
        int idx = 1;
        for (int i = 0; i < 3; i++) if (RATES[i] == ui->cfg.mix_rate) { idx = i; break; }
        idx = (idx + dir + 3) % 3;
        ui->cfg.mix_rate = RATES[idx];
        reinit_audio_and_reload(doc, ui);
        snprintf(ui->setup_status, sizeof(ui->setup_status), "Mix rate: %d Hz", ui->cfg.mix_rate);
        break;
    }
    case 2: {
        int idx = 2;
        for (int i = 0; i < 5; i++) if (BUFS[i] == ui->cfg.mix_buffer_frames) { idx = i; break; }
        idx = (idx + dir + 5) % 5;
        ui->cfg.mix_buffer_frames = BUFS[idx];
        reinit_audio_and_reload(doc, ui);
        snprintf(ui->setup_status, sizeof(ui->setup_status), "Buffer: %d frames", ui->cfg.mix_buffer_frames);
        break;
    }
    case 3:
        ui->cfg.palette = (ui->cfg.palette + dir + ST3_PALETTE_COUNT) % ST3_PALETTE_COUNT;
        snprintf(ui->setup_status, sizeof(ui->setup_status), "Palette: %s", st3_config_palette_name(ui->cfg.palette));
        break;
    case 4:
        ui->cfg.font_bold = !ui->cfg.font_bold;
        snprintf(ui->setup_status, sizeof(ui->setup_status), "Font: %s", ui->cfg.font_bold ? "8x8 Bold" : "8x8 Thin");
        break;
    case 5: {
        int s = ui->cfg.window_scale + dir;
        if (s < 1) s = 3;
        if (s > 3) s = 1;
        ui->cfg.window_scale = s;
        ui->window_scale_dirty = true;
        snprintf(ui->setup_status, sizeof(ui->setup_status), "Window scale: %dx", ui->cfg.window_scale);
        break;
    }
    default:
        break;
    }
}

static const char *path_basename(const char *path) {
    const char *base = path ? path : "";
    for (const char *p = base; *p; p++) {
        if (*p == '/' || *p == '\\') base = p + 1;
    }
    return base;
}

static void join_dir_file_trunc(const char *dir, const char *base, char *out, size_t cap) {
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
        copy_str_trunc(out, cap, base ? base : "");
    }
}

static void default_wav_filename(const st3_doc_t *doc, char *out, size_t cap) {
    const char *base = (doc && doc->path[0]) ? path_basename(doc->path) : "";
    if (!base[0]) {
        copy_str_trunc(out, cap, "module.wav");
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
        copy_str_trunc(out, cap, "module.wav");
    }
}

static void export_wav_path(st3_doc_t *doc, ui_t *ui, const char *path) {
    if (!doc || !doc->data || !path || !path[0]) {
        copy_str_trunc(ui->notice, sizeof(ui->notice), "WAV export cancelled (invalid path)");
        return;
    }
    st3_engine_state_t st;
    st3_engine_get_state(&st);
    if (!st.module_loaded) {
        if (st3_doc_write_back(doc) != 0 || st3_engine_load_s3m_mem(doc->data, doc->len) != 0) {
            copy_str_trunc(ui->notice, sizeof(ui->notice), "WAV export failed: module load error");
            return;
        }
        st3_engine_get_state(&st);
    }
    int rate = st.mix_rate > 0 ? st.mix_rate : 44100;
    if (st3_engine_render_wav(path, rate, 300) == 0) {
        char msg[128];
        snprintf(msg, sizeof(msg), "Exported WAV: %.48s (%.32s)",
                 path_basename(path), st3_engine_last_error());
        copy_str_trunc(ui->notice, sizeof(ui->notice), msg);
    } else {
        char msg[128];
        snprintf(msg, sizeof(msg), "WAV export failed: %.64s", st3_engine_last_error());
        copy_str_trunc(ui->notice, sizeof(ui->notice), msg);
    }
}

static void load_module_path(const char *val, st3_doc_t *doc, ui_t *ui,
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

static void handle_text_input(const SDL_Event *e, ui_t *ui) {
    if (!ui->input_active || ui->input_skip_text) return;
    size_t max_len = (ui->input_kind == 6) ? 2u
                   : (ui->input_kind == 2 || ui->input_kind == 3) ? 28u
                   : (sizeof(ui->input_buf) - 1u);
    size_t L = strlen(ui->input_buf);
    for (const char *p = e->text.text; *p && L < max_len; p++) {
        unsigned char ch = (unsigned char)*p;
        if (ui->input_kind == 6) {
            if (ch >= '0' && ch <= '9') ui->input_buf[L++] = (char)ch;
        } else if (ch >= 0x20 && ch <= 0x7E) {
            ui->input_buf[L++] = (char)ch;
        }
    }
    ui->input_buf[L] = '\0';
}

static void handle_prompt_key(SDL_Keycode k, st3_doc_t *doc, ui_t *ui,
                              char *module_path_buf, size_t module_path_cap,
                              const char **module_path) {
    if (k == SDLK_ESCAPE) {
        prompt_close(ui);
        return;
    }
    if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
        int kind = ui->input_kind;
        int ins = ui->input_ins;
        char val[256];
        snprintf(val, sizeof(val), "%s", ui->input_buf);
        prompt_close(ui);
        if (kind == 1 && doc->data) { /* saveas */
            save_and_reload(doc, val);
            if (doc->path[0]) {
                snprintf(module_path_buf, module_path_cap, "%s", doc->path);
                *module_path = module_path_buf;
            }
        } else if (kind == 2 && doc->data) {
            memset(doc->name, 0, sizeof(doc->name));
            snprintf(doc->name, sizeof(doc->name), "%.28s", val);
            st3_doc_set_header(doc);
            sync_globals(doc);
        } else if (kind == 3 && doc->data) {
            st3_doc_set_instrument_name(doc, ins, val);
            sync_instrument(doc, ins);
        } else if (kind == 4) {
            load_module_path(val, doc, ui, module_path_buf, module_path_cap, module_path);
        } else if (kind == 5 && doc->data) {
            export_wav_path(doc, ui, val);
        } else if (kind == 6) {
            if (val[0] != '\0') {
                int v = atoi(val);
                if (v < 0) v = 0;
                if (v > 64) v = 64;
                ui->beat_rows = v;
                if (v == 0) copy_str_trunc(ui->notice, sizeof(ui->notice), "Beat bars: off");
                else snprintf(ui->notice, sizeof(ui->notice), "Beat bars: every %d / %d rows", v, v * 4);
            }
        }
        return;
    }
    if (k == SDLK_BACKSPACE) {
        size_t L = strlen(ui->input_buf);
        if (L) ui->input_buf[L - 1] = 0;
    }
}

static void handle_file_dialog_key(SDL_Keycode k, st3_doc_t *doc, ui_t *ui,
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
            prompt_open(ui, 1, 0, "Save module as", doc->path[0] ? doc->path : "module.s3m");
        } else if (mode == UI_BROWSE_EXPORT_WAV && doc->data) {
            char wav_name[128], init[256];
            default_wav_filename(doc, wav_name, sizeof(wav_name));
            join_dir_file_trunc(b->dir, wav_name, init, sizeof(init));
            prompt_open(ui, 5, 0, "Export WAV to", init);
        } else {
            prompt_open(ui, 4, 0, "Load module", "");
        }
        return;
    }
    if (k == SDLK_n && (b->mode == UI_BROWSE_SAVE_S3M || b->mode == UI_BROWSE_EXPORT_WAV) && doc->data) {
        char init[256];
        if (b->mode == UI_BROWSE_EXPORT_WAV) {
            char wav_name[128];
            default_wav_filename(doc, wav_name, sizeof(wav_name));
            join_dir_file_trunc(b->dir, wav_name, init, sizeof(init));
            b->open = false;
            prompt_open(ui, 5, 0, "Export WAV to", init);
        } else {
            const char *base = doc->path[0] ? path_basename(doc->path) : "module.s3m";
            join_dir_file_trunc(b->dir, base, init, sizeof(init));
            b->open = false;
            prompt_open(ui, 1, 0, "Save module as", init);
        }
        return;
    }
    if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
        char picked[UI_BROWSER_PATH_MAX];
        if (ui_browser_enter(b, picked, sizeof(picked)) == 1) {
            int mode = b->mode;
            b->open = false;
            if (mode == UI_BROWSE_LOAD_S3M) {
                load_module_path(picked, doc, ui, module_path_buf, module_path_cap, module_path);
            } else if (mode == UI_BROWSE_SAVE_S3M && doc->data) {
                save_and_reload(doc, picked);
                if (doc->path[0]) {
                    snprintf(module_path_buf, module_path_cap, "%s", doc->path);
                    *module_path = module_path_buf;
                }
            } else if (mode == UI_BROWSE_EXPORT_WAV && doc->data) {
                export_wav_path(doc, ui, picked);
            }
        }
    }
}

static void handle_menu_key(SDL_Keycode k, st3_doc_t *doc, ui_t *ui,
                            char *module_path_buf, size_t module_path_cap,
                            const char **module_path, bool *running) {
    if (k == SDLK_ESCAPE) { ui->menu_open = false; return; }
    if (k == SDLK_UP) { ui->menu_sel = (ui->menu_sel + 5) % 6; return; }
    if (k == SDLK_DOWN) { ui->menu_sel = (ui->menu_sel + 1) % 6; return; }
    if (k == SDLK_n || (k == SDLK_RETURN && ui->menu_sel == 0)) {
        ui->menu_open = false;
        new_empty_song(doc, ui, module_path_buf, module_path_cap, module_path);
        return;
    }
    if (k == SDLK_l || (k == SDLK_RETURN && ui->menu_sel == 1)) {
        ui->menu_open = false;
        open_file_dialog(ui, UI_BROWSE_LOAD_S3M, doc->path);
        return;
    }
    if (k == SDLK_s || (k == SDLK_RETURN && ui->menu_sel == 2)) {
        ui->menu_open = false;
        if (doc->data) save_and_reload(doc, doc->path);
        return;
    }
    if (k == SDLK_w || (k == SDLK_RETURN && ui->menu_sel == 3)) {
        ui->menu_open = false;
        if (doc->data) open_file_dialog(ui, UI_BROWSE_SAVE_S3M, doc->path);
        return;
    }
    if (k == SDLK_e || (k == SDLK_RETURN && ui->menu_sel == 4)) {
        ui->menu_open = false;
        if (doc->data) open_file_dialog(ui, UI_BROWSE_EXPORT_WAV, doc->path);
        return;
    }
    if (k == SDLK_q || (k == SDLK_RETURN && ui->menu_sel == 5)) {
        *running = false;
    }
}

static bool handle_global_ctrl_key(SDL_Keycode k, bool shift, st3_doc_t *doc, ui_t *ui,
                                   char *module_path_buf, size_t module_path_cap,
                                   const char **module_path) {
    if (k == SDLK_w) {
        if (doc->data) open_file_dialog(ui, UI_BROWSE_SAVE_S3M, doc->path);
        return true;
    }
    if (k == SDLK_e) {
        if (doc->data) open_file_dialog(ui, UI_BROWSE_EXPORT_WAV, doc->path);
        return true;
    }
    if (k == SDLK_r) {
        open_file_dialog(ui, UI_BROWSE_LOAD_S3M, doc->path);
        return true;
    }
    if (k == SDLK_n && !shift) {
        new_empty_song(doc, ui, module_path_buf, module_path_cap, module_path);
        return true;
    }
    if (k == SDLK_n && shift) {
        if (doc->data) prompt_open(ui, 2, 0, "Song name", doc->name);
        return true;
    }
    if (k == SDLK_p) {
        if (doc->data) {
            int ords = 0;
            for (int i = 0; i < doc->ord_num; i++) {
                if (doc->orders[i] == 255) break;
                if (doc->orders[i] < 254) ords++;
            }
            int rows = ords * 64;
            int spd = doc->init_speed ? doc->init_speed : 6;
            int tmp = doc->init_tempo ? doc->init_tempo : 125;
            double sec = (tmp > 0) ? (rows * spd * 2.5 / tmp) : 0.0;
            char msg[128];
            snprintf(msg, sizeof(msg), "Approx length: %d orders, ~%02d:%02d", ords, (int)sec / 60, (int)sec % 60);
            fprintf(stderr, "%s\n", msg);
        }
        return true;
    }
    if (shift && k == SDLK_s) {
        if (doc->data) open_file_dialog(ui, UI_BROWSE_SAVE_S3M, doc->path);
        return true;
    }
    if (k == SDLK_s) {
        if (doc->data) save_and_reload(doc, doc->path);
        return true;
    }
    if (k == SDLK_z && !shift) {
        int uk = ui_apply_undo(doc, ui, false);
        if (uk == U_CELL) sync_pattern(doc, ui->cur_pat);
        else if (uk == U_ORDER) sync_orders(doc);
        else if (uk == U_GLOB) sync_globals(doc);
        return true;
    }
    if (k == SDLK_y || (shift && k == SDLK_z)) {
        int uk = ui_apply_undo(doc, ui, true);
        if (uk == U_CELL) sync_pattern(doc, ui->cur_pat);
        else if (uk == U_ORDER) sync_orders(doc);
        else if (uk == U_GLOB) sync_globals(doc);
        return true;
    }
    return false;
}

static void adjust_instrument_param(st3_doc_t *doc, ui_t *ui, int dir, bool shift) {
    int sel = ui->ins_row + 1;
    st3_ins_info_t info;
    if (!doc || !doc->data || st3_doc_get_instrument(doc, sel, &info) != 0) return;

    if (info.type == 1) {
        int vol = info.vol;
        int c2 = (int)info.c2spd;
        int lbeg = (int)info.lbeg;
        int lend = (int)info.lend;
        uint8_t flags = info.flags;
        if (ui->ins_field == 0) vol += dir * (shift ? 4 : 1);
        else if (ui->ins_field == 1) c2 += dir * (shift ? 500 : 50);
        else if (ui->ins_field == 2) flags ^= 1u;
        else if (ui->ins_field == 3) lbeg += dir * (shift ? 256 : 16);
        else if (ui->ins_field == 4) lend += dir * (shift ? 256 : 16);
        if (vol < 0) vol = 0;
        if (vol > 64) vol = 64;
        if (c2 < 1000) c2 = 1000;
        if (c2 > 65535) c2 = 65535;
        if (lend < 0) lend = 0;
        if ((uint32_t)lend > info.length) lend = (int)info.length;
        if (lbeg < 0) lbeg = 0;
        if (lbeg > lend) lbeg = lend;
        st3_doc_set_instrument_params(doc, sel, (uint8_t)vol, (uint32_t)c2,
                                      (uint32_t)lbeg, (uint32_t)lend, flags);
        sync_instrument(doc, sel);
    } else if (info.type >= 2 && info.type <= 7) {
        if (ui->ins_field == 0 || ui->ins_field == 1) {
            int vol = info.vol;
            int c2 = (int)info.c2spd;
            if (ui->ins_field == 0) vol += dir * (shift ? 4 : 1);
            else c2 += dir * (shift ? 500 : 50);
            if (vol < 0) vol = 0;
            if (vol > 64) vol = 64;
            if (c2 < 1000) c2 = 1000;
            if (c2 > 65535) c2 = 65535;
            st3_doc_set_instrument_params(doc, sel, (uint8_t)vol, (uint32_t)c2, 0, 0, 0);
            sync_instrument(doc, sel);
        } else if (ui->ins_field >= 2 && ui->ins_field <= 13) {
            int di = ui->ins_field - 2;
            int v = (int)info.adlib[di] + dir * (shift ? 16 : 1);
            if (v < 0) v = 0;
            if (v > 255) v = 255;
            info.adlib[di] = (uint8_t)v;
            st3_doc_set_adlib_bytes(doc, sel, info.adlib);
            sync_instrument(doc, sel);
        }
    }
}

static bool handle_pattern_alt_key(SDL_Keycode k, st3_doc_t *doc, ui_t *ui) {
    if (!doc->data) return false;
    switch (k) {
    case SDLK_b: ui_block_begin(ui); return true;
    case SDLK_e: ui_block_end(ui); return true;
    case SDLK_u: ui_block_unmark(ui); return true;
    case SDLK_c: ui_block_copy(doc, ui); return true;
    case SDLK_o: if (ui_block_paste(doc, ui, false) > 0) sync_pattern(doc, ui->cur_pat); return true;
    case SDLK_p: if (ui_block_paste(doc, ui, true) > 0) sync_pattern(doc, ui->cur_pat); return true;
    case SDLK_z: if (ui_block_clear(doc, ui) > 0) sync_pattern(doc, ui->cur_pat); return true;
    case SDLK_q: if (ui_block_transpose(doc, ui, 1) > 0) sync_pattern(doc, ui->cur_pat); return true;
    case SDLK_a: if (ui_block_transpose(doc, ui, -1) > 0) sync_pattern(doc, ui->cur_pat); return true;
    case SDLK_m: st3_engine_toggle_mute(ui->cur_ch); return true;
    case SDLK_s: st3_engine_solo_channel(ui->cur_ch); return true;
    case SDLK_0: st3_engine_clear_mutes(); return true;
    case SDLK_n:
        ui->poly_mask ^= (1u << ui->cur_ch);
        return true;
    case SDLK_t:
        if (ui_toggle_stationary(ui) < 0) {
            copy_str_trunc(ui->notice, sizeof(ui->notice), "Max 4 stationary channels (Alt+R resets)");
        }
        return true;
    case SDLK_r:
        ui_reset_stationary(ui);
        copy_str_trunc(ui->notice, sizeof(ui->notice), "Stationary channels reset");
        return true;
    case SDLK_d: {
        int np = st3_doc_clone_pattern(doc, ui->cur_pat);
        if (np >= 0) { ui->cur_pat = np; ui->cur_row = 0; ui->top_row = 0; ui->blk_active = false; reload_engine(doc); }
        return true;
    }
    default: return false;
    }
}

static void handle_default_key(SDL_Keycode k, bool ctrl, bool alt, bool shift, int nib, st3_doc_t *doc, ui_t *ui) {
    if (ui->page == UI_PAGE_SETUP && !alt && !ctrl) {
        if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
            apply_setup_change(doc, ui, 1);
            return;
        }
        if (k == SDLK_0) {
            ui->cfg.audio_device[0] = '\0';
            st3_audio_set_device(NULL);
            st3_audio_reopen();
            snprintf(ui->setup_status, sizeof(ui->setup_status), "Audio device: default");
            return;
        }
        if (k >= SDLK_1 && k <= SDLK_8) {
            int idx = (int)(k - SDLK_1);
            const char *dn = st3_audio_device_name_at(idx);
            if (dn) {
                snprintf(ui->cfg.audio_device, sizeof(ui->cfg.audio_device), "%s", dn);
                st3_audio_set_device(dn);
                st3_audio_reopen();
                snprintf(ui->setup_status, sizeof(ui->setup_status), "Device: %.60s", st3_audio_device_name());
            }
            return;
        }
        if (k == SDLK_s) {
            if (!ui->cfg_path[0]) st3_config_default_path(ui->cfg_path, sizeof(ui->cfg_path));
            if (st3_config_save(&ui->cfg, ui->cfg_path) == 0) {
                snprintf(ui->setup_status, sizeof(ui->setup_status), "Saved config: %.60s", ui->cfg_path);
            } else {
                snprintf(ui->setup_status, sizeof(ui->setup_status), "Failed to save config");
            }
            return;
        }
        if (k == SDLK_r) {
            st3_config_defaults(&ui->cfg);
            st3_audio_set_device(NULL);
            reinit_audio_and_reload(doc, ui);
            ui->window_scale_dirty = true;
            snprintf(ui->setup_status, sizeof(ui->setup_status), "Defaults restored");
            return;
        }
        return;
    }

    if (ui->page == UI_PAGE_STATUS && !alt && !ctrl && k >= SDLK_1 && k <= SDLK_8) {
        int idx = (int)(k - SDLK_1);
        const char *dn = st3_audio_device_name_at(idx);
        if (dn) {
            snprintf(ui->cfg.audio_device, sizeof(ui->cfg.audio_device), "%s", dn);
            st3_audio_set_device(dn);
            st3_audio_reopen();
        }
        return;
    }

    if (ui->page == UI_PAGE_LIBRARY && !ctrl && !alt) {
        if (k == SDLK_BACKSPACE) { ui_browser_parent(&ui->lib_browser); return; }
        if (k == SDLK_r) { ui_browser_refresh(&ui->lib_browser); return; }
        if ((k == SDLK_RETURN || k == SDLK_KP_ENTER) && doc->data) {
            char picked[UI_BROWSER_PATH_MAX];
            if (ui_browser_enter(&ui->lib_browser, picked, sizeof(picked)) == 1) {
                if (st3_doc_load_sample_file(doc, ui->cur_ins, picked) == 0) {
                    if (ui->cur_ins <= doc->ins_num) ui->ins_row = ui->cur_ins - 1;
                    snprintf(ui->lib_browser.status, sizeof(ui->lib_browser.status),
                             "Loaded -> Ins %02d", ui->cur_ins);
                    reload_engine(doc);
                } else {
                    snprintf(ui->lib_browser.status, sizeof(ui->lib_browser.status),
                             "Load failed (WAV PCM 8/16 or raw .smp)");
                }
            }
            return;
        }
        return;
    }

    if (ui->page == UI_PAGE_INSTRUMENTS && doc->data) {
        if (ctrl && !alt && k == SDLK_a) {
            int sel = doc->ins_num ? (ui->ins_row + 1) : 1;
            if (st3_doc_init_adlib(doc, sel, NULL) == 0) {
                ui->ins_row = sel - 1;
                ui->cur_ins = sel;
                ui->ins_field = 0;
                reload_engine(doc);
            }
            return;
        }
        if (ctrl && !alt && k == SDLK_l) {
            if (ui->cur_ins < 1) ui->cur_ins = 1;
            ensure_lib_browser(ui, doc);
            ui->page = UI_PAGE_LIBRARY;
            return;
        }
        if (!ctrl && !alt && (k == SDLK_RETURN || k == SDLK_KP_ENTER)) {
            int ins = ui->ins_row + 1;
            if (ins >= 1 && ins <= doc->ins_num) {
                char prompt[64];
                snprintf(prompt, sizeof(prompt), "Ins %02d name", ins);
                prompt_open(ui, 3, ins, prompt, st3_doc_instrument_name(doc, ins));
            }
            return;
        }
        if (!ctrl && !alt && k == SDLK_t) {
            int ins = ui->ins_row + 1;
            if (ins >= 1 && ins <= doc->ins_num) {
                if (shift) st3_engine_audition_loop(0, 0x40, (uint8_t)ins, ST3DOC_VOL_NONE);
                else st3_engine_audition_note(0, 0x40, (uint8_t)ins, ST3DOC_VOL_NONE);
            }
            return;
        }
        if (!ctrl && !alt && k == SDLK_PERIOD) {
            st3_engine_stop_audition();
            return;
        }
        if (!ctrl && !alt && nib >= 0 && ui->ins_field >= 2 && ui->ins_field <= 13) {
            int sel = ui->ins_row + 1;
            st3_ins_info_t info;
            if (st3_doc_get_instrument(doc, sel, &info) == 0 && info.type >= 2 && info.type <= 7) {
                int di = ui->ins_field - 2;
                uint8_t v = info.adlib[di];
                info.adlib[di] = ui->hex_high ? (uint8_t)((v & 0x0Fu) | ((nib & 0xF) << 4))
                                              : (uint8_t)((v & 0xF0u) | (nib & 0xF));
                ui->hex_high = !ui->hex_high;
                st3_doc_set_adlib_bytes(doc, sel, info.adlib);
                sync_instrument(doc, sel);
            }
            return;
        }
        return;
    }

    if (ui->page == UI_PAGE_ORDERS && doc->data && !ctrl && !alt) {
        if (ui->f1_zone == F1_ZONE_SONG) {
            if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
                prompt_open(ui, 2, 0, "Song name", doc->name);
            }
            return;
        }
        if (ui->f1_zone == F1_ZONE_CHANNELS) {
            int ch = ui->f1_ch_row;
            if (ch < 0 || ch >= 32) return;
            if (!ui->f1_ch_pan) {
                if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
                    adjust_f1_value(doc, ui, 1);
                } else if (k == SDLK_PERIOD) {
                    doc->channels[ch] = 255u;
                    st3_doc_set_header(doc);
                    sync_channels(doc);
                }
            } else {
                if (nib >= 0) {
                    doc->has_default_pan = true;
                    doc->default_pan[ch] = (uint8_t)(0x20u | (uint8_t)(nib & 0x0F));
                    doc->dirty = true;
                    sync_channels(doc);
                } else if (k == SDLK_PERIOD) {
                    doc->default_pan[ch] = 0;
                    doc->dirty = true;
                    sync_channels(doc);
                }
            }
            return;
        }
        if (ui->f1_zone == F1_ZONE_GLOBALS) {
            if ((k == SDLK_RETURN || k == SDLK_KP_ENTER) && ui->f1_var_row >= 4 && ui->f1_var_row <= 9) {
                adjust_f1_value(doc, ui, 1);
                return;
            }
            if (nib >= 0 && ui->f1_var_row >= 0 && ui->f1_var_row <= 3) {
                int r = ui->f1_var_row;
                if (r == 0) {
                    uint8_t before = doc->init_tempo;
                    int nv = ui->hex_high ? (((nib & 0xF) << 4) | (before & 0x0F)) : ((before & 0xF0) | (nib & 0xF));
                    if (nv < 32) nv = 32;
                    if (nv > 255) nv = 255;
                    if ((uint8_t)nv != before) {
                        undo_t u = {.kind = U_GLOB, .a = 1, .b = 0, .c = 0, .d = 0, .before = before, .after = (uint8_t)nv};
                        ui_undo_push(ui, u);
                        doc->init_tempo = (uint8_t)nv;
                        st3_doc_set_header(doc);
                        sync_globals(doc);
                    }
                } else if (r == 1) {
                    uint8_t before = doc->init_speed;
                    int nv = ui->hex_high ? (((nib & 0xF) << 4) | (before & 0x0F)) : ((before & 0xF0) | (nib & 0xF));
                    if (nv < 1) nv = 1;
                    if (nv > 255) nv = 255;
                    if ((uint8_t)nv != before) {
                        undo_t u = {.kind = U_GLOB, .a = 0, .b = 0, .c = 0, .d = 0, .before = before, .after = (uint8_t)nv};
                        ui_undo_push(ui, u);
                        doc->init_speed = (uint8_t)nv;
                        st3_doc_set_header(doc);
                        sync_globals(doc);
                    }
                } else if (r == 2) {
                    uint8_t before = doc->global_vol;
                    int nv = ui->hex_high ? (((nib & 0xF) << 4) | (before & 0x0F)) : ((before & 0xF0) | (nib & 0xF));
                    if (nv < 0) nv = 0;
                    if (nv > 64) nv = 64;
                    if ((uint8_t)nv != before) {
                        undo_t u = {.kind = U_GLOB, .a = 2, .b = 0, .c = 0, .d = 0, .before = before, .after = (uint8_t)nv};
                        ui_undo_push(ui, u);
                        doc->global_vol = (uint8_t)nv;
                        st3_doc_set_header(doc);
                        sync_globals(doc);
                    }
                } else if (r == 3) {
                    uint8_t base = doc->master_vol & 0x7Fu;
                    int nv = ui->hex_high ? (((nib & 0xF) << 4) | (base & 0x0F)) : ((base & 0xF0) | (nib & 0xF));
                    if (nv < 0x10) nv = 0x10;
                    if (nv > 0x7F) nv = 0x7F;
                    doc->master_vol = (uint8_t)((doc->master_vol & 0x80u) | (uint8_t)nv);
                    st3_doc_set_header(doc);
                    sync_header_opts(doc);
                }
                ui->hex_high = !ui->hex_high;
            }
            return;
        }

        /* Zone 0: Orders */
        if ((k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_g) &&
            ui->ord_row >= 0 && ui->ord_row < doc->ord_num) {
            uint8_t target = doc->orders[ui->ord_row];
            if (target < doc->pat_num) {
                ui->page = UI_PAGE_PATTERN;
                ui->cur_pat = target;
                ui->cur_row = 0;
                ui->top_row = 0;
                ui->hex_high = true;
            }
            return;
        }
        if (k == SDLK_s || k == SDLK_t) {
            int kind = (k == SDLK_s) ? 0 : 1;
            uint8_t before = (kind == 0) ? doc->init_speed : doc->init_tempo;
            int v = (int)before + (shift ? 1 : -1);
            if (kind == 0) { if (v < 1) v = 1; if (v > 255) v = 255; }
            else { if (v < 32) v = 32; if (v > 255) v = 255; }
            if ((uint8_t)v != before) {
                undo_t u = {.kind = U_GLOB, .a = kind, .b = 0, .c = 0, .d = 0, .before = before, .after = (uint8_t)v};
                ui_undo_push(ui, u);
                if (kind == 0) doc->init_speed = (uint8_t)v;
                else doc->init_tempo = (uint8_t)v;
                st3_doc_set_header(doc);
                sync_globals(doc);
            }
            return;
        }
        if (k >= SDLK_0 && k <= SDLK_9 && ui->ord_row < doc->ord_num) {
            int d = (int)(k - SDLK_0);
            uint8_t *ov = &doc->orders[ui->ord_row];
            uint8_t before = *ov;
            int after_i = ui->hex_high
                        ? (d * 10 + (before < 100u ? (int)(before % 10u) : 0))
                        : ((before < 100u ? (int)((before / 10u) * 10u) : 0) + d);
            uint8_t after = (uint8_t)after_i;
            if (before != after) {
                undo_t u = {.kind = U_ORDER, .a = ui->ord_row, .b = 0, .c = 0, .d = 0, .before = before, .after = after};
                ui_undo_push(ui, u);
                *ov = after;
                doc->dirty = true;
                sync_orders(doc);
            }
            ui->hex_high = !ui->hex_high;
            return;
        }
    }

    if (ui->page == UI_PAGE_PATTERN && doc->data) {
        if (alt && !ctrl) {
            handle_pattern_alt_key(k, doc, ui);
            return;
        }
        if (ctrl && !alt) {
            if (k == SDLK_b) {
                prompt_open(ui, 6, 0, "Enter distance between dark edit bars:", "");
                return;
            }
            if (k >= SDLK_1 && k <= SDLK_9) {
                ui->beat_rows = (int)(k - SDLK_0);
                snprintf(ui->notice, sizeof(ui->notice), "Beat bars: every %d / %d rows",
                         ui->beat_rows, ui->beat_rows * 4);
                return;
            }
            if (k == SDLK_0) {
                ui->beat_rows = 0;
                copy_str_trunc(ui->notice, sizeof(ui->notice), "Beat bars: off");
                return;
            }
            return;
        }
        if (ctrl || alt) return;
        if (k == SDLK_COMMA) {
            if (ui->cur_field == 1) ui->edit_mask ^= UI_EDIT_MASK_INS;
            else if (ui->cur_field == 2) ui->edit_mask ^= UI_EDIT_MASK_VOL;
            else if (ui->cur_field == 3 || ui->cur_field == 4) ui->edit_mask ^= UI_EDIT_MASK_CMD;
            return;
        }
        if (ui->cur_field == 0) {
            uint8_t nk = ui_note_key(k, ui->base_oct);
            if (nk != ST3DOC_NOTE_NONE) {
                int edit_ch = ui->cur_ch;
                st3_cell_t *c = st3_doc_cell(doc, ui->cur_pat, ui->cur_row, edit_ch);
                uint8_t aud_ins = (uint8_t)ui->cur_ins;
                uint8_t aud_vol = ST3DOC_VOL_NONE;
                if (c) {
                    bool changed = false;
                    uint8_t before_n = c->note;
                    if (before_n != nk) {
                        ui_undo_push_cell(ui, ui->cur_pat, ui->cur_row, edit_ch, 0, before_n, nk);
                        c->note = nk;
                        changed = true;
                    }
                    if ((ui->edit_mask & UI_EDIT_MASK_INS) &&
                        ui->cur_ins >= 1 && ui->cur_ins <= doc->ins_num &&
                        c->ins != (uint8_t)ui->cur_ins) {
                        ui_undo_push_cell(ui, ui->cur_pat, ui->cur_row, edit_ch, 1, c->ins, (uint8_t)ui->cur_ins);
                        c->ins = (uint8_t)ui->cur_ins;
                        changed = true;
                    }
                    if ((ui->edit_mask & UI_EDIT_MASK_VOL) &&
                        ui->last_vol != ST3DOC_VOL_NONE &&
                        c->vol != ui->last_vol) {
                        ui_undo_push_cell(ui, ui->cur_pat, ui->cur_row, edit_ch, 2, c->vol, ui->last_vol);
                        c->vol = ui->last_vol;
                        changed = true;
                    }
                    if ((ui->edit_mask & UI_EDIT_MASK_CMD) &&
                        (ui->last_cmd != 0 || ui->last_info != 0)) {
                        if (c->cmd != ui->last_cmd) {
                            ui_undo_push_cell(ui, ui->cur_pat, ui->cur_row, edit_ch, 3, c->cmd, ui->last_cmd);
                            c->cmd = ui->last_cmd;
                            changed = true;
                        }
                        if (c->info != ui->last_info) {
                            ui_undo_push_cell(ui, ui->cur_pat, ui->cur_row, edit_ch, 4, c->info, ui->last_info);
                            c->info = ui->last_info;
                            changed = true;
                        }
                    }
                    if (c->ins) aud_ins = c->ins;
                    aud_vol = c->vol;
                    if (changed) {
                        doc->dirty = true;
                        sync_pattern(doc, ui->cur_pat);
                    }
                }
                if (aud_ins >= 1 && aud_ins <= doc->ins_num) {
                    st3_engine_audition_note(edit_ch, nk, aud_ins, aud_vol);
                }
                ui->cur_row = (ui->cur_row + ui->edit_step) % 64;
                if ((ui->poly_mask & (1u << edit_ch)) != 0) {
                    for (int step = 1; step < 32; step++) {
                        int cand = (edit_ch + step) % 32;
                        if ((ui->poly_mask & (1u << cand)) != 0) {
                            ui->cur_ch = cand;
                            ui_sync_pattern_scroll(ui);
                            break;
                        }
                    }
                }
            } else if (k == SDLK_PERIOD) {
                st3_cell_t *c = st3_doc_cell(doc, ui->cur_pat, ui->cur_row, ui->cur_ch);
                if (c) {
                    uint8_t before = c->note;
                    if (before != ST3DOC_NOTE_CUT) {
                        ui_undo_push_cell(ui, ui->cur_pat, ui->cur_row, ui->cur_ch, 0, before, ST3DOC_NOTE_CUT);
                        c->note = ST3DOC_NOTE_CUT;
                        doc->dirty = true;
                        sync_pattern(doc, ui->cur_pat);
                    }
                }
                ui->cur_row = (ui->cur_row + ui->edit_step) % 64;
            }
        } else if (ui->cur_field == 3) {
            if (k >= SDLK_a && k <= SDLK_z) {
                uint8_t cmd = (uint8_t)(k - SDLK_a + 1);
                st3_cell_t *c = st3_doc_cell(doc, ui->cur_pat, ui->cur_row, ui->cur_ch);
                if (c) {
                    uint8_t before = c->cmd;
                    if (before != cmd) {
                        ui_undo_push_cell(ui, ui->cur_pat, ui->cur_row, ui->cur_ch, 3, before, cmd);
                        c->cmd = cmd;
                        doc->dirty = true;
                        sync_pattern(doc, ui->cur_pat);
                    }
                    ui->last_cmd = cmd;
                    ui->last_info = c->info;
                }
                ui->cur_field = 4;
                ui->hex_high = true;
            }
        } else if (nib >= 0) {
            ui_edit_cell(doc, ui, nib, ui->hex_high);
            st3_cell_t *c = st3_doc_cell(doc, ui->cur_pat, ui->cur_row, ui->cur_ch);
            if (c) {
                if (ui->cur_field == 1 && c->ins >= 1 && c->ins <= doc->ins_num) ui->cur_ins = c->ins;
                else if (ui->cur_field == 2) ui->last_vol = c->vol;
                else if (ui->cur_field == 4) { ui->last_cmd = c->cmd; ui->last_info = c->info; }
            }
            ui->hex_high = !ui->hex_high;
            sync_pattern(doc, ui->cur_pat);
        }
    }
}

static void handle_page_key(SDL_Keycode k, bool ctrl, bool alt, bool shift, int nib, st3_doc_t *doc, ui_t *ui) {
    switch (k) {
    case SDLK_F1: ui->page = UI_PAGE_ORDERS; break;
    case SDLK_F2: ui->page = UI_PAGE_PATTERN; break;
    case SDLK_F3: ui->page = UI_PAGE_INSTRUMENTS; break;
    case SDLK_F4: ensure_lib_browser(ui, doc); ui->page = UI_PAGE_LIBRARY; break;
    case SDLK_F5:
        ui->page = UI_PAGE_INFO;
        {
            st3_engine_state_t t;
            st3_engine_get_state(&t);
            if (shift || !t.playing) st3_engine_play(0);
        }
        break;
    case SDLK_F6: {
        st3_engine_state_t t;
        st3_engine_get_state(&t);
        if (shift) st3_engine_play(t.order);
        else st3_engine_play_pattern(ui->cur_pat, 0);
        break;
    }
    case SDLK_F7:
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
        break;
    case SDLK_F8: st3_engine_stop(); break;
    case SDLK_F9:
        if (alt && ui->page == UI_PAGE_PATTERN) st3_engine_toggle_mute(ui->cur_ch);
        else ui->page = shift ? UI_PAGE_SETUP : UI_PAGE_STATUS;
        break;
    case SDLK_F10:
        if (alt && ui->page == UI_PAGE_PATTERN) st3_engine_solo_channel(ui->cur_ch);
        else ui->page = UI_PAGE_HELP;
        break;
    case SDLK_SPACE:
        if (ui->page == UI_PAGE_ORDERS && !ctrl && !alt &&
            ((ui->f1_zone == F1_ZONE_CHANNELS && !ui->f1_ch_pan) ||
             (ui->f1_zone == F1_ZONE_GLOBALS && ui->f1_var_row >= 4 && ui->f1_var_row <= 9))) {
            adjust_f1_value(doc, ui, 1);
        } else {
            st3_engine_toggle_pause();
        }
        break;
    case SDLK_LEFT:
        if (ui->page == UI_PAGE_ORDERS) {
            if (ui->f1_zone == F1_ZONE_CHANNELS) {
                if (ui->f1_ch_pan) {
                    ui->f1_ch_pan = false;
                } else if (ui->f1_ch_row >= 16) {
                    ui->f1_ch_row -= 16;
                    ui->f1_ch_pan = true;
                } else {
                    ui->f1_zone = F1_ZONE_ORDERS;
                }
            } else if (ui->f1_zone == F1_ZONE_GLOBALS) {
                ui->f1_zone = F1_ZONE_CHANNELS;
                ui->f1_ch_row = 16;
                ui->f1_ch_pan = true;
            } else if (ui->f1_zone == F1_ZONE_SONG) {
                ui->f1_zone = F1_ZONE_ORDERS;
            }
            ui->hex_high = true;
        } else if (ui->page == UI_PAGE_PATTERN) {
            if (ctrl) { if (doc->data && ui->cur_pat > 0) ui->cur_pat--; }
            else if (ui->cur_field > 0) ui->cur_field--;
            else if (ui->cur_ch > 0) { ui->cur_ch--; ui->cur_field = 4; ui_sync_pattern_scroll(ui); }
            ui->hex_high = true;
        } else if (ui->page == UI_PAGE_INSTRUMENTS) {
            if (ui->ins_field > 0) ui->ins_field--;
            ui->hex_high = true;
        } else if (ui->page == UI_PAGE_LIBRARY) {
            if (ui->cur_ins > 1) ui->cur_ins--;
        } else if (ui->page == UI_PAGE_SETUP) {
            apply_setup_change(doc, ui, -1);
        } else {
            st3_engine_state_t t;
            st3_engine_get_state(&t);
            st3_engine_goto(t.order > 0 ? t.order - 1 : 0, 0);
        }
        break;
    case SDLK_RIGHT:
        if (ui->page == UI_PAGE_ORDERS) {
            if (ui->f1_zone == F1_ZONE_ORDERS) {
                ui->f1_zone = F1_ZONE_CHANNELS;
                ui->f1_ch_row = 0;
                ui->f1_ch_pan = false;
            } else if (ui->f1_zone == F1_ZONE_CHANNELS) {
                if (!ui->f1_ch_pan) {
                    ui->f1_ch_pan = true;
                } else if (ui->f1_ch_row < 16) {
                    ui->f1_ch_row += 16;
                    ui->f1_ch_pan = false;
                } else {
                    ui->f1_zone = F1_ZONE_GLOBALS;
                }
            } else if (ui->f1_zone == F1_ZONE_SONG) {
                ui->f1_zone = F1_ZONE_GLOBALS;
            }
            ui->hex_high = true;
        } else if (ui->page == UI_PAGE_PATTERN) {
            if (ctrl) { if (doc->data && ui->cur_pat + 1 < doc->pat_num) ui->cur_pat++; }
            else if (ui->cur_field < 4) ui->cur_field++;
            else if (ui->cur_ch < 31) { ui->cur_ch++; ui->cur_field = 0; ui_sync_pattern_scroll(ui); }
            ui->hex_high = true;
        } else if (ui->page == UI_PAGE_INSTRUMENTS) {
            st3_ins_info_t info;
            int maxf = 0;
            if (doc && st3_doc_get_instrument(doc, ui->ins_row + 1, &info) == 0) {
                maxf = (info.type == 1) ? 4 : (info.type >= 2 && info.type <= 7) ? 13 : 0;
            }
            if (ui->ins_field < maxf) ui->ins_field++;
            ui->hex_high = true;
        } else if (ui->page == UI_PAGE_LIBRARY) {
            int max_slot = (doc && doc->ins_num < ST3DOC_MAX_INS) ? (int)doc->ins_num + 1 : ST3DOC_MAX_INS;
            if (ui->cur_ins < max_slot) ui->cur_ins++;
        } else if (ui->page == UI_PAGE_SETUP) {
            apply_setup_change(doc, ui, 1);
        } else {
            st3_engine_state_t t;
            st3_engine_get_state(&t);
            st3_engine_goto(t.order + 1, 0);
        }
        break;
    case SDLK_LEFTBRACKET:
        if (ui->page == UI_PAGE_PATTERN && doc->data && ui->cur_pat > 0) { ui->cur_pat--; ui->hex_high = true; }
        break;
    case SDLK_RIGHTBRACKET:
        if (ui->page == UI_PAGE_PATTERN && doc->data && ui->cur_pat + 1 < doc->pat_num) { ui->cur_pat++; ui->hex_high = true; }
        break;
    case SDLK_UP:
        if (ui->page == UI_PAGE_ORDERS) {
            if (ui->f1_zone == F1_ZONE_ORDERS) {
                if (ui->ord_row > 0) ui->ord_row--;
            } else if (ui->f1_zone == F1_ZONE_CHANNELS) {
                int lo = (ui->f1_ch_row >= 16) ? 16 : 0;
                if (ui->f1_ch_row > lo) ui->f1_ch_row--;
            } else if (ui->f1_zone == F1_ZONE_GLOBALS) {
                if (ui->f1_var_row > 0) ui->f1_var_row--;
            } else if (ui->f1_zone == F1_ZONE_SONG) {
                ui->f1_zone = F1_ZONE_CHANNELS;
                ui->f1_ch_row = 15;
            }
        } else if (ui->page == UI_PAGE_INSTRUMENTS) {
            if (ui->ins_row > 0) ui->ins_row--;
            ui->cur_ins = ui->ins_row + 1;
        } else if (ui->page == UI_PAGE_LIBRARY) {
            ui_browser_move(&ui->lib_browser, -1, UI_LIB_VISIBLE_ROWS);
        } else if (ui->page == UI_PAGE_SETUP) {
            if (ui->setup_row > 0) ui->setup_row--;
        } else if (ui->cur_row > 0) {
            ui->cur_row--;
        }
        ui->hex_high = true;
        break;
    case SDLK_DOWN:
        if (ui->page == UI_PAGE_ORDERS) {
            if (ui->f1_zone == F1_ZONE_ORDERS) {
                int maxo = (doc->data && doc->ord_num > 0) ? (doc->ord_num - 1) : 0;
                if (ui->ord_row < maxo) ui->ord_row++;
            } else if (ui->f1_zone == F1_ZONE_CHANNELS) {
                int hi = (ui->f1_ch_row >= 16) ? 31 : 15;
                if (ui->f1_ch_row < hi) ui->f1_ch_row++;
            } else if (ui->f1_zone == F1_ZONE_GLOBALS) {
                if (ui->f1_var_row < 9) ui->f1_var_row++;
            }
        } else if (ui->page == UI_PAGE_INSTRUMENTS) {
            int maxi = (doc->data && doc->ins_num > 0) ? (doc->ins_num - 1) : 0;
            if (ui->ins_row < maxi) ui->ins_row++;
            ui->cur_ins = ui->ins_row + 1;
        } else if (ui->page == UI_PAGE_LIBRARY) {
            ui_browser_move(&ui->lib_browser, 1, UI_LIB_VISIBLE_ROWS);
        } else if (ui->page == UI_PAGE_SETUP) {
            if (ui->setup_row < 5) ui->setup_row++;
        } else if (ui->cur_row < 63) {
            ui->cur_row++;
        }
        ui->hex_high = true;
        break;
    case SDLK_PAGEUP:
        if (ui->page == UI_PAGE_ORDERS) {
            if (ui->f1_zone == F1_ZONE_ORDERS) ui->ord_row = ui->ord_row >= 16 ? ui->ord_row - 16 : 0;
            else if (ui->f1_zone == F1_ZONE_CHANNELS) ui->f1_ch_row = (ui->f1_ch_row >= 16) ? 16 : 0;
            else if (ui->f1_zone == F1_ZONE_GLOBALS) ui->f1_var_row = 0;
        } else if (ui->page == UI_PAGE_INSTRUMENTS) {
            ui->ins_row = ui->ins_row >= 10 ? ui->ins_row - 10 : 0;
            ui->cur_ins = ui->ins_row + 1;
        } else if (ui->page == UI_PAGE_LIBRARY) {
            ui_browser_move(&ui->lib_browser, -UI_LIB_VISIBLE_ROWS, UI_LIB_VISIBLE_ROWS);
        } else if (ui->page == UI_PAGE_PATTERN) {
            int step = (ui->beat_rows > 0) ? (ui->beat_rows * 4) : 16;
            if (step > 64) step = 64;
            ui->cur_row = ui->cur_row >= step ? ui->cur_row - step : 0;
        } else {
            ui->cur_row = ui->cur_row >= 16 ? ui->cur_row - 16 : 0;
        }
        ui->hex_high = true;
        break;
    case SDLK_PAGEDOWN:
        if (ui->page == UI_PAGE_ORDERS) {
            if (ui->f1_zone == F1_ZONE_ORDERS) {
                int maxo = (doc->data && doc->ord_num > 0) ? (doc->ord_num - 1) : 0;
                ui->ord_row = ui->ord_row + 16 <= maxo ? ui->ord_row + 16 : maxo;
            } else if (ui->f1_zone == F1_ZONE_CHANNELS) {
                ui->f1_ch_row = (ui->f1_ch_row >= 16) ? 31 : 15;
            } else if (ui->f1_zone == F1_ZONE_GLOBALS) {
                ui->f1_var_row = 9;
            }
        } else if (ui->page == UI_PAGE_INSTRUMENTS) {
            int maxi = (doc->data && doc->ins_num > 0) ? (doc->ins_num - 1) : 0;
            ui->ins_row = ui->ins_row + 10 <= maxi ? ui->ins_row + 10 : maxi;
            ui->cur_ins = ui->ins_row + 1;
        } else if (ui->page == UI_PAGE_LIBRARY) {
            ui_browser_move(&ui->lib_browser, UI_LIB_VISIBLE_ROWS, UI_LIB_VISIBLE_ROWS);
        } else if (ui->page == UI_PAGE_PATTERN) {
            int step = (ui->beat_rows > 0) ? (ui->beat_rows * 4) : 16;
            if (step > 64) step = 64;
            ui->cur_row = ui->cur_row + step < 64 ? ui->cur_row + step : 63;
        } else {
            ui->cur_row = ui->cur_row + 16 < 64 ? ui->cur_row + 16 : 63;
        }
        ui->hex_high = true;
        break;
    case SDLK_HOME:
        if (ui->page == UI_PAGE_PATTERN) ui->cur_row = 0;
        else if (ui->page == UI_PAGE_ORDERS) {
            if (ui->f1_zone == F1_ZONE_ORDERS) ui->ord_row = 0;
            else if (ui->f1_zone == F1_ZONE_CHANNELS) ui->f1_ch_row = (ui->f1_ch_row >= 16) ? 16 : 0;
            else if (ui->f1_zone == F1_ZONE_GLOBALS) ui->f1_var_row = 0;
        } else if (ui->page == UI_PAGE_INSTRUMENTS) { ui->ins_row = 0; ui->cur_ins = 1; }
        else if (ui->page == UI_PAGE_LIBRARY) ui_browser_move(&ui->lib_browser, -UI_BROWSER_MAX_ENTRIES, UI_LIB_VISIBLE_ROWS);
        else if (ui->page == UI_PAGE_SETUP) ui->setup_row = 0;
        else st3_engine_goto(0, 0);
        ui->hex_high = true;
        break;
    case SDLK_END:
        if (ui->page == UI_PAGE_PATTERN) ui->cur_row = 63;
        else if (ui->page == UI_PAGE_ORDERS) {
            if (ui->f1_zone == F1_ZONE_ORDERS) ui->ord_row = (doc->data && doc->ord_num > 0) ? (doc->ord_num - 1) : 0;
            else if (ui->f1_zone == F1_ZONE_CHANNELS) ui->f1_ch_row = (ui->f1_ch_row >= 16) ? 31 : 15;
            else if (ui->f1_zone == F1_ZONE_GLOBALS) ui->f1_var_row = 9;
        } else if (ui->page == UI_PAGE_INSTRUMENTS) {
            ui->ins_row = (doc->data && doc->ins_num > 0) ? (doc->ins_num - 1) : 0;
            ui->cur_ins = ui->ins_row + 1;
        } else if (ui->page == UI_PAGE_LIBRARY) {
            ui_browser_move(&ui->lib_browser, UI_BROWSER_MAX_ENTRIES, UI_LIB_VISIBLE_ROWS);
        } else if (ui->page == UI_PAGE_SETUP) {
            ui->setup_row = 5;
        }
        ui->hex_high = true;
        break;
    case SDLK_TAB:
        if (ui->page == UI_PAGE_ORDERS) {
            ui->f1_zone = (ui->f1_zone + (shift ? -1 : 1) + F1_ZONE_COUNT) % F1_ZONE_COUNT;
        } else {
            ui->cur_ch = (ui->cur_ch + (shift ? -1 : 1) + 32) % 32;
            ui_sync_pattern_scroll(ui);
        }
        ui->hex_high = true;
        break;
    case SDLK_F11: if (ui->base_oct > 0) ui->base_oct--; break;
    case SDLK_F12: if (ui->base_oct < 7) ui->base_oct++; break;
    case SDLK_PLUS: case SDLK_KP_PLUS: case SDLK_EQUALS:
        if (ui->page == UI_PAGE_ORDERS) adjust_f1_value(doc, ui, 1);
        else if (ui->page == UI_PAGE_INSTRUMENTS) adjust_instrument_param(doc, ui, 1, shift);
        else if (ui->edit_step < 16) ui->edit_step++;
        break;
    case SDLK_MINUS: case SDLK_KP_MINUS:
        if (ui->page == UI_PAGE_ORDERS) adjust_f1_value(doc, ui, -1);
        else if (ui->page == UI_PAGE_INSTRUMENTS) adjust_instrument_param(doc, ui, -1, shift);
        else if (ui->edit_step > 0) ui->edit_step--;
        break;
    case SDLK_INSERT:
        if (ui->page == UI_PAGE_ORDERS && ui->f1_zone == F1_ZONE_ORDERS &&
            doc->data && doc->ord_num < ST3DOC_MAX_ORDERS) {
            int at = ui->ord_row < 0 ? 0 : ui->ord_row;
            if (at > doc->ord_num) at = doc->ord_num;
            for (int i = doc->ord_num; i > at; i--) doc->orders[i] = doc->orders[i - 1];
            doc->orders[at] = 0;
            doc->ord_num++;
            doc->dirty = true;
            sync_orders(doc);
        } else if (ui->page == UI_PAGE_PATTERN && ctrl && doc->data) {
            int np = st3_doc_add_pattern(doc);
            if (np >= 0) { ui->cur_pat = np; ui->cur_row = 0; ui->top_row = 0; ui->blk_active = false; reload_engine(doc); }
        } else if (ui->page == UI_PAGE_INSTRUMENTS && doc->data) {
            int ni = st3_doc_add_instrument(doc, "New Instrument");
            if (ni >= 1) { ui->ins_row = ni - 1; ui->cur_ins = ni; ui->ins_field = 0; reload_engine(doc); }
        }
        break;
    case SDLK_DELETE:
        if (ui->page == UI_PAGE_ORDERS && doc->data) {
            if (ui->f1_zone == F1_ZONE_CHANNELS) {
                int ch = ui->f1_ch_row;
                if (ch >= 0 && ch < 32) {
                    if (!ui->f1_ch_pan) {
                        doc->channels[ch] = 255u;
                        st3_doc_set_header(doc);
                        sync_channels(doc);
                    } else {
                        doc->default_pan[ch] = 0;
                        doc->dirty = true;
                        sync_channels(doc);
                    }
                }
            } else if (ui->f1_zone == F1_ZONE_ORDERS && ui->ord_row < doc->ord_num && doc->ord_num > 1) {
                for (int i = ui->ord_row; i + 1 < doc->ord_num; i++) doc->orders[i] = doc->orders[i + 1];
                doc->ord_num--;
                if (ui->ord_row >= doc->ord_num) ui->ord_row = doc->ord_num - 1;
                doc->dirty = true;
                sync_orders(doc);
            }
        } else if (ui->page == UI_PAGE_INSTRUMENTS && doc->data && doc->ins_num > 0) {
            int sel = ui->ins_row + 1;
            if (sel >= 1 && sel <= doc->ins_num) {
                if (ctrl) {
                    if (st3_doc_delete_instrument(doc, sel) == 0) {
                        if (doc->ins_num == 0) {
                            ui->ins_row = 0;
                            ui->cur_ins = 1;
                        } else {
                            if (ui->ins_row >= doc->ins_num) ui->ins_row = doc->ins_num - 1;
                            if (ui->cur_ins > doc->ins_num) ui->cur_ins = doc->ins_num;
                        }
                        ui->ins_field = 0;
                        reload_engine(doc);
                        snprintf(ui->notice, sizeof(ui->notice), "Deleted instrument %02d", sel);
                    }
                } else {
                    if (st3_doc_clear_instrument(doc, sel) == 0) {
                        ui->ins_field = 0;
                        reload_engine(doc);
                        snprintf(ui->notice, sizeof(ui->notice), "Cleared instrument %02d", sel);
                    }
                }
            }
        } else if (ui->page == UI_PAGE_PATTERN && doc->data) {
            if (ctrl) {
                if (st3_doc_delete_pattern(doc, ui->cur_pat) == 0) {
                    if (ui->cur_pat >= doc->pat_num) ui->cur_pat = doc->pat_num - 1;
                    ui->blk_active = false;
                    reload_engine(doc);
                }
            } else {
                st3_cell_t *c = st3_doc_cell(doc, ui->cur_pat, ui->cur_row, ui->cur_ch);
                if (c) {
                    uint8_t *f = ui_cell_field(c, ui->cur_field);
                    uint8_t b = *f;
                    uint8_t empty = (ui->cur_field == 0) ? ST3DOC_NOTE_NONE : (ui->cur_field == 2) ? ST3DOC_VOL_NONE : 0u;
                    if (b != empty) {
                        ui_undo_push_cell(ui, ui->cur_pat, ui->cur_row, ui->cur_ch, ui->cur_field, b, empty);
                        *f = empty;
                        doc->dirty = true;
                        sync_pattern(doc, ui->cur_pat);
                    }
                }
            }
        }
        break;
    default:
        handle_default_key(k, ctrl, alt, shift, nib, doc, ui);
        break;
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
        handle_text_input(e, ui);
        return;
    }
    if (e->type != SDL_KEYDOWN) return;
    ui->notice[0] = '\0';

    SDL_Keymod mod = e->key.keysym.mod;
    bool ctrl = (mod & KMOD_CTRL) != 0;
    bool alt = (mod & KMOD_ALT) != 0;
    bool shift = (mod & KMOD_SHIFT) != 0;
    SDL_Keycode k = e->key.keysym.sym;
    int nib = ui_hex_nibble(k, mod);

    if (ctrl && k == SDLK_q) {
        *running = false;
        return;
    }
    if (ui->input_active) {
        handle_prompt_key(k, doc, ui, module_path_buf, module_path_cap, module_path);
        return;
    }
    if (ui->file_dialog.open) {
        handle_file_dialog_key(k, doc, ui, module_path_buf, module_path_cap, module_path);
        return;
    }
    if (ctrl && !alt && handle_global_ctrl_key(k, shift, doc, ui, module_path_buf, module_path_cap, module_path)) {
        return;
    }
    if (ui->menu_open) {
        handle_menu_key(k, doc, ui, module_path_buf, module_path_cap, module_path, running);
        return;
    }
    if (k == SDLK_ESCAPE) {
        ui->menu_open = true;
        ui->menu_sel = 0;
        return;
    }
    handle_page_key(k, ctrl, alt, shift, nib, doc, ui);
}

void ui_end_frame_events(ui_t *ui) {
    ui->input_skip_text = false;
}
