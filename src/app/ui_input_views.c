#include "app/ui_input_internal.h"

#include <stdio.h>

#include "engine/st3_engine.h"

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
        ui_input_reload_engine(doc);
        snprintf(ui->setup_status, sizeof(ui->setup_status), "Soundcard: %s",
                 st3_config_soundcard_name(ui->cfg.soundcard));
        break;
    }
    case 1: {
        int idx = 1;
        for (int i = 0; i < 3; i++) if (RATES[i] == ui->cfg.mix_rate) { idx = i; break; }
        idx = (idx + dir + 3) % 3;
        ui->cfg.mix_rate = RATES[idx];
        ui_input_reinit_audio_and_reload(doc, ui);
        snprintf(ui->setup_status, sizeof(ui->setup_status), "Mix rate: %d Hz", ui->cfg.mix_rate);
        break;
    }
    case 2: {
        int idx = 2;
        for (int i = 0; i < 5; i++) if (BUFS[i] == ui->cfg.mix_buffer_frames) { idx = i; break; }
        idx = (idx + dir + 5) % 5;
        ui->cfg.mix_buffer_frames = BUFS[idx];
        ui_input_reinit_audio_and_reload(doc, ui);
        snprintf(ui->setup_status, sizeof(ui->setup_status), "Buffer: %d frames", ui->cfg.mix_buffer_frames);
        break;
    }
    case 3:
        ui->cfg.palette = (ui->cfg.palette + dir + ST3_PALETTE_COUNT) % ST3_PALETTE_COUNT;
        snprintf(ui->setup_status, sizeof(ui->setup_status), "Palette: %s",
                 st3_config_palette_name(ui->cfg.palette));
        break;
    case 4:
        ui->cfg.font_bold = !ui->cfg.font_bold;
        snprintf(ui->setup_status, sizeof(ui->setup_status), "Font: %s",
                 ui->cfg.font_bold ? "8x8 Bold" : "8x8 Thin");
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

static void adjust_setup_color_brightness(ui_t *ui, int delta) {
    int row = ui->setup_color_row;
    for (int c = 0; c < 3; c++) {
        int v = (int)ui->cfg.custom_rgb[row][c] + delta;
        if (v < 0) v = 0;
        if (v > 63) v = 63;
        ui->cfg.custom_rgb[row][c] = (uint8_t)v;
    }
    ui->cfg.palette = ST3_PALETTE_ST3_CLASSIC;
    snprintf(ui->setup_status, sizeof(ui->setup_status),
             "Color %02d: %02u,%02u,%02u", row,
             (unsigned)ui->cfg.custom_rgb[row][0],
             (unsigned)ui->cfg.custom_rgb[row][1],
             (unsigned)ui->cfg.custom_rgb[row][2]);
}

void ui_input_handle_info_key(SDL_Keycode k, bool ctrl, bool alt, bool shift,
                              st3_doc_t *doc, ui_t *ui) {
    switch (k) {
    case SDLK_SPACE:
        st3_engine_toggle_pause();
        break;
    case SDLK_LEFT:
        if (ui->info_ch_scroll > 0) ui->info_ch_scroll--;
        ui->hex_high = true;
        break;
    case SDLK_RIGHT:
        if (ui->info_ch_scroll < 31) ui->info_ch_scroll++;
        ui->hex_high = true;
        break;
    case SDLK_UP:
        if (ui->info_eq_channels > 4) ui->info_eq_channels--;
        ui->hex_high = true;
        break;
    case SDLK_DOWN:
        if (ui->info_eq_channels < 16) ui->info_eq_channels++;
        ui->hex_high = true;
        break;
    case SDLK_PAGEUP:
        if (ui->info_bottom_mode > 0) ui->info_bottom_mode--;
        ui->hex_high = true;
        break;
    case SDLK_PAGEDOWN:
        if (ui->info_bottom_mode + 1 < UI_INFO_BOTTOM_COUNT) ui->info_bottom_mode++;
        ui->hex_high = true;
        break;
    case SDLK_HOME:
        st3_engine_goto(0, 0);
        ui->hex_high = true;
        break;
    case SDLK_END:
        ui->hex_high = true;
        break;
    case SDLK_TAB:
        ui->cur_ch = (ui->cur_ch + (shift ? -1 : 1) + 32) % 32;
        ui_sync_pattern_scroll(ui);
        ui->hex_high = true;
        break;
    case SDLK_PLUS: case SDLK_KP_PLUS: case SDLK_EQUALS: {
        st3_engine_state_t t;
        st3_engine_get_state(&t);
        int maxo = (doc && doc->data) ? ui_active_order_count(doc) : 0;
        if (doc && doc->data && maxo == 0) maxo = doc->ord_num;
        int next_ord = t.order + 1;
        if (maxo > 0 && next_ord >= maxo) next_ord = maxo - 1;
        if (next_ord < 0) next_ord = 0;
        st3_engine_goto(next_ord, 0);
        break;
    }
    case SDLK_MINUS: case SDLK_KP_MINUS: {
        st3_engine_state_t t;
        st3_engine_get_state(&t);
        st3_engine_goto(t.order > 0 ? t.order - 1 : 0, 0);
        break;
    }
    default:
        if (alt && !ctrl && k == SDLK_s) {
            if (doc && doc->data) {
                doc->master_vol ^= 0x80u;
                doc->dirty = true;
                st3_doc_set_header(doc);
                ui_input_sync_header_opts(doc);
                ui_input_copy_str(ui->notice, sizeof(ui->notice),
                                  (doc->master_vol & 0x80u) ? "Stereo: on" : "Stereo: off");
            }
            return;
        }
        if (!ctrl && !alt && !shift) {
            if (k == SDLK_4) ui->info_eq_channels = 4;
            else if (k == SDLK_8) ui->info_eq_channels = 8;
            else if (k == SDLK_6) ui->info_eq_channels = 16;
        }
        break;
    }
}

