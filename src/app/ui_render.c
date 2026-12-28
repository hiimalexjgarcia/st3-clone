#include "app/ui_render.h"

#include <stdio.h>

#include "app/ui_grid.h"

typedef struct {
    SDL_Color fg;
    SDL_Color hi;
    SDL_Color dim;
    SDL_Color bg;
    SDL_Color barbg;
    SDL_Color curbg;
    SDL_Color playbg;
    SDL_Color fieldbg;
    SDL_Color blkbg;
    SDL_Color menubg;
} ui_palette_t;

static const ui_palette_t PALETTES[ST3_PALETTE_COUNT] = {
    /* ST3 Blue */
    {
        .fg = {198, 198, 198, 255},
        .hi = {120, 220, 255, 255},
        .dim = {120, 120, 120, 255},
        .bg = {0, 0, 32, 255},
        .barbg = {20, 40, 80, 255},
        .curbg = {60, 60, 120, 255},
        .playbg = {30, 70, 40, 255},
        .fieldbg = {90, 90, 170, 255},
        .blkbg = {25, 65, 95, 255},
        .menubg = {20, 20, 60, 255},
    },
    /* Dark Slate */
    {
        .fg = {210, 214, 222, 255},
        .hi = {110, 200, 255, 255},
        .dim = {110, 118, 130, 255},
        .bg = {18, 22, 28, 255},
        .barbg = {34, 42, 54, 255},
        .curbg = {56, 70, 92, 255},
        .playbg = {32, 74, 52, 255},
        .fieldbg = {76, 102, 140, 255},
        .blkbg = {40, 62, 86, 255},
        .menubg = {26, 32, 42, 255},
    },
    /* Amber CRT */
    {
        .fg = {230, 165, 60, 255},
        .hi = {255, 220, 120, 255},
        .dim = {135, 88, 28, 255},
        .bg = {20, 12, 0, 255},
        .barbg = {58, 34, 0, 255},
        .curbg = {96, 56, 8, 255},
        .playbg = {68, 60, 12, 255},
        .fieldbg = {132, 82, 14, 255},
        .blkbg = {74, 44, 8, 255},
        .menubg = {36, 20, 0, 255},
    },
    /* Green CRT */
    {
        .fg = {90, 215, 110, 255},
        .hi = {175, 255, 185, 255},
        .dim = {42, 120, 56, 255},
        .bg = {0, 20, 6, 255},
        .barbg = {10, 52, 20, 255},
        .curbg = {22, 88, 36, 255},
        .playbg = {36, 98, 48, 255},
        .fieldbg = {34, 122, 52, 255},
        .blkbg = {18, 70, 32, 255},
        .menubg = {6, 34, 12, 255},
    },
};

static const ui_palette_t *g_pal = &PALETTES[0];
#define PAL (*g_pal)

static void draw_header(SDL_Renderer *r, int page, const st3_engine_state_t *st, const st3_doc_t *doc, const char *loaded_path) {
    char line[128];
    const ui_page_info_t *pinfo = ui_page_info(page);
    snprintf(line, sizeof(line), " Scream Tracker 3 Clone | %s (%s) | %s%s",
             pinfo->name, pinfo->key, doc && doc->dirty ? "*" : "", doc ? doc->name : "");
    for (int x = 0; x < UI_COLS; x++) ui_draw_char(r, x, 0, ' ', PAL.hi, PAL.barbg);
    ui_draw_text(r, 0, 0, PAL.hi, PAL.barbg, line);

    snprintf(line, sizeof(line), "Ord:%03d Pat:%03d Row:%02d Spd:%02d Tmp:%03d Vol:%02X  %s%s  Err:%s",
             st->order, st->pattern, st->row, st->speed, st->tempo, st->global_volume,
             st->playing ? (st->pattern_loop ? "PLAY/PAT" : "PLAY")
                         : (st->auditioning ? "AUD" : "STOP"),
             st->paused ? "/PAUSE" : "", st3_engine_last_error());
    ui_draw_text(r, 0, 2, PAL.fg, PAL.bg, line);
    snprintf(line, sizeof(line), "Mix:%d/%d PCM:%d OPL:%d  File:%.40s",
             st->mix_rate, st->mix_buffer_frames, st->pcm_voices, st->opl_voices, loaded_path ? loaded_path : "");
    ui_draw_text(r, 0, 3, PAL.dim, PAL.bg, line);
    ui_draw_hline(r, 4, PAL.dim, PAL.bg);
}

