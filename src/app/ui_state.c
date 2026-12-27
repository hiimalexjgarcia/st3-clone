#include "app/ui_state.h"

#include <stdio.h>
#include <string.h>

static const ui_page_info_t PAGES[UI_PAGE_COUNT] = {
    {"Order List / Global Vars", "F1"},
    {"Pattern Editor", "F2"},
    {"Instrument List", "F3"},
    {"Instrument Library", "F4"},
    {"Info Screen", "F5"},
    {"Status Screen", "F9"},
    {"Quick Help", "F10"},
    {"Setup Screen", "Shift+F9"},
};

const ui_page_info_t *ui_page_info(int page) {
    if (page < 0 || page >= UI_PAGE_COUNT) return &PAGES[UI_PAGE_ORDERS];
    return &PAGES[page];
}

void ui_init(ui_t *ui) {
    memset(ui, 0, sizeof(*ui));
    ui->base_oct = 4;
    ui->edit_step = 1;
    ui->hex_high = true;
}

void ui_reset_for_module(ui_t *ui) {
    ui->cur_pat = 0;
    ui->cur_row = 0;
    ui->cur_ch = 0;
    ui->cur_field = 0;
    ui->top_row = 0;
    ui->ord_row = 0;
    ui->ins_row = 0;
    ui->undo_len = 0;
    ui->undo_pos = 0;
    ui->mark_set = false;
    ui->hex_high = true;
}

void ui_undo_push(ui_t *ui, undo_t u) {
    if (u.before == u.after) return;
    if (ui->undo_pos < ui->undo_len) ui->undo_len = ui->undo_pos;
    if (ui->undo_len < UNDO_MAX) {
        ui->undo[ui->undo_len++] = u;
        ui->undo_pos = ui->undo_len;
    } else {
        memmove(ui->undo, ui->undo + 1, sizeof(undo_t) * (UNDO_MAX - 1));
        ui->undo[UNDO_MAX - 1] = u;
        ui->undo_pos = ui->undo_len = UNDO_MAX;
    }
}

void ui_undo_push_cell(ui_t *ui, int pat, int row, int ch, int field, uint8_t before, uint8_t after) {
    undo_t u = {.kind = U_CELL, .a = pat, .b = row, .c = ch, .d = field, .before = before, .after = after};
    ui_undo_push(ui, u);
}

uint8_t *ui_cell_field(st3_cell_t *c, int field) {
    switch (field) {
    case 0: return &c->note;
    case 1: return &c->ins;
    case 2: return &c->vol;
    case 3: return &c->cmd;
    case 4: return &c->info;
    default: return &c->note;
    }
}

void ui_apply_undo(st3_doc_t *doc, ui_t *ui, bool redo) {
    if (!redo && ui->undo_pos <= 0) return;
    if (redo && ui->undo_pos >= ui->undo_len) return;
    undo_t *u = redo ? &ui->undo[ui->undo_pos++] : &ui->undo[--ui->undo_pos];
    int val = redo ? u->after : u->before;
    if (u->kind == U_CELL) {
        st3_cell_t *c = st3_doc_cell(doc, u->a, u->b, u->c);
        if (!c) return;
        *ui_cell_field(c, u->d) = (uint8_t)val;
        ui->cur_pat = u->a;
        ui->cur_row = u->b;
        ui->cur_ch = u->c;
        ui->cur_field = u->d;
    } else if (u->kind == U_ORDER) {
        if (u->a >= 0 && u->a < doc->ord_num) {
            doc->orders[u->a] = (uint8_t)val;
            ui->ord_row = u->a;
            ui->page = UI_PAGE_ORDERS;
        }
    } else if (u->kind == U_GLOB) {
        if (u->a == 0) doc->init_speed = (uint8_t)val;
        else if (u->a == 1) doc->init_tempo = (uint8_t)val;
        else if (u->a == 2) doc->global_vol = (uint8_t)val;
        st3_doc_set_header(doc);
    }
    doc->dirty = true;
}

