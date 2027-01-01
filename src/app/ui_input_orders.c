#include "app/ui_input_internal.h"

#include <stdio.h>
#include <string.h>

#include "app/ui_grid.h"
#include "engine/st3_engine.h"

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
            ui_input_sync_orders(doc);
        }
        return;
    }
    if (ui->f1_zone == F1_ZONE_CHANNELS) {
        int ch = ui->f1_ch_row;
        if (ch < 0 || ch >= 32) return;
        if (!ui->f1_ch_pan) {
            doc->channels[ch] = cycle_st3_channel(doc->channels[ch], dir);
            st3_doc_set_header(doc);
            ui_input_sync_channels(doc);
        } else {
            int p = (doc->has_default_pan && (doc->default_pan[ch] & 0x20u))
                  ? (int)(doc->default_pan[ch] & 0x0Fu) : 7;
            p += dir;
            if (p < 0) p = 0;
            if (p > 15) p = 15;
            doc->has_default_pan = true;
            doc->default_pan[ch] = (uint8_t)(0x20u | (uint8_t)p);
            doc->dirty = true;
            ui_input_sync_channels(doc);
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
                ui_input_sync_globals(doc);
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
                ui_input_sync_globals(doc);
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
                ui_input_sync_globals(doc);
            }
            break;
        }
        case 3: { /* MasterVol (0x10..0x7F preserving stereo bit 0x80) */
            int mv = (int)(doc->master_vol & 0x7Fu) + dir;
            if (mv < 0x10) mv = 0x10;
            if (mv > 0x7F) mv = 0x7F;
            doc->master_vol = (uint8_t)((doc->master_vol & 0x80u) | (uint8_t)mv);
            st3_doc_set_header(doc);
            ui_input_sync_header_opts(doc);
            break;
        }
        case 4: doc->flags ^= 8u;  st3_doc_set_header(doc); ui_input_sync_header_opts(doc); break;
        case 5: doc->flags ^= 16u; st3_doc_set_header(doc); ui_input_sync_header_opts(doc); break;
        case 6: doc->flags ^= 64u; st3_doc_set_header(doc); ui_input_sync_header_opts(doc); break;
        case 7: ui->mod_edit_mode = !ui->mod_edit_mode; break;
        case 8: { /* UltraClick 16 -> 24 -> 32 */
            int idx = (doc->ultraclick == 24) ? 1 : (doc->ultraclick == 32) ? 2 : 0;
            idx = (idx + dir + 3) % 3;
            doc->ultraclick = (uint8_t)(idx == 0 ? 16 : idx == 1 ? 24 : 32);
            st3_doc_set_header(doc);
            ui_input_reload_engine(doc);
            break;
        }
        case 9:
            doc->master_vol ^= 0x80u;
            st3_doc_set_header(doc);
            ui_input_sync_header_opts(doc);
            break;
        default:
            break;
        }
    }
}

static void handle_orders_default_key(SDL_Keycode k, bool ctrl, bool alt, bool shift,
                                      int nib, st3_doc_t *doc, ui_t *ui) {
    if (!doc->data || ctrl || alt) return;
    if (ui->f1_zone == F1_ZONE_SONG) {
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
                ui_input_sync_channels(doc);
            }
        } else {
            if (nib >= 0) {
                doc->has_default_pan = true;
                doc->default_pan[ch] = (uint8_t)(0x20u | (uint8_t)(nib & 0x0F));
                doc->dirty = true;
                ui_input_sync_channels(doc);
            } else if (k == SDLK_PERIOD) {
                doc->default_pan[ch] = 0;
                doc->dirty = true;
                ui_input_sync_channels(doc);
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
                    ui_input_sync_globals(doc);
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
                    ui_input_sync_globals(doc);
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
                    ui_input_sync_globals(doc);
                }
            } else if (r == 3) {
                uint8_t base = doc->master_vol & 0x7Fu;
                int nv = ui->hex_high ? (((nib & 0xF) << 4) | (base & 0x0F)) : ((base & 0xF0) | (nib & 0xF));
                if (nv < 0x10) nv = 0x10;
                if (nv > 0x7F) nv = 0x7F;
                doc->master_vol = (uint8_t)((doc->master_vol & 0x80u) | (uint8_t)nv);
                st3_doc_set_header(doc);
                ui_input_sync_header_opts(doc);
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
            ui_input_sync_globals(doc);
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
            ui_input_sync_orders(doc);
        }
        ui->hex_high = !ui->hex_high;
    }
}

