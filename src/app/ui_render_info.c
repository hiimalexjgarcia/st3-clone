#include "app/ui_render_internal.h"

#include <stdio.h>
#include <string.h>

#include "app/ui_grid.h"

static int info_resolve_channels(const st3_engine_telemetry_t *tel, const st3_doc_t *doc, int out_ch[32]) {
    int n = 0;
    if (tel && tel->active_ch_count > 0) {
        for (int i = 0; i < tel->active_ch_count && i < 32; i++) out_ch[n++] = tel->active_ch_map[i];
        return n;
    }
    if (doc && doc->data) {
        for (int c = 0; c < 32; c++) {
            if (doc->channels[c] < 128u) out_ch[n++] = c;
        }
    }
    return n;
}

static void draw_scope_wave_i8(SDL_Renderer *r, int col, int row, int cols, int rows,
                               const int8_t *samples, int count) {
    int x0 = col * UI_CW;
    int y0 = row * UI_CH;
    int w = cols * UI_CW;
    int h = rows * UI_CH;
    int mid_y = y0 + h / 2;

    SDL_SetRenderDrawColor(r, PAL.beat4_bg.r, PAL.beat4_bg.g, PAL.beat4_bg.b, 255);
    SDL_RenderDrawLine(r, x0, mid_y, x0 + w - 1, mid_y);

    if (!samples || count < 2 || w < 2) return;
    SDL_SetRenderDrawColor(r, PAL.well_hi.r, PAL.well_hi.g, PAL.well_hi.b, 255);
    int prev_x = x0;
    int prev_y = mid_y - ((int)samples[0] * (h / 2 - 2)) / 128;
    for (int px = 1; px < w; px++) {
        int si = (px * (count - 1)) / (w - 1);
        int py = mid_y - ((int)samples[si] * (h / 2 - 2)) / 128;
        if (py < y0 + 1) py = y0 + 1;
        if (py >= y0 + h - 1) py = y0 + h - 2;
        SDL_RenderDrawLine(r, prev_x, prev_y, x0 + px, py);
        prev_x = x0 + px;
        prev_y = py;
    }
}

static void draw_scope_wave_i16(SDL_Renderer *r, int col, int row, int cols, int rows,
                                const int16_t *samples, int count) {
    int x0 = col * UI_CW;
    int y0 = row * UI_CH;
    int w = cols * UI_CW;
    int h = rows * UI_CH;
    int mid_y = y0 + h / 2;

    SDL_SetRenderDrawColor(r, PAL.beat4_bg.r, PAL.beat4_bg.g, PAL.beat4_bg.b, 255);
    SDL_RenderDrawLine(r, x0, mid_y, x0 + w - 1, mid_y);

    if (!samples || count < 2 || w < 2) return;
    SDL_SetRenderDrawColor(r, PAL.well_hi.r, PAL.well_hi.g, PAL.well_hi.b, 255);
    int prev_x = x0;
    int prev_y = mid_y - ((int)samples[0] * (h / 2 - 2)) / 32768;
    for (int px = 1; px < w; px++) {
        int si = (px * (count - 1)) / (w - 1);
        int py = mid_y - ((int)samples[si] * (h / 2 - 2)) / 32768;
        if (py < y0 + 1) py = y0 + 1;
        if (py >= y0 + h - 1) py = y0 + h - 2;
        SDL_RenderDrawLine(r, prev_x, prev_y, x0 + px, py);
        prev_x = x0 + px;
        prev_y = py;
    }
}