static void draw_orders_page(SDL_Renderer *r, const st3_engine_state_t *st, const st3_doc_t *doc, const ui_t *ui) {
    char line[128];
    ui_draw_text(r, 2, 5, PAL.hi, PAL.bg, "Orders                  Global");
    int start = ui->ord_row - 5;
    if (start < 0) start = 0;
    int ordn = doc ? doc->ord_num : 0;
    for (int i = 0; i < 16 && start + i < ordn; i++) {
        int o = start + i;
        uint8_t v = doc->orders[o];
        char b[40];
        const char *mark = (v == 255) ? "---" : (v == 254) ? "+++" : "   ";
        snprintf(b, sizeof(b), " %02X: %02X %s %s", o, v, mark, o == st->order ? "<" : " ");
        SDL_Color cbg = (o == ui->ord_row) ? PAL.curbg : PAL.bg;
        ui_draw_text(r, 2, 6 + i, o == ui->ord_row ? PAL.hi : (o == st->order ? PAL.hi : PAL.fg), cbg, b);
    }
    if (doc) {
        snprintf(line, sizeof(line), "Song: %.28s", doc->name);
        ui_draw_text(r, 28, 6, PAL.fg, PAL.bg, line);
        snprintf(line, sizeof(line), "Orders:%3d  Patterns:%3d  Ins:%3d", doc->ord_num, doc->pat_num, doc->ins_num);
        ui_draw_text(r, 28, 7, PAL.fg, PAL.bg, line);
        snprintf(line, sizeof(line), "Init Speed:%2d (S/s) Tempo:%3d (T/t) GVol:%02X (G/g)", doc->init_speed, doc->init_tempo, doc->global_vol);
        ui_draw_text(r, 28, 8, PAL.fg, PAL.bg, line);
        snprintf(line, sizeof(line), "Edit order %02X (hex, Enter open pat, Ins/Del)", ui->ord_row);
        ui_draw_text(r, 28, 10, PAL.dim, PAL.bg, line);
        ui_draw_text(r, 28, 12, PAL.dim, PAL.bg, "Ctrl+Shift+N song name  Ctrl+W/Shift+S saveas");
    }
    ui_draw_text(r, 2, 22, PAL.dim, PAL.bg, "Up/Dn Enter pat  Ins/Del hex  S/s spd T/t tmp G/g gvol (Shift=+)");
}

static void draw_pattern_page(SDL_Renderer *r, const st3_engine_state_t *st, const st3_doc_t *doc, ui_t *ui) {
    char line[128];
    int pat = ui->cur_pat;
    if (doc && pat >= doc->pat_num) pat = doc->pat_num ? doc->pat_num - 1 : 0;
    snprintf(line, sizeof(line), "Pat %02X/%02X Row %02X Ch %02X F:%d Ins:%02d Oct:%d Step:%d",
             pat, doc && doc->pat_num ? doc->pat_num - 1 : 0,
             ui->cur_row, ui->cur_ch, ui->cur_field, ui->cur_ins, ui->base_oct, ui->edit_step);
    ui_draw_text(r, 1, 5, PAL.hi, PAL.bg, line);
    int ch_start = 0;
    if (ui->cur_ch >= 4) ch_start = ui->cur_ch - 3;
    ui_draw_text(r, 1, 6, PAL.dim, PAL.bg, "Row");
    for (int cidx = 0; cidx < 4; cidx++) {
        int ch = ch_start + cidx;
        if (ch >= 32) break;
        bool muted = (st->mute_mask & (1u << ch)) != 0;
        char chlbl[16];
        snprintf(chlbl, sizeof(chlbl), "Ch%02d%c", ch, muted ? '*' : ' ');
        ui_draw_text(r, 5 + cidx * 15, 6, muted ? PAL.dim : PAL.fg, PAL.bg, chlbl);
    }
    if (ui->cur_row < ui->top_row) ui->top_row = ui->cur_row;
    if (ui->cur_row >= ui->top_row + 15) ui->top_row = ui->cur_row - 14;
    for (int i = 0; i < 15; i++) {
        int row = ui->top_row + i;
        if (row >= 64) break;
        char rb[4];
        snprintf(rb, sizeof(rb), "%02X", row);
        SDL_Color rbg = (st->playing && row == st->row && pat == st->pattern) ? PAL.playbg : PAL.bg;
        ui_draw_text(r, 1, 7 + i, row == st->row ? PAL.hi : PAL.fg, rbg, rb);
        for (int cidx = 0; cidx < 4; cidx++) {
            int ch = ch_start + cidx;
            if (ch >= 32) break;
            st3_cell_t *c = doc ? st3_doc_cell((st3_doc_t *)doc, pat, row, ch) : NULL;
            char ct[16];
            ui_cell_text(c, ct);
            int cx = 5 + cidx * 15;
            bool active_cell = (row == ui->cur_row && ch == ui->cur_ch);
            bool in_blk = ui_block_contains(ui, pat, row, ch);
            for (int k = 0; k < 13 && cx + k < UI_COLS; k++) {
                bool active_field = false;
                if (active_cell) {
                    if (ui->cur_field == 0) active_field = (k >= 0 && k <= 2);
                    else if (ui->cur_field == 1) active_field = (k >= 4 && k <= 5);
                    else if (ui->cur_field == 2) active_field = (k >= 7 && k <= 8);
                    else if (ui->cur_field == 3) active_field = (k == 10);
                    else if (ui->cur_field == 4) active_field = (k >= 11 && k <= 12);
                }
                SDL_Color cfg = active_field ? PAL.hi : PAL.fg;
                SDL_Color cbg = active_field ? PAL.fieldbg : (active_cell ? PAL.curbg : (in_blk ? PAL.blkbg : rbg));
                ui_draw_char(r, cx + k, 7 + i, (unsigned char)ct[k], cfg, cbg);
            }
        }
    }
    ui_draw_text(r, 1, 22, PAL.dim, PAL.bg, "Tab ch [/] pat Alt+B/E/U/C/O/P/Z/Q/A blk Alt+M/S/0 mute Ctrl+Ins/Del pat");
}

