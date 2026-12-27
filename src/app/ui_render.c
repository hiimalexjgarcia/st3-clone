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
    SDL_Color menubg;
} ui_palette_t;

static const ui_palette_t PAL = {
    .fg = {198, 198, 198, 255},
    .hi = {120, 220, 255, 255},
    .dim = {120, 120, 120, 255},
    .bg = {0, 0, 32, 255},
    .barbg = {20, 40, 80, 255},
    .curbg = {60, 60, 120, 255},
    .playbg = {30, 70, 40, 255},
    .fieldbg = {90, 90, 170, 255},
    .menubg = {20, 20, 60, 255},
};

static void draw_header(SDL_Renderer *r, int page, const st3_engine_state_t *st, const st3_doc_t *doc, const char *loaded_path) {
    char line[128];
    const ui_page_info_t *pinfo = ui_page_info(page);
    snprintf(line, sizeof(line), " Scream Tracker 3 Clone | %s (%s) | %s%s",
             pinfo->name, pinfo->key, doc && doc->dirty ? "*" : "", doc ? doc->name : "");
    for (int x = 0; x < UI_COLS; x++) ui_draw_char(r, x, 0, ' ', PAL.hi, PAL.barbg);
    ui_draw_text(r, 0, 0, PAL.hi, PAL.barbg, line);

    snprintf(line, sizeof(line), "Ord:%03d Pat:%03d Row:%02d Spd:%02d Tmp:%03d Vol:%02X  %s%s  Err:%s",
             st->order, st->pattern, st->row, st->speed, st->tempo, st->global_volume,
             st->playing ? "PLAY" : "STOP", st->paused ? "/PAUSE" : "", st3_engine_last_error());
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
    snprintf(line, sizeof(line), "Pat %02X Row %02X Ch %02X Field:%d Oct:%d Step:%d  (qwerty, A-Z cmd, [/] pat)",
             pat, ui->cur_row, ui->cur_ch, ui->cur_field, ui->base_oct, ui->edit_step);
    ui_draw_text(r, 1, 5, PAL.hi, PAL.bg, line);
    int ch_start = 0;
    if (ui->cur_ch >= 4) ch_start = ui->cur_ch - 3;
    char hdr[96];
    snprintf(hdr, sizeof(hdr), "Row  Ch%02d           Ch%02d           Ch%02d           Ch%02d",
             ch_start, ch_start + 1, ch_start + 2, ch_start + 3);
    ui_draw_text(r, 1, 6, PAL.dim, PAL.bg, hdr);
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
                SDL_Color cbg = active_field ? PAL.fieldbg : (active_cell ? PAL.curbg : rbg);
                ui_draw_char(r, cx + k, 7 + i, (unsigned char)ct[k], cfg, cbg);
            }
        }
    }
    ui_draw_text(r, 2, 22, PAL.dim, PAL.bg, "Tab ch  [/] pat  F11/12 oct  +/- step  . cut  A-Z cmd  Ctrl+Z/Y/S");
}

