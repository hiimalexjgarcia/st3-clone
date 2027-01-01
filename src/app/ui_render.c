#include "app/ui_render.h"

#include <stdio.h>
#include <string.h>

#include "app/ui_grid.h"

typedef struct {
    SDL_Color panel;
    SDL_Color bevel_hi;
    SDL_Color bevel_lo;
    SDL_Color panel_fg;
    SDL_Color panel_dim;
    SDL_Color well_bg;
    SDL_Color well_fg;
    SDL_Color well_hi;
    SDL_Color well_white;
    SDL_Color beat4_bg;
    SDL_Color beat16_bg;
    SDL_Color ch_hdr_bg;
    SDL_Color ch_hdr_fg;
    SDL_Color cur_bg;
    SDL_Color field_bg;
    SDL_Color field_fg;
    SDL_Color play_bg;
    SDL_Color blk_bg;
    SDL_Color blk_beat;
    SDL_Color err_fg;
    SDL_Color menu_bg;
    SDL_Color menu_sel;
} ui_palette_t;

static const ui_palette_t PALETTES[ST3_PALETTE_COUNT] = {
    /* ST3 Classic — exact RGB values extracted from ST3 3.21 reference captures */
    {
        .panel      = {166, 146, 85, 255},
        .bevel_hi   = {255, 223, 134, 255},
        .bevel_lo   = {81, 69, 40, 255},
        .panel_fg   = {0, 0, 0, 255},
        .panel_dim  = {81, 69, 40, 255},
        .well_bg    = {0, 0, 0, 255},
        .well_fg    = {154, 150, 146, 255},
        .well_hi    = {0, 178, 0, 255},
        .well_white = {255, 255, 255, 255},
        .beat4_bg   = {48, 44, 40, 255},
        .beat16_bg  = {73, 65, 60, 255},
        .ch_hdr_bg  = {81, 69, 40, 255},
        .ch_hdr_fg  = {255, 223, 134, 255},
        .cur_bg     = {81, 69, 40, 255},
        .field_bg   = {255, 223, 134, 255},
        .field_fg   = {0, 0, 0, 255},
        .play_bg    = {24, 62, 24, 255},
        .blk_bg     = {20, 36, 89, 255},
        .blk_beat   = {24, 48, 117, 255},
        .err_fg     = {231, 0, 0, 255},
        .menu_bg    = {166, 146, 85, 255},
        .menu_sel   = {81, 69, 40, 255},
    },
    /* ST3 Blue */
    {
        .panel      = {24, 42, 84, 255},
        .bevel_hi   = {120, 170, 235, 255},
        .bevel_lo   = {10, 18, 40, 255},
        .panel_fg   = {215, 225, 240, 255},
        .panel_dim  = {125, 145, 180, 255},
        .well_bg    = {0, 0, 24, 255},
        .well_fg    = {198, 204, 218, 255},
        .well_hi    = {120, 220, 255, 255},
        .well_white = {255, 255, 255, 255},
        .beat4_bg   = {16, 26, 56, 255},
        .beat16_bg  = {28, 44, 86, 255},
        .ch_hdr_bg  = {14, 28, 60, 255},
        .ch_hdr_fg  = {150, 225, 255, 255},
        .cur_bg     = {52, 68, 130, 255},
        .field_bg   = {110, 200, 255, 255},
        .field_fg   = {0, 0, 24, 255},
        .play_bg    = {24, 72, 46, 255},
        .blk_bg     = {32, 72, 112, 255},
        .blk_beat   = {44, 92, 138, 255},
        .err_fg     = {255, 96, 96, 255},
        .menu_bg    = {24, 42, 84, 255},
        .menu_sel   = {62, 92, 156, 255},
    },
    /* Dark Slate */
    {
        .panel      = {44, 52, 64, 255},
        .bevel_hi   = {120, 136, 158, 255},
        .bevel_lo   = {18, 22, 28, 255},
        .panel_fg   = {220, 226, 236, 255},
        .panel_dim  = {138, 148, 164, 255},
        .well_bg    = {16, 20, 26, 255},
        .well_fg    = {206, 212, 222, 255},
        .well_hi    = {110, 205, 255, 255},
        .well_white = {255, 255, 255, 255},
        .beat4_bg   = {28, 34, 44, 255},
        .beat16_bg  = {42, 52, 66, 255},
        .ch_hdr_bg  = {30, 38, 48, 255},
        .ch_hdr_fg  = {130, 212, 255, 255},
        .cur_bg     = {58, 72, 94, 255},
        .field_bg   = {110, 200, 255, 255},
        .field_fg   = {12, 16, 22, 255},
        .play_bg    = {28, 72, 50, 255},
        .blk_bg     = {38, 66, 102, 255},
        .blk_beat   = {52, 86, 128, 255},
        .err_fg     = {255, 100, 100, 255},
        .menu_bg    = {44, 52, 64, 255},
        .menu_sel   = {72, 90, 118, 255},
    },
    /* Amber CRT */
    {
        .panel      = {68, 40, 4, 255},
        .bevel_hi   = {210, 138, 36, 255},
        .bevel_lo   = {28, 16, 0, 255},
        .panel_fg   = {255, 212, 120, 255},
        .panel_dim  = {156, 104, 34, 255},
        .well_bg    = {18, 10, 0, 255},
        .well_fg    = {230, 165, 60, 255},
        .well_hi    = {255, 228, 128, 255},
        .well_white = {255, 240, 185, 255},
        .beat4_bg   = {38, 22, 2, 255},
        .beat16_bg  = {58, 34, 4, 255},
        .ch_hdr_bg  = {42, 24, 2, 255},
        .ch_hdr_fg  = {255, 220, 120, 255},
        .cur_bg     = {96, 56, 8, 255},
        .field_bg   = {245, 180, 60, 255},
        .field_fg   = {18, 10, 0, 255},
        .play_bg    = {68, 62, 12, 255},
        .blk_bg     = {84, 44, 12, 255},
        .blk_beat   = {108, 60, 16, 255},
        .err_fg     = {255, 90, 40, 255},
        .menu_bg    = {68, 40, 4, 255},
        .menu_sel   = {120, 72, 12, 255},
    },
    /* Green CRT */
    {
        .panel      = {14, 56, 22, 255},
        .bevel_hi   = {98, 210, 118, 255},
        .bevel_lo   = {4, 24, 8, 255},
        .panel_fg   = {190, 255, 198, 255},
        .panel_dim  = {64, 140, 78, 255},
        .well_bg    = {0, 16, 4, 255},
        .well_fg    = {90, 215, 110, 255},
        .well_hi    = {180, 255, 188, 255},
        .well_white = {225, 255, 228, 255},
        .beat4_bg   = {6, 36, 12, 255},
        .beat16_bg  = {16, 56, 24, 255},
        .ch_hdr_bg  = {8, 38, 14, 255},
        .ch_hdr_fg  = {175, 255, 185, 255},
        .cur_bg     = {26, 94, 40, 255},
        .field_bg   = {110, 235, 130, 255},
        .field_fg   = {0, 20, 6, 255},
        .play_bg    = {36, 108, 52, 255},
        .blk_bg     = {18, 72, 48, 255},
        .blk_beat   = {28, 96, 66, 255},
        .err_fg     = {255, 120, 80, 255},
        .menu_bg    = {14, 56, 22, 255},
        .menu_sel   = {32, 108, 48, 255},
    },
};

