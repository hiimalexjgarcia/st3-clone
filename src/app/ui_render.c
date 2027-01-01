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

static ui_palette_t g_active_pal;
static const ui_palette_t *g_pal = &PALETTES[0];
#define PAL (*g_pal)

static uint8_t vga6_to_8(uint8_t v) {
    if (v > 63u) v = 63u;
    return (uint8_t)(((unsigned)v * 255u + 31u) / 63u);
}

static SDL_Color vga6_color(const uint8_t rgb[3]) {
    SDL_Color c = { vga6_to_8(rgb[0]), vga6_to_8(rgb[1]), vga6_to_8(rgb[2]), 255 };
    return c;
}

static void build_custom_classic_palette(const st3_config_t *cfg) {
    SDL_Color c0  = vga6_color(cfg->custom_rgb[0]);
    SDL_Color c1  = vga6_color(cfg->custom_rgb[1]);
    SDL_Color c2  = vga6_color(cfg->custom_rgb[2]);
    SDL_Color c3  = vga6_color(cfg->custom_rgb[3]);
    SDL_Color c4  = vga6_color(cfg->custom_rgb[4]);
    SDL_Color c5  = vga6_color(cfg->custom_rgb[5]);
    SDL_Color c7  = vga6_color(cfg->custom_rgb[7]);
    SDL_Color c8  = vga6_color(cfg->custom_rgb[8]);
    SDL_Color c9  = vga6_color(cfg->custom_rgb[9]);
    SDL_Color c10 = vga6_color(cfg->custom_rgb[10]);
    SDL_Color c11 = vga6_color(cfg->custom_rgb[11]);

    g_active_pal.panel      = c2;
    g_active_pal.bevel_hi   = c3;
    g_active_pal.bevel_lo   = c1;
    g_active_pal.panel_fg   = c0;
    g_active_pal.panel_dim  = c1;
    g_active_pal.well_bg    = c0;
    g_active_pal.well_fg    = c7;
    g_active_pal.well_hi    = c5;
    g_active_pal.well_white = (SDL_Color){255, 255, 255, 255};
    g_active_pal.beat4_bg   = c11;
    g_active_pal.beat16_bg  = c10;
    g_active_pal.ch_hdr_bg  = c1;
    g_active_pal.ch_hdr_fg  = c3;
    g_active_pal.cur_bg     = c1;
    g_active_pal.field_bg   = c3;
    g_active_pal.field_fg   = c0;
    g_active_pal.play_bg    = (SDL_Color){24, 62, 24, 255};
    g_active_pal.blk_bg     = c8;
    g_active_pal.blk_beat   = c9;
    g_active_pal.err_fg     = c4;
    g_active_pal.menu_bg    = c2;
    g_active_pal.menu_sel   = c1;
    g_pal = &g_active_pal;
}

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

static const char *screen_divider_title(int page, int help_prev_page) {
    if (page == UI_PAGE_HELP) {
        switch (help_prev_page) {
        case UI_PAGE_ORDERS:      return "Order List and Variables (F1)";
        case UI_PAGE_PATTERN:     return "Pattern Editor (F2)";
        case UI_PAGE_INSTRUMENTS: return "Instrument List (F3)";
        case UI_PAGE_LIBRARY:     return "Instrument Library (F4)";
        case UI_PAGE_INFO:        return "InfoPage (F5)";
        case UI_PAGE_STATUS:      return "Status Screen (F9)";
        case UI_PAGE_SETUP:       return "Configuration (Shift+F9)";
        default:                  return "Quickhelp (F10)";
        }
    }
    switch (page) {
    case UI_PAGE_ORDERS:      return "Order List and Variables (F1)";
    case UI_PAGE_PATTERN:     return "Pattern Editor (F2)";
    case UI_PAGE_INSTRUMENTS: return "Instrument List (F3)";
    case UI_PAGE_LIBRARY:     return "Instrument Library (F4)";
    case UI_PAGE_INFO:        return "InfoPage (F5)";
    case UI_PAGE_STATUS:      return "Status Screen (F9)";
    case UI_PAGE_SETUP:       return "Configuration (Shift+F9)";
    default:                  return "Scream Tracker 3 Clone";
    }
}

static void draw_header(SDL_Renderer *r, const st3_engine_state_t *st, const st3_engine_telemetry_t *tel,
                        const st3_doc_t *doc, const ui_t *ui, const char *loaded_path) {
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
    const char *chord_label = "none";
    if (ui->chord_idx >= 0 && ui->chord_idx < ST3_CHORD_COUNT) {
        chord_label = ui->cfg.chords[ui->chord_idx].name[0] ? ui->cfg.chords[ui->chord_idx].name : "custom";
    }
    ui_draw_text_n(r, 52, 4, 25,
                   ui->chord_idx >= 0 ? PAL.well_white : PAL.well_hi,
                   PAL.well_bg, chord_label);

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
        int loops = tel ? tel->loop_count : 0;
        int pct = tel ? tel->played_pct : 0;
        snprintf(line, sizeof(line), "%s%s; loop:%d %03d/%03d pat:%02d row:%02d %02d%%",
                 st->pattern_loop ? "Pat" : "Playing",
                 st->paused ? " (paused)" : "",
                 loops, st->order, ord_max, st->pattern, st->row, pct);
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
                         screen_divider_title(ui->page, ui->help_prev_page));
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

        unsigned char glyph = (k == 10) ? (unsigned char)ct[k] : cell_display_char(ct[k]);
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