void ui_input_handle_orders_key(SDL_Keycode k, bool ctrl, bool alt, bool shift,
                                int nib, st3_doc_t *doc, ui_t *ui) {
    bool in_song = (ui_inline_field(doc, ui) == UI_INLINE_F1_SONG);
    switch (k) {
    case SDLK_BACKSPACE:
        if (!ctrl && !alt && in_song) ui_input_inline_backspace(doc, ui);
        break;
    case SDLK_SPACE:
        if (!ctrl && !alt && in_song) {
            break;
        }
        if (!ctrl && !alt &&
            ((ui->f1_zone == F1_ZONE_CHANNELS && !ui->f1_ch_pan) ||
             (ui->f1_zone == F1_ZONE_GLOBALS && ui->f1_var_row >= 4 && ui->f1_var_row <= 9))) {
            adjust_f1_value(doc, ui, 1);
        } else {
            st3_engine_toggle_pause();
        }
        break;
    case SDLK_LEFT:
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
        break;
    case SDLK_RIGHT:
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
        break;
    case SDLK_UP:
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
        ui->hex_high = true;
        break;
    case SDLK_DOWN:
        if (ui->f1_zone == F1_ZONE_ORDERS) {
            int maxo = (doc->data && doc->ord_num > 0) ? (doc->ord_num - 1) : 0;
            if (ui->ord_row < maxo) ui->ord_row++;
        } else if (ui->f1_zone == F1_ZONE_CHANNELS) {
            int hi = (ui->f1_ch_row >= 16) ? 31 : 15;
            if (ui->f1_ch_row < hi) ui->f1_ch_row++;
        } else if (ui->f1_zone == F1_ZONE_GLOBALS) {
            if (ui->f1_var_row < 9) ui->f1_var_row++;
        }
        ui->hex_high = true;
        break;
    case SDLK_PAGEUP:
        if (ui->f1_zone == F1_ZONE_ORDERS) ui->ord_row = ui->ord_row >= 16 ? ui->ord_row - 16 : 0;
        else if (ui->f1_zone == F1_ZONE_CHANNELS) ui->f1_ch_row = (ui->f1_ch_row >= 16) ? 16 : 0;
        else if (ui->f1_zone == F1_ZONE_GLOBALS) ui->f1_var_row = 0;
        ui->hex_high = true;
        break;
    case SDLK_PAGEDOWN:
        if (ui->f1_zone == F1_ZONE_ORDERS) {
            int maxo = (doc->data && doc->ord_num > 0) ? (doc->ord_num - 1) : 0;
            ui->ord_row = ui->ord_row + 16 <= maxo ? ui->ord_row + 16 : maxo;
        } else if (ui->f1_zone == F1_ZONE_CHANNELS) {
            ui->f1_ch_row = (ui->f1_ch_row >= 16) ? 31 : 15;
        } else if (ui->f1_zone == F1_ZONE_GLOBALS) {
            ui->f1_var_row = 9;
        }
        ui->hex_high = true;
        break;
    case SDLK_HOME:
        if (ui->f1_zone == F1_ZONE_ORDERS) ui->ord_row = 0;
        else if (ui->f1_zone == F1_ZONE_CHANNELS) ui->f1_ch_row = (ui->f1_ch_row >= 16) ? 16 : 0;
        else if (ui->f1_zone == F1_ZONE_GLOBALS) ui->f1_var_row = 0;
        ui->hex_high = true;
        break;
    case SDLK_END:
        if (ui->f1_zone == F1_ZONE_ORDERS) ui->ord_row = (doc->data && doc->ord_num > 0) ? (doc->ord_num - 1) : 0;
        else if (ui->f1_zone == F1_ZONE_CHANNELS) ui->f1_ch_row = (ui->f1_ch_row >= 16) ? 31 : 15;
        else if (ui->f1_zone == F1_ZONE_GLOBALS) ui->f1_var_row = 9;
        ui->hex_high = true;
        break;
    case SDLK_TAB:
        ui->f1_zone = (ui->f1_zone + (shift ? -1 : 1) + F1_ZONE_COUNT) % F1_ZONE_COUNT;
        ui->hex_high = true;
        break;
    case SDLK_PLUS: case SDLK_KP_PLUS: case SDLK_EQUALS:
        if (!in_song) adjust_f1_value(doc, ui, 1);
        break;
    case SDLK_MINUS: case SDLK_KP_MINUS:
        if (!in_song) adjust_f1_value(doc, ui, -1);
        break;
    case SDLK_INSERT:
        if (ui->f1_zone == F1_ZONE_ORDERS && doc->data && doc->ord_num < ST3DOC_MAX_ORDERS) {
            int at = ui->ord_row < 0 ? 0 : ui->ord_row;
            if (at > doc->ord_num) at = doc->ord_num;
            for (int i = doc->ord_num; i > at; i--) doc->orders[i] = doc->orders[i - 1];
            doc->orders[at] = 0;
            doc->ord_num++;
            doc->dirty = true;
            ui_input_sync_orders(doc);
        }
        break;
    case SDLK_DELETE:
        if (doc->data) {
            if (ui->f1_zone == F1_ZONE_CHANNELS) {
                int ch = ui->f1_ch_row;
                if (ch >= 0 && ch < 32) {
                    if (!ui->f1_ch_pan) {
                        doc->channels[ch] = 255u;
                        st3_doc_set_header(doc);
                        ui_input_sync_channels(doc);
                    } else {
                        doc->default_pan[ch] = 0;
                        doc->dirty = true;
                        ui_input_sync_channels(doc);
                    }
                }
            } else if (ui->f1_zone == F1_ZONE_ORDERS && ui->ord_row < doc->ord_num && doc->ord_num > 1) {
                for (int i = ui->ord_row; i + 1 < doc->ord_num; i++) doc->orders[i] = doc->orders[i + 1];
                doc->ord_num--;
                if (ui->ord_row >= doc->ord_num) ui->ord_row = doc->ord_num - 1;
                doc->dirty = true;
                ui_input_sync_orders(doc);
            }
        }
        break;
    default:
        handle_orders_default_key(k, ctrl, alt, shift, nib, doc, ui);
        break;
    }
}