static void draw_ins_field(SDL_Renderer *r, int x, int y, bool active, const char *text) {
    ui_draw_text(r, x, y, active ? PAL.hi : PAL.fg, active ? PAL.fieldbg : PAL.bg, text);
}

static const char *adlib_type_name(uint8_t t) {
    switch (t) {
    case 2: return "MEL";
    case 3: return "BDR";
    case 4: return "SNR";
    case 5: return "TOM";
    case 6: return "CYM";
    case 7: return "HH";
    default: return "---";
    }
}

static const char *adlib_reg_desc(int d) {
    static const char *DESC[12] = {
        "Mod Char/Mult", "Car Char/Mult",
        "Mod KSL/Lvl",   "Car KSL/Lvl",
        "Mod Att/Dec",   "Car Att/Dec",
        "Mod Sus/Rel",   "Car Sus/Rel",
        "Mod Wave",      "Car Wave",
        "Fdbk/Conn",     "Unused",
    };
    if (d < 0 || d >= 12) return "";
    return DESC[d];
}

static void draw_instruments_page(SDL_Renderer *r, const st3_doc_t *doc, const ui_t *ui) {
    char line[128];
    ui_draw_text(r, 2, 5, PAL.hi, PAL.bg, "Instrument List  (Ins add, Del clr, Ctrl+Del del, Ctrl+A AdLib, Ctrl+L lib)");
    int insn = doc ? doc->ins_num : 0;
    int top = ui->ins_row - 5;
    if (top > insn - 10) top = insn - 10;
    if (top < 0) top = 0;
    for (int i = 0; i < 10; i++) {
        int ins = top + i + 1;
        if (!doc || ins > insn) break;
        const char *nm = st3_doc_instrument_name(doc, ins);
        int t = st3_doc_instrument_type(doc, ins);
        const char *ts = (t == 1) ? "SMP" : (t >= 2 && t <= 7) ? adlib_type_name((uint8_t)t) : "---";
        snprintf(line, sizeof(line), " %02d %-3s %.56s", ins, ts, nm ? nm : "");
        SDL_Color cbg = (ins == ui->ins_row + 1) ? PAL.curbg : PAL.bg;
        ui_draw_text(r, 2, 6 + i, ins == ui->ins_row + 1 ? PAL.hi : PAL.fg, cbg, line);
    }
    ui_draw_hline(r, 16, PAL.dim, PAL.bg);
    int sel = ui->ins_row + 1;
    st3_ins_info_t info;
    if (doc && sel >= 1 && sel <= insn && st3_doc_get_instrument(doc, sel, &info) == 0) {
        char fb[48];
        if (info.type == 1) {
            ui_draw_text(r, 2, 17, PAL.hi, PAL.bg, "PCM Params (Lt/Rt field, +/- edit, Shift coarse, T play, Sh+T loop, . stop):");
            snprintf(fb, sizeof(fb), "Vol:%02u", info.vol);
            draw_ins_field(r, 2, 18, ui->ins_field == 0, fb);
            snprintf(fb, sizeof(fb), "C2Spd:%5u", info.c2spd);
            draw_ins_field(r, 10, 18, ui->ins_field == 1, fb);
            snprintf(fb, sizeof(fb), "Loop:%s", (info.flags & 1u) ? "ON " : "OFF");
            draw_ins_field(r, 23, 18, ui->ins_field == 2, fb);
            snprintf(fb, sizeof(fb), "LBeg:%5u", info.lbeg);
            draw_ins_field(r, 33, 18, ui->ins_field == 3, fb);
            snprintf(fb, sizeof(fb), "LEnd:%5u", info.lend);
            draw_ins_field(r, 45, 18, ui->ins_field == 4, fb);
            snprintf(fb, sizeof(fb), "Len:%5u", info.length);
            ui_draw_text(r, 57, 18, PAL.dim, PAL.bg, fb);
            snprintf(line, sizeof(line), "Slot %02d: %.28s  Flags:%02X", sel, info.name, info.flags);
            ui_draw_text(r, 2, 19, PAL.dim, PAL.bg, line);
            ui_draw_text(r, 2, 20, PAL.dim, PAL.bg, "Loop audition: Shift+T starts at LBeg; . or Space stops audition");
        } else if (info.type >= 2 && info.type <= 7) {
            if (info.type == 2) {
                ui_draw_text(r, 2, 17, PAL.hi, PAL.bg, "AdLib Melodic OPL2 (Lt/Rt field, +/- or hex Dxx, T play, . stop):");
            } else {
                ui_draw_text(r, 2, 17, PAL.hi, PAL.bg, "AdLib Percussion (ST3.21/st3play does not render AdLib drums 3-7):");
            }
            snprintf(fb, sizeof(fb), "Vol:%02u", info.vol);
            draw_ins_field(r, 2, 18, ui->ins_field == 0, fb);
            snprintf(fb, sizeof(fb), "C2Spd:%5u", info.c2spd);
            draw_ins_field(r, 10, 18, ui->ins_field == 1, fb);
            if (info.type == 2) {
                if (ui->ins_field >= 2 && ui->ins_field <= 13) {
                    int d = ui->ins_field - 2;
                    snprintf(line, sizeof(line), "Type:2 (MEL)  D%02X: %s", d, adlib_reg_desc(d));
                } else {
                    snprintf(line, sizeof(line), "Type:2 (MEL)");
                }
            } else {
                snprintf(line, sizeof(line), "Type:%u (%s - silent in ST3.21)", info.type, adlib_type_name(info.type));
            }
            ui_draw_text(r, 24, 18, PAL.dim, PAL.bg, line);
            for (int d = 0; d < 6; d++) {
                snprintf(fb, sizeof(fb), "D%02X:%02X", d, info.adlib[d]);
                draw_ins_field(r, 2 + d * 8, 19, ui->ins_field == 2 + d, fb);
                snprintf(fb, sizeof(fb), "D%02X:%02X", d + 6, info.adlib[d + 6]);
                draw_ins_field(r, 2 + d * 8, 20, ui->ins_field == 8 + d, fb);
            }
        } else {
            ui_draw_text(r, 2, 18, PAL.dim, PAL.bg, "Empty slot (Ctrl+A init AdLib, Ctrl+L load sample from F4).");
        }
    } else {
        ui_draw_text(r, 2, 18, PAL.dim, PAL.bg, "No instruments (Ins add, Ctrl+A init AdLib, Ctrl+L load sample).");
    }
    ui_draw_text(r, 2, 22, PAL.dim, PAL.bg, "Enter name  Ins add  Del clr  Ctrl+Del del  T/Sh+T play  . stop  Ctrl+A/L");
}