static const ui_palette_t *g_pal = &PALETTES[0];
#define PAL (*g_pal)

static const char *short_basename(const char *path) {
    if (!path || !path[0]) return "";
    const char *base = path;
    for (const char *p = path; *p; p++) {
        if (*p == '/' || *p == '\\') base = p + 1;
    }
    return base;
}

static int active_order_count(const st3_doc_t *doc) {
    if (!doc) return 0;
    int n = 0;
    for (int i = 0; i < doc->ord_num; i++) {
        if (doc->orders[i] == 255) break;
        n++;
    }
    return n;
}

static const char *screen_divider_title(int page) {
    switch (page) {
    case UI_PAGE_ORDERS:      return "Order List and Variables (F1)";
    case UI_PAGE_PATTERN:     return "Pattern Editor (F2)";
    case UI_PAGE_INSTRUMENTS: return "Instrument List (F3)";
    case UI_PAGE_LIBRARY:     return "Instrument Library (F4)";
    case UI_PAGE_INFO:        return "InfoPage (F5)";
    case UI_PAGE_STATUS:      return "Status Screen (F9)";
    case UI_PAGE_SETUP:       return "Configuration (Shift+F9)";
    case UI_PAGE_HELP:        return "Quickhelp (F10)";
    default:                  return "Scream Tracker 3 Clone";
    }
}