static void draw_instruments_page(SDL_Renderer *r, const st3_doc_t *doc, const ui_t *ui) {
    char line[128];
    ui_draw_text(r, 2, 5, PAL.hi, PAL.bg, "Instrument List  (Enter rename)");
    int top = ui->ins_row;
    int insn = doc ? doc->ins_num : 0;
    if (top > insn - 10) top = insn - 10;
    if (top < 0) top = 0;
    for (int i = 0; i < 14; i++) {
        int ins = top + i + 1;
        if (!doc || ins > insn) break;
        const char *nm = st3_doc_instrument_name(doc, ins);
        int t = st3_doc_instrument_type(doc, ins);
        const char *ts = (t == 1) ? "SMP" : (t == 2) ? "MEL" : (t == 3) ? "BDR" : (t == 4) ? "SNR" : (t == 5) ? "TOM" : (t == 6) ? "CYM" : (t == 7) ? "HH " : "---";
        snprintf(line, sizeof(line), " %02d %-3s %.56s", ins, ts, nm ? nm : "");
        SDL_Color cbg = (ins == ui->ins_row + 1) ? PAL.curbg : PAL.bg;
        ui_draw_text(r, 2, 6 + i, ins == ui->ins_row + 1 ? PAL.hi : PAL.fg, cbg, line);
    }
    int sel = ui->ins_row + 1;
    if (doc && sel >= 1 && sel <= insn) {
        uint16_t pp = doc->ins_ptr[sel - 1];
        size_t off = (size_t)pp * 16u;
        if (pp != 0 && off + 80 <= doc->len) {
            const uint8_t *ib = doc->data + off;
            int t = ib[0];
            if (t == 1) {
                uint32_t len = ib[16] | ((uint32_t)ib[17] << 8) | ((uint32_t)ib[18] << 16) | ((uint32_t)ib[19] << 24);
                uint32_t lbeg = ib[20] | ((uint32_t)ib[21] << 8) | ((uint32_t)ib[22] << 16) | ((uint32_t)ib[23] << 24);
                uint32_t lend = ib[24] | ((uint32_t)ib[25] << 8) | ((uint32_t)ib[26] << 16) | ((uint32_t)ib[27] << 24);
                uint32_t c2 = ib[32] | ((uint32_t)ib[33] << 8) | ((uint32_t)ib[34] << 16) | ((uint32_t)ib[35] << 24);
                snprintf(line, sizeof(line), "Sample: Len:%u Loop:%u-%u C2:%u Vol:%u Flags:%02X", len, lbeg, lend, c2, ib[28], ib[31]);
            } else if (t >= 2 && t <= 7) {
                uint32_t c2 = ib[32] | ((uint32_t)ib[33] << 8) | ((uint32_t)ib[34] << 16) | ((uint32_t)ib[35] << 24);
                snprintf(line, sizeof(line), "AdLib: type=%d vol=%u c2=%u", t, ib[28], c2);
            } else {
                snprintf(line, sizeof(line), "Type %d (unsupported/empty)", t);
            }
            ui_draw_text(r, 2, 20, PAL.dim, PAL.bg, line);
        }
    }
    ui_draw_text(r, 2, 22, PAL.dim, PAL.bg, "Up/Dn select  Enter rename  Ctrl+S save");
}

static void draw_library_page(SDL_Renderer *r) {
    ui_draw_text(r, 2, 5, PAL.hi, PAL.bg, "Instrument Library");
    ui_draw_text(r, 2, 7, PAL.dim, PAL.bg, "Not implemented yet. Use F3 instrument list for S3M instruments.");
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
    snprintf(line, sizeof(line), "Playback: %s%s  Order:%03d Pat:%03d Row:%02d",
             st->playing ? "PLAY" : "STOP", st->paused ? "/PAUSE" : "", st->order, st->pattern, st->row);
    ui_draw_text(r, 2, 9, PAL.fg, PAL.bg, line);
    ui_draw_text(r, 2, 11, PAL.dim, PAL.bg, "Shift+F9 for Setup screen. 1-8 on Setup selects audio device.");
}

static void draw_setup_page(SDL_Renderer *r, const st3_engine_state_t *st) {
    char line[128];
    ui_draw_text(r, 2, 5, PAL.hi, PAL.bg, "Setup Screen (Shift+F9)");
    snprintf(line, sizeof(line), "Active device: %s", st3_audio_device_name());
    ui_draw_text(r, 2, 7, PAL.fg, PAL.bg, line);
    snprintf(line, sizeof(line), "Mix rate: %d  Buffer: %d", st->mix_rate, st->mix_buffer_frames);
    ui_draw_text(r, 2, 8, PAL.fg, PAL.bg, line);
    ui_draw_text(r, 2, 10, PAL.hi, PAL.bg, "Audio devices (press 1-8 to select/reopen):");
    int ndev = st3_audio_num_devices();
    for (int i = 0; i < ndev && i < 8; i++) {
        const char *dn = st3_audio_device_name_at(i);
        snprintf(line, sizeof(line), " %d. %.70s", i + 1, dn ? dn : "?");
        ui_draw_text(r, 2, 11 + i, PAL.fg, PAL.bg, line);
    }
    if (ndev <= 0) ui_draw_text(r, 2, 11, PAL.dim, PAL.bg, " (none reported / dummy driver)");
    ui_draw_text(r, 2, 20, PAL.dim, PAL.bg, "Palette/font/persistent config: planned.");
}

