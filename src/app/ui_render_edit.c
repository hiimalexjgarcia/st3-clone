#include "app/ui_render_internal.h"

#include <stdio.h>

#include "app/ui_grid.h"

void ui_render_orders_page(SDL_Renderer *r, const st3_engine_state_t *st, const st3_doc_t *doc, const ui_t *ui) {
    char line[128];
    int ordn = doc ? doc->ord_num : 0;
    int start = ui->ord_row - 12;
    if (start > ordn - 32) start = ordn - 32;
    if (start < 0) start = 0;

    /* Zone 0: 32-row decimal Order List */
    ui_draw_well(r, 6, 16, 4, 32, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
    for (int i = 0; i < 32; i++) {
        int o = start + i;
        snprintf(line, sizeof(line), "%03d", o);
        ui_draw_text(r, 2, 16 + i, PAL.panel_fg, PAL.panel, line);
        if (!doc || o >= ordn) {
            ui_draw_text_n(r, 6, 16 + i, 4, PAL.well_fg, PAL.well_bg, " -- ");
            continue;
        }
        uint8_t v = doc->orders[o];
        char ob[16];
        if (v == 255) snprintf(ob, sizeof(ob), " -- ");
        else if (v == 254) snprintf(ob, sizeof(ob), " ++ ");
        else if (v < 100) snprintf(ob, sizeof(ob), " %02u ", (unsigned)v);
        else snprintf(ob, sizeof(ob), " %02X ", (unsigned)v);
        bool is_cur = (o == ui->ord_row);
        bool is_play = (o == st->order);
        bool focused = (ui->f1_zone == F1_ZONE_ORDERS);
        SDL_Color fg = (is_cur && focused) ? PAL.field_fg : (is_play ? PAL.well_hi : PAL.well_fg);
        SDL_Color bg = (is_cur && focused) ? PAL.field_bg
                     : is_cur              ? PAL.cur_bg
                     : is_play             ? PAL.play_bg
                                           : PAL.well_bg;
        ui_draw_text_n(r, 6, 16 + i, 4, fg, bg, ob);
    }

    /* Zone 1: 32 Channels (01..16, 17..32) & Default Pan */
    ui_draw_well(r, 15, 16, 8, 16, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
    ui_draw_well(r, 28, 16, 8, 16, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
    for (int ch = 0; ch < 32; ch++) {
        int col_idx = (ch < 16) ? 0 : 1;
        int row = (ch < 16) ? ch : (ch - 16);
        int num_x = col_idx ? 25 : 12;
        int well_x = col_idx ? 28 : 15;
        int y = 16 + row;
        snprintf(line, sizeof(line), "%02d", ch + 1);
        ui_draw_text(r, num_x, y,
                     (ui->f1_zone == F1_ZONE_CHANNELS && ch == ui->f1_ch_row) ? PAL.bevel_hi : PAL.panel_fg,
                     PAL.panel, line);
        const char *lbl = doc ? st3_doc_channel_label(doc->channels[ch]) : "(--)";
        char pchar = '.';
        if (doc && doc->has_default_pan && (doc->default_pan[ch] & 0x20u)) {
            static const char HEX[] = "0123456789ABCDEF";
            pchar = HEX[doc->default_pan[ch] & 0x0Fu];
        }
        bool is_sel = (ui->f1_zone == F1_ZONE_CHANNELS && ch == ui->f1_ch_row);
        bool sel_map = is_sel && !ui->f1_ch_pan;
        bool sel_pan = is_sel && ui->f1_ch_pan;
        char lbl_buf[8];
        snprintf(lbl_buf, sizeof(lbl_buf), "%-4s", lbl);
        ui_draw_char(r, well_x, y, ' ', PAL.well_fg, PAL.well_bg);
        ui_draw_text_n(r, well_x + 1, y, 4,
                       sel_map ? PAL.field_fg : ((doc && doc->channels[ch] < 128u) ? PAL.well_fg : PAL.panel_dim),
                       sel_map ? PAL.field_bg : PAL.well_bg,
                       lbl_buf);
        ui_draw_char(r, well_x + 5, y, ' ', PAL.well_fg, PAL.well_bg);
        ui_draw_char(r, well_x + 6, y, (unsigned char)pchar,
                     sel_pan ? PAL.field_fg : ((pchar != '.') ? PAL.well_hi : PAL.well_fg),
                     sel_pan ? PAL.field_bg : PAL.well_bg);
        ui_draw_char(r, well_x + 7, y, ' ', PAL.well_fg, PAL.well_bg);
    }

    /* Zone 2: Global Variables (Init & Current) */
    static const char *const VAR_LABELS[10] = {
        "Tempo",
        "Speed",
        "GlobalVol (00..40)",
        "MasterVol (10..7F)",
        "Vol0 Optimizations",
        "Force Amiga Limits",
        "Fast volumeslides",
        "MOD edit mode",
        "UltraClick-removal",
        "Enable Stereo",
    };
    ui_draw_text(r, 62, 15, PAL.panel_fg, PAL.panel, "Init");
    ui_draw_text(r, 69, 15, PAL.panel_fg, PAL.panel, "Current");
    ui_draw_well(r, 62, 17, 5, 10, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
    ui_draw_well(r, 69, 17, 5, 10, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);

    int uc_init = (doc && (doc->ultraclick == 16 || doc->ultraclick == 24 || doc->ultraclick == 32))
                ? (int)doc->ultraclick : 16;
    int uc_cur = (st->ultraclick == 16 || st->ultraclick == 24 || st->ultraclick == 32)
               ? st->ultraclick : 16;
    int cur_tempo = (st->playing && st->tempo > 0) ? st->tempo
                  : (doc && doc->init_tempo > 0) ? doc->init_tempo : st->tempo;
    int cur_speed = (st->playing && st->speed > 0) ? st->speed
                  : (doc && doc->init_speed > 0) ? doc->init_speed : st->speed;
    int cur_gvol = (st->playing || st->global_volume > 0) ? st->global_volume
                 : (doc ? doc->global_vol : 0);
    int cur_mvol = (st->master_vol > 0) ? st->master_vol
                 : (doc ? (int)(doc->master_vol & 0x7Fu) : 0);

    for (int i = 0; i < 10; i++) {
        int y = 17 + i;
        snprintf(line, sizeof(line), "%20s", VAR_LABELS[i]);
        ui_draw_text_n(r, 41, y, 20, PAL.panel_fg, PAL.panel, line);

        char ib[16], cb[16];
        switch (i) {
        case 0:
            snprintf(ib, sizeof(ib), " %02X  ", doc ? (unsigned)(doc->init_tempo & 0xFFu) : 0u);
            snprintf(cb, sizeof(cb), " %02X  ", (unsigned)(cur_tempo & 0xFF));
            break;
        case 1:
            snprintf(ib, sizeof(ib), " %02u  ", doc ? (unsigned)(doc->init_speed % 100u) : 0u);
            snprintf(cb, sizeof(cb), " %02d  ", cur_speed >= 0 ? (cur_speed % 100) : 0);
            break;
        case 2:
            snprintf(ib, sizeof(ib), " %02X  ", doc ? (unsigned)(doc->global_vol & 0x7Fu) : 0u);
            snprintf(cb, sizeof(cb), " %02X  ", (unsigned)(cur_gvol & 0x7F));
            break;
        case 3:
            snprintf(ib, sizeof(ib), " %02X  ", doc ? (unsigned)(doc->master_vol & 0x7Fu) : 0u);
            snprintf(cb, sizeof(cb), " %02X  ", (unsigned)(cur_mvol & 0x7F));
            break;
        case 4:
            snprintf(ib, sizeof(ib), "%s", (doc && (doc->flags & 8u)) ? " on  " : " --  ");
            snprintf(cb, sizeof(cb), "%s", (st->flags & 8u) ? " on  " : " --  ");
            break;
        case 5:
            snprintf(ib, sizeof(ib), "%s", (doc && (doc->flags & 16u)) ? " on  " : " --  ");
            snprintf(cb, sizeof(cb), "%s", (st->flags & 16u) ? " on  " : " --  ");
            break;
        case 6:
            snprintf(ib, sizeof(ib), "%s", (doc && (doc->flags & 64u)) ? " on  " : " --  ");
            snprintf(cb, sizeof(cb), "%s", (st->flags & 64u) ? " on  " : " --  ");
            break;
        case 7:
            snprintf(ib, sizeof(ib), "%s", ui->mod_edit_mode ? " on  " : " --  ");
            snprintf(cb, sizeof(cb), "%s", ui->mod_edit_mode ? " on  " : " --  ");
            break;
        case 8:
            snprintf(ib, sizeof(ib), " %2d  ", uc_init / 2);
            snprintf(cb, sizeof(cb), " %2d  ", uc_cur / 2);
            break;
        case 9:
            snprintf(ib, sizeof(ib), "%s", (doc && (doc->master_vol & 0x80u)) ? " on  " : " --  ");
            snprintf(cb, sizeof(cb), "%s",
                     (st->playing ? st->stereo : (doc && (doc->master_vol & 0x80u))) ? " on  " : " --  ");
            break;
        default:
            ib[0] = cb[0] = '\0';
            break;
        }
        bool active_var = (ui->f1_zone == F1_ZONE_GLOBALS && ui->f1_var_row == i);
        ui_draw_text_n(r, 62, y, 5, active_var ? PAL.field_fg : PAL.well_fg,
                       active_var ? PAL.field_bg : PAL.well_bg, ib);
        ui_draw_text_n(r, 69, y, 5, PAL.well_hi, PAL.well_bg, cb);
    }

    /* Zone 3: Inline Song Name Box */
    bool song_sel = (ui->f1_zone == F1_ZONE_SONG);
    bool song_inline = (ui_inline_field(doc, ui) == UI_INLINE_F1_SONG);
    ui_draw_text(r, 12, 34, song_sel ? PAL.bevel_hi : PAL.panel_fg, PAL.panel, "Song");
    ui_draw_well(r, 17, 34, 29, 1, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
    ui_draw_inline_text_field(r, 17, 34, 28, 28, doc ? doc->name : "", song_inline, PAL.well_hi, PAL.well_bg);
    ui_draw_char(r, 45, 34, ' ', PAL.well_hi, song_inline ? PAL.cur_bg : PAL.well_bg);

    /* Compact F1 key legend */
    ui_draw_text(r, 15, 38, PAL.panel_fg, PAL.panel, "F1 Keys:");
    ui_draw_text(r, 15, 39, PAL.bevel_hi, PAL.panel, "Tab / Shift+Tab    Switch zone (Orders/Channels/Globals/Song)");
    ui_draw_text(r, 15, 40, PAL.bevel_hi, PAL.panel, "Orders: 0-9 dec    Enter/G open pat   +/- (++/--)   Ins/Del");
    ui_draw_text(r, 15, 41, PAL.bevel_hi, PAL.panel, "Channels: +/- map  0-F pan            Del/. clear");
    ui_draw_text(r, 15, 42, PAL.bevel_hi, PAL.panel, "Globals: +/- val   0-F hex (rows 0-3) Enter/Space toggle");
    ui_draw_text(r, 15, 43, PAL.bevel_hi, PAL.panel, "Song: Type inline (or Ctrl+Shift+N from any screen)");
    ui_draw_text(r, 15, 44, PAL.bevel_hi, PAL.panel, "S/s spd  T/t tmp   (in Orders)        Ctrl+Z/Y undo/redo");
    ui_draw_text(r, 2, 48, PAL.panel_dim, PAL.panel, "Tab zone  Arrows move  Enter/G jump  +/- edit  S/s spd T/t tmp");
}

static void draw_pattern_slot_tab(SDL_Renderer *r, const st3_engine_state_t *st,
                                  const st3_doc_t *doc, int cx, int ch) {
    char line[32];
    bool muted = (st->mute_mask & (1u << ch)) != 0;
    snprintf(line, sizeof(line), " %02d: %-4s%c", ch + 1,
             st3_doc_channel_label(doc ? doc->channels[ch] : 255u),
             muted ? '*' : ' ');
    ui_draw_text_n(r, cx + 1, 15, 10, muted ? PAL.well_fg : PAL.ch_hdr_fg, PAL.ch_hdr_bg, line);
}

static void draw_pattern_slot_cell(SDL_Renderer *r, const st3_doc_t *doc, const ui_t *ui,
                                   int pat, int row, int y, int cx, int ch,
                                   bool is_beat_minor, bool is_beat_major, SDL_Color row_bg) {
    st3_cell_t *c = doc ? st3_doc_cell((st3_doc_t *)doc, pat, row, ch) : NULL;
    char ct[16];
    ui_cell_text(c, ct);
    uint8_t warn = ui->mod_edit_mode ? ui_cell_mod_warn(c) : 0u;
    bool active_cell = (row == ui->cur_row && ch == ui->cur_ch);
    bool chord_cursor = (!active_cell && ui->chord_idx >= 0 && row == ui->cur_row &&
                         (ui_chord_channel_mask(ui) & (1u << ch)) != 0);
    bool in_blk = ui_block_contains(ui, pat, row, ch);
    SDL_Color cell_base_bg = (active_cell || chord_cursor) ? PAL.cur_bg
                           : in_blk      ? ((is_beat_minor || is_beat_major) ? PAL.blk_beat : PAL.blk_bg)
                                         : row_bg;
    for (int k = 0; k < 13; k++) {
        bool active_field = false;
        bool is_warn = false;
        if (active_cell) {
            if (ui->cur_field == 0) active_field = (k >= 0 && k <= 2);
            else if (ui->cur_field == 1) active_field = (k >= 4 && k <= 5);
            else if (ui->cur_field == 2) active_field = (k >= 7 && k <= 8);
            else if (ui->cur_field == 3) active_field = (k == 10);
            else if (ui->cur_field == 4) active_field = (k >= 11 && k <= 12);
        }
        if (k >= 0 && k <= 2) is_warn = (warn & UI_MOD_WARN_NOTE) != 0;
        else if (k >= 4 && k <= 5) is_warn = (warn & UI_MOD_WARN_INS) != 0;
        else if (k >= 7 && k <= 8) is_warn = (warn & UI_MOD_WARN_VOL) != 0;
        else if (k >= 10 && k <= 12) is_warn = (warn & UI_MOD_WARN_CMD) != 0;

        unsigned char glyph = (k == 10) ? (unsigned char)ct[k] : ui_render_cell_char(ct[k]);
        SDL_Color cfg = active_field ? PAL.field_fg
                      : (chord_cursor && k <= 2) ? PAL.bevel_hi
                      : is_warn      ? PAL.err_fg
                      : in_blk       ? PAL.well_white
                                     : PAL.well_fg;
        SDL_Color cbg = active_field ? PAL.field_bg : cell_base_bg;
        ui_draw_char(r, cx + k, y, glyph, cfg, cbg);
    }
}

static void draw_pattern_slot_footer(SDL_Renderer *r, const ui_t *ui, int cx, int ch) {
    if (ch == ui->cur_ch) {
        ui_draw_char(r, cx + 0, 48, (unsigned char)UI_GLYPH_ARROW_U, PAL.bevel_hi, PAL.panel);
        ui_draw_char(r, cx + 1, 48, (unsigned char)UI_GLYPH_ARROW_U, PAL.bevel_hi, PAL.panel);
        ui_draw_char(r, cx + 2, 48, (unsigned char)UI_GLYPH_ARROW_U, PAL.bevel_hi, PAL.panel);
        if (ui->edit_mask & UI_EDIT_MASK_INS) {
            ui_draw_char(r, cx + 4, 48, (unsigned char)UI_GLYPH_ARROW_U, PAL.bevel_hi, PAL.panel);
            ui_draw_char(r, cx + 5, 48, (unsigned char)UI_GLYPH_ARROW_U, PAL.bevel_hi, PAL.panel);
        }
        if (ui->edit_mask & UI_EDIT_MASK_VOL) {
            ui_draw_char(r, cx + 7, 48, (unsigned char)UI_GLYPH_ARROW_U, PAL.bevel_hi, PAL.panel);
            ui_draw_char(r, cx + 8, 48, (unsigned char)UI_GLYPH_ARROW_U, PAL.bevel_hi, PAL.panel);
        }
        if (ui->edit_mask & UI_EDIT_MASK_CMD) {
            ui_draw_char(r, cx + 10, 48, (unsigned char)UI_GLYPH_ARROW_U, PAL.bevel_hi, PAL.panel);
            ui_draw_char(r, cx + 11, 48, (unsigned char)UI_GLYPH_ARROW_U, PAL.bevel_hi, PAL.panel);
            ui_draw_char(r, cx + 12, 48, (unsigned char)UI_GLYPH_ARROW_U, PAL.bevel_hi, PAL.panel);
        }
    }
    if ((ui->poly_mask & (1u << ch)) != 0) {
        ui_draw_char(r, cx + 3, 48, 'M', PAL.bevel_hi, PAL.panel);
    }
}

void ui_render_pattern_page(SDL_Renderer *r, const st3_engine_state_t *st, const st3_doc_t *doc, ui_t *ui) {
    char line[128];
    int pat = ui->cur_pat;
    if (doc && pat >= doc->pat_num) pat = doc->pat_num ? doc->pat_num - 1 : 0;

    ui_sync_pattern_scroll(ui);

    char beat_buf[16];
    if (ui->beat_rows > 0) snprintf(beat_buf, sizeof(beat_buf), "%d", ui->beat_rows);
    else snprintf(beat_buf, sizeof(beat_buf), "off");
    snprintf(line, sizeof(line), "Pat %02d/%02d Skip:%d Beat:%s%s  , mask Alt+N poly Alt+T/R pin Ctrl+B",
             pat, doc && doc->pat_num ? doc->pat_num - 1 : 0, ui->edit_step,
             beat_buf, ui->mod_edit_mode ? " [MOD]" : "");
    ui_draw_text_n(r, 3, 13, 74, PAL.panel_dim, PAL.panel, line);

    int S = ui->stat_count;
    if (S < 0) S = 0;
    if (S > 4) S = 4;
    int R = 5 - S;
    int row_num_x = 2 + S * 14;
    int right_x = 5 + S * 14;

    /* Row 15 channel tabs (10 cols each, centered at cx+1) */
    for (int i = 0; i < S; i++) {
        int ch = ui->stat_ch[i];
        if (ch >= 0 && ch < 32) {
            draw_pattern_slot_tab(r, st, doc, 2 + i * 14, ch);
        }
    }
    for (int j = 0; j < R; j++) {
        int ch = ui->pat_left_ch + j;
        if (ch >= 0 && ch < 32) {
            draw_pattern_slot_tab(r, st, doc, right_x + j * 14, ch);
        }
    }

    /* Wells for stationary left window (if S > 0) and scrollable right window */
    if (S > 0) {
        ui_draw_well(r, 2, 16, S * 14 - 1, 32, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
        for (int i = 1; i < S; i++) {
            ui_draw_channel_sep(r, 2 + i * 14 - 1, 16, 32, PAL.panel, PAL.well_bg);
        }
    }
    ui_draw_well(r, right_x, 16, R * 14 - 1, 32, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
    for (int j = 1; j < R; j++) {
        ui_draw_channel_sep(r, right_x + j * 14 - 1, 16, 32, PAL.panel, PAL.well_bg);
    }

    if (ui->cur_row < ui->top_row) ui->top_row = ui->cur_row;
    if (ui->cur_row >= ui->top_row + 32) ui->top_row = ui->cur_row - 31;
    if (ui->top_row < 0) ui->top_row = 0;
    if (ui->top_row > 32) ui->top_row = 32;

    int b_minor = ui->beat_rows;
    int b_major = (b_minor > 0) ? (b_minor * 4) : 0;

    for (int i = 0; i < 32; i++) {
        int row = ui->top_row + i;
        if (row >= 64) break;
        int y = 16 + i;
        bool is_play_row = (st->playing && row == st->row && pat == st->pattern);
        bool is_mark_row = (ui->mark_set && ui->mark_pat == pat && row == ui->mark_row);
        bool is_beat_major = (b_major > 0) && (row % b_major == 0);
        bool is_beat_minor = (b_minor > 0) && (row % b_minor == 0);
        SDL_Color row_bg = is_play_row   ? PAL.play_bg
                         : is_beat_major ? PAL.beat16_bg
                         : is_beat_minor ? PAL.beat4_bg
                                         : PAL.well_bg;

        char rb[16];
        snprintf(rb, sizeof(rb), "%02d", row);
        SDL_Color rfg = (row == ui->cur_row) ? PAL.bevel_hi : PAL.panel_fg;
        ui_draw_text(r, row_num_x, y, rfg, PAL.panel, rb);
        if (is_play_row || is_mark_row) {
            ui_draw_char(r, 1, y, (unsigned char)UI_GLYPH_ARROW_R, PAL.panel_fg, PAL.panel);
        }

        for (int si = 0; si < S; si++) {
            int cx = 2 + si * 14;
            int ch = ui->stat_ch[si];
            if (ch >= 0 && ch < 32) {
                draw_pattern_slot_cell(r, doc, ui, pat, row, y, cx, ch, is_beat_minor, is_beat_major, row_bg);
            } else {
                ui_fill_cells(r, cx, y, 13, 1, row_bg);
            }
        }
        for (int sj = 0; sj < R; sj++) {
            int cx = right_x + sj * 14;
            int ch = ui->pat_left_ch + sj;
            if (ch >= 0 && ch < 32) {
                draw_pattern_slot_cell(r, doc, ui, pat, row, y, cx, ch, is_beat_minor, is_beat_major, row_bg);
            } else {
                ui_fill_cells(r, cx, y, 13, 1, row_bg);
            }
        }
    }

    /* Row 48: live edit-mask markers and polychannel 'M' across all visible slots */
    for (int i = 0; i < S; i++) {
        int ch = ui->stat_ch[i];
        if (ch >= 0 && ch < 32) draw_pattern_slot_footer(r, ui, 2 + i * 14, ch);
    }
    for (int j = 0; j < R; j++) {
        int ch = ui->pat_left_ch + j;
        if (ch >= 0 && ch < 32) draw_pattern_slot_footer(r, ui, right_x + j * 14, ch);
    }
}