static void draw_browser_entries(SDL_Renderer *r, const ui_browser_t *b, int x, int y, int rows, int name_w, SDL_Color bg) {
    for (int i = 0; i < rows; i++) {
        int idx = b->top + i;
        if (idx >= b->count) break;
        const ui_browser_entry_t *e = &b->entries[idx];
        char line[128];
        if (e->is_dir) {
            snprintf(line, sizeof(line), " %-*.*s  <DIR>", name_w, name_w, e->name);
        } else {
            snprintf(line, sizeof(line), " %-*.*s %7u", name_w, name_w, e->name, e->size);
        }
        bool sel = (idx == b->sel);
        ui_draw_text(r, x, y + i, sel ? PAL.hi : (e->is_dir ? PAL.hi : PAL.fg), sel ? PAL.curbg : bg, line);
    }
}

static void draw_library_page(SDL_Renderer *r, const ui_t *ui) {
    char line[128];
    snprintf(line, sizeof(line), "Instrument Library (F4)  -> Target Slot: %02d  (.wav/.smp)", ui->cur_ins);
    ui_draw_text(r, 2, 5, PAL.hi, PAL.bg, line);
    snprintf(line, sizeof(line), "Dir: %.72s", ui->lib_browser.dir);
    ui_draw_text(r, 2, 6, PAL.dim, PAL.bg, line);
    ui_draw_hline(r, 7, PAL.dim, PAL.bg);
    draw_browser_entries(r, &ui->lib_browser, 2, 8, 13, 56, PAL.bg);
    if (ui->lib_browser.status[0]) {
        ui_draw_text(r, 2, 21, PAL.hi, PAL.bg, ui->lib_browser.status);
    }
    ui_draw_text(r, 2, 22, PAL.dim, PAL.bg, "Up/Dn/Pg move  Enter open/load  Bksp up  R refresh  Lt/Rt target slot");
}