static void handle_setup_default_key(SDL_Keycode k, bool ctrl, bool alt, st3_doc_t *doc, ui_t *ui) {
    if (alt || ctrl) return;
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
        ui_input_reinit_audio_and_reload(doc, ui);
        ui->window_scale_dirty = true;
        snprintf(ui->setup_status, sizeof(ui->setup_status), "Defaults restored");
        return;
    }
    if (k == SDLK_d) {
        st3_config_default_palette_rgb(ui->cfg.custom_rgb);
        ui->cfg.palette = ST3_PALETTE_ST3_CLASSIC;
        snprintf(ui->setup_status, sizeof(ui->setup_status), "Default colors restored");
        return;
    }
    if (ui->setup_zone == SETUP_ZONE_SETTINGS) {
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
        return;
    }
    if (ui->setup_zone == SETUP_ZONE_COLORS) {
        int row = ui->setup_color_row;
        int ch = ui->setup_color_chan;
        if (row < 0) row = 0;
        if (row >= ST3_CUSTOM_COLORS) row = ST3_CUSTOM_COLORS - 1;
        if (ch < 0) ch = 0;
        if (ch > 2) ch = 2;
        if (k == SDLK_LEFTBRACKET || k == SDLK_RIGHTBRACKET || k == SDLK_RETURN || k == SDLK_KP_ENTER) {
            int delta = (k == SDLK_LEFTBRACKET) ? -1 : 1;
            int v = (int)ui->cfg.custom_rgb[row][ch] + delta;
            if (v < 0) v = 0;
            if (v > 63) v = 63;
            ui->cfg.custom_rgb[row][ch] = (uint8_t)v;
            ui->cfg.palette = ST3_PALETTE_ST3_CLASSIC;
            snprintf(ui->setup_status, sizeof(ui->setup_status),
                     "Color %02d: %02u,%02u,%02u", row,
                     (unsigned)ui->cfg.custom_rgb[row][0],
                     (unsigned)ui->cfg.custom_rgb[row][1],
                     (unsigned)ui->cfg.custom_rgb[row][2]);
            return;
        }
        if (k >= SDLK_0 && k <= SDLK_9) {
            int d = (int)(k - SDLK_0);
            int cur = (int)ui->cfg.custom_rgb[row][ch];
            int nv = ui->hex_high ? (d * 10 + (cur % 10)) : ((cur / 10) * 10 + d);
            if (nv > 63) nv = 63;
            ui->cfg.custom_rgb[row][ch] = (uint8_t)nv;
            ui->cfg.palette = ST3_PALETTE_ST3_CLASSIC;
            ui->hex_high = !ui->hex_high;
            snprintf(ui->setup_status, sizeof(ui->setup_status),
                     "Color %02d: %02u,%02u,%02u", row,
                     (unsigned)ui->cfg.custom_rgb[row][0],
                     (unsigned)ui->cfg.custom_rgb[row][1],
                     (unsigned)ui->cfg.custom_rgb[row][2]);
            return;
        }
        return;
    }
    if (ui->setup_zone == SETUP_ZONE_DIRS) {
        if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
            if (ui->setup_dir_row == 0) {
                ui_input_prompt_open(ui, UI_INPUT_SETUP_INS_DIR, 0,
                                     "Default Instrument directory:", ui->cfg.ins_dir);
            } else {
                ui_input_prompt_open(ui, UI_INPUT_SETUP_SONG_DIR, 0,
                                     "Default Song directory:", ui->cfg.song_dir);
            }
            return;
        }
        if (k == SDLK_BACKSPACE) {
            if (ui->setup_dir_row == 0) ui->cfg.ins_dir[0] = '\0';
            else ui->cfg.song_dir[0] = '\0';
            snprintf(ui->setup_status, sizeof(ui->setup_status), "Directory cleared (S to save)");
            return;
        }
        return;
    }
    if (ui->setup_zone == SETUP_ZONE_CHORDS) {
        int row = ui->setup_chord_row;
        int col = ui->setup_chord_col;
        if (row < 0) row = 0;
        if (row >= ST3_CHORD_COUNT) row = ST3_CHORD_COUNT - 1;
        if (col == 0) {
            if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
                ui_input_prompt_open(ui, UI_INPUT_SETUP_CHORD_NAME, row,
                                     "Chord name (max 10 chars):", ui->cfg.chords[row].name);
            } else if (k == SDLK_BACKSPACE) {
                ui->cfg.chords[row].name[0] = '\0';
            }
        } else if (col >= 1 && col <= ST3_CHORD_NOTES) {
            if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
                ui_input_prompt_open(ui, UI_INPUT_SETUP_CHORD_NOTE, row,
                                     "Chord note (C..B, C2..B2, or -):",
                                     st3_chord_note_name(ui->cfg.chords[row].notes[col - 1]));
                ui->input_sub = col - 1;
            } else if (k == SDLK_PERIOD) {
                ui->cfg.chords[row].notes[col - 1] = -1;
            }
        }
    }
}