static void draw_info_upper(SDL_Renderer *r, const st3_engine_state_t *st,
                            const st3_engine_telemetry_t *tel, const st3_doc_t *doc,
                            int eq_h, int mode, const int active_map[32], int active_cnt) {
    static const char *const MODE_NAMES[UI_INFO_BOTTOM_COUNT] = {
        "None", "Track-5", "Track-8", "Track-18",
        "ChannelScope", "SOutputScope", "NoteSpectrum", "NoteDots8", "Values"
    };
    char line[128];

    /* Upper region: channel labels, VU bars, live pan, instrument names, mode list */
    ui_draw_well(r, 6, 16, 16, eq_h, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
    ui_draw_well(r, 25, 16, 31, eq_h, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);

    for (int i = 0; i < eq_h; i++) {
        int y = 16 + i;
        int ch = (i < active_cnt) ? active_map[i] : -1;
        if (ch < 0) continue;

        const st3_engine_ch_info_t *ci = tel ? &tel->ch[ch] : NULL;
        uint8_t ch_type = ci ? ci->ch_type : (doc ? doc->channels[ch] : 255u);
        bool muted = ci ? ci->muted : ((st->mute_mask & (1u << ch)) != 0);
        snprintf(line, sizeof(line), "%-2.2s%c", st3_doc_channel_label(ch_type), muted ? '*' : ' ');
        ui_draw_text_n(r, 2, y, 3, muted ? PAL.panel_dim : PAL.panel_fg, PAL.panel, line);

        /* Segmented horizontal VU bar (16 cells = 128 px) */
        if (ci && ci->vu > 0u) {
            int segs = ((int)ci->vu * 16 + 31) / 64;
            if (segs > 16) segs = 16;
            for (int s = 0; s < segs; s++) {
                SDL_Color sc = (s < 10) ? PAL.well_hi : (s < 13) ? PAL.bevel_hi : PAL.err_fg;
                SDL_SetRenderDrawColor(r, sc.r, sc.g, sc.b, 255);
                SDL_Rect rc = { (6 + s) * UI_CW + 1, y * UI_CH + 1, UI_CW - 2, UI_CH - 2 };
                SDL_RenderFillRect(r, &rc);
            }
        }

        /* Live pan hex column */
        uint8_t pan = ci ? (ci->pan & 0x0Fu) : 7u;
        snprintf(line, sizeof(line), "%X", (unsigned)pan);
        ui_draw_text_n(r, 23, y, 1, muted ? PAL.panel_dim : PAL.panel_fg, PAL.panel, line);

        /* Instrument name with red colon when sounding */
        if (ci && ci->ins >= 1u && doc && ci->ins <= doc->ins_num) {
            const char *iname = st3_doc_instrument_name(doc, (int)ci->ins);
            snprintf(line, sizeof(line), "%02u", (unsigned)ci->ins);
            ui_draw_text_n(r, 25, y, 2, ci->active ? PAL.well_white : PAL.well_fg, PAL.well_bg, line);
            ui_draw_char(r, 27, y, ':', ci->active ? PAL.err_fg : PAL.well_white, PAL.well_bg);
            ui_draw_text_n(r, 29, y, 27, ci->active ? PAL.well_white : PAL.well_fg, PAL.well_bg,
                           iname ? iname : "");
        }
    }

    for (int i = 0; i < UI_INFO_BOTTOM_COUNT; i++) {
        bool sel = (i == mode);
        snprintf(line, sizeof(line), "%-14.14s", MODE_NAMES[i]);
        ui_draw_text_n(r, 58, 16 + i, 14,
                       sel ? PAL.bevel_hi : PAL.panel_fg,
                       sel ? PAL.menu_sel : PAL.panel,
                       line);
    }
}

static void draw_info_track5(SDL_Renderer *r, const st3_engine_state_t *st,
                             const st3_doc_t *doc, const ui_t *ui,
                             int bot_y, int play_pat, int play_row, int ch_scroll) {
    char line[128];
    int rows_vis = 46 - bot_y;
    if (rows_vis < 3) return;
    int center = rows_vis / 2;
    int beat = ui->beat_rows > 0 ? ui->beat_rows : 4;
    for (int s = 0; s < 5; s++) {
        int ch = ch_scroll + s;
        int x = 5 + s * 14;
        if (ch < 32) {
            uint8_t ct = doc ? doc->channels[ch] : 255u;
            snprintf(line, sizeof(line), " %02d: %-4.4s%c   ", ch + 1, st3_doc_channel_label(ct),
                     ((st->mute_mask & (1u << ch)) != 0) ? '*' : ' ');
        } else {
            snprintf(line, sizeof(line), " --:(--)     ");
        }
        ui_draw_text_n(r, x, bot_y, 13, PAL.ch_hdr_fg, PAL.ch_hdr_bg, line);
    }
    ui_draw_well(r, 5, bot_y + 1, 70, rows_vis, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
    for (int r_i = 0; r_i < rows_vis; r_i++) {
        int row = play_row + (r_i - center);
        int y = bot_y + 1 + r_i;
        bool is_cur = (r_i == center);
        if (row < 0 || row > 63) {
            ui_draw_text_n(r, 2, y, 2, PAL.panel_dim, PAL.panel, "  ");
            continue;
        }
        bool is_maj = (beat > 0 && (row % (beat * 4)) == 0);
        bool is_min = (beat > 0 && (row % beat) == 0);
        SDL_Color rbg = is_cur ? PAL.cur_bg : is_maj ? PAL.beat16_bg : is_min ? PAL.beat4_bg : PAL.well_bg;
        snprintf(line, sizeof(line), "%02d", row);
        ui_draw_text_n(r, 2, y, 2, is_cur ? PAL.bevel_hi : PAL.panel_fg, PAL.panel, line);
        for (int s = 0; s < 5; s++) {
            int ch = ch_scroll + s;
            int x = 5 + s * 14;
            st3_cell_t *c = (doc && doc->data && ch < 32 && play_pat < doc->pat_num)
                            ? st3_doc_cell((st3_doc_t *)doc, play_pat, row, ch) : NULL;
            char ct[16];
            ui_cell_text(c, ct);
            SDL_Color fg = is_cur ? PAL.bevel_hi : PAL.well_fg;
            for (int k = 0; k < 13; k++) {
                ui_draw_char(r, x + k, y, ui_render_cell_char(ct[k]), fg, rbg);
            }
            if (s < 4) ui_draw_char(r, x + 13, y, (unsigned char)UI_GLYPH_VLINE, PAL.panel_dim, rbg);
        }
    }
}

static void draw_info_track8(SDL_Renderer *r, const st3_engine_state_t *st,
                             const st3_doc_t *doc, const ui_t *ui,
                             int bot_y, int play_pat, int play_row, int ch_scroll) {
    char line[128];
    int rows_vis = 46 - bot_y;
    if (rows_vis < 3) return;
    int center = rows_vis / 2;
    int beat = ui->beat_rows > 0 ? ui->beat_rows : 4;
    for (int s = 0; s < 8; s++) {
        int ch = ch_scroll + s;
        int x = 5 + s * 9;
        if (ch < 32) {
            uint8_t ct = doc ? doc->channels[ch] : 255u;
            snprintf(line, sizeof(line), "%02d:%-4.4s%c", ch + 1, st3_doc_channel_label(ct),
                     ((st->mute_mask & (1u << ch)) != 0) ? '*' : ' ');
        } else {
            snprintf(line, sizeof(line), "--:(--) ");
        }
        ui_draw_text_n(r, x, bot_y, 8, PAL.ch_hdr_fg, PAL.ch_hdr_bg, line);
    }
    ui_draw_well(r, 5, bot_y + 1, 72, rows_vis, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
    for (int r_i = 0; r_i < rows_vis; r_i++) {
        int row = play_row + (r_i - center);
        int y = bot_y + 1 + r_i;
        bool is_cur = (r_i == center);
        if (row < 0 || row > 63) continue;
        bool is_maj = (beat > 0 && (row % (beat * 4)) == 0);
        bool is_min = (beat > 0 && (row % beat) == 0);
        SDL_Color rbg = is_cur ? PAL.cur_bg : is_maj ? PAL.beat16_bg : is_min ? PAL.beat4_bg : PAL.well_bg;
        snprintf(line, sizeof(line), "%02d", row);
        ui_draw_text_n(r, 2, y, 2, is_cur ? PAL.bevel_hi : PAL.panel_fg, PAL.panel, line);
        for (int s = 0; s < 8; s++) {
            int ch = ch_scroll + s;
            int x = 5 + s * 9;
            st3_cell_t *c = (doc && doc->data && ch < 32 && play_pat < doc->pat_num)
                            ? st3_doc_cell((st3_doc_t *)doc, play_pat, row, ch) : NULL;
            char ns[8];
            ui_note_text(c ? c->note : 0xFFu, ns);
            char vs[8], cs[8];
            if (c && c->vol <= 64u) snprintf(vs, sizeof(vs), "%02u", (unsigned)(c->vol % 100u));
            else if (c && c->ins > 0u) snprintf(vs, sizeof(vs), "%02u", (unsigned)(c->ins % 100u));
            else strcpy(vs, "..");
            if (c && c->cmd >= 1u && c->cmd <= 26u) {
                snprintf(cs, sizeof(cs), "%c%02X", (char)('A' + c->cmd - 1), (unsigned)c->info);
            } else {
                strcpy(cs, ".00");
            }
            snprintf(line, sizeof(line), "%s%s%s", ns, vs, cs);
            SDL_Color fg = is_cur ? PAL.bevel_hi : PAL.well_fg;
            for (int k = 0; k < 8; k++) ui_draw_char(r, x + k, y, ui_render_cell_char(line[k]), fg, rbg);
            if (s < 7) ui_draw_char(r, x + 8, y, (unsigned char)UI_GLYPH_VLINE, PAL.panel_dim, rbg);
        }
    }
}

static void draw_info_track18(SDL_Renderer *r, const st3_engine_state_t *st,
                              const st3_doc_t *doc, const ui_t *ui,
                              int bot_y, int play_pat, int play_row, int ch_scroll) {
    char line[128];
    int rows_vis = 46 - bot_y;
    if (rows_vis < 3) return;
    int center = rows_vis / 2;
    int beat = ui->beat_rows > 0 ? ui->beat_rows : 4;
    for (int s = 0; s < 18; s++) {
        int ch = ch_scroll + s;
        int x = 5 + s * 4;
        if (ch < 32) {
            uint8_t ct = doc ? doc->channels[ch] : 255u;
            snprintf(line, sizeof(line), "%-2.2s%c",
                     (ct < 128u) ? st3_doc_channel_label(ct) : "--",
                     ((st->mute_mask & (1u << ch)) != 0) ? '*' : ' ');
        } else {
            strcpy(line, "-- ");
        }
        ui_draw_text_n(r, x, bot_y, 3, PAL.ch_hdr_fg, PAL.ch_hdr_bg, line);
    }
    ui_draw_well(r, 5, bot_y + 1, 72, rows_vis, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
    for (int r_i = 0; r_i < rows_vis; r_i++) {
        int row = play_row + (r_i - center);
        int y = bot_y + 1 + r_i;
        bool is_cur = (r_i == center);
        if (row < 0 || row > 63) continue;
        bool is_maj = (beat > 0 && (row % (beat * 4)) == 0);
        bool is_min = (beat > 0 && (row % beat) == 0);
        SDL_Color rbg = is_cur ? PAL.cur_bg : is_maj ? PAL.beat16_bg : is_min ? PAL.beat4_bg : PAL.well_bg;
        snprintf(line, sizeof(line), "%02d", row);
        ui_draw_text_n(r, 2, y, 2, is_cur ? PAL.bevel_hi : PAL.panel_fg, PAL.panel, line);
        for (int s = 0; s < 18; s++) {
            int ch = ch_scroll + s;
            int x = 5 + s * 4;
            st3_cell_t *c = (doc && doc->data && ch < 32 && play_pat < doc->pat_num)
                            ? st3_doc_cell((st3_doc_t *)doc, play_pat, row, ch) : NULL;
            char ns[8];
            if (c && c->note != 0xFFu) ui_note_text(c->note, ns);
            else if (c && c->vol <= 64u) snprintf(ns, sizeof(ns), "v%02u", (unsigned)(c->vol % 100u));
            else strcpy(ns, "...");
            SDL_Color fg = is_cur ? PAL.bevel_hi : PAL.well_fg;
            for (int k = 0; k < 3; k++) ui_draw_char(r, x + k, y, ui_render_cell_char(ns[k]), fg, rbg);
            if (s < 17) ui_draw_char(r, x + 3, y, (unsigned char)UI_GLYPH_VLINE, PAL.panel_dim, rbg);
        }
    }
}

static void draw_info_ch_scope(SDL_Renderer *r, const st3_engine_telemetry_t *tel,
                               const st3_doc_t *doc, int bot_y, int ch_scroll) {
    char line[32];
    for (int s = 0; s < 8; s++) {
        int ch = ch_scroll + s;
        int bx = 6 + s * 9;
        const st3_engine_ch_info_t *ci = (tel && ch < 32) ? &tel->ch[ch] : NULL;
        uint8_t ct = ci ? ci->ch_type : (doc && ch < 32 ? doc->channels[ch] : 255u);
        snprintf(line, sizeof(line), " %-4.4s%c ", st3_doc_channel_label(ct),
                 (ci && ci->muted) ? '*' : ' ');
        ui_draw_text_n(r, bx, bot_y, 7, PAL.ch_hdr_fg, PAL.ch_hdr_bg, line);
        ui_draw_well(r, bx, bot_y + 1, 7, 4, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
        draw_scope_wave_i8(r, bx, bot_y + 1, 7, 4,
                           ci ? ci->wave : NULL, ST3_SCOPE_SAMPLES);
    }
}

static void draw_info_out_scope(SDL_Renderer *r, const st3_engine_telemetry_t *tel, int bot_y) {
    ui_draw_text_n(r, 6, bot_y, 18, PAL.ch_hdr_fg, PAL.ch_hdr_bg, " L Output Scope   ");
    ui_draw_well(r, 6, bot_y + 1, 18, 6, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
    draw_scope_wave_i16(r, 6, bot_y + 1, 18, 6, tel ? tel->out_l : NULL, ST3_SCOPE_SAMPLES);

    ui_draw_text_n(r, 26, bot_y, 18, PAL.ch_hdr_fg, PAL.ch_hdr_bg, " R Output Scope   ");
    ui_draw_well(r, 26, bot_y + 1, 18, 6, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
    draw_scope_wave_i16(r, 26, bot_y + 1, 18, 6, tel ? tel->out_r : NULL, ST3_SCOPE_SAMPLES);
}

static void draw_info_note_spectrum(SDL_Renderer *r, const st3_engine_telemetry_t *tel, int bot_y) {
    int sx = 5, sw = 70, sy = bot_y + 1, sh = 6;
    ui_draw_well(r, sx, sy, sw, sh, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
    if (!tel) return;
    int px0 = sx * UI_CW;
    int py_bot = (sy + sh) * UI_CH - 1;
    int full_w = sw * UI_CW;
    int max_h = sh * UI_CH - 4;
    for (int i = 0; i < 96; i++) {
        uint8_t v = tel->note_spec[i];
        if (v == 0u) continue;
        int bh = ((int)v * max_h) / 64;
        if (bh < 2) bh = 2;
        int bx = px0 + (i * full_w) / 96;
        SDL_Color bc = (v > 38u) ? PAL.err_fg : (v > 16u) ? PAL.bevel_hi : PAL.well_fg;
        SDL_SetRenderDrawColor(r, bc.r, bc.g, bc.b, 255);
        SDL_Rect rc = { bx, py_bot - bh, 4, bh };
        SDL_RenderFillRect(r, &rc);
    }
}

static void draw_info_note_dots8(SDL_Renderer *r, const st3_engine_telemetry_t *tel,
                                 const st3_doc_t *doc, int bot_y, int ch_scroll) {
    char line[32];
    int wx = 6, ww = 70, wy = bot_y + 1;
    ui_draw_well(r, wx, wy, ww, 8, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
    for (int s = 0; s < 8; s++) {
        int ch = ch_scroll + s;
        int y = wy + s;
        const st3_engine_ch_info_t *ci = (tel && ch < 32) ? &tel->ch[ch] : NULL;
        uint8_t ct = ci ? ci->ch_type : (doc && ch < 32 ? doc->channels[ch] : 255u);
        snprintf(line, sizeof(line), "%-2.2s%c",
                 (ct < 128u) ? st3_doc_channel_label(ct) : "--",
                 (ci && ci->muted) ? '*' : ' ');
        ui_draw_text_n(r, 2, y, 3, (ci && ci->muted) ? PAL.panel_dim : PAL.panel_fg, PAL.panel, line);
        for (int dx = 0; dx < ww; dx += 2) {
            ui_draw_char(r, wx + dx, y, (unsigned char)UI_GLYPH_MDOT, PAL.beat16_bg, PAL.well_bg);
        }
        if (ci && ci->active && ci->note < 0xF0u) {
            int idx = (int)(ci->note >> 4) * 12 + (int)(ci->note & 0x0Fu);
            if (idx >= 0 && idx < 96) {
                int px = wx * UI_CW + (idx * (ww * UI_CW - 6)) / 95;
                int py = y * UI_CH + 2;
                SDL_SetRenderDrawColor(r, PAL.well_hi.r, PAL.well_hi.g, PAL.well_hi.b, 255);
                SDL_Rect dot = { px, py, 4, 4 };
                SDL_RenderFillRect(r, &dot);
            }
        }
    }
}

static void draw_info_values(SDL_Renderer *r, const st3_engine_telemetry_t *tel,
                             const st3_doc_t *doc, int bot_y, int ch_scroll) {
    static const char *const ROW_LABELS[9] = {
        "speed", "pos", "vol/pl", "end", "loop", "period", "orgper", "spdchg", "oldpos"
    };
    char line[32];
    ui_draw_text(r, 2, bot_y + 1, PAL.panel_fg, PAL.panel, "volume");
    ui_draw_text(r, 2, bot_y + 2, PAL.panel_fg, PAL.panel, "speed/hz");
    ui_draw_text(r, 2, bot_y + 3, PAL.panel_fg, PAL.panel, "position");
    for (int s = 0; s < 8; s++) {
        int ch = ch_scroll + s;
        int x = 12 + s * 8;
        const st3_engine_ch_info_t *ci = (tel && ch < 32) ? &tel->ch[ch] : NULL;
        uint8_t ct = ci ? ci->ch_type : (doc && ch < 32 ? doc->channels[ch] : 255u);
        snprintf(line, sizeof(line), " %-4.4s%c", st3_doc_channel_label(ct),
                 (ci && ci->muted) ? '*' : ' ');
        ui_draw_text_n(r, x, bot_y, 7, PAL.ch_hdr_fg, PAL.ch_hdr_bg, line);
        ui_draw_well(r, x, bot_y + 1, 7, 3, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
        if (!ci) continue;
        snprintf(line, sizeof(line), "%7u", (unsigned)ci->m_vol);
        ui_draw_text_n(r, x, bot_y + 1, 7, PAL.well_fg, PAL.well_bg, line);
        snprintf(line, sizeof(line), "%7u", (unsigned)(ci->hz % 10000000u));
        ui_draw_text_n(r, x, bot_y + 2, 7, PAL.well_fg, PAL.well_bg, line);
        snprintf(line, sizeof(line), "%7u", (unsigned)((ci->pos == 0xFFFFFFFFu) ? 0u : ci->pos));
        ui_draw_text_n(r, x, bot_y + 3, 7, PAL.well_fg, PAL.well_bg, line);
    }
    int dy0 = bot_y + 5;
    for (int ri = 0; ri < 9; ri++) {
        int y = dy0 + ri;
        if (y > 46) break;
        ui_draw_text_n(r, 2, y, 8, PAL.panel_dim, PAL.panel, ROW_LABELS[ri]);
        for (int s = 0; s < 8; s++) {
            int ch = ch_scroll + s;
            int x = 12 + s * 8;
            const st3_engine_ch_info_t *ci = (tel && ch < 32) ? &tel->ch[ch] : NULL;
            if (!ci) continue;
            switch (ri) {
            case 0: snprintf(line, sizeof(line), "%07X", (unsigned)(ci->speed & 0x0FFFFFFFu)); break;
            case 1: snprintf(line, sizeof(line), "%07X", (unsigned)(ci->pos & 0x0FFFFFFFu)); break;
            case 2: snprintf(line, sizeof(line), "%02X %04X", (unsigned)ci->m_vol, (unsigned)(ci->pos_low & 0xFFFFu)); break;
            case 3: snprintf(line, sizeof(line), "%07X", (unsigned)(ci->end & 0x0FFFFFFFu)); break;
            case 4: snprintf(line, sizeof(line), "%07X", (unsigned)(ci->loop & 0x0FFFFFFFu)); break;
            case 5: snprintf(line, sizeof(line), "%07X", (unsigned)ci->period); break;
            case 6: snprintf(line, sizeof(line), "%07X", (unsigned)ci->org_period); break;
            case 7: snprintf(line, sizeof(line), "%07X", (unsigned)ci->speed_chg); break;
            default: snprintf(line, sizeof(line), "%07X", (unsigned)(ci->oldpos & 0x0FFFFFFFu)); break;
            }
            ui_draw_text_n(r, x, y, 7, PAL.panel_fg, PAL.panel, line);
        }
    }
}

void ui_render_info_page(SDL_Renderer *r, const st3_engine_state_t *st,
                         const st3_engine_telemetry_t *tel, const st3_doc_t *doc, const ui_t *ui) {
    int active_map[32];
    int active_cnt = info_resolve_channels(tel, doc, active_map);

    int eq_h = ui->info_eq_channels;
    if (eq_h < 4) eq_h = 4;
    if (eq_h > 16) eq_h = 16;

    int mode = ui->info_bottom_mode;
    if (mode < 0 || mode >= UI_INFO_BOTTOM_COUNT) mode = UI_INFO_BOTTOM_NONE;

    draw_info_upper(r, st, tel, doc, eq_h, mode, active_map, active_cnt);

    int bot_y = 16 + (eq_h > 9 ? eq_h : 9) + 2;
    int play_pat = st->playing ? st->pattern : ui->cur_pat;
    int play_row = st->playing ? st->row : ui->cur_row;
    if (play_pat < 0) play_pat = 0;
    if (play_row < 0) play_row = 0;
    if (play_row > 63) play_row = 63;

    int ch_scroll = ui->info_ch_scroll;
    if (ch_scroll < 0) ch_scroll = 0;
    if (ch_scroll > 31) ch_scroll = 31;

    switch (mode) {
    case UI_INFO_BOTTOM_TRACK5:        draw_info_track5(r, st, doc, ui, bot_y, play_pat, play_row, ch_scroll); break;
    case UI_INFO_BOTTOM_TRACK8:        draw_info_track8(r, st, doc, ui, bot_y, play_pat, play_row, ch_scroll); break;
    case UI_INFO_BOTTOM_TRACK18:       draw_info_track18(r, st, doc, ui, bot_y, play_pat, play_row, ch_scroll); break;
    case UI_INFO_BOTTOM_CH_SCOPE:      draw_info_ch_scope(r, tel, doc, bot_y, ch_scroll); break;
    case UI_INFO_BOTTOM_OUT_SCOPE:     draw_info_out_scope(r, tel, bot_y); break;
    case UI_INFO_BOTTOM_NOTE_SPECTRUM: draw_info_note_spectrum(r, tel, bot_y); break;
    case UI_INFO_BOTTOM_NOTE_DOTS8:    draw_info_note_dots8(r, tel, doc, bot_y, ch_scroll); break;
    case UI_INFO_BOTTOM_VALUES:        draw_info_values(r, tel, doc, bot_y, ch_scroll); break;
    default: break;
    }

    ui_draw_text_n(r, 2, 48, 76, PAL.panel_dim, PAL.panel,
                   "4/8/6 Up/Dn EQ  PgUp/Dn mode  Ctrl+T track  Lt/Rt ch  +/- ord  Alt+S stereo");
}