static void draw_help_page(SDL_Renderer *r) {
    ui_draw_text(r, 2, 5, PAL.hi, PAL.bg, "Quick Help");
    ui_draw_text(r, 2, 7, PAL.fg, PAL.bg, "F1 Orders  F2 Pattern  F3 Instruments  F4 Library  F5 Info  F9 Status  Shift+F9 Setup");
    ui_draw_text(r, 2, 8, PAL.fg, PAL.bg, "F5/Shift+F5 play song  F6 pattern  Shift+F6 play from order  F7 mark/cursor  Shift+F7 mark");
    ui_draw_text(r, 2, 9, PAL.fg, PAL.bg, "F8 stop  Space pause  Esc menu  Ctrl+Q quit  Ctrl+S save  Ctrl+W saveas  Ctrl+R load");
    ui_draw_text(r, 2, 10, PAL.fg, PAL.bg, "Pattern: qwerty note, . cut, A-Z cmd, [/] pat, Tab ch, F11/F12 oct, +/- step");
    ui_draw_text(r, 2, 11, PAL.fg, PAL.bg, "Edit: Ctrl+Z undo  Ctrl+Y redo  Ctrl+N clear song  Ctrl+Shift+N name  Ctrl+P length");
    ui_draw_text(r, 2, 12, PAL.fg, PAL.bg, "F1: Enter open pat, Ins/Del order, S/s spd T/t tmp G/g gvol  F3: Enter rename");
}

static void draw_footer_and_menu(SDL_Renderer *r, const ui_t *ui) {
    if (ui->input_active) {
        char p[400];
        snprintf(p, sizeof(p), "%s: %s_", ui->input_prompt, ui->input_buf);
        for (int x = 0; x < UI_COLS; x++) ui_draw_char(r, x, UI_ROWS - 2, ' ', PAL.hi, PAL.barbg);
        ui_draw_text(r, 0, UI_ROWS - 2, PAL.hi, PAL.barbg, p);
    } else if (ui->menu_open) {
        for (int x = 0; x < UI_COLS; x++) ui_draw_char(r, x, UI_ROWS - 2, ' ', PAL.hi, PAL.barbg);
        ui_draw_text(r, 0, UI_ROWS - 2, PAL.hi, PAL.barbg, "MENU: L Load  S Save  Q Quit  Esc close");
    } else {
        ui_draw_text(r, 0, UI_ROWS - 2, PAL.dim, PAL.bg,
                     "F1-5/9/10 pages  F5-7 play F8 stop Space pause Esc menu Ctrl+S/W save Ctrl+Q quit");
    }

    if (ui->menu_open) {
        for (int y = 6; y <= 13; y++) {
            for (int x = 22; x <= 58; x++) ui_draw_char(r, x, y, ' ', PAL.hi, PAL.menubg);
        }
        ui_draw_text(r, 24, 6, PAL.hi, PAL.menubg, " ST3 Clone Main Menu ");
        ui_draw_text(r, 24, 8, ui->menu_sel == 0 ? PAL.hi : PAL.fg, ui->menu_sel == 0 ? PAL.curbg : PAL.menubg, " L  Load module...   ");
        ui_draw_text(r, 24, 9, ui->menu_sel == 1 ? PAL.hi : PAL.fg, ui->menu_sel == 1 ? PAL.curbg : PAL.menubg, " S  Save module      ");
        ui_draw_text(r, 24, 10, ui->menu_sel == 2 ? PAL.hi : PAL.fg, ui->menu_sel == 2 ? PAL.curbg : PAL.menubg, " Q  Quit             ");
        ui_draw_text(r, 24, 12, PAL.dim, PAL.menubg, "Enter select  Esc close");
    }
}

void ui_draw_page(SDL_Renderer *r, const st3_engine_state_t *st, const st3_doc_t *doc, ui_t *ui, const char *loaded_path) {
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
    case UI_PAGE_LIBRARY: draw_library_page(r); break;
    case UI_PAGE_INFO: draw_info_page(r, doc, loaded_path); break;
    case UI_PAGE_STATUS: draw_status_page(r, st); break;
    case UI_PAGE_HELP: draw_help_page(r); break;
    case UI_PAGE_SETUP: draw_setup_page(r, st); break;
    default: ui_draw_text(r, 2, 7, PAL.dim, PAL.bg, "Page not yet implemented."); break;
    }

    draw_footer_and_menu(r, ui);
}
