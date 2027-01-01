#include "app/ui_state.h"

#include <stdio.h>
#include <stdlib.h>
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
    ui->last_note = 0x40;
    ui->last_vol = ST3DOC_VOL_NONE;
    ui->chord_idx = -1;
    ui->info_eq_channels = 8;
    ui->info_bottom_mode = UI_INFO_BOTTOM_NONE;
    ui->info_ch_scroll = 0;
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
    ui->last_note = 0x40;
    ui->last_vol = ST3DOC_VOL_NONE;
    ui->last_cmd = 0;
    ui->last_info = 0;
    ui->chord_idx = -1;
    ui->alt_repeat_key = 0;
    ui->clip_whole_ch = false;
    ui->clip_whole_pat = false;
    ui->pat_snap_valid = false;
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
    ui->info_ch_scroll = 0;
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

int ui_active_order_count(const st3_doc_t *doc) {
    if (!doc) return 0;
    int n = 0;
    for (int i = 0; i < doc->ord_num; i++) {
        if (doc->orders[i] == 255u) break;
        n++;
    }
    return n;
}

const char *ui_path_basename(const char *path) {
    if (!path || !path[0]) return "";
    const char *base = path;
    for (const char *p = path; *p; p++) {
        if (*p == '/' || *p == '\\') base = p + 1;
    }
    return base;
}

void ui_note_text(uint8_t note, char out[4]) {
    static const char *NOTES[12] = {"C-", "C#", "D-", "D#", "E-", "F-", "F#", "G-", "G#", "A-", "A#", "B-"};
    if (note == ST3DOC_NOTE_NONE) {
        out[0] = '.'; out[1] = '.'; out[2] = '.'; out[3] = '\0';
        return;
    }
    if (note == ST3DOC_NOTE_CUT) {
        out[0] = '^'; out[1] = '^'; out[2] = '.'; out[3] = '\0';
        return;
    }
    int sem = (int)(note & 0x0Fu);
    int oct = (int)(note >> 4);
    if (sem >= 0 && sem < 12 && oct <= 9) {
        out[0] = NOTES[sem][0];
        out[1] = NOTES[sem][1];
        out[2] = (char)('0' + oct);
    } else {
        out[0] = '?'; out[1] = '?'; out[2] = '?';
    }
    out[3] = '\0';
}

void ui_cell_text(const st3_cell_t *c, char out[14]) {
    /* "C-4 01 20 A08" => 13 chars + NUL */
    char nb[4];
    ui_note_text(c ? c->note : ST3DOC_NOTE_NONE, nb);
    out[0] = nb[0]; out[1] = nb[1]; out[2] = nb[2];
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

uint32_t ui_chord_channel_mask(const ui_t *ui) {
    if (!ui) return 1u;
    int base = (ui->cur_ch >= 0 && ui->cur_ch < 32) ? ui->cur_ch : 0;
    if (ui->chord_idx < 0 || ui->chord_idx >= ST3_CHORD_COUNT) return (1u << base);
    const st3_chord_t *ch = &ui->cfg.chords[ui->chord_idx];
    uint32_t mask = 0;
    for (int j = 0; j < ST3_CHORD_NOTES; j++) {
        if (ch->notes[j] >= 0 && base + j < 32) {
            mask |= (1u << (base + j));
        }
    }
    return mask ? mask : (1u << base);
}

int ui_default_note_ins_key(SDL_Keycode k) {
    switch (k) {
    case SDLK_q: return 1;  case SDLK_w: return 2;  case SDLK_e: return 3;  case SDLK_r: return 4;
    case SDLK_t: return 5;  case SDLK_y: return 6;  case SDLK_u: return 7;  case SDLK_i: return 8;
    case SDLK_o: return 9;  case SDLK_p: return 10;
    case SDLK_a: return 11; case SDLK_s: return 12; case SDLK_d: return 13; case SDLK_f: return 14;
    case SDLK_g: return 15; case SDLK_h: return 16; case SDLK_j: return 17; case SDLK_k: return 18;
    case SDLK_l: return 19;
    default: return 0;
    }
}

int ui_chord_select_key(SDL_Keycode k) {
    switch (k) {
    case SDLK_z: return 0;
    case SDLK_x: return 1;
    case SDLK_c: return 2;
    case SDLK_v: return 3;
    case SDLK_b: return 4;
    case SDLK_n: return 5;
    case SDLK_m: return 6;
    default: return -1;
    }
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

ui_inline_field_t ui_inline_field(const st3_doc_t *doc, const ui_t *ui) {
    if (!ui) return UI_INLINE_NONE;
    if (ui->confirm_kind != UI_CONFIRM_NONE || ui->length_modal_open ||
        ui->input_active || ui->file_dialog.open || ui->menu_open) {
        return UI_INLINE_NONE;
    }
    switch (ui->page) {
    case UI_PAGE_INSTRUMENTS:
        if (ui->f3_text_view || !doc || !doc->data) return UI_INLINE_NONE;
        if (ui->f3_zone == F3_ZONE_LIST && ui->f3_col == F3_COL_NAME) {
            return UI_INLINE_F3_NAME;
        }
        if (ui->f3_zone == F3_ZONE_SUBWIN && ui->ins_field == 0) {
            int sel = ui->ins_row + 1;
            if (sel >= 1 && sel <= (int)doc->ins_num && st3_doc_instrument_type(doc, sel) > 0) {
                return UI_INLINE_F3_FILENAME;
            }
        }
        return UI_INLINE_NONE;
    case UI_PAGE_ORDERS:
        if (ui->f1_zone == F1_ZONE_SONG && doc && doc->data) {
            return UI_INLINE_F1_SONG;
        }
        return UI_INLINE_NONE;
    case UI_PAGE_SETUP:
        if (ui->setup_zone == SETUP_ZONE_DIRS) {
            return (ui->setup_dir_row == 0) ? UI_INLINE_SETUP_INS_DIR : UI_INLINE_SETUP_SONG_DIR;
        }
        if (ui->setup_zone == SETUP_ZONE_CHORDS && ui->setup_chord_col == 0) {
            return UI_INLINE_SETUP_CHORD_NAME;
        }
        return UI_INLINE_NONE;
    default:
        return UI_INLINE_NONE;
    }
}