static void draw_info_page(SDL_Renderer *r, const st3_doc_t *doc, const char *loaded_path) {
    char line[128];
    ui_draw_text(r, 2, 5, PAL.hi, PAL.bg, "Info / Song");
    if (doc) {
        snprintf(line, sizeof(line), "Name: %.28s", doc->name);
        ui_draw_text(r, 2, 7, PAL.fg, PAL.bg, line);
        snprintf(line, sizeof(line), "File: %.64s", loaded_path ? loaded_path : "(none)");
        ui_draw_text(r, 2, 8, PAL.fg, PAL.bg, line);
        snprintf(line, sizeof(line), "Orders: %d   Patterns: %d   Instruments: %d", doc->ord_num, doc->pat_num, doc->ins_num);
        ui_draw_text(r, 2, 9, PAL.fg, PAL.bg, line);
        snprintf(line, sizeof(line), "Init Speed: %d   Init Tempo: %d   Global Vol: %02X", doc->init_speed, doc->init_tempo, doc->global_vol);
        ui_draw_text(r, 2, 10, PAL.fg, PAL.bg, line);
        ui_draw_text(r, 2, 12, PAL.dim, PAL.bg, "S3M reference behavior: ST3.DOC/TECH.DOC; ARMANI.S3M loops infinitely.");
    } else {
        ui_draw_text(r, 2, 7, PAL.dim, PAL.bg, "No module loaded.");
    }
}

static void draw_status_page(SDL_Renderer *r, const st3_engine_state_t *st) {
    char line[128];
    ui_draw_text(r, 2, 5, PAL.hi, PAL.bg, "Status Screen (F9)");
    snprintf(line, sizeof(line), "Audio: %s  Device: %s", st3_engine_last_error(), st3_audio_device_name());
    ui_draw_text(r, 2, 7, PAL.fg, PAL.bg, line);
    snprintf(line, sizeof(line), "Mix rate: %d  Buffer: %d  PCM:%d  OPL:%d", st->mix_rate, st->mix_buffer_frames, st->pcm_voices, st->opl_voices);
    ui_draw_text(r, 2, 8, PAL.fg, PAL.bg, line);
    snprintf(line, sizeof(line), "Soundcard: %s (pref: %s)",
             st3_config_soundcard_name(st->soundcard),
             st3_config_soundcard_name(st->soundcard_pref));
    ui_draw_text(r, 2, 9, PAL.fg, PAL.bg, line);
    snprintf(line, sizeof(line), "Playback: %s%s  Order:%03d Pat:%03d Row:%02d",
             st->playing ? (st->pattern_loop ? "PLAY/PAT" : "PLAY") : "STOP",
             st->paused ? "/PAUSE" : "", st->order, st->pattern, st->row);
    ui_draw_text(r, 2, 10, PAL.fg, PAL.bg, line);
    ui_draw_text(r, 2, 12, PAL.dim, PAL.bg, "Shift+F9 for Setup screen (soundcard/rate/palette/font/scale/save).");
}