void ui_input_handle_setup_key(SDL_Keycode k, bool ctrl, bool alt, bool shift,
                               st3_doc_t *doc, ui_t *ui) {
    switch (k) {
    case SDLK_SPACE:
        if (!ctrl && !alt && ui->setup_zone == SETUP_ZONE_CHORDS &&
            ui->setup_chord_col >= 1 && ui->setup_chord_col <= ST3_CHORD_NOTES) {
            int row = ui->setup_chord_row;
            int j = ui->setup_chord_col - 1;
            int v = (int)ui->cfg.chords[row].notes[j] + 1;
            if (v > 23) v = -1;
            ui->cfg.chords[row].notes[j] = (int8_t)v;
        } else {
            st3_engine_toggle_pause();
        }
        break;
    case SDLK_LEFT:
        if (ui->setup_zone == SETUP_ZONE_SETTINGS) apply_setup_change(doc, ui, -1);
        else if (ui->setup_zone == SETUP_ZONE_COLORS) {
            if (ui->setup_color_chan > 0) ui->setup_color_chan--;
            ui->hex_high = true;
        } else if (ui->setup_zone == SETUP_ZONE_CHORDS) {
            if (ui->setup_chord_col > 0) ui->setup_chord_col--;
        }
        ui->hex_high = true;
        break;
    case SDLK_RIGHT:
        if (ui->setup_zone == SETUP_ZONE_SETTINGS) apply_setup_change(doc, ui, 1);
        else if (ui->setup_zone == SETUP_ZONE_COLORS) {
            if (ui->setup_color_chan < 2) ui->setup_color_chan++;
            ui->hex_high = true;
        } else if (ui->setup_zone == SETUP_ZONE_CHORDS) {
            if (ui->setup_chord_col < ST3_CHORD_NOTES) ui->setup_chord_col++;
        }
        ui->hex_high = true;
        break;
    case SDLK_UP:
        if (ui->setup_zone == SETUP_ZONE_SETTINGS) {
            if (ui->setup_row > 0) ui->setup_row--;
        } else if (ui->setup_zone == SETUP_ZONE_COLORS) {
            if (ui->setup_color_row > 0) ui->setup_color_row--;
        } else if (ui->setup_zone == SETUP_ZONE_DIRS) {
            if (ui->setup_dir_row > 0) ui->setup_dir_row--;
        } else if (ui->setup_zone == SETUP_ZONE_CHORDS) {
            if (ui->setup_chord_row > 0) ui->setup_chord_row--;
        }
        ui->hex_high = true;
        break;
    case SDLK_DOWN:
        if (ui->setup_zone == SETUP_ZONE_SETTINGS) {
            if (ui->setup_row < 5) ui->setup_row++;
        } else if (ui->setup_zone == SETUP_ZONE_COLORS) {
            if (ui->setup_color_row + 1 < ST3_CUSTOM_COLORS) ui->setup_color_row++;
        } else if (ui->setup_zone == SETUP_ZONE_DIRS) {
            if (ui->setup_dir_row < 1) ui->setup_dir_row++;
        } else if (ui->setup_zone == SETUP_ZONE_CHORDS) {
            if (ui->setup_chord_row + 1 < ST3_CHORD_COUNT) ui->setup_chord_row++;
        }
        ui->hex_high = true;
        break;
    case SDLK_PAGEUP:
        ui->cur_row = ui->cur_row >= 16 ? ui->cur_row - 16 : 0;
        ui->hex_high = true;
        break;
    case SDLK_PAGEDOWN:
        ui->cur_row = ui->cur_row + 16 < 64 ? ui->cur_row + 16 : 63;
        ui->hex_high = true;
        break;
    case SDLK_HOME:
        if (ui->setup_zone == SETUP_ZONE_SETTINGS) ui->setup_row = 0;
        else if (ui->setup_zone == SETUP_ZONE_COLORS) ui->setup_color_row = 0;
        else if (ui->setup_zone == SETUP_ZONE_DIRS) ui->setup_dir_row = 0;
        else if (ui->setup_zone == SETUP_ZONE_CHORDS) ui->setup_chord_row = 0;
        ui->hex_high = true;
        break;
    case SDLK_END:
        if (ui->setup_zone == SETUP_ZONE_SETTINGS) ui->setup_row = 5;
        else if (ui->setup_zone == SETUP_ZONE_COLORS) ui->setup_color_row = ST3_CUSTOM_COLORS - 1;
        else if (ui->setup_zone == SETUP_ZONE_DIRS) ui->setup_dir_row = 1;
        else if (ui->setup_zone == SETUP_ZONE_CHORDS) ui->setup_chord_row = ST3_CHORD_COUNT - 1;
        ui->hex_high = true;
        break;
    case SDLK_TAB:
        ui->setup_zone = (ui->setup_zone + (shift ? -1 : 1) + SETUP_ZONE_COUNT) % SETUP_ZONE_COUNT;
        ui->hex_high = true;
        break;
    case SDLK_PLUS: case SDLK_KP_PLUS: case SDLK_EQUALS:
        if (ui->setup_zone == SETUP_ZONE_COLORS) {
            adjust_setup_color_brightness(ui, 1);
        } else if (ui->setup_zone == SETUP_ZONE_CHORDS &&
                   ui->setup_chord_col >= 1 && ui->setup_chord_col <= ST3_CHORD_NOTES) {
            int row = ui->setup_chord_row, j = ui->setup_chord_col - 1;
            int v = (int)ui->cfg.chords[row].notes[j] + 1;
            if (v > 23) v = -1;
            ui->cfg.chords[row].notes[j] = (int8_t)v;
        } else if (ui->edit_step < 16) {
            ui->edit_step++;
        }
        break;
    case SDLK_MINUS: case SDLK_KP_MINUS:
        if (ui->setup_zone == SETUP_ZONE_COLORS) {
            adjust_setup_color_brightness(ui, -1);
        } else if (ui->setup_zone == SETUP_ZONE_CHORDS &&
                   ui->setup_chord_col >= 1 && ui->setup_chord_col <= ST3_CHORD_NOTES) {
            int row = ui->setup_chord_row, j = ui->setup_chord_col - 1;
            int v = (int)ui->cfg.chords[row].notes[j] - 1;
            if (v < -1) v = 23;
            ui->cfg.chords[row].notes[j] = (int8_t)v;
        } else if (ui->edit_step > 0) {
            ui->edit_step--;
        }
        break;
    case SDLK_DELETE:
        if (!ctrl && !alt) {
            if (ui->setup_zone == SETUP_ZONE_DIRS) {
                if (ui->setup_dir_row == 0) ui->cfg.ins_dir[0] = '\0';
                else ui->cfg.song_dir[0] = '\0';
                snprintf(ui->setup_status, sizeof(ui->setup_status), "Directory cleared (S to save)");
            } else if (ui->setup_zone == SETUP_ZONE_CHORDS) {
                if (ui->setup_chord_col == 0) {
                    ui->cfg.chords[ui->setup_chord_row].name[0] = '\0';
                } else if (ui->setup_chord_col >= 1 && ui->setup_chord_col <= ST3_CHORD_NOTES) {
                    ui->cfg.chords[ui->setup_chord_row].notes[ui->setup_chord_col - 1] = -1;
                }
            }
        }
        break;
    default:
        handle_setup_default_key(k, ctrl, alt, doc, ui);
        break;
    }
}