void ui_cell_text(const st3_cell_t *c, char out[14]) {
    /* "C-4 01 20 A08" => 13 chars + NUL */
    static const char *notes[] = {"C-", "C#", "D-", "D#", "E-", "F-", "F#", "G-", "G#", "A-", "A#", "B-"};
    if (!c || c->note == ST3DOC_NOTE_NONE) {
        out[0] = '.'; out[1] = '.'; out[2] = '.';
    } else if (c->note == ST3DOC_NOTE_CUT) {
        out[0] = '^'; out[1] = '^'; out[2] = '^';
    } else {
        int sem = (c->note & 0xF);
        int oct = (c->note >> 4);
        if (sem >= 0 && sem <= 11 && oct <= 9) {
            out[0] = notes[sem][0];
            out[1] = notes[sem][1];
            out[2] = (char)('0' + oct);
        } else {
            out[0] = '?'; out[1] = '?'; out[2] = '?';
        }
    }
    out[3] = ' ';
    if (c && c->ins) snprintf(out + 4, 3, "%02X", c->ins);
    else { out[4] = '.'; out[5] = '.'; }
    out[6] = ' ';
    if (c && c->vol != ST3DOC_VOL_NONE) snprintf(out + 7, 3, "%02X", c->vol);
    else { out[7] = '.'; out[8] = '.'; }
    out[9] = ' ';
    if (c && (c->cmd || c->info)) {
        char cc = c->cmd ? (char)('@' + c->cmd) : '.';
        out[10] = cc;
        snprintf(out + 11, 3, "%02X", c->info);
    } else {
        out[10] = '.'; out[11] = '.'; out[12] = '.';
    }
    out[13] = 0;
}

int ui_hex_nibble(SDL_Keycode k, SDL_Keymod mod) {
    (void)mod;
    if (k >= SDLK_0 && k <= SDLK_9) return k - SDLK_0;
    if (k >= SDLK_a && k <= SDLK_f) return 10 + k - SDLK_a;
    return -1;
}

/* Basic ST3-like qwerty note entry: returns S3M note byte (hi=oct, lo=0..11), ST3DOC_NOTE_NONE=no */
uint8_t ui_note_key(SDL_Keycode k, int base_oct) {
    int sem = -1;
    switch (k) {
    case SDLK_z: sem = 0; break; case SDLK_s: sem = 1; break; case SDLK_x: sem = 2; break; case SDLK_d: sem = 3; break;
    case SDLK_c: sem = 4; break; case SDLK_v: sem = 5; break; case SDLK_g: sem = 6; break; case SDLK_b: sem = 7; break;
    case SDLK_h: sem = 8; break; case SDLK_n: sem = 9; break; case SDLK_j: sem = 10; break; case SDLK_m: sem = 11; break;
    case SDLK_q: sem = 12; break; case SDLK_2: sem = 13; break; case SDLK_w: sem = 14; break; case SDLK_3: sem = 15; break;
    case SDLK_e: sem = 16; break; case SDLK_r: sem = 17; break; case SDLK_5: sem = 18; break; case SDLK_t: sem = 19; break;
    case SDLK_6: sem = 20; break; case SDLK_y: sem = 21; break; case SDLK_7: sem = 22; break; case SDLK_u: sem = 23; break;
    case SDLK_i: sem = 24; break; case SDLK_9: sem = 25; break; case SDLK_o: sem = 26; break; case SDLK_0: sem = 27; break;
    case SDLK_p: sem = 28; break;
    default: return ST3DOC_NOTE_NONE;
    }
    int n = base_oct * 12 + sem;
    int oct = n / 12;
    int s = n % 12;
    if (oct < 0) oct = 0;
    if (oct > 7) oct = 7;
    return (uint8_t)((oct << 4) | s);
}

void ui_edit_cell(st3_doc_t *doc, ui_t *ui, int nibble, bool high) {
    st3_cell_t *c = st3_doc_cell(doc, ui->cur_pat, ui->cur_row, ui->cur_ch);
    if (!c) return;
    uint8_t *f = ui_cell_field(c, ui->cur_field);
    uint8_t before = *f;
    uint8_t base = (ui->cur_field == 2 && before == ST3DOC_VOL_NONE) ? 0u : before;
    uint8_t after;
    if (high) after = (uint8_t)((base & 0x0F) | ((nibble & 0xF) << 4));
    else after = (uint8_t)((base & 0xF0) | (nibble & 0xF));
    if (ui->cur_field == 2 && after > 64) after = 64;
    if (before == after) return;
    ui_undo_push_cell(ui, ui->cur_pat, ui->cur_row, ui->cur_ch, ui->cur_field, before, after);
    *f = after;
    doc->dirty = true;
}