static void draw_setup_row(SDL_Renderer *r, int row_y, bool selected, const char *text) {
    char pad[78];
    snprintf(pad, sizeof(pad), "%-76.76s", text);
    ui_draw_text(r, 2, row_y, selected ? PAL.hi : PAL.fg, selected ? PAL.curbg : PAL.bg, pad);
}

static void draw_setup_page(SDL_Renderer *r, const st3_engine_state_t *st, const ui_t *ui) {
    char line[128];
    ui_draw_text(r, 2, 5, PAL.hi, PAL.bg, "Setup Screen (Shift+F9)  [S save config, R defaults]");

    snprintf(line, sizeof(line), " Soundcard : %-6s  (active: %s)",
             st3_config_soundcard_name(ui->cfg.soundcard),
             st3_config_soundcard_name(st->soundcard));
    draw_setup_row(r, 7, ui->setup_row == 0, line);

    snprintf(line, sizeof(line), " Mix Rate  : %d Hz  (active: %d Hz)",
             ui->cfg.mix_rate, st->mix_rate);
    draw_setup_row(r, 8, ui->setup_row == 1, line);

    snprintf(line, sizeof(line), " Buffer    : %d frames", ui->cfg.mix_buffer_frames);
    draw_setup_row(r, 9, ui->setup_row == 2, line);

    snprintf(line, sizeof(line), " Palette   : %s", st3_config_palette_name(ui->cfg.palette));
    draw_setup_row(r, 10, ui->setup_row == 3, line);

    snprintf(line, sizeof(line), " Font      : %s", ui->cfg.font_bold ? "5x7 Bold" : "5x7 Thin");
    draw_setup_row(r, 11, ui->setup_row == 4, line);

    snprintf(line, sizeof(line), " Win Scale : %dx (%dx%d)",
             ui->cfg.window_scale,
             UI_COLS * UI_CW * ui->cfg.window_scale,
             UI_ROWS * UI_CH * ui->cfg.window_scale);
    draw_setup_row(r, 12, ui->setup_row == 5, line);

    ui_draw_hline(r, 13, PAL.dim, PAL.bg);
    snprintf(line, sizeof(line), "Audio device (0=default, 1-8 select): %.40s", st3_audio_device_name());
    ui_draw_text(r, 2, 14, PAL.hi, PAL.bg, line);
    int ndev = st3_audio_num_devices();
    for (int i = 0; i < ndev && i < 6; i++) {
        const char *dn = st3_audio_device_name_at(i);
        snprintf(line, sizeof(line), " %d. %.70s", i + 1, dn ? dn : "?");
        ui_draw_text(r, 2, 15 + i, PAL.fg, PAL.bg, line);
    }
    if (ndev <= 0) ui_draw_text(r, 2, 15, PAL.dim, PAL.bg, " (none reported / dummy driver)");
    if (ui->setup_status[0]) {
        ui_draw_text(r, 2, 21, PAL.hi, PAL.bg, ui->setup_status);
    } else {
        snprintf(line, sizeof(line), "Config: %.68s", ui->cfg_path[0] ? ui->cfg_path : "(default)");
        ui_draw_text(r, 2, 21, PAL.dim, PAL.bg, line);
    }
    ui_draw_text(r, 2, 22, PAL.dim, PAL.bg, "Up/Dn select  Lt/Rt/Enter change  0/1-8 device  S save  R defaults");
}

