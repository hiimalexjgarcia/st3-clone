#include "app/ui_render_internal.h"

#include <stdio.h>
#include <string.h>

#include "app/ui_grid.h"

static void draw_ins_field(SDL_Renderer *r, int x, int y, int w, bool active, const char *text) {
    ui_draw_text_n(r, x, y, w, active ? PAL.field_fg : PAL.well_fg,
                   active ? PAL.field_bg : PAL.well_bg, text);
}

static const char *f3_type_short(uint8_t t) {
    switch (t) {
    case 1: return "SMP";
    case 2: return "AME";
    case 3: return "ABD";
    case 4: return "ASN";
    case 5: return "ATO";
    case 6: return "ACY";
    case 7: return "AHH";
    default: return "---";
    }
}

static const char *f3_type_long(uint8_t t) {
    switch (t) {
    case 1: return "sample";
    case 2: return "a-mel";
    case 3: return "a-bd";
    case 4: return "a-snare";
    case 5: return "a-tom";
    case 6: return "a-cym";
    case 7: return "a-hihat";
    default: return "empty";
    }
}

static void draw_f3_text_view(SDL_Renderer *r, const st3_doc_t *doc, const ui_t *ui) {
    ui_draw_well(r, 2, 16, 76, 32, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
    int sel = ui->ins_row + 1;
    size_t pcm_len = 0;
    const uint8_t *pcm = doc ? st3_doc_get_pcm_ptr(doc, sel, &pcm_len) : NULL;
    if (!pcm || pcm_len == 0) {
        ui_draw_text(r, 4, 18, PAL.well_fg, PAL.well_bg, "No PCM sample data.");
    } else {
        int line_idx = 0;
        int col = 0;
        char row_buf[80];
        for (size_t i = 0; i <= pcm_len; i++) {
            bool eof = (i == pcm_len);
            unsigned char b = eof ? '\n' : pcm[i];
            if (b == '\r') continue;
            if (b == '\n' || col >= 74) {
                row_buf[col] = '\0';
                if (line_idx >= ui->f3_text_scroll) {
                    int dy = line_idx - ui->f3_text_scroll;
                    if (dy >= 32) break;
                    if (col > 0) ui_draw_text_n(r, 3, 16 + dy, 74, PAL.well_hi, PAL.well_bg, row_buf);
                }
                line_idx++;
                col = 0;
                if (b == '\n') continue;
            }
            if (!eof) {
                row_buf[col++] = (b >= 0x20u && b <= 0x7Eu) ? (char)b : '.';
            }
        }
    }
    ui_draw_text_n(r, 2, 48, 76, PAL.panel_dim, PAL.panel,
                   "Alt+V Sample Text View -- Up/Dn/Pg scroll  Alt+A flip  Esc/Alt+V close");
}

static void draw_f3_waveform(SDL_Renderer *r, const st3_doc_t *doc, int ins1, const st3_ins_info_t *info) {
    ui_draw_well(r, 52, 28, 24, 3, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
    int wx = 52 * UI_CW;
    int wy = 28 * UI_CH;
    int ww = 24 * UI_CW;
    int wh = 3 * UI_CH;
    int mid = wy + wh / 2;

    SDL_SetRenderDrawColor(r, PAL.panel_dim.r, PAL.panel_dim.g, PAL.panel_dim.b, 255);
    SDL_RenderDrawLine(r, wx, mid, wx + ww - 1, mid);

    size_t pcm_len = 0;
    const uint8_t *pcm = (doc && doc->data) ? st3_doc_get_pcm_ptr(doc, ins1, &pcm_len) : NULL;
    if (!pcm || pcm_len == 0) return;

    bool is_signed = (doc->data[0x2Au] == 1u);
    SDL_SetRenderDrawColor(r, PAL.well_hi.r, PAL.well_hi.g, PAL.well_hi.b, 255);
    int prev_y = mid;
    for (int x = 0; x < ww; x++) {
        size_t idx = (size_t)(((uint64_t)x * (uint64_t)pcm_len) / (uint64_t)ww);
        if (idx >= pcm_len) idx = pcm_len - 1u;
        int s = is_signed ? (int)(int8_t)pcm[idx] : ((int)pcm[idx] - 128);
        int py = mid - (s * (wh / 2 - 1)) / 128;
        if (py < wy) py = wy;
        if (py >= wy + wh) py = wy + wh - 1;
        if (x > 0) SDL_RenderDrawLine(r, wx + x - 1, prev_y, wx + x, py);
        else SDL_RenderDrawPoint(r, wx, py);
        prev_y = py;
    }

    if ((info->flags & 1u) && info->lend > info->lbeg) {
        int lx0 = wx + (int)(((uint64_t)info->lbeg * (uint64_t)(ww - 1)) / (uint64_t)pcm_len);
        int lx1 = wx + (int)(((uint64_t)info->lend * (uint64_t)(ww - 1)) / (uint64_t)pcm_len);
        if (lx0 < wx) lx0 = wx;
        if (lx0 >= wx + ww) lx0 = wx + ww - 1;
        if (lx1 < wx) lx1 = wx;
        if (lx1 >= wx + ww) lx1 = wx + ww - 1;
        SDL_SetRenderDrawColor(r, PAL.bevel_hi.r, PAL.bevel_hi.g, PAL.bevel_hi.b, 255);
        SDL_RenderDrawLine(r, lx0, wy, lx0, wy + wh - 1);
        SDL_RenderDrawLine(r, lx1, wy, lx1, wy + wh - 1);
    }
}

void ui_render_instruments_page(SDL_Renderer *r, const st3_doc_t *doc, const ui_t *ui) {
    if (ui->f3_text_view) {
        draw_f3_text_view(r, doc, ui);
        return;
    }

    char line[128];
    int insn = doc ? doc->ins_num : 0;
    int top = ui->ins_row - 10;
    if (top > ST3DOC_MAX_INS - 32) top = ST3DOC_MAX_INS - 32;
    if (top < 0) top = 0;

    ui_draw_well(r, 4, 16, 46, 32, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
    bool in_list = (ui->f3_zone == F3_ZONE_LIST);

    for (int i = 0; i < 32; i++) {
        int ins = top + i + 1;
        int y = 16 + i;
        bool row_sel = (ins == ui->ins_row + 1);
        snprintf(line, sizeof(line), "%02d", ins <= 99 ? ins : 99);
        ui_draw_text(r, 1, y, row_sel ? PAL.bevel_hi : PAL.panel_fg, PAL.panel, line);

        st3_ins_info_t ri;
        memset(&ri, 0, sizeof(ri));
        bool has_info = (doc && ins <= insn && st3_doc_get_instrument(doc, ins, &ri) == 0);
        uint8_t rtype = has_info ? ri.type : 0u;
        unsigned rvol = (has_info && rtype != 0u) ? ri.vol : 64u;
        unsigned rc2 = (has_info && rtype != 0u) ? ri.c2spd : 8363u;
        SDL_Color row_bg = row_sel ? PAL.cur_bg : PAL.well_bg;
        SDL_Color row_fg = (has_info && rtype != 0u) ? PAL.well_fg : PAL.panel_dim;
        SDL_Color name_fg = (has_info && (rtype != 0u || ri.name[0] != '\0')) ? PAL.well_fg : PAL.panel_dim;

        char type_buf[8], vol_buf[8], c2_buf[16];
        snprintf(type_buf, sizeof(type_buf), "%-3s", f3_type_short(rtype));
        snprintf(vol_buf, sizeof(vol_buf), "%02u", rvol > 99u ? 99u : rvol);
        snprintf(c2_buf, sizeof(c2_buf), "%05u", rc2 > 99999u ? 99999u : rc2);

        bool s_name = row_sel && in_list && ui->f3_col == F3_COL_NAME;
        bool name_inline = s_name && (ui_inline_field(doc, ui) == UI_INLINE_F3_NAME);
        bool s_type = row_sel && in_list && ui->f3_col == F3_COL_TYPE;
        bool s_vol  = row_sel && in_list && ui->f3_col == F3_COL_VOL;
        bool s_c2   = row_sel && in_list && ui->f3_col == F3_COL_C4SPD;
        bool s_tm   = row_sel && in_list && ui->f3_col == F3_COL_TM;
        bool s_t    = row_sel && in_list && ui->f3_col == F3_COL_T;

        ui_draw_inline_text_field(r, 4, y, 28, 28, has_info ? ri.name : "", name_inline, name_fg, row_bg);
        ui_draw_char(r, 32, y, (unsigned char)UI_GLYPH_VLINE, PAL.panel_dim, row_bg);
        ui_draw_text_n(r, 33, y, 3, s_type ? PAL.field_fg : row_fg, s_type ? PAL.field_bg : row_bg, type_buf);
        ui_draw_char(r, 36, y, (unsigned char)UI_GLYPH_VLINE, PAL.panel_dim, row_bg);
        ui_draw_text_n(r, 37, y, 2, s_vol ? PAL.field_fg : row_fg, s_vol ? PAL.field_bg : row_bg, vol_buf);
        ui_draw_char(r, 39, y, (unsigned char)UI_GLYPH_VLINE, PAL.panel_dim, row_bg);
        ui_draw_text_n(r, 40, y, 5, s_c2 ? PAL.field_fg : row_fg, s_c2 ? PAL.field_bg : row_bg, c2_buf);
        ui_draw_char(r, 45, y, (unsigned char)UI_GLYPH_VLINE, PAL.panel_dim, row_bg);
        ui_draw_text_n(r, 46, y, 2, s_tm ? PAL.field_fg : PAL.well_fg, s_tm ? PAL.field_bg : row_bg, "TM");
        ui_draw_char(r, 48, y, (unsigned char)UI_GLYPH_VLINE, PAL.panel_dim, row_bg);
        ui_draw_char(r, 49, y, 'T', s_t ? PAL.field_fg : PAL.well_fg, s_t ? PAL.field_bg : row_bg);
    }

    /* Right subwindow (cols 52..77) */
    int sel = ui->ins_row + 1;
    st3_ins_info_t info;
    memset(&info, 0, sizeof(info));
    bool has_sel = (doc && sel >= 1 && sel <= insn && st3_doc_get_instrument(doc, sel, &info) == 0);
    uint8_t stype = has_sel ? info.type : 0u;
    bool in_sub = (ui->f3_zone == F3_ZONE_SUBWIN);

    snprintf(line, sizeof(line), "Instrument %02d: %s", sel <= 99 ? sel : 99, f3_type_long(stype));
    ui_draw_text_n(r, 52, 16, 26, in_sub ? PAL.bevel_hi : PAL.panel_fg, PAL.panel, line);

    if (stype == 1u) {
        char fb[64];
        ui_draw_text(r, 54, 18, PAL.panel_fg, PAL.panel, "Filename:");
        ui_draw_text(r, 58, 19, PAL.panel_fg, PAL.panel, "Loop:");
        ui_draw_text(r, 52, 20, PAL.panel_fg, PAL.panel, "Loop start:");
        ui_draw_text(r, 54, 21, PAL.panel_fg, PAL.panel, "Loop end:");
        ui_draw_text(r, 56, 22, PAL.panel_fg, PAL.panel, "Length:");
        ui_draw_well(r, 63, 18, 13, 5, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);

        bool fn_inline = in_sub && ui->ins_field == 0 && (ui_inline_field(doc, ui) == UI_INLINE_F3_FILENAME);
        ui_draw_inline_text_field(r, 63, 18, 12, 12, info.filename, fn_inline, PAL.well_fg, PAL.well_bg);
        ui_draw_char(r, 75, 18, ' ', PAL.well_fg, fn_inline ? PAL.cur_bg : PAL.well_bg);
        snprintf(fb, sizeof(fb), "%-13s", (info.flags & 1u) ? "on" : "off");
        draw_ins_field(r, 63, 19, 13, in_sub && ui->ins_field == 1, fb);
        snprintf(fb, sizeof(fb), "%06u       ", info.lbeg);
        draw_ins_field(r, 63, 20, 13, in_sub && ui->ins_field == 2, fb);
        snprintf(fb, sizeof(fb), "%06u       ", info.lend);
        draw_ins_field(r, 63, 21, 13, in_sub && ui->ins_field == 3, fb);
        snprintf(fb, sizeof(fb), "%06u       ", info.length);
        ui_draw_text_n(r, 63, 22, 13, PAL.well_fg, PAL.well_bg, fb);

        ui_draw_text(r, 54, 24, PAL.panel_fg, PAL.panel, "Cut@LEnd:");
        ui_draw_well(r, 63, 24, 13, 1, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
        bool can_cut = (info.flags & 1u) && info.lend > 0u && info.lend < info.length;
        draw_ins_field(r, 63, 24, 13, in_sub && ui->ins_field == 4, can_cut ? "Cut at LEnd  " : "---          ");

        draw_f3_waveform(r, doc, sel, &info);

        ui_draw_text(r, 52, 33, PAL.panel_fg, PAL.panel, "Keys:");
        ui_draw_text(r, 52, 34, PAL.bevel_hi, PAL.panel, "Tab subwin   Enter F4 lib");
        ui_draw_text(r, 52, 35, PAL.bevel_hi, PAL.panel, "Type name    Ins/Del slot");
        ui_draw_text(r, 52, 36, PAL.bevel_hi, PAL.panel, "Ctrl+Del delete + remap");
        ui_draw_text(r, 52, 37, PAL.bevel_hi, PAL.panel, "Alt+O/W save hdr / raw");
        ui_draw_text(r, 52, 38, PAL.bevel_hi, PAL.panel, "Alt+M max    Alt+A flip");
        ui_draw_text(r, 52, 39, PAL.bevel_hi, PAL.panel, "Alt+X exch   Alt+S swap");
        ui_draw_text(r, 52, 40, PAL.bevel_hi, PAL.panel, "Alt+V sample text view");
        ui_draw_text(r, 52, 41, PAL.bevel_hi, PAL.panel, "C4: + - * / (2x,/2,8363)");
        ui_draw_text(r, 52, 42, PAL.bevel_hi, PAL.panel, "T/TM piano   . stop aud.");
        ui_draw_text(r, 52, 43, PAL.bevel_hi, PAL.panel, "Ctrl+A init AdLib");
        ui_draw_text(r, 52, 44, PAL.bevel_hi, PAL.panel, "Ctrl+L open F4 library");
        ui_draw_text(r, 52, 45, PAL.bevel_hi, PAL.panel, "T/Sh+T play / loop C-4");
    } else if (stype >= 2u && stype <= 7u) {
        static const char *const OPL_LABELS[12] = {
            "Attack", "Decay", "Sustain", "Release", "Volume", "LvlScale",
            "FreqMult", "Wave", "ScaleEnv", "SustSnd", "PitchVib", "VolVib",
        };
        static const char *const WAVE_NAMES[4] = {"Sin", "Hlf", "Abs", "Pul"};
        char fb[64];

        ui_draw_text(r, 52, 18, PAL.panel_fg, PAL.panel, "Filename:");
        ui_draw_well(r, 62, 18, 14, 1, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
        bool fn_inline = in_sub && ui->ins_field == 0 && (ui_inline_field(doc, ui) == UI_INLINE_F3_FILENAME);
        ui_draw_inline_text_field(r, 62, 18, 12, 12, info.filename, fn_inline, PAL.well_fg, PAL.well_bg);
        ui_draw_text_n(r, 74, 18, 2, PAL.well_fg, fn_inline ? PAL.cur_bg : PAL.well_bg, "  ");

        ui_draw_text(r, 52, 20, PAL.panel_fg, PAL.panel, "Synth:");
        ui_draw_well(r, 62, 20, 14, 1, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
        int add = ui_adlib_param_get(info.adlib, 1);
        draw_ins_field(r, 62, 20, 14, in_sub && ui->ins_field == 1, add ? "Additive      " : "FM            ");

        ui_draw_text(r, 52, 21, PAL.panel_fg, PAL.panel, "Feedbk:");
        ui_draw_well(r, 62, 21, 14, 1, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
        snprintf(fb, sizeof(fb), "%d             ", ui_adlib_param_get(info.adlib, 2));
        draw_ins_field(r, 62, 21, 14, in_sub && ui->ins_field == 2, fb);

        ui_draw_text(r, 52, 23, PAL.panel_fg, PAL.panel, "Parameter   Mod   Car");
        ui_draw_well(r, 64, 24, 12, 12, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
        for (int row = 0; row < 12; row++) {
            int y = 24 + row;
            ui_draw_text_n(r, 52, y, 10, PAL.panel_fg, PAL.panel, OPL_LABELS[row]);
            for (int op = 0; op < 2; op++) {
                int fld = 3 + row * 2 + op;
                int v = ui_adlib_param_get(info.adlib, fld);
                if (row == 7) snprintf(fb, sizeof(fb), " %-4s ", WAVE_NAMES[v & 3]);
                else if (row >= 8) snprintf(fb, sizeof(fb), " %-4s ", v ? "on" : "off");
                else snprintf(fb, sizeof(fb), " %3d  ", v);
                draw_ins_field(r, 64 + op * 6, y, 6, in_sub && ui->ins_field == fld, fb);
            }
        }

        snprintf(fb, sizeof(fb), "D00:%02X %02X %02X %02X %02X %02X",
                 info.adlib[0], info.adlib[1], info.adlib[2],
                 info.adlib[3], info.adlib[4], info.adlib[5]);
        ui_draw_text_n(r, 52, 37, 26, PAL.panel_dim, PAL.panel, fb);
        snprintf(fb, sizeof(fb), "D06:%02X %02X %02X %02X %02X",
                 info.adlib[6], info.adlib[7], info.adlib[8],
                 info.adlib[9], info.adlib[10]);
        ui_draw_text_n(r, 52, 38, 26, PAL.panel_dim, PAL.panel, fb);

        if (stype >= 3u) {
            ui_draw_text_n(r, 52, 40, 26, PAL.err_fg, PAL.panel, "ST3.21 drums 3-7 muted");
        }
        ui_draw_text(r, 52, 42, PAL.bevel_hi, PAL.panel, "Tab list  Arrows move");
        ui_draw_text(r, 52, 43, PAL.bevel_hi, PAL.panel, "+/- edit  Space toggle");
        ui_draw_text(r, 52, 44, PAL.bevel_hi, PAL.panel, "Alt+O save  Alt+X/S swap");
        ui_draw_text(r, 52, 45, PAL.bevel_hi, PAL.panel, "T/TM piano  . stop aud.");
    } else {
        ui_draw_well(r, 52, 18, 24, 12, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
        ui_draw_text_n(r, 54, 20, 20, PAL.well_fg, PAL.well_bg, "Empty slot.");
        ui_draw_text_n(r, 54, 22, 20, PAL.well_hi, PAL.well_bg, "Enter   F4 library");
        ui_draw_text_n(r, 54, 23, 20, PAL.well_hi, PAL.well_bg, "A/Ct+A  init AdLib");
        ui_draw_text_n(r, 54, 24, 20, PAL.well_hi, PAL.well_bg, "Alt+X/S exch / swap");
        ui_draw_text_n(r, 54, 25, 20, PAL.well_hi, PAL.well_bg, "Ins     add slot");
        ui_draw_text_n(r, 54, 26, 20, PAL.well_hi, PAL.well_bg, "Ctrl+L  open F4");
    }

    if (ui->notice[0]) {
        ui_draw_text_n(r, 2, 48, 76, PAL.bevel_hi, PAL.panel, ui->notice);
    } else {
        ui_draw_text_n(r, 2, 48, 76, PAL.panel_dim, PAL.panel,
                       "Tab subwin  Type name/file  Enter F4  A AdLib  C4:+-*/  Alt+O/W/M/A/X/S/V");
    }
}

void ui_render_browser_entries(SDL_Renderer *r, const ui_browser_t *b, int x, int y,
                               int rows, int name_w, SDL_Color bg, SDL_Color fg,
                               SDL_Color dir_fg, SDL_Color sel_fg, SDL_Color sel_bg) {
    char line[128];
    for (int i = 0; i < rows; i++) {
        int idx = b->top + i;
        if (idx >= b->count) break;
        const ui_browser_entry_t *e = &b->entries[idx];
        if (e->is_dir) {
            snprintf(line, sizeof(line), " %-*.*s  <DIR> ", name_w, name_w, e->name);
        } else {
            snprintf(line, sizeof(line), " %-*.*s %7u", name_w, name_w, e->name, e->size);
        }
        bool sel = (idx == b->sel);
        ui_draw_text_n(r, x, y + i, name_w + 9, sel ? sel_fg : (e->is_dir ? dir_fg : fg),
                       sel ? sel_bg : bg, line);
    }
}

void ui_render_library_page(SDL_Renderer *r, const ui_t *ui) {
    char line[128];
    const ui_browser_t *b = &ui->lib_browser;
    const ui_browser_entry_t *sel_e = (b->count > 0 && b->sel >= 0 && b->sel < b->count) ? &b->entries[b->sel] : NULL;

    /* Row 16: ST3.21 46-col preview well + active target slot label */
    ui_draw_well(r, 4, 16, 46, 1, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
    char p_name[48], p_type[8], p_vol[8], p_c2[16];
    if (sel_e && sel_e->is_dir) {
        snprintf(p_name, sizeof(p_name), "%-28.28s", "Directory------------------>");
        snprintf(p_type, sizeof(p_type), "%s", "---");
        snprintf(p_vol, sizeof(p_vol), "%s", "  ");
        snprintf(p_c2, sizeof(p_c2), "%s", "     ");
    } else if (sel_e && sel_e->has_hdr) {
        if (sel_e->ins_title[0]) snprintf(p_name, sizeof(p_name), "%-28.28s", sel_e->ins_title);
        else snprintf(p_name, sizeof(p_name), "%.20s (%.5s)", sel_e->name, sel_e->ins_format);
        snprintf(p_type, sizeof(p_type), "%-3s", f3_type_short(sel_e->ins_type));
        snprintf(p_vol, sizeof(p_vol), "%02u", sel_e->ins_vol > 99u ? 99u : sel_e->ins_vol);
        snprintf(p_c2, sizeof(p_c2), "%05u", sel_e->ins_c2spd > 99999u ? 99999u : sel_e->ins_c2spd);
    } else if (sel_e) {
        snprintf(p_name, sizeof(p_name), "%.16s (no header)", sel_e->name);
        snprintf(p_type, sizeof(p_type), "%s", "RAW");
        snprintf(p_vol, sizeof(p_vol), "%s", "64");
        snprintf(p_c2, sizeof(p_c2), "%s", "08363");
    } else {
        snprintf(p_name, sizeof(p_name), "%-28s", "(empty)");
        snprintf(p_type, sizeof(p_type), "%s", "---");
        snprintf(p_vol, sizeof(p_vol), "%s", "  ");
        snprintf(p_c2, sizeof(p_c2), "%s", "     ");
    }
    char p_pad[32];
    snprintf(p_pad, sizeof(p_pad), "%-28.28s", p_name);
    ui_draw_text_n(r, 4, 16, 28, PAL.well_hi, PAL.well_bg, p_pad);
    ui_draw_char(r, 32, 16, (unsigned char)UI_GLYPH_VLINE, PAL.panel_dim, PAL.well_bg);
    ui_draw_text_n(r, 33, 16, 3, PAL.well_fg, PAL.well_bg, p_type);
    ui_draw_char(r, 36, 16, (unsigned char)UI_GLYPH_VLINE, PAL.panel_dim, PAL.well_bg);
    ui_draw_text_n(r, 37, 16, 2, PAL.well_fg, PAL.well_bg, p_vol);
    ui_draw_char(r, 39, 16, (unsigned char)UI_GLYPH_VLINE, PAL.panel_dim, PAL.well_bg);
    ui_draw_text_n(r, 40, 16, 5, PAL.well_fg, PAL.well_bg, p_c2);
    ui_draw_char(r, 45, 16, (unsigned char)UI_GLYPH_VLINE, PAL.panel_dim, PAL.well_bg);
    ui_draw_text_n(r, 46, 16, 2, PAL.well_fg, PAL.well_bg, "TM");
    ui_draw_char(r, 48, 16, (unsigned char)UI_GLYPH_VLINE, PAL.panel_dim, PAL.well_bg);
    ui_draw_char(r, 49, 16, 'T', PAL.well_fg, PAL.well_bg);

    snprintf(line, sizeof(line), "Instrument %02d: [Lt/Rt]", ui->cur_ins);
    ui_draw_text_n(r, 52, 16, 26, PAL.panel_fg, PAL.panel, line);

    snprintf(line, sizeof(line), "Directory: %.63s", b->dir);
    ui_draw_text_n(r, 4, 18, 74, PAL.panel_fg, PAL.panel, line);

    /* Rows 20..47: dual-pane well (left=inspected title, right=filename+size) */
    ui_draw_well(r, 4, 20, 72, UI_LIB_VISIBLE_ROWS, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
    for (int i = 0; i < UI_LIB_VISIBLE_ROWS; i++) {
        int y = 20 + i;
        int idx = b->top + i;
        if (idx >= b->count) {
            ui_draw_char(r, 32, y, (unsigned char)UI_GLYPH_VLINE, PAL.panel_dim, PAL.well_bg);
            continue;
        }
        const ui_browser_entry_t *e = &b->entries[idx];
        bool sel = (idx == b->sel);
        snprintf(line, sizeof(line), "%03d", (idx + 1) % 1000);
        ui_draw_text(r, 1, y, sel ? PAL.bevel_hi : PAL.panel_fg, PAL.panel, line);

        char left[64], left_pad[32], right[64];
        if (e->is_dir) {
            snprintf(left, sizeof(left), "Directory------------------>");
            snprintf(right, sizeof(right), " %-34.34s  <DIR> ", e->name);
        } else {
            if (e->has_hdr && e->ins_title[0]) {
                snprintf(left, sizeof(left), "%.28s", e->ins_title);
            } else if (e->has_hdr && e->ins_format[0]) {
                snprintf(left, sizeof(left), "%.20s (%.5s)", e->name, e->ins_format);
            } else {
                snprintf(left, sizeof(left), "%.16s (no header)", e->name);
            }
            snprintf(right, sizeof(right), " %-34.34s %7u", e->name, e->size);
        }
        snprintf(left_pad, sizeof(left_pad), "%-28.28s", left);

        bool is_st3_hdr = e->has_hdr && (strcmp(e->ins_format, "SCRS") == 0 || strcmp(e->ins_format, "SCRI") == 0);
        SDL_Color bg = sel ? PAL.field_bg : PAL.well_bg;
        SDL_Color fg = sel ? PAL.field_fg
                     : e->is_dir ? PAL.well_hi
                     : is_st3_hdr ? PAL.well_white
                     : PAL.well_fg;
        ui_draw_text_n(r, 4, y, 28, fg, bg, left_pad);
        ui_draw_char(r, 32, y, (unsigned char)UI_GLYPH_VLINE, sel ? PAL.field_fg : PAL.panel_dim, bg);
        ui_draw_text_n(r, 33, y, 43, fg, bg, right);
    }

    if (ui->notice[0]) {
        ui_draw_text_n(r, 2, 48, 76, PAL.bevel_hi, PAL.panel, ui->notice);
    } else if (b->status[0] && !strstr(b->status, " items")) {
        ui_draw_text_n(r, 2, 48, 76, PAL.err_fg, PAL.panel, b->status);
    } else {
        ui_draw_text_n(r, 2, 48, 76, PAL.panel_dim, PAL.panel,
                       "Enter load/open  Alt+G cd  Bksp up  Lt/Rt slot  R refresh  F3 list");
    }
}