static void draw_pattern_page(SDL_Renderer *r, const st3_engine_state_t *st, const st3_doc_t *doc, ui_t *ui) {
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

static void info_note_str(uint8_t note, char out[4]) {
    static const char *NAMES[12] = {"C-","C#","D-","D#","E-","F-","F#","G-","G#","A-","A#","B-"};
    if (note == 0xFEu) { memcpy(out, "^^.", 4); return; }
    if (note == 0xFFu) { memcpy(out, "...", 4); return; }
    int oct = (int)(note >> 4);
    int semi = (int)(note & 0x0Fu);
    if (semi >= 12 || oct > 9) { memcpy(out, "???", 4); return; }
    out[0] = NAMES[semi][0];
    out[1] = NAMES[semi][1];
    out[2] = (char)('0' + oct);
    out[3] = '\0';
}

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

static void draw_info_page(SDL_Renderer *r, const st3_engine_state_t *st,
                           const st3_engine_telemetry_t *tel, const st3_doc_t *doc, const ui_t *ui) {
    static const char *MODE_NAMES[UI_INFO_BOTTOM_COUNT] = {
        "None", "Track-5", "Track-8", "Track-18",
        "ChannelScope", "SOutputScope", "NoteSpectrum", "NoteDots8", "Values"
    };
    char line[128];
    int active_map[32];
    int active_cnt = info_resolve_channels(tel, doc, active_map);

    int eq_h = ui->info_eq_channels;
    if (eq_h < 4) eq_h = 4;
    if (eq_h > 16) eq_h = 16;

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

    int mode = ui->info_bottom_mode;
    if (mode < 0 || mode >= UI_INFO_BOTTOM_COUNT) mode = UI_INFO_BOTTOM_NONE;
    for (int i = 0; i < UI_INFO_BOTTOM_COUNT; i++) {
        bool sel = (i == mode);
        snprintf(line, sizeof(line), "%-14.14s", MODE_NAMES[i]);
        ui_draw_text_n(r, 58, 16 + i, 14,
                       sel ? PAL.bevel_hi : PAL.panel_fg,
                       sel ? PAL.menu_sel : PAL.panel,
                       line);
    }

    /* Bottom visualization region */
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
    case UI_INFO_BOTTOM_TRACK5: {
        int rows_vis = 46 - bot_y;
        if (rows_vis < 3) break;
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
                    ui_draw_char(r, x + k, y, cell_display_char(ct[k]), fg, rbg);
                }
                if (s < 4) ui_draw_char(r, x + 13, y, (unsigned char)UI_GLYPH_VLINE, PAL.panel_dim, rbg);
            }
        }
        break;
    }
    case UI_INFO_BOTTOM_TRACK8: {
        int rows_vis = 46 - bot_y;
        if (rows_vis < 3) break;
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
                info_note_str(c ? c->note : 0xFFu, ns);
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
                for (int k = 0; k < 8; k++) ui_draw_char(r, x + k, y, cell_display_char(line[k]), fg, rbg);
                if (s < 7) ui_draw_char(r, x + 8, y, (unsigned char)UI_GLYPH_VLINE, PAL.panel_dim, rbg);
            }
        }
        break;
    }
    case UI_INFO_BOTTOM_TRACK18: {
        int rows_vis = 46 - bot_y;
        if (rows_vis < 3) break;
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
                if (c && c->note != 0xFFu) info_note_str(c->note, ns);
                else if (c && c->vol <= 64u) snprintf(ns, sizeof(ns), "v%02u", (unsigned)(c->vol % 100u));
                else strcpy(ns, "...");
                SDL_Color fg = is_cur ? PAL.bevel_hi : PAL.well_fg;
                for (int k = 0; k < 3; k++) ui_draw_char(r, x + k, y, cell_display_char(ns[k]), fg, rbg);
                if (s < 17) ui_draw_char(r, x + 3, y, (unsigned char)UI_GLYPH_VLINE, PAL.panel_dim, rbg);
            }
        }
        break;
    }
    case UI_INFO_BOTTOM_CH_SCOPE: {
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
        break;
    }
    case UI_INFO_BOTTOM_OUT_SCOPE: {
        ui_draw_text_n(r, 6, bot_y, 18, PAL.ch_hdr_fg, PAL.ch_hdr_bg, " L Output Scope   ");
        ui_draw_well(r, 6, bot_y + 1, 18, 6, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
        draw_scope_wave_i16(r, 6, bot_y + 1, 18, 6, tel ? tel->out_l : NULL, ST3_SCOPE_SAMPLES);

        ui_draw_text_n(r, 26, bot_y, 18, PAL.ch_hdr_fg, PAL.ch_hdr_bg, " R Output Scope   ");
        ui_draw_well(r, 26, bot_y + 1, 18, 6, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
        draw_scope_wave_i16(r, 26, bot_y + 1, 18, 6, tel ? tel->out_r : NULL, ST3_SCOPE_SAMPLES);
        break;
    }
    case UI_INFO_BOTTOM_NOTE_SPECTRUM: {
        int sx = 5, sw = 70, sy = bot_y + 1, sh = 6;
        ui_draw_well(r, sx, sy, sw, sh, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
        if (tel) {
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
        break;
    }
    case UI_INFO_BOTTOM_NOTE_DOTS8: {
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
        break;
    }
    case UI_INFO_BOTTOM_VALUES: {
        static const char *ROW_LABELS[9] = {
            "speed", "pos", "vol/pl", "end", "loop", "period", "orgper", "spdchg", "oldpos"
        };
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
        break;
    }
    default:
        break;
    }

    ui_draw_text_n(r, 2, 48, 76, PAL.panel_dim, PAL.panel,
                   "4/8/6 Up/Dn EQ  PgUp/Dn mode  Ctrl+T track  Lt/Rt ch  +/- ord  Alt+S stereo");
}

static void draw_status_page(SDL_Renderer *r, const st3_engine_state_t *st, const st3_doc_t *doc) {
    char line[128];
    st3_doc_mem_stats_t ms;
    memset(&ms, 0, sizeof(ms));
    if (doc) st3_doc_memory_stats(doc, &ms);

    ui_draw_text(r, 4, 16, PAL.panel_fg, PAL.panel, "Memory taken by:          KB      Bytes   Details");
    snprintf(line, sizeof(line), "Patterns             %5zuK  %9zu   %d pattern(s)",
             (ms.pattern_bytes + 512u) / 1024u, ms.pattern_bytes, doc ? (int)doc->pat_num : 0);
    ui_draw_text_n(r, 4, 18, 72, PAL.panel_fg, PAL.panel, line);
    snprintf(line, sizeof(line), "Samples              %5zuK  %9zu   %d PCM, %d AdLib",
             (ms.sample_bytes + 512u) / 1024u, ms.sample_bytes, ms.used_samples, ms.used_adlib);
    ui_draw_text_n(r, 4, 19, 72, PAL.panel_fg, PAL.panel, line);
    snprintf(line, sizeof(line), "Instruments          %5zuK  %9zu   %d slot(s)",
             (ms.instrument_bytes + 512u) / 1024u, ms.instrument_bytes, doc ? (int)doc->ins_num : 0);
    ui_draw_text_n(r, 4, 20, 72, PAL.panel_fg, PAL.panel, line);
    snprintf(line, sizeof(line), "Song (Pat+Smp)       %5zuK  %9zu   %d active order(s)",
             (ms.song_bytes + 512u) / 1024u, ms.song_bytes, ms.active_orders);
    ui_draw_text_n(r, 4, 21, 72, PAL.panel_fg, PAL.panel, line);
    snprintf(line, sizeof(line), "S3M File             %5zuK  %9zu   header %zu B",
             (ms.total_file_bytes + 512u) / 1024u, ms.total_file_bytes, ms.header_bytes);
    ui_draw_text_n(r, 4, 22, 72, PAL.panel_fg, PAL.panel, line);

    ui_draw_text(r, 4, 24, PAL.panel_fg, PAL.panel, "Engine & Audio Status");
    ui_draw_well(r, 4, 26, 72, 20, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
    snprintf(line, sizeof(line), "Audio       : %s", st3_engine_last_error());
    ui_draw_text_n(r, 6, 27, 68, PAL.well_fg, PAL.well_bg, line);
    snprintf(line, sizeof(line), "Device      : %.54s", st3_audio_device_name());
    ui_draw_text_n(r, 6, 28, 68, PAL.well_fg, PAL.well_bg, line);
    snprintf(line, sizeof(line), "Mix rate    : %d Hz   Buffer: %d frames", st->mix_rate, st->mix_buffer_frames);
    ui_draw_text_n(r, 6, 29, 68, PAL.well_fg, PAL.well_bg, line);
    snprintf(line, sizeof(line), "Voices      : PCM %d   OPL %d", st->pcm_voices, st->opl_voices);
    ui_draw_text_n(r, 6, 30, 68, PAL.well_fg, PAL.well_bg, line);
    snprintf(line, sizeof(line), "Soundcard   : %s (pref: %s)",
             st3_config_soundcard_name(st->soundcard),
             st3_config_soundcard_name(st->soundcard_pref));
    ui_draw_text_n(r, 6, 31, 68, PAL.well_fg, PAL.well_bg, line);
    snprintf(line, sizeof(line), "Playback    : %s%s  Order:%03d Pat:%03d Row:%02d",
             st->playing ? (st->pattern_loop ? "PLAY/PAT" : "PLAY")
                         : (st->auditioning ? "AUD" : "STOP"),
             st->paused ? "/PAUSE" : "", st->order, st->pattern, st->row);
    ui_draw_text_n(r, 6, 32, 68, PAL.well_hi, PAL.well_bg, line);

    ui_draw_text_n(r, 6, 34, 68, PAL.well_white, PAL.well_bg, "Output Devices (1-8 select):");
    int ndev = st3_audio_num_devices();
    for (int i = 0; i < ndev && i < 8; i++) {
        const char *dn = st3_audio_device_name_at(i);
        snprintf(line, sizeof(line), " %d. %.64s", i + 1, dn ? dn : "?");
        ui_draw_text_n(r, 6, 35 + i, 68, PAL.well_fg, PAL.well_bg, line);
    }
    if (ndev <= 0) {
        ui_draw_text_n(r, 6, 35, 68, PAL.well_fg, PAL.well_bg, " (none reported / dummy driver)");
    }
    ui_draw_text_n(r, 6, 44, 68, PAL.well_fg, PAL.well_bg,
                   "Shift+F9 for colors, dirs, chords, and audio settings.");
    ui_draw_text(r, 3, 48, PAL.panel_dim, PAL.panel,
                 "1-8 select audio device   Shift+F9 configuration   Ctrl+P approx length");
}

static void draw_setup_row(SDL_Renderer *r, int x, int row_y, int w, bool selected, const char *text) {
    char pad[80];
    snprintf(pad, sizeof(pad), "%-*.*s", w, w, text);
    ui_draw_text_n(r, x, row_y, w, selected ? PAL.field_fg : PAL.well_fg,
                   selected ? PAL.field_bg : PAL.well_bg, pad);
}

static void draw_setup_page(SDL_Renderer *r, const st3_engine_state_t *st, const ui_t *ui) {
    char line[128];

    /* Left: 13-color VGA RGB (0..63) editor */
    ui_draw_text(r, 3, 16, ui->setup_zone == SETUP_ZONE_COLORS ? PAL.bevel_hi : PAL.panel_fg,
                 PAL.panel, "Screen colors");
    ui_draw_well(r, 8, 18, 8, 16, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
    for (int i = 0; i < 16; i++) {
        int y = 18 + i;
        if (i < ST3_CUSTOM_COLORS) {
            SDL_Color sw = vga6_color(ui->cfg.custom_rgb[i]);
            ui_fill_cells(r, 5, y, 2, 1, sw);
            if (ui->setup_zone == SETUP_ZONE_COLORS && i == ui->setup_color_row) {
                ui_draw_char(r, 3, y, (unsigned char)UI_GLYPH_ARROW_R, PAL.panel_fg, PAL.panel);
            }
            for (int c = 0; c < 3; c++) {
                char num[4];
                snprintf(num, sizeof(num), "%02u", (unsigned)ui->cfg.custom_rgb[i][c]);
                bool sel = (ui->setup_zone == SETUP_ZONE_COLORS &&
                            i == ui->setup_color_row && c == ui->setup_color_chan);
                ui_draw_text_n(r, 8 + c * 3, y, 2,
                               sel ? PAL.field_fg : PAL.well_fg,
                               sel ? PAL.field_bg : PAL.well_bg, num);
                if (c < 2) {
                    ui_draw_char(r, 10 + c * 3, y, (unsigned char)UI_GLYPH_VLINE, PAL.panel_dim, PAL.well_bg);
                }
            }
        } else {
            SDL_Color lk = (i == 13) ? (SDL_Color){0, 178, 0, 255}
                         : (i == 14) ? (SDL_Color){0, 0, 0, 255}
                         : (SDL_Color){154, 150, 146, 255};
            ui_fill_cells(r, 5, y, 2, 1, lk);
            ui_draw_text_n(r, 8, y, 2, PAL.panel_dim, PAL.well_bg, "xx");
            ui_draw_char(r, 10, y, (unsigned char)UI_GLYPH_VLINE, PAL.panel_dim, PAL.well_bg);
            ui_draw_text_n(r, 11, y, 2, PAL.panel_dim, PAL.well_bg, "xx");
            ui_draw_char(r, 13, y, (unsigned char)UI_GLYPH_VLINE, PAL.panel_dim, PAL.well_bg);
            ui_draw_text_n(r, 14, y, 2, PAL.panel_dim, PAL.well_bg, "xx");
        }
    }

    /* Right: Audio & Display Settings */
    ui_draw_text(r, 21, 16, ui->setup_zone == SETUP_ZONE_SETTINGS ? PAL.bevel_hi : PAL.panel_fg,
                 PAL.panel, "Audio & Display Settings");
    ui_draw_bevel_frame(r, 21, 17, 56, 17, PAL.panel, PAL.bevel_hi, PAL.bevel_lo, false, 1);
    ui_draw_well(r, 23, 18, 52, 6, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
    bool in_set = (ui->setup_zone == SETUP_ZONE_SETTINGS);

    snprintf(line, sizeof(line), " Soundcard : %-6s (active: %s)",
             st3_config_soundcard_name(ui->cfg.soundcard),
             st3_config_soundcard_name(st->soundcard));
    draw_setup_row(r, 23, 18, 52, in_set && ui->setup_row == 0, line);

    snprintf(line, sizeof(line), " Mix Rate  : %d Hz (active: %d Hz)",
             ui->cfg.mix_rate, st->mix_rate);
    draw_setup_row(r, 23, 19, 52, in_set && ui->setup_row == 1, line);

    snprintf(line, sizeof(line), " Buffer    : %d frames", ui->cfg.mix_buffer_frames);
    draw_setup_row(r, 23, 20, 52, in_set && ui->setup_row == 2, line);

    snprintf(line, sizeof(line), " Palette   : %s", st3_config_palette_name(ui->cfg.palette));
    draw_setup_row(r, 23, 21, 52, in_set && ui->setup_row == 3, line);

    snprintf(line, sizeof(line), " Font      : %s", ui->cfg.font_bold ? "8x8 Bold" : "8x8 Thin");
    draw_setup_row(r, 23, 22, 52, in_set && ui->setup_row == 4, line);

    snprintf(line, sizeof(line), " Win Scale : %dx (%dx%d)",
             ui->cfg.window_scale,
             UI_COLS * UI_CW * ui->cfg.window_scale,
             UI_ROWS * UI_CH * ui->cfg.window_scale);
    draw_setup_row(r, 23, 23, 52, in_set && ui->setup_row == 5, line);

    ui_draw_text_n(r, 23, 25, 52, PAL.panel_fg, PAL.panel, "Audio Device (0=default, 1-8 select)");
    ui_draw_well(r, 23, 26, 52, 7, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
    snprintf(line, sizeof(line), "Active: %.44s", st3_audio_device_name());
    ui_draw_text_n(r, 23, 26, 52, PAL.well_hi, PAL.well_bg, line);
    int ndev = st3_audio_num_devices();
    for (int i = 0; i < ndev && i < 6; i++) {
        const char *dn = st3_audio_device_name_at(i);
        snprintf(line, sizeof(line), " %d. %.48s", i + 1, dn ? dn : "?");
        ui_draw_text_n(r, 23, 27 + i, 52, PAL.well_fg, PAL.well_bg, line);
    }
    if (ndev <= 0) {
        ui_draw_text_n(r, 23, 28, 52, PAL.well_fg, PAL.well_bg, " (none reported / dummy driver)");
    }

    /* Middle: Default directories */
    bool in_dirs = (ui->setup_zone == SETUP_ZONE_DIRS);
    ui_draw_text(r, 3, 35, in_dirs && ui->setup_dir_row == 0 ? PAL.bevel_hi : PAL.panel_fg,
                 PAL.panel, "Instrument dir");
    ui_draw_text(r, 3, 36, in_dirs && ui->setup_dir_row == 1 ? PAL.bevel_hi : PAL.panel_fg,
                 PAL.panel, "Song directory");
    ui_draw_well(r, 19, 35, 58, 2, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
    draw_setup_row(r, 19, 35, 58, in_dirs && ui->setup_dir_row == 0,
                   ui->cfg.ins_dir[0] ? ui->cfg.ins_dir : "(module dir)");
    draw_setup_row(r, 19, 36, 58, in_dirs && ui->setup_dir_row == 1,
                   ui->cfg.song_dir[0] ? ui->cfg.song_dir : "(current dir)");

    /* Bottom: Editing Chords table + key legend */
    bool in_ch = (ui->setup_zone == SETUP_ZONE_CHORDS);
    ui_draw_text(r, 3, 39, in_ch ? PAL.bevel_hi : PAL.panel_fg, PAL.panel, "Editing Chords");
    ui_draw_well(r, 19, 39, 31, ST3_CHORD_COUNT, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
    for (int i = 0; i < ST3_CHORD_COUNT; i++) {
        int y = 39 + i;
        char nm[16];
        snprintf(nm, sizeof(nm), "%-10.10s", ui->cfg.chords[i].name[0] ? ui->cfg.chords[i].name : "-");
        bool sname = (in_ch && ui->setup_chord_row == i && ui->setup_chord_col == 0);
        ui_draw_text_n(r, 19, y, 10, sname ? PAL.field_fg : PAL.well_fg,
                       sname ? PAL.field_bg : PAL.well_bg, nm);
        ui_draw_char(r, 29, y, (unsigned char)UI_GLYPH_VLINE, PAL.panel_dim, PAL.well_bg);
        for (int j = 0; j < ST3_CHORD_NOTES; j++) {
            char nb[8];
            snprintf(nb, sizeof(nb), " %-3s ", st3_chord_note_name(ui->cfg.chords[i].notes[j]));
            bool snt = (in_ch && ui->setup_chord_row == i && ui->setup_chord_col == j + 1);
            ui_draw_text_n(r, 30 + j * 5, y, 5, snt ? PAL.field_fg : PAL.well_fg,
                           snt ? PAL.field_bg : PAL.well_bg, nb);
        }
    }

    ui_draw_text(r, 52, 39, PAL.panel_fg, PAL.panel, "Tab   : switch zone");
    ui_draw_text(r, 52, 40, PAL.panel_fg, PAL.panel, "D     : default colors");
    ui_draw_text(r, 52, 41, PAL.panel_fg, PAL.panel, "+/-   : bright / note");
    ui_draw_text(r, 52, 42, PAL.panel_fg, PAL.panel, "[/]   : adj RGB channel");
    ui_draw_text(r, 52, 43, PAL.panel_fg, PAL.panel, "Enter : edit field");
    ui_draw_text(r, 52, 44, PAL.panel_fg, PAL.panel, "S / R : save / reset all");
    ui_draw_text(r, 52, 45, PAL.panel_fg, PAL.panel, "0/1-8 : audio device");

    if (ui->setup_status[0]) {
        ui_draw_text_n(r, 3, 47, 74, PAL.bevel_hi, PAL.panel, ui->setup_status);
    } else {
        snprintf(line, sizeof(line), "Config: %.66s", ui->cfg_path[0] ? ui->cfg_path : "(default)");
        ui_draw_text_n(r, 3, 47, 74, PAL.panel_dim, PAL.panel, line);
    }
    ui_draw_text(r, 3, 48, PAL.panel_dim, PAL.panel,
                 "Tab zone  Arrows move  +/- bright/note  D colors  S save  R defaults");
}

static void draw_help_page(SDL_Renderer *r, const ui_t *ui) {
    char footer[96];
    switch (ui->help_page) {
    case UI_HELP_F1:
        ui_draw_text(r, 2, 15, PAL.panel_fg, PAL.panel, "Quickhelp; ORDER LIST / VARIABLES");
        ui_draw_text(r, 2, 16, PAL.panel_fg, PAL.panel, "(see Infopage help (F5+F10) for global keys)");
        ui_draw_text(r, 2, 18, PAL.panel_fg, PAL.panel, "TAB        Toggle subwindow (Orders/Channels/Globals/Song)");
        ui_draw_text(r, 2, 19, PAL.panel_fg, PAL.panel, "G / ENTER  Go to pattern under cursor");
        ui_draw_text(r, 2, 20, PAL.panel_fg, PAL.panel, "0..9       Enter decimal order / hex global value");
        ui_draw_text(r, 2, 21, PAL.panel_fg, PAL.panel, "+/-        Adjust value (Orders: ++/-- skip/end)");
        ui_draw_text(r, 2, 22, PAL.panel_fg, PAL.panel, "INS/DEL    Insert / delete order entry");
        ui_draw_text(r, 2, 23, PAL.panel_fg, PAL.panel, "S/s, T/t   Adjust initial speed / tempo");
        ui_draw_text(r, 2, 24, PAL.panel_fg, PAL.panel, "SPACE      Toggle channel / flag option");
        ui_draw_text(r, 2, 25, PAL.panel_fg, PAL.panel, "ALT-S      Toggle stereo (in Global Vars or Menu)");
        ui_draw_text(r, 2, 26, PAL.panel_fg, PAL.panel, "ALT-A      Toggle Amiga limits (in Global Vars)");
        ui_draw_text(r, 2, 27, PAL.panel_fg, PAL.panel, "ALT-M      Toggle MOD edit mode (in Global Vars)");
        ui_draw_text(r, 2, 29, PAL.panel_fg, PAL.panel, "NOTE: Default channel panning (0..F beside channel name)");
        ui_draw_text(r, 2, 30, PAL.panel_fg, PAL.panel, "      saves to S3M defaultpan252 extension.");
        break;
    case UI_HELP_F2_EFFECTS:
        ui_draw_text(r, 2, 15, PAL.panel_fg, PAL.panel, "Quickhelp; PATTERN 1/3: EFFECTS (F10 next page)");
        ui_draw_text(r, 2, 17, PAL.panel_fg, PAL.panel, "Axx Set speed to xx (default 06)");
        ui_draw_text(r, 2, 18, PAL.panel_fg, PAL.panel, "Bxx Jump to order xx");
        ui_draw_text(r, 2, 19, PAL.panel_fg, PAL.panel, "Cxx Break pattern to row xx");
        ui_draw_text(r, 2, 20, PAL.panel_fg, PAL.panel, "D0y Volume slide down by y");
        ui_draw_text(r, 2, 21, PAL.panel_fg, PAL.panel, "Dx0 Volume slide up by x");
        ui_draw_text(r, 2, 22, PAL.panel_fg, PAL.panel, "DFy Fine vol slide down by y(!=0,F)");
        ui_draw_text(r, 2, 23, PAL.panel_fg, PAL.panel, "DxF Fine vol slide up by x(!=0,F)");
        ui_draw_text(r, 2, 24, PAL.panel_fg, PAL.panel, "Exx Slide down by xx (00..DF)");
        ui_draw_text(r, 2, 25, PAL.panel_fg, PAL.panel, "EFx Fine slide down by x");
        ui_draw_text(r, 2, 26, PAL.panel_fg, PAL.panel, "EEx Extra fine slide down by x");
        ui_draw_text(r, 2, 27, PAL.panel_fg, PAL.panel, "Fxx Slide up by xx (00..DF)");
        ui_draw_text(r, 2, 28, PAL.panel_fg, PAL.panel, "FFx Fine slide up by x");
        ui_draw_text(r, 2, 29, PAL.panel_fg, PAL.panel, "FEx Extra fine slide up by x");
        ui_draw_text(r, 2, 30, PAL.panel_fg, PAL.panel, "Gxx Tone portamento, speed xx");
        ui_draw_text(r, 2, 31, PAL.panel_fg, PAL.panel, "Hxy Vibrato, speed x and depth y");
        ui_draw_text(r, 2, 32, PAL.panel_fg, PAL.panel, "Ixy Tremor ontime x, offtime y");
        ui_draw_text(r, 2, 33, PAL.panel_fg, PAL.panel, "Jxy Arpeggio; halfnotes x, y, 0");
        ui_draw_text(r, 2, 34, PAL.panel_fg, PAL.panel, "Kxy Dual: H00 & Dxy");
        ui_draw_text(r, 2, 35, PAL.panel_fg, PAL.panel, "Lxy Dual: G00 & Dxy");
        ui_draw_text(r, 2, 36, PAL.panel_fg, PAL.panel, "Oxx Set SampleOffset=xx00h");
        ui_draw_text(r, 2, 37, PAL.panel_fg, PAL.panel, "Qxy Retrig note (see right)");
        ui_draw_text(r, 2, 38, PAL.panel_fg, PAL.panel, "Rxy Tremolo speed x, depth y");
        ui_draw_text(r, 2, 39, PAL.panel_fg, PAL.panel, "Sxy Special commands (top-right)");
        ui_draw_text(r, 2, 40, PAL.panel_fg, PAL.panel, "Txx Tempo=xx (20..FF, def:7Dh)");
        ui_draw_text(r, 2, 41, PAL.panel_fg, PAL.panel, "Uxx Fine vibrato (see Hxx)");
        ui_draw_text(r, 2, 42, PAL.panel_fg, PAL.panel, "Vxx Set global volume (0..40h)");
        ui_draw_text(r, 2, 43, PAL.panel_dim, PAL.panel, "Xxx unused amiga command 8xx");

        ui_draw_text(r, 40, 17, PAL.panel_dim, PAL.panel, "S0x Set filter (1/0/F)");
        ui_draw_text(r, 40, 18, PAL.panel_fg, PAL.panel, "S1x Glissando control x=0/1");
        ui_draw_text(r, 40, 19, PAL.panel_fg, PAL.panel, "S2x Set finetune");
        ui_draw_text(r, 40, 20, PAL.panel_fg, PAL.panel, "S3x Set vibrato waveform x");
        ui_draw_text(r, 40, 21, PAL.panel_fg, PAL.panel, "S4x Set tremolo waveform x");
        ui_draw_text(r, 40, 22, PAL.panel_fg, PAL.panel, "S8x Set pan position (0..F)");
        ui_draw_text(r, 40, 23, PAL.panel_dim, PAL.panel, "SAx old stereo control");
        ui_draw_text(r, 40, 24, PAL.panel_fg, PAL.panel, "SBx Loop (x=cnt)/Start (x=0)");
        ui_draw_text(r, 40, 25, PAL.panel_fg, PAL.panel, "SCx NoteCut in x frames");
        ui_draw_text(r, 40, 26, PAL.panel_fg, PAL.panel, "SDx NoteDelay for x frames");
        ui_draw_text(r, 40, 27, PAL.panel_fg, PAL.panel, "SEx PatternDelay for x rows");
        ui_draw_text(r, 40, 28, PAL.panel_dim, PAL.panel, "SFx FunkRepeat, x=speed");

        ui_draw_text(r, 40, 30, PAL.panel_fg, PAL.panel, "Vibrato waveforms (S3x & S4x)");
        ui_draw_text(r, 41, 31, PAL.panel_fg, PAL.panel, "0:sinewave    1:ramp down");
        ui_draw_text(r, 41, 32, PAL.panel_fg, PAL.panel, "2:squarewave  3:random");
        ui_draw_text(r, 41, 33, PAL.panel_fg, PAL.panel, "+4:don't reset waveform");

        ui_draw_text(r, 40, 35, PAL.panel_fg, PAL.panel, "Retrig note infobyte (Qxy)");
        ui_draw_text(r, 41, 36, PAL.panel_fg, PAL.panel, "y=frames between retrigs");
        ui_draw_text(r, 41, 37, PAL.panel_fg, PAL.panel, "x=volume change per retrig:");
        ui_draw_text(r, 41, 38, PAL.panel_fg, PAL.panel, "0:0   4:-8   8:?    C:8");
        ui_draw_text(r, 41, 39, PAL.panel_fg, PAL.panel, "1:-1  5:-16  9:1    D:16");
        ui_draw_text(r, 41, 40, PAL.panel_fg, PAL.panel, "2:-2  6:*2/3 A:2    E:*3/2");
        ui_draw_text(r, 41, 41, PAL.panel_fg, PAL.panel, "3:-4  7:*1/2 B:4    F:*2");
        ui_draw_text(r, 40, 43, PAL.panel_dim, PAL.panel, "(dimmed entries are disabled)");
        break;
    case UI_HELP_F2_KEYS1:
        ui_draw_text(r, 2, 15, PAL.panel_fg, PAL.panel, "Quickhelp; PATTERN 2/3: KEYS 1 (F10 next page)");
        ui_draw_text(r, 2, 16, PAL.panel_fg, PAL.panel, "(see Infopage help (F5+F10) for global keys)");
        ui_draw_text(r, 2, 18, PAL.panel_fg, PAL.panel, ",          Toggle edit mask for current column");
        ui_draw_text(r, 2, 19, PAL.panel_fg, PAL.panel, "< >        Change current instrument");
        ui_draw_text(r, 2, 20, PAL.panel_fg, PAL.panel, "/ *        Change baseoctave (also F11/F12)");
        ui_draw_text(r, 2, 21, PAL.panel_fg, PAL.panel, "+ -        Change pattern (Shift: +/-4; also [/])");
        ui_draw_text(r, 2, 22, PAL.panel_fg, PAL.panel, "{ }        Change global speed");
        ui_draw_text(r, 2, 23, PAL.panel_fg, PAL.panel, ".          Clear field respecting edit mask");
        ui_draw_text(r, 2, 24, PAL.panel_fg, PAL.panel, "1          Note cut / AdLib note-off (^^.)");
        ui_draw_text(r, 2, 25, PAL.panel_fg, PAL.panel, "4 / 8      Audition note / row under cursor");
        ui_draw_text(r, 2, 26, PAL.panel_fg, PAL.panel, "ALT-0..8   Set cursor skip (affects Up/Dn)");
        ui_draw_text(r, 2, 27, PAL.panel_fg, PAL.panel, "CTRL-1..9  Beat bar spacing (0 off, Ctrl+B prompt)");
        ui_draw_text(r, 2, 28, PAL.panel_fg, PAL.panel, "ALT-N      Toggle polymode for channel (M)");
        ui_draw_text(r, 2, 29, PAL.panel_fg, PAL.panel, "CT-HM/END  Move 1 row up/down ignoring skip");
        ui_draw_text(r, 2, 30, PAL.panel_fg, PAL.panel, "HOME/END   3-stage: field -> row -> first/last ch");
        ui_draw_text(r, 2, 31, PAL.panel_fg, PAL.panel, "BKSP       Step back by skip (and polychannel)");
        ui_draw_text(r, 2, 32, PAL.panel_fg, PAL.panel, "INS/DEL    Insert/delete row (Sh: all ch, Ct: pat)");
        ui_draw_text(r, 2, 33, PAL.panel_fg, PAL.panel, "ENTER      Pick up defaults from current cell");
        ui_draw_text(r, 2, 34, PAL.panel_fg, PAL.panel, "CT-ENT/BKS Store / restore pattern undo snapshot");
        ui_draw_text(r, 2, 35, PAL.panel_fg, PAL.panel, "ALT-T/R    Pin stationary channel (max 4) / reset");
        ui_draw_text(r, 2, 36, PAL.panel_fg, PAL.panel, "SH-Q..L    Enter default note with ins 1..19");
        ui_draw_text(r, 2, 37, PAL.panel_fg, PAL.panel, "SH-Z..M / : Select chord mode / disable chord mode");
        ui_draw_text(r, 2, 39, PAL.panel_fg, PAL.panel, "CTRL-D     Clone pattern (QoL)");
        ui_draw_text(r, 2, 40, PAL.panel_fg, PAL.panel, "CTRL-Z/Y   Multi-step Undo / Redo (QoL)");
        break;
    case UI_HELP_F2_KEYS2:
        ui_draw_text(r, 2, 15, PAL.panel_fg, PAL.panel, "Quickhelp; PATTERN 3/3: KEYS 2 (BLOCK COMMANDS)");
        ui_draw_text(r, 2, 16, PAL.panel_fg, PAL.panel, "(see Infopage help (F5+F10) for global keys)");
        ui_draw_text(r, 2, 18, PAL.panel_fg, PAL.panel, "ALT-D      Quick 16/32/64 (beat*4) area select");
        ui_draw_text(r, 2, 19, PAL.panel_fg, PAL.panel, "ALT-B/E    Mark begin / end of area");
        ui_draw_text(r, 2, 20, PAL.panel_fg, PAL.panel, "ALT-L      Mark channel (2x: whole pattern)");
        ui_draw_text(r, 2, 21, PAL.panel_fg, PAL.panel, "ALT-U      Unmark area (2x: empty clipboard)");
        ui_draw_text(r, 2, 23, PAL.panel_fg, PAL.panel, "ALT-C      Copy area to clipboard");
        ui_draw_text(r, 2, 24, PAL.panel_fg, PAL.panel, "ALT-P      Paste non-empty fields (full pat: 0,0)");
        ui_draw_text(r, 2, 25, PAL.panel_fg, PAL.panel, "ALT-O      Overwrite verbatim (ch/pat aligned)");
        ui_draw_text(r, 2, 26, PAL.panel_fg, PAL.panel, "ALT-M      Mix clipboard (empty fields, echoes)");
        ui_draw_text(r, 2, 27, PAL.panel_fg, PAL.panel, "ALT-H      Overwrite notes/ins, keep vol/cmd");
        ui_draw_text(r, 2, 28, PAL.panel_fg, PAL.panel, "ALT-Y      Swap area with area at cursor");
        ui_draw_text(r, 2, 29, PAL.panel_fg, PAL.panel, "2*ALT-Z    Erase (Zap) area");
        ui_draw_text(r, 2, 30, PAL.panel_fg, PAL.panel, "2*ALT-X    Erase command/infobyte from area");
        ui_draw_text(r, 2, 32, PAL.panel_fg, PAL.panel, "ALT-Q/A    Transpose area notes +1 / -1 semitone");
        ui_draw_text(r, 2, 33, PAL.panel_fg, PAL.panel, "ALT-V/W    Set area vol to default (W: notes only)");
        ui_draw_text(r, 2, 34, PAL.panel_fg, PAL.panel, "ALT-S      Set area instrument to default");
        ui_draw_text(r, 2, 35, PAL.panel_fg, PAL.panel, "ALT-I/J    Multiply area vols by 3/2 / 2/3");
        ui_draw_text(r, 2, 36, PAL.panel_fg, PAL.panel, "ALT-F/G    Double / halve area length");
        ui_draw_text(r, 2, 37, PAL.panel_fg, PAL.panel, "ALT-K      Slide volume linearly across area");
        ui_draw_text(r, 2, 39, PAL.panel_fg, PAL.panel, "Global Channel Mute / Solo:");
        ui_draw_text(r, 2, 40, PAL.panel_fg, PAL.panel, "ALT-F1..F8   Toggle channel 1..8 mute");
        ui_draw_text(r, 2, 41, PAL.panel_fg, PAL.panel, "ALT-F9/F10   Mute / Solo current channel");
        ui_draw_text(r, 2, 42, PAL.panel_fg, PAL.panel, "CTRL-SH-M    Unmute all channels");
        break;
    case UI_HELP_F3_F4:
        ui_draw_text(r, 2, 15, PAL.panel_fg, PAL.panel, "Quickhelp; INSTRUMENTS & LIBRARY (F3/F4)");
        ui_draw_text(r, 2, 16, PAL.panel_fg, PAL.panel, "(see Infopage help (F5+F10) for global keys)");
        ui_draw_text(r, 2, 18, PAL.panel_fg, PAL.panel, "TAB        Toggle right subwindow (PCM / OPL2 FM)");
        ui_draw_text(r, 2, 19, PAL.panel_fg, PAL.panel, "ENTER      Open F4 library (or edit number field)");
        ui_draw_text(r, 2, 20, PAL.panel_fg, PAL.panel, "SH-ENTER   Rename instrument slot");
        ui_draw_text(r, 2, 21, PAL.panel_fg, PAL.panel, "INS        Add empty instrument slot");
        ui_draw_text(r, 2, 22, PAL.panel_fg, PAL.panel, "DEL/ALT-D  Clear instrument (Ctrl+Del deletes slot)");
        ui_draw_text(r, 2, 23, PAL.panel_fg, PAL.panel, "A / CTRL-A Initialize AdLib melody instrument");
        ui_draw_text(r, 2, 24, PAL.panel_fg, PAL.panel, "ALT-O      Save current instrument (with header)");
        ui_draw_text(r, 2, 25, PAL.panel_fg, PAL.panel, "ALT-W      Save raw PCM sample (without header)");
        ui_draw_text(r, 2, 26, PAL.panel_fg, PAL.panel, "ALT-M      Maximize volume (PCM samples only)");
        ui_draw_text(r, 2, 27, PAL.panel_fg, PAL.panel, "ALT-A      Sample Flip: Amiga <-> PC signed/unsigned");
        ui_draw_text(r, 2, 28, PAL.panel_fg, PAL.panel, "ALT-L      Cut sample to loop end");
        ui_draw_text(r, 2, 29, PAL.panel_fg, PAL.panel, "ALT-X      Exchange two instruments (list only)");
        ui_draw_text(r, 2, 30, PAL.panel_fg, PAL.panel, "ALT-S      Swap two instruments (remaps patterns)");
        ui_draw_text(r, 2, 31, PAL.panel_fg, PAL.panel, "ALT-V      View PCM sample text/ASCII dump");
        ui_draw_text(r, 2, 32, PAL.panel_fg, PAL.panel, "+/-        C4Spd mul/div 2 (Sh +/-50); Vol adjust");
        ui_draw_text(r, 2, 33, PAL.panel_fg, PAL.panel, "*  /       C4Spd reset 8363 / tune from note");
        ui_draw_text(r, 2, 34, PAL.panel_fg, PAL.panel, "T / SH-T   Audition C-4 / looped (. stops)");
        ui_draw_text(r, 2, 35, PAL.panel_fg, PAL.panel, "TM / T col Play QWERTY piano (rotating / ch 0)");
        ui_draw_text(r, 2, 37, PAL.panel_fg, PAL.panel, "F4 Library: Enter load .smp/.s3i/.wav  Alt+G cd");
        ui_draw_text(r, 2, 38, PAL.panel_fg, PAL.panel, "            Bksp parent  Lt/Rt target slot  R ref");
        break;
    default: /* UI_HELP_GLOBAL */
        ui_draw_text(r, 2, 15, PAL.panel_fg, PAL.panel, "Quickhelp; GLOBAL KEYS");
        ui_draw_text(r, 2, 17, PAL.panel_fg, PAL.panel, "ESC        Main Menu (File / Play / Misc / Views)");
        ui_draw_text(r, 2, 18, PAL.panel_fg, PAL.panel, "F1..F4     Orders / Patterns / Instruments / Library");
        ui_draw_text(r, 2, 19, PAL.panel_fg, PAL.panel, "F5 / SF5   Info screen & play / Play song");
        ui_draw_text(r, 2, 20, PAL.panel_fg, PAL.panel, "F6 / SF6   Play pattern loop / Play from order");
        ui_draw_text(r, 2, 21, PAL.panel_fg, PAL.panel, "F7 / SF7   Play from mark or cursor / Set mark");
        ui_draw_text(r, 2, 22, PAL.panel_fg, PAL.panel, "F8 / SF8   Stop playback / Reload sounds");
        ui_draw_text(r, 2, 23, PAL.panel_fg, PAL.panel, "F9 / SF9   Status (memory) / Configuration");
        ui_draw_text(r, 2, 24, PAL.panel_fg, PAL.panel, "F10        Context-sensitive Quickhelp");
        ui_draw_text(r, 2, 25, PAL.panel_fg, PAL.panel, "SPACE      Pause / resume (or stop audition)");
        ui_draw_text(r, 2, 26, PAL.panel_fg, PAL.panel, "CTRL-R/N   Load module / New song");
        ui_draw_text(r, 2, 27, PAL.panel_fg, PAL.panel, "CTRL-S/W   Save current / Save As");
        ui_draw_text(r, 2, 28, PAL.panel_fg, PAL.panel, "CTRL-E/P   Export WAV / Approx length (stops play)");
        ui_draw_text(r, 2, 29, PAL.panel_fg, PAL.panel, "CTRL-SH-N  Rename song");
        ui_draw_text(r, 2, 30, PAL.panel_fg, PAL.panel, "ALT-F1..8  Toggle ch 1..8 mute (Alt-F9/F10 cur)");
        ui_draw_text(r, 2, 31, PAL.panel_fg, PAL.panel, "CT-SH-M    Unmute all   CTRL-Z/Y Undo/Redo");
        ui_draw_text(r, 2, 32, PAL.panel_fg, PAL.panel, "CTRL-Q     Quit (confirms if dirty)");
        ui_draw_text(r, 2, 34, PAL.panel_fg, PAL.panel, "Quickhelp; INFO SCREEN (F5)");
        ui_draw_text(r, 2, 35, PAL.panel_fg, PAL.panel, "4/8/6 Up/Dn  Top VU channels   PgUp/Dn Bottom mode");
        ui_draw_text(r, 2, 36, PAL.panel_fg, PAL.panel, "CTRL-T Track 5/8/18  Lt/Rt Ch  +/- Ord  ALT-S St.");
        ui_draw_text(r, 2, 38, PAL.panel_fg, PAL.panel, "Quickhelp; CONFIG SCREEN (SF9)");
        ui_draw_text(r, 2, 39, PAL.panel_fg, PAL.panel, "TAB        Cycle Settings / Colors / Dirs / Chords");
        ui_draw_text(r, 2, 40, PAL.panel_fg, PAL.panel, "D          Restore default 13-color palette");
        ui_draw_text(r, 2, 41, PAL.panel_fg, PAL.panel, "+/-        Change color brightness or chord note");
        ui_draw_text(r, 2, 42, PAL.panel_fg, PAL.panel, "S / R      Save config INI / Restore all defaults");
        break;
    }

    snprintf(footer, sizeof(footer),
             "F10 next/close   PgUp/PgDn/Lt/Rt browse pages (%d/%d)   Esc return",
             ui->help_page + 1, UI_HELP_COUNT);
    ui_draw_text_n(r, 3, 48, 74, PAL.panel_dim, PAL.panel, footer);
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

static void draw_menu_button(SDL_Renderer *r, int x, int y, int w, bool sel,
                             const char *label, const char *hotkey) {
    SDL_Color bg = sel ? PAL.menu_sel : PAL.menu_bg;
    SDL_Color fg = sel ? PAL.bevel_hi : PAL.panel_fg;
    SDL_Color hk_fg = sel ? PAL.bevel_hi : PAL.bevel_hi;
    ui_draw_well(r, x, y, w, 2, bg,
                 sel ? PAL.bevel_hi : PAL.bevel_lo,
                 sel ? PAL.bevel_lo : PAL.bevel_hi);
    if (hotkey && hotkey[0]) {
        int hlen = (int)strlen(hotkey);
        if (hlen < w) {
            ui_draw_text_n(r, x + w - hlen, y, hlen, hk_fg, bg, hotkey);
        }
    }
    ui_draw_text_n(r, x + 1, y + 1, w - 1, fg, bg, label);
}

static void draw_menu_overlay(SDL_Renderer *r, const ui_t *ui) {
    static const struct { const char *label; const char *hk; } MAIN_ITEMS[10] = {
        {"File...",                 ""},
        {"Play...",                 ""},
        {"Miscellaneous...",        ""},
        {"Status",                  "F9"},
        {"Settings",                "SF9"},
        {"View Order/Variables",    "F1"},
        {"View Patterns",           "F2"},
        {"View Instruments",        "F3"},
        {"View Instrument library", "F4"},
        {"Help",                    "F10"},
    };
    static const struct { const char *label; const char *hk; } FILE_ITEMS[6] = {
        {"Load...",       "C-R"},
        {"New...",        "C-N"},
        {"Save As...",    "C-W"},
        {"Save Current",  "C-S"},
        {"Export WAV...", "C-E"},
        {"Quit",          "C-Q"},
    };
    static const struct { const char *label; const char *hk; } PLAY_ITEMS[7] = {
        {"Show Infopage",         "F5"},
        {"Play Song",             "SF5"},
        {"Stop Song",             "F8"},
        {"Play Pattern",          "F6"},
        {"Play from Curr. Order", "SF6"},
        {"Play from Mark/Cursor", "F7"},
        {"Set/Clear Mark",        "SF7"},
    };
    static const struct { const char *label; const char *hk; } MISC_ITEMS[4] = {
        {"Reload Sounds",      "SF8"},
        {"Approximate Length", "C-P"},
        {"Song Name...",       "CS-N"},
        {"Toggle Stereo",      "A-S"},
    };

    ui_draw_bevel_frame(r, 14, 13, 30, 34, PAL.menu_bg, PAL.bevel_hi, PAL.bevel_lo, false, 2);
    ui_draw_text(r, 17, 14, PAL.bevel_hi, PAL.menu_bg, "Scream Tracker 3 Clone");
    for (int i = 0; i < 10; i++) {
        draw_menu_button(r, 16, 16 + i * 3, 26,
                         ui->menu_sub == UI_MENU_SUB_NONE && ui->menu_sel == i,
                         MAIN_ITEMS[i].label, MAIN_ITEMS[i].hk);
    }

    if (ui->menu_sub == UI_MENU_SUB_FILE) {
        ui_draw_bevel_frame(r, 18, 16, 30, 21, PAL.menu_bg, PAL.bevel_hi, PAL.bevel_lo, false, 2);
        ui_draw_text(r, 20, 17, PAL.bevel_hi, PAL.menu_bg, "File");
        for (int i = 0; i < 6; i++) {
            draw_menu_button(r, 20, 19 + i * 3, 26, ui->menu_sub_sel == i,
                             FILE_ITEMS[i].label, FILE_ITEMS[i].hk);
        }
    } else if (ui->menu_sub == UI_MENU_SUB_PLAY) {
        ui_draw_bevel_frame(r, 18, 19, 32, 24, PAL.menu_bg, PAL.bevel_hi, PAL.bevel_lo, false, 2);
        ui_draw_text(r, 20, 20, PAL.bevel_hi, PAL.menu_bg, "Play");
        for (int i = 0; i < 7; i++) {
            draw_menu_button(r, 20, 22 + i * 3, 28, ui->menu_sub_sel == i,
                             PLAY_ITEMS[i].label, PLAY_ITEMS[i].hk);
        }
    } else if (ui->menu_sub == UI_MENU_SUB_MISC) {
        ui_draw_bevel_frame(r, 18, 22, 32, 15, PAL.menu_bg, PAL.bevel_hi, PAL.bevel_lo, false, 2);
        ui_draw_text(r, 20, 23, PAL.bevel_hi, PAL.menu_bg, "Miscellaneous");
        for (int i = 0; i < 4; i++) {
            draw_menu_button(r, 20, 25 + i * 3, 28, ui->menu_sub_sel == i,
                             MISC_ITEMS[i].label, MISC_ITEMS[i].hk);
        }
    }
}

static void draw_length_modal(SDL_Renderer *r, const ui_t *ui) {
    char line[64];
    ui_draw_bevel_frame(r, 21, 23, 38, 9, PAL.menu_bg, PAL.bevel_hi, PAL.bevel_lo, false, 2);
    ui_draw_text(r, 23, 24, PAL.panel_fg, PAL.menu_bg, "Approximate song length:");
    snprintf(line, sizeof(line), "%d:%02d minutes.%s",
             ui->length_info.minutes, ui->length_info.seconds,
             ui->length_info.looped ? " (loop)" : "");
    ui_draw_text_n(r, 23, 25, 34, PAL.panel_fg, PAL.menu_bg, line);
    snprintf(line, sizeof(line), "(%d order%s, %d rows)",
             ui->length_info.orders_played,
             ui->length_info.orders_played == 1 ? "" : "s",
             ui->length_info.rows_played);
    ui_draw_text_n(r, 23, 26, 34, PAL.panel_dim, PAL.menu_bg, line);
    ui_draw_well(r, 35, 28, 10, 2, PAL.menu_sel, PAL.bevel_hi, PAL.bevel_lo);
    ui_draw_text(r, 43, 28, PAL.bevel_hi, PAL.menu_sel, "CR");
    ui_draw_text(r, 39, 29, PAL.bevel_hi, PAL.menu_sel, "OK");
}

static void draw_confirm_modal(SDL_Renderer *r, const ui_t *ui) {
    ui_draw_bevel_frame(r, 17, 23, 46, 9, PAL.menu_bg, PAL.bevel_hi, PAL.bevel_lo, false, 2);
    ui_draw_text_n(r, 19, 25, 42, PAL.panel_fg, PAL.menu_bg, ui->confirm_msg);

    bool yes_sel = (ui->confirm_sel == 0);
    ui_draw_well(r, 27, 28, 10, 2,
                 yes_sel ? PAL.menu_sel : PAL.menu_bg,
                 yes_sel ? PAL.bevel_hi : PAL.bevel_lo,
                 yes_sel ? PAL.bevel_lo : PAL.bevel_hi);
    ui_draw_text(r, 36, 28, PAL.bevel_hi, yes_sel ? PAL.menu_sel : PAL.menu_bg, "Y");
    ui_draw_text(r, 30, 29, yes_sel ? PAL.bevel_hi : PAL.panel_fg,
                 yes_sel ? PAL.menu_sel : PAL.menu_bg, "Yes");

    bool no_sel = (ui->confirm_sel != 0);
    ui_draw_well(r, 41, 28, 10, 2,
                 no_sel ? PAL.menu_sel : PAL.menu_bg,
                 no_sel ? PAL.bevel_hi : PAL.bevel_lo,
                 no_sel ? PAL.bevel_lo : PAL.bevel_hi);
    ui_draw_text(r, 50, 28, PAL.bevel_hi, no_sel ? PAL.menu_sel : PAL.menu_bg, "N");
    ui_draw_text(r, 45, 29, no_sel ? PAL.bevel_hi : PAL.panel_fg,
                 no_sel ? PAL.menu_sel : PAL.menu_bg, "No");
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
    if (ui->length_modal_open) {
        draw_length_modal(r, ui);
    }
    if (ui->confirm_kind != UI_CONFIRM_NONE) {
        draw_confirm_modal(r, ui);
    }
}

void ui_draw_page(SDL_Renderer *r, const st3_engine_state_t *st, const st3_engine_telemetry_t *tel,
                  const st3_doc_t *doc, ui_t *ui, const char *loaded_path) {
    int pal_idx = ui->cfg.palette;
    if (pal_idx < 0 || pal_idx >= ST3_PALETTE_COUNT) pal_idx = ST3_PALETTE_ST3_CLASSIC;
    if (pal_idx == ST3_PALETTE_ST3_CLASSIC) {
        build_custom_classic_palette(&ui->cfg);
    } else {
        g_pal = &PALETTES[pal_idx];
    }
    ui_grid_set_bold(ui->cfg.font_bold);

    SDL_SetRenderDrawColor(r, PAL.panel.r, PAL.panel.g, PAL.panel.b, 255);
    SDL_RenderClear(r);

    /* Outer 2px raised 3D beveled frame */
    ui_draw_bevel_frame(r, 0, 0, UI_COLS, UI_ROWS, PAL.panel, PAL.bevel_hi, PAL.bevel_lo, false, 2);

    draw_header(r, st, tel, doc, ui, loaded_path);

    switch (ui->page) {
    case UI_PAGE_ORDERS:      draw_orders_page(r, st, doc, ui); break;
    case UI_PAGE_PATTERN:     draw_pattern_page(r, st, doc, ui); break;
    case UI_PAGE_INSTRUMENTS: draw_instruments_page(r, doc, ui); break;
    case UI_PAGE_LIBRARY:     draw_library_page(r, ui); break;
    case UI_PAGE_INFO:        draw_info_page(r, st, tel, doc, ui); break;
    case UI_PAGE_STATUS:      draw_status_page(r, st, doc); break;
    case UI_PAGE_HELP:        draw_help_page(r, ui); break;
    case UI_PAGE_SETUP:       draw_setup_page(r, st, ui); break;
    default:
        ui_draw_text(r, 4, 18, PAL.panel_fg, PAL.panel, "Page not yet implemented.");
        break;
    }

    draw_footer_and_overlays(r, ui);
}