static void draw_help_page(SDL_Renderer *r) {
    ui_draw_text(r, 2, 5, PAL.hi, PAL.bg, "Quick Help");
    ui_draw_text(r, 2, 7, PAL.fg, PAL.bg, "F1 Orders  F2 Pattern  F3 Instruments  F4 Library  F5 Info  F9 Status  Shift+F9 Setup");
    ui_draw_text(r, 2, 8, PAL.fg, PAL.bg, "F5/Sh+F5 play song  F6 pat loop  Sh+F6 from ord  F7 mark/cur  Sh+F7 mark  F8 stop");
    ui_draw_text(r, 2, 9, PAL.fg, PAL.bg, "Space pause/stop aud  Esc menu(N/L/S/W/E/Q)  Ctrl+Q quit  Ctrl+S/W/R/E");
    ui_draw_text(r, 2, 10, PAL.fg, PAL.bg, "F2: qwerty note(+audition), . cut, A-Z cmd, [/] pat, Ctrl+Ins/Del pat, Alt+D clone");
    ui_draw_text(r, 2, 11, PAL.fg, PAL.bg, "F2 blk: Alt+B beg E end U unmark C copy O paste P mix Z clr Q/A +/-1 semi");
    ui_draw_text(r, 2, 12, PAL.fg, PAL.bg, "F2 ch: Alt+M/F9 mute  Alt+S/F10 solo  Alt+0 unmute  Tab ch  F11/12 oct  +/- step");
    ui_draw_text(r, 2, 13, PAL.fg, PAL.bg, "F3: Enter name Ins add Del clr Ctrl+Del del T/Sh+T play/loop . stop Ctrl+A/L");
    ui_draw_text(r, 2, 14, PAL.fg, PAL.bg, "F4: Up/Dn/Pg move  Enter open/load .wav/.smp  Bksp up  R refresh  Lt/Rt slot");
    ui_draw_text(r, 2, 15, PAL.fg, PAL.bg, "Edit: Ctrl+Z undo  Ctrl+Y redo  Ctrl+N new song  Ctrl+Shift+N name  Ctrl+P length");
    ui_draw_text(r, 2, 16, PAL.fg, PAL.bg, "F1: Enter open pat, Ins/Del order, S/s spd T/t tmp G/g gvol (Shift=+), hex edit");
    ui_draw_text(r, 2, 17, PAL.fg, PAL.bg, "Shift+F9 Setup: Soundcard/Rate/Buffer/Palette/Font/Scale  0/1-8 dev  S save");
}

static void draw_file_dialog(SDL_Renderer *r, const ui_t *ui) {
    for (int y = 5; y <= 20; y++) {
        for (int x = 6; x <= 73; x++) ui_draw_char(r, x, y, ' ', PAL.hi, PAL.menubg);
    }
    const char *title = (ui->file_dialog.mode == UI_BROWSE_SAVE_S3M)   ? " Save S3M As "
                      : (ui->file_dialog.mode == UI_BROWSE_EXPORT_WAV) ? " Export WAV "
                      : (ui->file_dialog.mode == UI_BROWSE_SAMPLES)    ? " Load Sample (.wav/.smp) "
                      : " Load S3M Module ";
    ui_draw_text(r, 8, 5, PAL.hi, PAL.menubg, title);
    char line[128];
    snprintf(line, sizeof(line), "Dir: %.58s", ui->file_dialog.dir);
    ui_draw_text(r, 8, 6, PAL.dim, PAL.menubg, line);
    draw_browser_entries(r, &ui->file_dialog, 8, 8, 11, 52, PAL.menubg);
    if (ui->file_dialog.mode == UI_BROWSE_SAVE_S3M) {
        ui_draw_text(r, 8, 19, PAL.dim, PAL.menubg, "Enter open/save  N filename  T path  Bksp up  Esc cancel");
    } else if (ui->file_dialog.mode == UI_BROWSE_EXPORT_WAV) {
        ui_draw_text(r, 8, 19, PAL.dim, PAL.menubg, "Enter open/export  N filename  T path  Bksp up  Esc cancel");
    } else {
        ui_draw_text(r, 8, 19, PAL.dim, PAL.menubg, "Enter open/load  T path prompt  Bksp up  Esc cancel");
    }
}

