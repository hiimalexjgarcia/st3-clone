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
    st3_config_defaults(&ui->cfg);
    ui->cur_ins = 1;
    ui->base_oct = 4;
    ui->edit_step = 1;
    ui->beat_rows = 4;
    ui->edit_mask = UI_EDIT_MASK_INS;
    ui->last_vol = ST3DOC_VOL_NONE;
    ui->hex_high = true;
}

void ui_reset_for_module(ui_t *ui) {
    ui->cur_pat = 0;
    ui->cur_row = 0;
    ui->cur_ch = 0;
    ui->cur_field = 0;
    ui->top_row = 0;
    ui->pat_left_ch = 0;
    ui->stat_count = 0;
    ui->poly_mask = 0;
    ui->last_vol = ST3DOC_VOL_NONE;
    ui->last_cmd = 0;
    ui->last_info = 0;
    ui->ord_row = 0;
    ui->f1_zone = F1_ZONE_ORDERS;
    ui->f1_ch_row = 0;
    ui->f1_ch_pan = false;
    ui->f1_var_row = 0;
    ui->mod_edit_mode = false;
    ui->ins_row = 0;
    ui->cur_ins = 1;
    ui->ins_field = 0;
    ui->f3_zone = F3_ZONE_LIST;
    ui->f3_col = F3_COL_NAME;
    ui->f3_tm_ch = 0;
    ui->f3_text_view = false;
    ui->f3_text_scroll = 0;
    ui->f4_return_to_f3 = false;
    ui->undo_len = 0;
    ui->undo_pos = 0;
    ui->mark_set = false;
    ui->blk_active = false;
    ui->length_modal_open = false;
    ui->confirm_kind = UI_CONFIRM_NONE;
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

int ui_apply_undo(st3_doc_t *doc, ui_t *ui, bool redo) {
    if (!redo && ui->undo_pos <= 0) return -1;
    if (redo && ui->undo_pos >= ui->undo_len) return -1;
    undo_t *u = redo ? &ui->undo[ui->undo_pos++] : &ui->undo[--ui->undo_pos];
    int val = redo ? u->after : u->before;
    if (u->kind == U_CELL) {
        st3_cell_t *c = st3_doc_cell(doc, u->a, u->b, u->c);
        if (!c) return -1;
        *ui_cell_field(c, u->d) = (uint8_t)val;
        ui->cur_pat = u->a;
        ui->cur_row = u->b;
        ui->cur_ch = u->c;
        ui->cur_field = u->d;
        ui_sync_pattern_scroll(ui);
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
    return (int)u->kind;
}

void ui_cell_text(const st3_cell_t *c, char out[14]) {
    /* "C-4 01 20 A08" => 13 chars + NUL */
    static const char *notes[] = {"C-", "C#", "D-", "D#", "E-", "F-", "F#", "G-", "G#", "A-", "A#", "B-"};
    if (!c || c->note == ST3DOC_NOTE_NONE) {
        out[0] = '.'; out[1] = '.'; out[2] = '.';
    } else if (c->note == ST3DOC_NOTE_CUT) {
        out[0] = '^'; out[1] = '^'; out[2] = '.';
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
        out[10] = '.'; out[11] = '0'; out[12] = '0';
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

static void block_bounds(const ui_t *ui, int *r0, int *r1, int *c0, int *c1) {
    int a_r = ui->blk_r0, b_r = ui->blk_r1;
    int a_c = ui->blk_c0, b_c = ui->blk_c1;
    if (a_r > b_r) { int t = a_r; a_r = b_r; b_r = t; }
    if (a_c > b_c) { int t = a_c; a_c = b_c; b_c = t; }
    if (a_r < 0) a_r = 0;
    if (b_r > 63) b_r = 63;
    if (a_c < 0) a_c = 0;
    if (b_c > 31) b_c = 31;
    *r0 = a_r; *r1 = b_r;
    *c0 = a_c; *c1 = b_c;
}

void ui_block_begin(ui_t *ui) {
    if (!ui) return;
    if (!ui->blk_active || ui->blk_pat != ui->cur_pat) {
        ui->blk_active = true;
        ui->blk_pat = ui->cur_pat;
        ui->blk_r0 = ui->blk_r1 = ui->cur_row;
        ui->blk_c0 = ui->blk_c1 = ui->cur_ch;
    } else {
        ui->blk_r0 = ui->cur_row;
        ui->blk_c0 = ui->cur_ch;
    }
}

void ui_block_end(ui_t *ui) {
    if (!ui) return;
    if (!ui->blk_active || ui->blk_pat != ui->cur_pat) {
        ui->blk_active = true;
        ui->blk_pat = ui->cur_pat;
        ui->blk_r0 = ui->blk_r1 = ui->cur_row;
        ui->blk_c0 = ui->blk_c1 = ui->cur_ch;
    } else {
        ui->blk_r1 = ui->cur_row;
        ui->blk_c1 = ui->cur_ch;
    }
}

void ui_block_unmark(ui_t *ui) {
    if (ui) ui->blk_active = false;
}

bool ui_block_contains(const ui_t *ui, int pat, int row, int ch) {
    if (!ui || !ui->blk_active || ui->blk_pat != pat) return false;
    int r0, r1, c0, c1;
    block_bounds(ui, &r0, &r1, &c0, &c1);
    return row >= r0 && row <= r1 && ch >= c0 && ch <= c1;
}

static void push_cell_diff_undo(ui_t *ui, int pat, int row, int ch,
                                const st3_cell_t *before, const st3_cell_t *after) {
    if (before->note != after->note) ui_undo_push_cell(ui, pat, row, ch, 0, before->note, after->note);
    if (before->ins != after->ins) ui_undo_push_cell(ui, pat, row, ch, 1, before->ins, after->ins);
    if (before->vol != after->vol) ui_undo_push_cell(ui, pat, row, ch, 2, before->vol, after->vol);
    if (before->cmd != after->cmd) ui_undo_push_cell(ui, pat, row, ch, 3, before->cmd, after->cmd);
    if (before->info != after->info) ui_undo_push_cell(ui, pat, row, ch, 4, before->info, after->info);
}

int ui_block_copy(const st3_doc_t *doc, ui_t *ui) {
    if (!doc || !ui || !doc->patterns || ui->cur_pat < 0 || ui->cur_pat >= doc->pat_num) return -1;
    int r0, r1, c0, c1;
    if (ui->blk_active && ui->blk_pat == ui->cur_pat) {
        block_bounds(ui, &r0, &r1, &c0, &c1);
    } else {
        r0 = r1 = ui->cur_row;
        c0 = c1 = ui->cur_ch;
    }
    int rows = r1 - r0 + 1;
    int cols = c1 - c0 + 1;
    if (rows <= 0 || cols <= 0 || rows > 64 || cols > 32) return -1;
    int idx = 0;
    for (int r = r0; r <= r1; r++) {
        for (int c = c0; c <= c1; c++) {
            const st3_cell_t *src = st3_doc_cell((st3_doc_t *)doc, ui->cur_pat, r, c);
            if (!src) return -1;
            ui->clip[idx++] = *src;
        }
    }
    ui->clip_valid = true;
    ui->clip_rows = rows;
    ui->clip_cols = cols;
    return idx;
}

int ui_block_paste(st3_doc_t *doc, ui_t *ui, bool mix_only) {
    if (!doc || !ui || !ui->clip_valid || !doc->patterns) return -1;
    if (ui->cur_pat < 0 || ui->cur_pat >= doc->pat_num) return -1;
    int changed = 0;
    for (int dr = 0; dr < ui->clip_rows; dr++) {
        int r = ui->cur_row + dr;
        if (r >= 64) break;
        for (int dc = 0; dc < ui->clip_cols; dc++) {
            int ch = ui->cur_ch + dc;
            if (ch >= 32) break;
            st3_cell_t *dst = st3_doc_cell(doc, ui->cur_pat, r, ch);
            if (!dst) continue;
            st3_cell_t src = ui->clip[dr * ui->clip_cols + dc];
            st3_cell_t before = *dst;
            st3_cell_t after = before;
            if (mix_only) {
                if (after.note == ST3DOC_NOTE_NONE && src.note != ST3DOC_NOTE_NONE) after.note = src.note;
                if (after.ins == 0 && src.ins != 0) after.ins = src.ins;
                if (after.vol == ST3DOC_VOL_NONE && src.vol != ST3DOC_VOL_NONE) after.vol = src.vol;
                if (after.cmd == 0 && src.cmd != 0) after.cmd = src.cmd;
                if (after.info == 0 && src.info != 0) after.info = src.info;
            } else {
                after = src;
            }
            if (memcmp(&before, &after, sizeof(before)) != 0) {
                push_cell_diff_undo(ui, ui->cur_pat, r, ch, &before, &after);
                *dst = after;
                changed++;
            }
        }
    }
    if (changed > 0) doc->dirty = true;
    return changed;
}

int ui_block_clear(st3_doc_t *doc, ui_t *ui) {
    if (!doc || !ui || !doc->patterns || ui->cur_pat < 0 || ui->cur_pat >= doc->pat_num) return -1;
    int r0, r1, c0, c1;
    if (ui->blk_active && ui->blk_pat == ui->cur_pat) {
        block_bounds(ui, &r0, &r1, &c0, &c1);
    } else {
        r0 = r1 = ui->cur_row;
        c0 = c1 = ui->cur_ch;
    }
    st3_cell_t empty = {
        .note = ST3DOC_NOTE_NONE,
        .ins = 0,
        .vol = ST3DOC_VOL_NONE,
        .cmd = 0,
        .info = 0,
    };
    int changed = 0;
    for (int r = r0; r <= r1; r++) {
        for (int ch = c0; ch <= c1; ch++) {
            st3_cell_t *dst = st3_doc_cell(doc, ui->cur_pat, r, ch);
            if (!dst) continue;
            st3_cell_t before = *dst;
            if (memcmp(&before, &empty, sizeof(before)) != 0) {
                push_cell_diff_undo(ui, ui->cur_pat, r, ch, &before, &empty);
                *dst = empty;
                changed++;
            }
        }
    }
    if (changed > 0) doc->dirty = true;
    return changed;
}

int ui_block_transpose(st3_doc_t *doc, ui_t *ui, int semitones) {
    if (!doc || !ui || !doc->patterns || ui->cur_pat < 0 || ui->cur_pat >= doc->pat_num) return -1;
    int r0, r1, c0, c1;
    if (ui->blk_active && ui->blk_pat == ui->cur_pat) {
        block_bounds(ui, &r0, &r1, &c0, &c1);
    } else {
        r0 = r1 = ui->cur_row;
        c0 = c1 = ui->cur_ch;
    }
    int changed = 0;
    for (int r = r0; r <= r1; r++) {
        for (int ch = c0; ch <= c1; ch++) {
            st3_cell_t *dst = st3_doc_cell(doc, ui->cur_pat, r, ch);
            if (!dst) continue;
            uint8_t n = dst->note;
            if (n == ST3DOC_NOTE_NONE || n == ST3DOC_NOTE_CUT) continue;
            int oct = (int)(n >> 4);
            int sem = (int)(n & 0x0Fu);
            if (sem > 11 || oct > 9) continue;
            int linear = oct * 12 + sem + semitones;
            if (linear < 0) linear = 0;
            if (linear > 95) linear = 95; /* B-7 */
            uint8_t after = (uint8_t)(((linear / 12) << 4) | (linear % 12));
            if (after != n) {
                ui_undo_push_cell(ui, ui->cur_pat, r, ch, 0, n, after);
                dst->note = after;
                changed++;
            }
        }
    }
    if (changed > 0) doc->dirty = true;
    return changed;
}

void ui_sync_pattern_scroll(ui_t *ui) {
    if (!ui) return;
    int vis = 5 - ui->stat_count;
    if (vis < 1) vis = 1;
    if (vis > 5) vis = 5;
    if (ui->cur_ch < ui->pat_left_ch) ui->pat_left_ch = ui->cur_ch;
    if (ui->cur_ch >= ui->pat_left_ch + vis) ui->pat_left_ch = ui->cur_ch - vis + 1;
    if (ui->pat_left_ch < 0) ui->pat_left_ch = 0;
    if (ui->pat_left_ch > 32 - vis) ui->pat_left_ch = 32 - vis;
}

int ui_toggle_stationary(ui_t *ui) {
    if (!ui) return -1;
    for (int i = 0; i < ui->stat_count; i++) {
        if (ui->stat_ch[i] == ui->cur_ch) {
            for (int j = i; j + 1 < ui->stat_count; j++) {
                ui->stat_ch[j] = ui->stat_ch[j + 1];
            }
            ui->stat_count--;
            ui_sync_pattern_scroll(ui);
            return 0;
        }
    }
    if (ui->stat_count >= 4) return -1;
    ui->stat_ch[ui->stat_count++] = ui->cur_ch;
    ui_sync_pattern_scroll(ui);
    return 1;
}

void ui_reset_stationary(ui_t *ui) {
    if (!ui) return;
    ui->stat_count = 0;
    ui_sync_pattern_scroll(ui);
}

uint8_t ui_cell_mod_warn(const st3_cell_t *c) {
    if (!c) return 0u;
    uint8_t warn = 0u;
    if (c->note != ST3DOC_NOTE_NONE && c->note != ST3DOC_NOTE_CUT) {
        uint8_t oct = (uint8_t)(c->note >> 4);
        uint8_t sem = (uint8_t)(c->note & 0x0Fu);
        if (oct < 3u || oct > 5u || sem > 11u) warn |= UI_MOD_WARN_NOTE;
    }
    if (c->ins > 31u) warn |= UI_MOD_WARN_INS;
    if (c->vol != ST3DOC_VOL_NONE && c->cmd != 0u) warn |= UI_MOD_WARN_VOL;
    if (c->cmd != 0u) {
        if (((c->cmd == 5u || c->cmd == 6u) && ((c->info & 0xF0u) == 0xE0u)) ||
            (c->cmd == 9u) ||
            (c->cmd == 17u && ((c->info & 0xF0u) != 0u)) ||
            (c->cmd == 20u && c->info < 0x20u) ||
            (c->cmd == 21u) ||
            (c->cmd == 22u)) {
            warn |= UI_MOD_WARN_CMD;
        }
    }
    return warn;
}

uint8_t ui_parse_note_text(const char *s) {
    if (!s) return ST3DOC_NOTE_NONE;
    while (*s == ' ' || *s == '\t') s++;
    char ch = *s++;
    int sem = -1;
    if (ch >= 'a' && ch <= 'z') ch = (char)(ch - 'a' + 'A');
    switch (ch) {
    case 'C': sem = 0; break;
    case 'D': sem = 2; break;
    case 'E': sem = 4; break;
    case 'F': sem = 5; break;
    case 'G': sem = 7; break;
    case 'A': sem = 9; break;
    case 'B': sem = 11; break;
    default: return ST3DOC_NOTE_NONE;
    }
    if (*s == '#') {
        if (sem == 4 || sem == 11) return ST3DOC_NOTE_NONE;
        sem++;
        s++;
    } else if (*s == '-') {
        s++;
    }
    if (*s < '0' || *s > '7') return ST3DOC_NOTE_NONE;
    int oct = *s++ - '0';
    while (*s == ' ' || *s == '\t') s++;
    if (*s != '\0') return ST3DOC_NOTE_NONE;
    return (uint8_t)((oct << 4) | sem);
}

int ui_adlib_param_get(const uint8_t d[12], int field) {
    if (!d || field < 1 || field > 26) return 0;
    if (field == 1) return (int)(d[10] & 1u);
    if (field == 2) return (int)((d[10] >> 1) & 7u);
    int op = (field - 3) & 1;
    int row = (field - 3) / 2;
    switch (row) {
    case 0: return (int)((d[4 + op] >> 4) & 0x0Fu);
    case 1: return (int)(d[4 + op] & 0x0Fu);
    case 2: return 15 - (int)((d[6 + op] >> 4) & 0x0Fu);
    case 3: return (int)(d[6 + op] & 0x0Fu);
    case 4: return 63 - (int)(d[2 + op] & 0x3Fu);
    case 5: return (int)(((d[2 + op] >> 7) & 1u) | ((d[2 + op] >> 5) & 2u));
    case 6: return (int)(d[0 + op] & 0x0Fu);
    case 7: return (int)(d[8 + op] & 0x03u);
    case 8: return (int)((d[0 + op] >> 4) & 1u);
    case 9: return (int)((d[0 + op] >> 5) & 1u);
    case 10: return (int)((d[0 + op] >> 6) & 1u);
    case 11: return (int)((d[0 + op] >> 7) & 1u);
    default: return 0;
    }
}

void ui_adlib_param_adjust(uint8_t d[12], int field, int delta) {
    if (!d || field < 1 || field > 26) return;
    int v = ui_adlib_param_get(d, field) + delta;
    if (field == 1) {
        if (v < 0) v = 1;
        if (v > 1) v = 0;
        d[10] = (uint8_t)((d[10] & ~1u) | (uint8_t)v);
        return;
    }
    if (field == 2) {
        if (v < 0) v = 0;
        if (v > 7) v = 7;
        d[10] = (uint8_t)((d[10] & ~0x0Eu) | (uint8_t)(v << 1));
        return;
    }
    int op = (field - 3) & 1;
    int row = (field - 3) / 2;
    switch (row) {
    case 0:
        if (v < 0) v = 0;
        if (v > 15) v = 15;
        d[4 + op] = (uint8_t)((d[4 + op] & 0x0Fu) | (uint8_t)(v << 4));
        break;
    case 1:
        if (v < 0) v = 0;
        if (v > 15) v = 15;
        d[4 + op] = (uint8_t)((d[4 + op] & 0xF0u) | (uint8_t)v);
        break;
    case 2:
        if (v < 0) v = 0;
        if (v > 15) v = 15;
        d[6 + op] = (uint8_t)((d[6 + op] & 0x0Fu) | (uint8_t)((15 - v) << 4));
        break;
    case 3:
        if (v < 0) v = 0;
        if (v > 15) v = 15;
        d[6 + op] = (uint8_t)((d[6 + op] & 0xF0u) | (uint8_t)v);
        break;
    case 4:
        if (v < 0) v = 0;
        if (v > 63) v = 63;
        d[2 + op] = (uint8_t)((d[2 + op] & 0xC0u) | (uint8_t)(63 - v));
        break;
    case 5:
        if (v < 0) v = 0;
        if (v > 3) v = 3;
        d[2 + op] = (uint8_t)((d[2 + op] & 0x3Fu) | (uint8_t)(((v & 1) << 7) | ((v & 2) << 5)));
        break;
    case 6:
        if (v < 0) v = 0;
        if (v > 15) v = 15;
        d[0 + op] = (uint8_t)((d[0 + op] & 0xF0u) | (uint8_t)v);
        break;
    case 7:
        if (v < 0) v = 0;
        if (v > 3) v = 3;
        d[8 + op] = (uint8_t)((d[8 + op] & 0xFCu) | (uint8_t)v);
        break;
    case 8:
        v = (v & 1);
        d[0 + op] = (uint8_t)((d[0 + op] & ~0x10u) | (uint8_t)(v << 4));
        break;
    case 9:
        v = (v & 1);
        d[0 + op] = (uint8_t)((d[0 + op] & ~0x20u) | (uint8_t)(v << 5));
        break;
    case 10:
        v = (v & 1);
        d[0 + op] = (uint8_t)((d[0 + op] & ~0x40u) | (uint8_t)(v << 6));
        break;
    case 11:
        v = (v & 1);
        d[0 + op] = (uint8_t)((d[0 + op] & ~0x80u) | (uint8_t)(v << 7));
        break;
    default:
        break;
    }
}