void ui_input_handle_status_key(SDL_Keycode k, bool ctrl, bool alt, bool shift,
                                st3_doc_t *doc, ui_t *ui) {
    (void)doc;
    switch (k) {
    case SDLK_SPACE:
        st3_engine_toggle_pause();
        break;
    case SDLK_LEFT: {
        st3_engine_state_t t;
        st3_engine_get_state(&t);
        st3_engine_goto(t.order > 0 ? t.order - 1 : 0, 0);
        ui->hex_high = true;
        break;
    }
    case SDLK_RIGHT: {
        st3_engine_state_t t;
        st3_engine_get_state(&t);
        st3_engine_goto(t.order + 1, 0);
        ui->hex_high = true;
        break;
    }
    case SDLK_UP:
        if (ui->cur_row > 0) ui->cur_row--;
        ui->hex_high = true;
        break;
    case SDLK_DOWN:
        if (ui->cur_row < 63) ui->cur_row++;
        ui->hex_high = true;
        break;
    case SDLK_PAGEUP:
        ui->cur_row = ui->cur_row >= 16 ? ui->cur_row - 16 : 0;
        ui->hex_high = true;
        break;
    case SDLK_PAGEDOWN:
        ui->cur_row = ui->cur_row + 16 < 64 ? ui->cur_row + 16 : 63;
        ui->hex_high = true;
        break;
    case SDLK_HOME:
        st3_engine_goto(0, 0);
        ui->hex_high = true;
        break;
    case SDLK_END:
        ui->hex_high = true;
        break;
    case SDLK_TAB:
        ui->cur_ch = (ui->cur_ch + (shift ? -1 : 1) + 32) % 32;
        ui_sync_pattern_scroll(ui);
        ui->hex_high = true;
        break;
    case SDLK_PLUS: case SDLK_KP_PLUS: case SDLK_EQUALS:
        if (ui->edit_step < 16) ui->edit_step++;
        break;
    case SDLK_MINUS: case SDLK_KP_MINUS:
        if (ui->edit_step > 0) ui->edit_step--;
        break;
    default:
        if (!alt && !ctrl && k >= SDLK_1 && k <= SDLK_8) {
            int idx = (int)(k - SDLK_1);
            const char *dn = st3_audio_device_name_at(idx);
            if (dn) {
                snprintf(ui->cfg.audio_device, sizeof(ui->cfg.audio_device), "%s", dn);
                st3_audio_set_device(dn);
                st3_audio_reopen();
            }
        }
        break;
    }
}