static void draw_footer_and_menu(SDL_Renderer *r, const ui_t *ui) {
    if (ui->input_active) {
        char p[400];
        snprintf(p, sizeof(p), "%s: %s_", ui->input_prompt, ui->input_buf);
        for (int x = 0; x < UI_COLS; x++) ui_draw_char(r, x, UI_ROWS - 2, ' ', PAL.hi, PAL.barbg);
        ui_draw_text(r, 0, UI_ROWS - 2, PAL.hi, PAL.barbg, p);
    } else if (ui->file_dialog.open) {
        for (int x = 0; x < UI_COLS; x++) ui_draw_char(r, x, UI_ROWS - 2, ' ', PAL.hi, PAL.barbg);
        ui_draw_text(r, 0, UI_ROWS - 2, PAL.hi, PAL.barbg,
                     ui->file_dialog.status[0] ? ui->file_dialog.status : "File Dialog (Esc cancel)");
    } else if (ui->menu_open) {
        for (int x = 0; x < UI_COLS; x++) ui_draw_char(r, x, UI_ROWS - 2, ' ', PAL.hi, PAL.barbg);
        ui_draw_text(r, 0, UI_ROWS - 2, PAL.hi, PAL.barbg, "MENU: N New  L Load  S Save  W SaveAs  E WAV  Q Quit  Esc close");
    } else if (ui->notice[0]) {
        for (int x = 0; x < UI_COLS; x++) ui_draw_char(r, x, UI_ROWS - 2, ' ', PAL.hi, PAL.barbg);
        ui_draw_text(r, 0, UI_ROWS - 2, PAL.hi, PAL.barbg, ui->notice);
    } else {
        ui_draw_text(r, 0, UI_ROWS - 2, PAL.dim, PAL.bg,
                     "F1-5/9/10 pages  F5-7 play F8 stop Space pause Esc menu Ctrl+S/W save Ctrl+Q quit");
    }

    if (ui->file_dialog.open) {
        draw_file_dialog(r, ui);
    } else if (ui->menu_open) {
        for (int y = 6; y <= 16; y++) {
            for (int x = 22; x <= 58; x++) ui_draw_char(r, x, y, ' ', PAL.hi, PAL.menubg);
        }
        ui_draw_text(r, 24, 6, PAL.hi, PAL.menubg, " ST3 Clone Main Menu ");
        ui_draw_text(r, 24, 8,  ui->menu_sel == 0 ? PAL.hi : PAL.fg, ui->menu_sel == 0 ? PAL.curbg : PAL.menubg, " N  New song          ");
        ui_draw_text(r, 24, 9,  ui->menu_sel == 1 ? PAL.hi : PAL.fg, ui->menu_sel == 1 ? PAL.curbg : PAL.menubg, " L  Load module...    ");
        ui_draw_text(r, 24, 10, ui->menu_sel == 2 ? PAL.hi : PAL.fg, ui->menu_sel == 2 ? PAL.curbg : PAL.menubg, " S  Save module       ");
        ui_draw_text(r, 24, 11, ui->menu_sel == 3 ? PAL.hi : PAL.fg, ui->menu_sel == 3 ? PAL.curbg : PAL.menubg, " W  Save module as... ");
        ui_draw_text(r, 24, 12, ui->menu_sel == 4 ? PAL.hi : PAL.fg, ui->menu_sel == 4 ? PAL.curbg : PAL.menubg, " E  Export WAV...     ");
        ui_draw_text(r, 24, 13, ui->menu_sel == 5 ? PAL.hi : PAL.fg, ui->menu_sel == 5 ? PAL.curbg : PAL.menubg, " Q  Quit              ");
        ui_draw_text(r, 24, 15, PAL.dim, PAL.menubg, "Enter select  Esc close");
    }
}

void ui_draw_page(SDL_Renderer *r, const st3_engine_state_t *st, const st3_doc_t *doc, ui_t *ui, const char *loaded_path) {
    int pal_idx = ui->cfg.palette;
    if (pal_idx < 0 || pal_idx >= ST3_PALETTE_COUNT) pal_idx = ST3_PALETTE_ST3_BLUE;
    g_pal = &PALETTES[pal_idx];
    ui_grid_set_bold(ui->cfg.font_bold);

    SDL_SetRenderDrawColor(r, PAL.bg.r, PAL.bg.g, PAL.bg.b, 255);
    SDL_RenderClear(r);
    for (int y = 0; y < UI_ROWS; y++) {
        for (int x = 0; x < UI_COLS; x++) ui_draw_char(r, x, y, ' ', PAL.fg, PAL.bg);
    }

    draw_header(r, ui->page, st, doc, loaded_path);

    switch (ui->page) {
    case UI_PAGE_ORDERS: draw_orders_page(r, st, doc, ui); break;
    case UI_PAGE_PATTERN: draw_pattern_page(r, st, doc, ui); break;
    case UI_PAGE_INSTRUMENTS: draw_instruments_page(r, doc, ui); break;
    case UI_PAGE_LIBRARY: draw_library_page(r, ui); break;
    case UI_PAGE_INFO: draw_info_page(r, doc, loaded_path); break;
    case UI_PAGE_STATUS: draw_status_page(r, st); break;
    case UI_PAGE_HELP: draw_help_page(r); break;
    case UI_PAGE_SETUP: draw_setup_page(r, st, ui); break;
    default: ui_draw_text(r, 2, 7, PAL.dim, PAL.bg, "Page not yet implemented."); break;
    }

    draw_footer_and_menu(r, ui);
}
