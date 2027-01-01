#include "app/ui_render.h"
#include "app/ui_render_internal.h"

#include <stdio.h>
#include <string.h>

#include "app/ui_grid.h"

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

const ui_palette_t *ui_render_palette(void) {
    return g_pal;
}

static uint8_t vga6_to_8(uint8_t v) {
    if (v > 63u) v = 63u;
    return (uint8_t)(((unsigned)v * 255u + 31u) / 63u);
}

SDL_Color ui_render_vga6_color(const uint8_t rgb[3]) {
    SDL_Color c = { vga6_to_8(rgb[0]), vga6_to_8(rgb[1]), vga6_to_8(rgb[2]), 255 };
    return c;
}

unsigned char ui_render_cell_char(char ch) {
    return (ch == '.') ? (unsigned char)UI_GLYPH_MDOT : (unsigned char)ch;
}

void ui_draw_inline_text_field(SDL_Renderer *r, int x, int y, int width, int max_chars,
                               const char *text, bool active, SDL_Color fg_idle, SDL_Color bg_idle) {
    if (!r || width <= 0) return;
    const char *s = text ? text : "";
    size_t len = strlen(s);
    if (max_chars > 0 && len > (size_t)max_chars) len = (size_t)max_chars;

    size_t start = 0;
    int caret = -1;
    if (active) {
        if (max_chars > width && len >= (size_t)width) {
            start = len - (size_t)(width - 1);
            caret = width - 1;
        } else {
            caret = (len < (size_t)width) ? (int)len : (width - 1);
        }
    } else if (max_chars > width && len > (size_t)width) {
        start = len - (size_t)width;
    }

    for (int i = 0; i < width; i++) {
        unsigned char ch = (start + (size_t)i < len) ? (unsigned char)s[start + (size_t)i] : ' ';
        if (active) {
            if (i == caret) ui_draw_char(r, x + i, y, ch, PAL.field_fg, PAL.field_bg);
            else ui_draw_char(r, x + i, y, ch, PAL.well_fg, PAL.cur_bg);
        } else {
            ui_draw_char(r, x + i, y, ch, fg_idle, bg_idle);
        }
    }
}

static void build_custom_classic_palette(const st3_config_t *cfg) {
    SDL_Color c0  = ui_render_vga6_color(cfg->custom_rgb[0]);
    SDL_Color c1  = ui_render_vga6_color(cfg->custom_rgb[1]);
    SDL_Color c2  = ui_render_vga6_color(cfg->custom_rgb[2]);
    SDL_Color c3  = ui_render_vga6_color(cfg->custom_rgb[3]);
    SDL_Color c4  = ui_render_vga6_color(cfg->custom_rgb[4]);
    SDL_Color c5  = ui_render_vga6_color(cfg->custom_rgb[5]);
    SDL_Color c7  = ui_render_vga6_color(cfg->custom_rgb[7]);
    SDL_Color c8  = ui_render_vga6_color(cfg->custom_rgb[8]);
    SDL_Color c9  = ui_render_vga6_color(cfg->custom_rgb[9]);
    SDL_Color c10 = ui_render_vga6_color(cfg->custom_rgb[10]);
    SDL_Color c11 = ui_render_vga6_color(cfg->custom_rgb[11]);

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

    int ord_max = ui_active_order_count(doc);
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
    const char *base = ui_path_basename(loaded_path);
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
    case UI_PAGE_ORDERS:      ui_render_orders_page(r, st, doc, ui); break;
    case UI_PAGE_PATTERN:     ui_render_pattern_page(r, st, doc, ui); break;
    case UI_PAGE_INSTRUMENTS: ui_render_instruments_page(r, doc, ui); break;
    case UI_PAGE_LIBRARY:     ui_render_library_page(r, ui); break;
    case UI_PAGE_INFO:        ui_render_info_page(r, st, tel, doc, ui); break;
    case UI_PAGE_STATUS:      ui_render_status_page(r, st, doc); break;
    case UI_PAGE_HELP:        ui_render_help_page(r, ui); break;
    case UI_PAGE_SETUP:       ui_render_setup_page(r, st, ui); break;
    default:
        ui_draw_text(r, 4, 18, PAL.panel_fg, PAL.panel, "Page not yet implemented.");
        break;
    }

    ui_render_footer_and_overlays(r, ui);
}