void ui_input_handle_help_key(SDL_Keycode k, bool ctrl, bool alt, bool shift,
                              st3_doc_t *doc, ui_t *ui) {
    (void)ctrl;
    (void)alt;
    (void)doc;
    switch (k) {
    case SDLK_SPACE:
        st3_engine_toggle_pause();
        break;
    case SDLK_LEFT:
    case SDLK_PAGEUP:
        ui->help_page = (ui->help_page + UI_HELP_COUNT - 1) % UI_HELP_COUNT;
        ui->hex_high = true;
        break;
    case SDLK_RIGHT:
    case SDLK_PAGEDOWN:
        ui->help_page = (ui->help_page + 1) % UI_HELP_COUNT;
        ui->hex_high = true;
        break;
    case SDLK_UP:
        if (ui->cur_row > 0) ui->cur_row--;
        ui->hex_high = true;
        break;
    case SDLK_DOWN:
        if (ui->cur_row < 63) ui->cur_row++;
        ui->hex_high = true;
        break;
    case SDLK_HOME:
        st3_engine_goto(0, 0);
        ui->hex_high = true;
        break;
    case SDLK_END:
        ui->hex_high = true;
        break;
    case SDLK_TAB:
        ui->cur_ch = (ui->cur_ch + (shift ? -1 : 1) + 32) % 32;
        ui_sync_pattern_scroll(ui);
        ui->hex_high = true;
        break;
    case SDLK_PLUS: case SDLK_KP_PLUS: case SDLK_EQUALS:
        if (ui->edit_step < 16) ui->edit_step++;
        break;
    case SDLK_MINUS: case SDLK_KP_MINUS:
        if (ui->edit_step > 0) ui->edit_step--;
        break;
    default:
        break;
    }
}