static void draw_header(SDL_Renderer *r, const st3_engine_state_t *st, const st3_doc_t *doc,
                        const ui_t *ui, const char *loaded_path) {
    char line[128];

    /* Top title line */
    ui_draw_text(r, 6, 1, PAL.bevel_hi, PAL.panel, "Scream Tracker 3 Clone");
    ui_draw_text(r, 51, 1, PAL.bevel_hi, PAL.panel, "ST3.21 Parity (GPLv2+)");

    /* Left metadata labels */
    ui_draw_text(r, 8, 3, PAL.panel_fg, PAL.panel, "Song");
    ui_draw_text(r, 2, 4, PAL.panel_fg, PAL.panel, "Instrument");
    ui_draw_text(r, 7, 5, PAL.panel_fg, PAL.panel, "Order");
    ui_draw_text(r, 5, 6, PAL.panel_fg, PAL.panel, "Pattern");
    ui_draw_text(r, 23, 6, PAL.panel_fg, PAL.panel, "Row");
    ui_draw_text(r, 33, 6, PAL.panel_fg, PAL.panel, "Channel");

    /* Right metadata labels */
    ui_draw_text(r, 47, 3, PAL.panel_fg, PAL.panel, "File");
    ui_draw_text(r, 46, 4, PAL.panel_fg, PAL.panel, "Chord");
    ui_draw_text(r, 44, 5, PAL.panel_fg, PAL.panel, "C.Tempo");
    ui_draw_text(r, 44, 6, PAL.panel_fg, PAL.panel, "C.Speed");
    ui_draw_text(r, 64, 6, PAL.panel_fg, PAL.panel, "Baseoctave");

    /* Left recessed wells */
    ui_draw_well(r, 13, 3, 30, 2, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
    ui_draw_well(r, 13, 5, 7, 1, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
    ui_draw_well(r, 13, 6, 2, 1, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
    ui_draw_well(r, 27, 6, 2, 1, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
    ui_draw_well(r, 41, 6, 2, 1, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);

    /* Right recessed wells */
    ui_draw_well(r, 52, 3, 25, 2, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
    ui_draw_well(r, 52, 5, 2, 2, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
    ui_draw_well(r, 75, 6, 2, 1, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);

    /* Populate left wells */
    snprintf(line, sizeof(line), "%s%.28s", (doc && doc->dirty) ? "*" : "", doc ? doc->name : "");
    ui_draw_text_n(r, 13, 3, 30, PAL.well_hi, PAL.well_bg, line);

    int active_ins = (ui->page == UI_PAGE_INSTRUMENTS) ? (ui->ins_row + 1) : ui->cur_ins;
    if (active_ins < 1) active_ins = 1;
    const char *ins_name = (doc && active_ins <= doc->ins_num) ? st3_doc_instrument_name(doc, active_ins) : "";
    snprintf(line, sizeof(line), "%02d:%-26.26s", active_ins, ins_name ? ins_name : "");
    ui_draw_text_n(r, 13, 4, 30, PAL.well_hi, PAL.well_bg, line);

    int ord_max = active_order_count(doc);
    snprintf(line, sizeof(line), "%03d/%03d", st->order >= 0 ? st->order : 0, ord_max);
    ui_draw_text_n(r, 13, 5, 7, PAL.well_hi, PAL.well_bg, line);

    int show_pat = st->playing ? st->pattern : ui->cur_pat;
    int show_row = st->playing ? st->row : ui->cur_row;
    snprintf(line, sizeof(line), "%02d", show_pat >= 0 ? (show_pat % 100) : 0);
    ui_draw_text_n(r, 13, 6, 2, PAL.well_hi, PAL.well_bg, line);
    snprintf(line, sizeof(line), "%02d", show_row >= 0 ? (show_row % 100) : 0);
    ui_draw_text_n(r, 27, 6, 2, PAL.well_hi, PAL.well_bg, line);
    snprintf(line, sizeof(line), "%02d", ui->cur_ch + 1);
    ui_draw_text_n(r, 41, 6, 2, PAL.well_hi, PAL.well_bg, line);

    /* Populate right wells */
    const char *base = short_basename(loaded_path);
    if (base[0]) {
        snprintf(line, sizeof(line), "%s%.17s (S3M)", (doc && doc->dirty) ? "*" : "", base);
    } else {
        snprintf(line, sizeof(line), "%s", (doc && doc->dirty) ? "*untitled.s3m" : "(none)");
    }
    ui_draw_text_n(r, 52, 3, 25, PAL.well_hi, PAL.well_bg, line);
    ui_draw_text_n(r, 52, 4, 25, PAL.well_hi, PAL.well_bg, "none");

    int show_tempo = (st->playing && st->tempo > 0) ? st->tempo
                   : (doc && doc->init_tempo > 0) ? doc->init_tempo : st->tempo;
    int show_speed = (st->playing && st->speed > 0) ? st->speed
                   : (doc && doc->init_speed > 0) ? doc->init_speed : st->speed;
    snprintf(line, sizeof(line), "%02X", (unsigned)(show_tempo & 0xFF));
    ui_draw_text_n(r, 52, 5, 2, PAL.well_hi, PAL.well_bg, line);
    snprintf(line, sizeof(line), "%02d", show_speed >= 0 ? (show_speed % 100) : 0);
    ui_draw_text_n(r, 52, 6, 2, PAL.well_hi, PAL.well_bg, line);
    snprintf(line, sizeof(line), "%2d", ui->base_oct);
    ui_draw_text_n(r, 75, 6, 2, PAL.well_hi, PAL.well_bg, line);

    /* Row 8: live status / notice on left, cross-platform audio telemetry on right */
    if (st->playing) {
        snprintf(line, sizeof(line), "%s%s; ord:%03d/%03d pat:%02d row:%02d",
                 st->pattern_loop ? "Playing pattern" : "Playing",
                 st->paused ? " (paused)" : "",
                 st->order, ord_max, st->pattern, st->row);
        ui_draw_text_n(r, 3, 8, 51, PAL.panel_fg, PAL.panel, line);
    } else if (st->auditioning) {
        ui_draw_text_n(r, 3, 8, 51, PAL.panel_fg, PAL.panel, "Auditioning... (. or Space to stop)");
    } else if (st->paused) {
        ui_draw_text_n(r, 3, 8, 51, PAL.panel_fg, PAL.panel, "Paused (Space resume, F8 stop)");
    } else if (ui->notice[0]) {
        ui_draw_text_n(r, 3, 8, 51, PAL.panel_fg, PAL.panel, ui->notice);
    }

    const char *sc = st3_config_soundcard_name(st->soundcard);
    snprintf(line, sizeof(line), "Mix:%5d/%4d %s", st->mix_rate, st->mix_buffer_frames, sc);
    ui_draw_text_n(r, 55, 8, 22, PAL.panel_fg, PAL.panel, line);
    const char *err = st3_engine_last_error();
    if (err && err[0] && strcmp(err, "ok") != 0) {
        snprintf(line, sizeof(line), "Err: %.17s", err);
        ui_draw_text_n(r, 55, 9, 22, PAL.err_fg, PAL.panel, line);
    } else {
        snprintf(line, sizeof(line), "PCM:%2d   OPL:%2d", st->pcm_voices, st->opl_voices);
        ui_draw_text_n(r, 55, 9, 22, PAL.panel_fg, PAL.panel, line);
    }

    /* Rows 10..12: ST3 shortcut strip */
    ui_draw_text(r, 3, 10, PAL.bevel_hi, PAL.panel, "ESC ..... Main Menu     F1..F4 .. Edit Screen");
    ui_draw_text(r, 3, 11, PAL.bevel_hi, PAL.panel, "F10 ..... Quick-Help    CTRL-R .. Load Module");
    ui_draw_text(r, 3, 12, PAL.bevel_hi, PAL.panel, "CTRL-Q .. Quit          F5/F8 ... Play / Stop");

    /* Row 14: dotted screen divider */
    ui_draw_dotted_title(r, 14, 2, 78, PAL.panel_dim, PAL.bevel_hi, PAL.panel,
                         screen_divider_title(ui->page));
}

static void draw_orders_page(SDL_Renderer *r, const st3_engine_state_t *st, const st3_doc_t *doc, const ui_t *ui) {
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
    ui_draw_text(r, 12, 34, song_sel ? PAL.bevel_hi : PAL.panel_fg, PAL.panel, "Song");
    ui_draw_well(r, 17, 34, 29, 1, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
    snprintf(line, sizeof(line), "%-28.28s", doc ? doc->name : "");
    ui_draw_text_n(r, 17, 34, 29, song_sel ? PAL.field_fg : PAL.well_hi,
                   song_sel ? PAL.field_bg : PAL.well_bg, line);

    /* Compact F1 key legend */
    ui_draw_text(r, 15, 38, PAL.panel_fg, PAL.panel, "F1 Keys:");
    ui_draw_text(r, 15, 39, PAL.bevel_hi, PAL.panel, "Tab / Shift+Tab    Switch zone (Orders/Channels/Globals/Song)");
    ui_draw_text(r, 15, 40, PAL.bevel_hi, PAL.panel, "Orders: 0-9 dec    Enter/G open pat   +/- (++/--)   Ins/Del");
    ui_draw_text(r, 15, 41, PAL.bevel_hi, PAL.panel, "Channels: +/- map  0-F pan            Del/. clear");
    ui_draw_text(r, 15, 42, PAL.bevel_hi, PAL.panel, "Globals: +/- val   0-F hex (rows 0-3) Enter/Space toggle");
    ui_draw_text(r, 15, 43, PAL.bevel_hi, PAL.panel, "Song: Enter rename (or Ctrl+Shift+N from any screen)");
    ui_draw_text(r, 15, 44, PAL.bevel_hi, PAL.panel, "S/s spd  T/t tmp   (in Orders)        Ctrl+Z/Y undo/redo");
    ui_draw_text(r, 2, 48, PAL.panel_dim, PAL.panel, "Tab zone  Arrows move  Enter/G jump  +/- edit  S/s spd T/t tmp");
}

static unsigned char cell_display_char(char ch) {
    return (ch == '.') ? (unsigned char)UI_GLYPH_MDOT : (unsigned char)ch;
}

static void draw_pattern_slot_tab(SDL_Renderer *r, const st3_engine_state_t *st,
                                  const st3_doc_t *doc, int cx, int ch) {
    char line[32];
    bool muted = (st->mute_mask & (1u << ch)) != 0;
    snprintf(line, sizeof(line), " %02d: %-4s%c", ch + 1,
             st3_doc_channel_label(doc ? doc->channels[ch] : 255u),
             muted ? '*' : ' ');
    ui_draw_text_n(r, cx + 1, 15, 10, muted ? PAL.panel_dim : PAL.ch_hdr_fg, PAL.ch_hdr_bg, line);
}

static void draw_pattern_slot_cell(SDL_Renderer *r, const st3_doc_t *doc, const ui_t *ui,
                                   int pat, int row, int y, int cx, int ch,
                                   bool is_beat_minor, bool is_beat_major, SDL_Color row_bg) {
    st3_cell_t *c = doc ? st3_doc_cell((st3_doc_t *)doc, pat, row, ch) : NULL;
    char ct[16];
    ui_cell_text(c, ct);
    uint8_t warn = ui->mod_edit_mode ? ui_cell_mod_warn(c) : 0u;
    bool active_cell = (row == ui->cur_row && ch == ui->cur_ch);
    bool in_blk = ui_block_contains(ui, pat, row, ch);
    SDL_Color cell_base_bg = active_cell ? PAL.cur_bg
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

        unsigned char glyph = (k == 10) ? (unsigned char)ct[k] : cell_display_char(ct[k]);
        SDL_Color cfg = active_field ? PAL.field_fg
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

static void draw_pattern_page(SDL_Renderer *r, const st3_engine_state_t *st, const st3_doc_t *doc, ui_t *ui) {
    char line[128];
    int pat = ui->cur_pat;
    if (doc && pat >= doc->pat_num) pat = doc->pat_num ? doc->pat_num - 1 : 0;

    ui_sync_pattern_scroll(ui);

    char beat_buf[16];
    if (ui->beat_rows > 0) snprintf(beat_buf, sizeof(beat_buf), "%d", ui->beat_rows);
    else snprintf(beat_buf, sizeof(beat_buf), "off");
    snprintf(line, sizeof(line), "Pat %02d/%02d Step:%d Beat:%s%s  , mask Alt+N poly Alt+T/R pin Ctrl+B",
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

static void draw_instruments_page(SDL_Renderer *r, const st3_doc_t *doc, const ui_t *ui) {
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

        char name_buf[32], type_buf[8], vol_buf[8], c2_buf[16];
        snprintf(name_buf, sizeof(name_buf), "%-28.28s", has_info ? ri.name : "");
        snprintf(type_buf, sizeof(type_buf), "%-3s", f3_type_short(rtype));
        snprintf(vol_buf, sizeof(vol_buf), "%02u", rvol > 99u ? 99u : rvol);
        snprintf(c2_buf, sizeof(c2_buf), "%05u", rc2 > 99999u ? 99999u : rc2);

        bool s_name = row_sel && in_list && ui->f3_col == F3_COL_NAME;
        bool s_type = row_sel && in_list && ui->f3_col == F3_COL_TYPE;
        bool s_vol  = row_sel && in_list && ui->f3_col == F3_COL_VOL;
        bool s_c2   = row_sel && in_list && ui->f3_col == F3_COL_C4SPD;
        bool s_tm   = row_sel && in_list && ui->f3_col == F3_COL_TM;
        bool s_t    = row_sel && in_list && ui->f3_col == F3_COL_T;

        ui_draw_text_n(r, 4, y, 28, s_name ? PAL.field_fg : row_fg, s_name ? PAL.field_bg : row_bg, name_buf);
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

        snprintf(fb, sizeof(fb), "%-12.12s ", info.filename);
        draw_ins_field(r, 63, 18, 13, in_sub && ui->ins_field == 0, fb);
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
        ui_draw_text(r, 52, 35, PAL.bevel_hi, PAL.panel, "Sh+Ent name  Ins/Del slot");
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
        snprintf(fb, sizeof(fb), "%-14.12s", info.filename);
        draw_ins_field(r, 62, 18, 14, in_sub && ui->ins_field == 0, fb);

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
                       "Tab subwin  Enter F4  Sh+Ent name  A AdLib  C4:+-*/  Alt+O/W/M/A/X/S/V");
    }
}

static void draw_browser_entries(SDL_Renderer *r, const ui_browser_t *b, int x, int y,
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

static void draw_library_page(SDL_Renderer *r, const ui_t *ui) {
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

static void draw_info_page(SDL_Renderer *r, const st3_doc_t *doc, const char *loaded_path) {
    char line[128];
    ui_draw_well(r, 3, 16, 74, 28, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
    ui_draw_text(r, 5, 18, PAL.well_hi, PAL.well_bg, "Module Information");
    if (doc) {
        snprintf(line, sizeof(line), "Song Name   : %.28s", doc->name);
        ui_draw_text_n(r, 5, 20, 70, PAL.well_fg, PAL.well_bg, line);
        snprintf(line, sizeof(line), "File        : %.56s", loaded_path ? loaded_path : "(none)");
        ui_draw_text_n(r, 5, 22, 70, PAL.well_fg, PAL.well_bg, line);
        snprintf(line, sizeof(line), "Orders      : %d   Patterns: %d   Instruments: %d",
                 doc->ord_num, doc->pat_num, doc->ins_num);
        ui_draw_text_n(r, 5, 24, 70, PAL.well_fg, PAL.well_bg, line);
        snprintf(line, sizeof(line), "Init Speed  : %d   Init Tempo: %d   Global Vol: %02X",
                 doc->init_speed, doc->init_tempo, doc->global_vol);
        ui_draw_text_n(r, 5, 26, 70, PAL.well_fg, PAL.well_bg, line);
        ui_draw_text_n(r, 5, 29, 70, PAL.well_hi, PAL.well_bg,
                       "Reference: ST3.DOC / TECH.DOC; ARMANI.S3M loops infinitely.");
        ui_draw_text_n(r, 5, 31, 70, PAL.well_fg, PAL.well_bg,
                       "Live VU equalizers, Track-5/8/18, ChannelScope, SOutputScope,");
        ui_draw_text_n(r, 5, 32, 70, PAL.well_fg, PAL.well_bg,
                       "NoteSpectrum, NoteDots8, and Values are scheduled in Phase 9.");
    } else {
        ui_draw_text(r, 5, 20, PAL.well_fg, PAL.well_bg, "No module loaded.");
    }
    ui_draw_text(r, 3, 48, PAL.panel_dim, PAL.panel,
                 "F5/Shift+F5 play song  F6 pat loop  F7 mark/cur  F8 stop  Space pause");
}

static void draw_status_page(SDL_Renderer *r, const st3_engine_state_t *st) {
    char line[128];
    ui_draw_well(r, 3, 16, 74, 24, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
    ui_draw_text(r, 5, 18, PAL.well_hi, PAL.well_bg, "Engine & Audio Status (F9)");
    snprintf(line, sizeof(line), "Audio       : %s", st3_engine_last_error());
    ui_draw_text_n(r, 5, 20, 70, PAL.well_fg, PAL.well_bg, line);
    snprintf(line, sizeof(line), "Device      : %.56s", st3_audio_device_name());
    ui_draw_text_n(r, 5, 22, 70, PAL.well_fg, PAL.well_bg, line);
    snprintf(line, sizeof(line), "Mix rate    : %d Hz   Buffer: %d frames", st->mix_rate, st->mix_buffer_frames);
    ui_draw_text_n(r, 5, 24, 70, PAL.well_fg, PAL.well_bg, line);
    snprintf(line, sizeof(line), "Voices      : PCM %d   OPL %d", st->pcm_voices, st->opl_voices);
    ui_draw_text_n(r, 5, 26, 70, PAL.well_fg, PAL.well_bg, line);
    snprintf(line, sizeof(line), "Soundcard   : %s (pref: %s)",
             st3_config_soundcard_name(st->soundcard),
             st3_config_soundcard_name(st->soundcard_pref));
    ui_draw_text_n(r, 5, 28, 70, PAL.well_fg, PAL.well_bg, line);
    snprintf(line, sizeof(line), "Playback    : %s%s  Order:%03d Pat:%03d Row:%02d",
             st->playing ? (st->pattern_loop ? "PLAY/PAT" : "PLAY")
                         : (st->auditioning ? "AUD" : "STOP"),
             st->paused ? "/PAUSE" : "", st->order, st->pattern, st->row);
    ui_draw_text_n(r, 5, 30, 70, PAL.well_hi, PAL.well_bg, line);
    ui_draw_text_n(r, 5, 34, 70, PAL.well_fg, PAL.well_bg,
                   "Press Shift+F9 for Configuration (soundcard/rate/palette/font/scale/save).");
    ui_draw_text(r, 3, 48, PAL.panel_dim, PAL.panel,
                 "1-8 select audio device   Shift+F9 configuration");
}

static void draw_setup_row(SDL_Renderer *r, int row_y, bool selected, const char *text) {
    char pad[72];
    snprintf(pad, sizeof(pad), "%-70.70s", text);
    ui_draw_text_n(r, 5, row_y, 70, selected ? PAL.field_fg : PAL.well_fg,
                   selected ? PAL.field_bg : PAL.well_bg, pad);
}

static void draw_setup_page(SDL_Renderer *r, const st3_engine_state_t *st, const ui_t *ui) {
    char line[128];
    ui_draw_text(r, 4, 15, PAL.panel_fg, PAL.panel, "Cross-Platform Audio & Display Settings");
    ui_draw_well(r, 4, 17, 72, 12, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);

    snprintf(line, sizeof(line), " Soundcard : %-6s  (active: %s)",
             st3_config_soundcard_name(ui->cfg.soundcard),
             st3_config_soundcard_name(st->soundcard));
    draw_setup_row(r, 18, ui->setup_row == 0, line);

    snprintf(line, sizeof(line), " Mix Rate  : %d Hz  (active: %d Hz)",
             ui->cfg.mix_rate, st->mix_rate);
    draw_setup_row(r, 19, ui->setup_row == 1, line);

    snprintf(line, sizeof(line), " Buffer    : %d frames", ui->cfg.mix_buffer_frames);
    draw_setup_row(r, 20, ui->setup_row == 2, line);

    snprintf(line, sizeof(line), " Palette   : %s", st3_config_palette_name(ui->cfg.palette));
    draw_setup_row(r, 21, ui->setup_row == 3, line);

    snprintf(line, sizeof(line), " Font      : %s", ui->cfg.font_bold ? "8x8 Bold" : "8x8 Thin");
    draw_setup_row(r, 22, ui->setup_row == 4, line);

    snprintf(line, sizeof(line), " Win Scale : %dx (%dx%d)",
             ui->cfg.window_scale,
             UI_COLS * UI_CW * ui->cfg.window_scale,
             UI_ROWS * UI_CH * ui->cfg.window_scale);
    draw_setup_row(r, 23, ui->setup_row == 5, line);

    ui_draw_text_n(r, 5, 26, 70, PAL.well_fg, PAL.well_bg,
                   " (13-color RGB 0..63 editor, dirs & Editing Chords: Phase 7)");

    ui_draw_text(r, 4, 31, PAL.panel_fg, PAL.panel, "Audio Output Device (0=default, 1-8 select)");
    ui_draw_well(r, 4, 33, 72, 9, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
    snprintf(line, sizeof(line), "Active: %.62s", st3_audio_device_name());
    ui_draw_text_n(r, 5, 34, 70, PAL.well_hi, PAL.well_bg, line);
    int ndev = st3_audio_num_devices();
    for (int i = 0; i < ndev && i < 6; i++) {
        const char *dn = st3_audio_device_name_at(i);
        snprintf(line, sizeof(line), " %d. %.66s", i + 1, dn ? dn : "?");
        ui_draw_text_n(r, 5, 35 + i, 70, PAL.well_fg, PAL.well_bg, line);
    }
    if (ndev <= 0) {
        ui_draw_text_n(r, 5, 36, 70, PAL.well_fg, PAL.well_bg, " (none reported / dummy driver)");
    }

    if (ui->setup_status[0]) {
        ui_draw_text_n(r, 4, 44, 72, PAL.panel_fg, PAL.panel, ui->setup_status);
    } else {
        snprintf(line, sizeof(line), "Config: %.64s", ui->cfg_path[0] ? ui->cfg_path : "(default)");
        ui_draw_text_n(r, 4, 44, 72, PAL.panel_dim, PAL.panel, line);
    }
    ui_draw_text(r, 3, 48, PAL.panel_dim, PAL.panel,
                 "Up/Dn select  Lt/Rt/Enter change  0/1-8 device  S save  R defaults");
}

static void draw_help_page(SDL_Renderer *r) {
    ui_draw_well(r, 3, 16, 74, 30, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
    ui_draw_text(r, 5, 18, PAL.well_hi, PAL.well_bg, "Quickhelp — Keys Summary");
    ui_draw_text(r, 5, 20, PAL.well_fg, PAL.well_bg, "Screens : F1 Orders  F2 Pattern  F3 Instruments  F4 Library");
    ui_draw_text(r, 5, 21, PAL.well_fg, PAL.well_bg, "          F5 Info    F9 Status   Shift+F9 Setup  F10 Help");
    ui_draw_text(r, 5, 23, PAL.well_fg, PAL.well_bg, "Playback: F5/Sh+F5 song   F6 pat loop   Sh+F6 from order");
    ui_draw_text(r, 5, 24, PAL.well_fg, PAL.well_bg, "          F7 mark/cur     Sh+F7 mark    F8 stop   Space pause");
    ui_draw_text(r, 5, 26, PAL.well_fg, PAL.well_bg, "Files   : Esc menu (N/L/S/W/E/Q)   Ctrl+R load   Ctrl+N new");
    ui_draw_text(r, 5, 27, PAL.well_fg, PAL.well_bg, "          Ctrl+S save   Ctrl+W SaveAs   Ctrl+E Export WAV");
    ui_draw_text(r, 5, 28, PAL.well_fg, PAL.well_bg, "          Ctrl+Shift+N song name   Ctrl+P approx len   Ctrl+Q quit");
    ui_draw_text(r, 5, 30, PAL.well_fg, PAL.well_bg, "Edit    : Ctrl+Z undo   Ctrl+Y / Ctrl+Shift+Z redo");
    ui_draw_text(r, 5, 32, PAL.well_fg, PAL.well_bg, "F1      : Enter open pat   Ins/Del order   S/s spd  T/t tmp  G/g gvol");
    ui_draw_text(r, 5, 34, PAL.well_fg, PAL.well_bg, "F2      : QWERTY note (+aud)  . cut  A-Z cmd  [/] pat  Tab ch  , mask");
    ui_draw_text(r, 5, 35, PAL.well_fg, PAL.well_bg, "          F11/F12 oct  +/- step  Ctrl+Ins/Del pat  Alt+D clone");
    ui_draw_text(r, 5, 36, PAL.well_fg, PAL.well_bg, "          Alt+N poly  Alt+T/R pin  Ctrl+B/1-9/0 beat  F1 MOD warn");
    ui_draw_text(r, 5, 37, PAL.well_fg, PAL.well_bg, "F2 blk  : Alt+B/E/U/C/O/P/Z/Q/A  Alt+M/F9 mute  S/F10 solo  0 all");
    ui_draw_text(r, 5, 39, PAL.well_fg, PAL.well_bg, "F3      : Tab subwin  Enter F4  Sh+Ent name  A AdLib  C4:+-*/  T/TM");
    ui_draw_text(r, 5, 40, PAL.well_fg, PAL.well_bg, "          Alt+O/W save  M max  A flip  X/S exch/swap  V text  D clr");
    ui_draw_text(r, 5, 42, PAL.well_fg, PAL.well_bg, "F4      : Up/Dn/Pg  Enter open/load .smp/.s3i/.wav  Alt+G cd  R ref");
    ui_draw_text(r, 5, 44, PAL.well_fg, PAL.well_bg, "Sh+F9   : Soundcard / Rate / Buffer / Palette / Font / Scale / S save");
    ui_draw_text(r, 3, 48, PAL.panel_dim, PAL.panel, "Esc or F1-F9 to return");
}

static void draw_file_dialog(SDL_Renderer *r, const ui_t *ui) {
    ui_draw_bevel_frame(r, 5, 14, 70, 31, PAL.menu_bg, PAL.bevel_hi, PAL.bevel_lo, false, 2);
    const char *title = (ui->file_dialog.mode == UI_BROWSE_SAVE_S3M)   ? "Save S3M As"
                      : (ui->file_dialog.mode == UI_BROWSE_EXPORT_WAV) ? "Export WAV"
                      : (ui->file_dialog.mode == UI_BROWSE_SAMPLES)    ? "Load Sample (.wav/.smp)"
                      : "Load S3M Module";
    ui_draw_text(r, 7, 15, PAL.bevel_hi, PAL.menu_bg, title);

    ui_draw_well(r, 7, 17, 66, 1, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
    char line[128];
    snprintf(line, sizeof(line), "Dir: %.60s", ui->file_dialog.dir);
    ui_draw_text_n(r, 7, 17, 66, PAL.well_hi, PAL.well_bg, line);

    ui_draw_well(r, 7, 19, 66, UI_DIALOG_VISIBLE_ROWS, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
    draw_browser_entries(r, &ui->file_dialog, 7, 19, UI_DIALOG_VISIBLE_ROWS, 55,
                         PAL.well_bg, PAL.well_fg, PAL.well_hi, PAL.field_fg, PAL.field_bg);

    if (ui->file_dialog.mode == UI_BROWSE_SAVE_S3M) {
        ui_draw_text(r, 7, 42, PAL.panel_fg, PAL.menu_bg, "Enter open/save  N filename  T path  Bksp up  Esc cancel");
    } else if (ui->file_dialog.mode == UI_BROWSE_EXPORT_WAV) {
        ui_draw_text(r, 7, 42, PAL.panel_fg, PAL.menu_bg, "Enter open/export  N filename  T path  Bksp up  Esc cancel");
    } else {
        ui_draw_text(r, 7, 42, PAL.panel_fg, PAL.menu_bg, "Enter open/load  T path prompt  Bksp up  Esc cancel");
    }
    if (ui->file_dialog.status[0]) {
        ui_draw_text_n(r, 7, 43, 66, PAL.bevel_hi, PAL.menu_bg, ui->file_dialog.status);
    }
}

static void draw_menu_overlay(SDL_Renderer *r, const ui_t *ui) {
    static const char *ITEMS[6] = {
        "N  New song",
        "L  Load module...",
        "S  Save module",
        "W  Save module as...",
        "E  Export WAV...",
        "Q  Quit",
    };
    ui_draw_bevel_frame(r, 20, 15, 36, 19, PAL.menu_bg, PAL.bevel_hi, PAL.bevel_lo, false, 2);
    ui_draw_text(r, 22, 16, PAL.bevel_hi, PAL.menu_bg, "Scream Tracker 3 Clone");
    for (int i = 0; i < 6; i++) {
        int by = 18 + i * 2;
        bool sel = (ui->menu_sel == i);
        /* Outer 1px bevel keeps 1-row button text completely unclipped */
        ui_draw_well(r, 22, by, 32, 1,
                     sel ? PAL.menu_sel : PAL.menu_bg,
                     sel ? PAL.bevel_hi : PAL.bevel_lo,
                     sel ? PAL.bevel_lo : PAL.bevel_hi);
        ui_draw_text_n(r, 24, by, 28,
                       sel ? PAL.bevel_hi : PAL.panel_fg,
                       sel ? PAL.menu_sel : PAL.menu_bg,
                       ITEMS[i]);
    }
    ui_draw_text(r, 22, 31, PAL.panel_dim, PAL.menu_bg, "Enter select  N/L/S/W/E/Q  Esc");
}

static void draw_footer_and_overlays(SDL_Renderer *r, const ui_t *ui) {
    if (ui->input_active && ui->input_kind >= 6) {
        ui_draw_bevel_frame(r, 10, 27, 60, 8, PAL.menu_bg, PAL.bevel_hi, PAL.bevel_lo, false, 2);
        ui_draw_text_n(r, 12, 28, 56, PAL.panel_fg, PAL.menu_bg, ui->input_prompt);
        ui_draw_well(r, 12, 30, 56, 1, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
        char p[300];
        snprintf(p, sizeof(p), "%s_", ui->input_buf);
        size_t plen = strlen(p);
        const char *vis = (plen > 56u) ? (p + plen - 56u) : p;
        ui_draw_text_n(r, 12, 30, 56, PAL.well_white, PAL.well_bg, vis);
        ui_draw_well(r, 23, 32, 13, 1, PAL.menu_bg, PAL.bevel_lo, PAL.bevel_hi);
        ui_draw_text_n(r, 24, 32, 11, PAL.panel_fg, PAL.menu_bg, "[ OK (CR) ]");
        ui_draw_well(r, 42, 32, 14, 1, PAL.menu_bg, PAL.bevel_lo, PAL.bevel_hi);
        ui_draw_text_n(r, 43, 32, 12, PAL.panel_fg, PAL.menu_bg, "Cancel (ESC)");
    } else if (ui->input_active) {
        char p[400];
        snprintf(p, sizeof(p), "%s: %s_", ui->input_prompt, ui->input_buf);
        ui_draw_well(r, 2, 47, 76, 1, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
        ui_draw_text_n(r, 2, 47, 76, PAL.well_white, PAL.well_bg, p);
    }

    if (ui->file_dialog.open) {
        draw_file_dialog(r, ui);
    } else if (ui->menu_open) {
        draw_menu_overlay(r, ui);
    }
}

void ui_draw_page(SDL_Renderer *r, const st3_engine_state_t *st, const st3_doc_t *doc, ui_t *ui, const char *loaded_path) {
    int pal_idx = ui->cfg.palette;
    if (pal_idx < 0 || pal_idx >= ST3_PALETTE_COUNT) pal_idx = ST3_PALETTE_ST3_CLASSIC;
    g_pal = &PALETTES[pal_idx];
    ui_grid_set_bold(ui->cfg.font_bold);

    SDL_SetRenderDrawColor(r, PAL.panel.r, PAL.panel.g, PAL.panel.b, 255);
    SDL_RenderClear(r);

    /* Outer 2px raised 3D beveled frame */
    ui_draw_bevel_frame(r, 0, 0, UI_COLS, UI_ROWS, PAL.panel, PAL.bevel_hi, PAL.bevel_lo, false, 2);

    draw_header(r, st, doc, ui, loaded_path);

    switch (ui->page) {
    case UI_PAGE_ORDERS:      draw_orders_page(r, st, doc, ui); break;
    case UI_PAGE_PATTERN:     draw_pattern_page(r, st, doc, ui); break;
    case UI_PAGE_INSTRUMENTS: draw_instruments_page(r, doc, ui); break;
    case UI_PAGE_LIBRARY:     draw_library_page(r, ui); break;
    case UI_PAGE_INFO:        draw_info_page(r, doc, loaded_path); break;
    case UI_PAGE_STATUS:      draw_status_page(r, st); break;
    case UI_PAGE_HELP:        draw_help_page(r); break;
    case UI_PAGE_SETUP:       draw_setup_page(r, st, ui); break;
    default:
        ui_draw_text(r, 4, 18, PAL.panel_fg, PAL.panel, "Page not yet implemented.");
        break;
    }

    draw_footer_and_overlays(r, ui);
}
