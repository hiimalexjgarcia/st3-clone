#include "app/ui_input.h"

#include <stdio.h>
#include <string.h>

#include "engine/st3_engine.h"

static void prompt_open(ui_t *ui, int kind, int ins, const char *prompt, const char *initial) {
    ui->input_active = true;
    ui->input_skip_text = true;
    ui->input_kind = kind;
    ui->input_ins = ins;
    snprintf(ui->input_prompt, sizeof(ui->input_prompt), "%s", prompt ? prompt : "");
    snprintf(ui->input_buf, sizeof(ui->input_buf), "%s", initial ? initial : "");
    SDL_StartTextInput();
}

static void prompt_close(ui_t *ui) {
    ui->input_active = false;
    ui->input_skip_text = false;
    ui->input_buf[0] = '\0';
    SDL_StopTextInput();
}

static void reload_engine_preserve(st3_doc_t *doc, bool preserve_pos) {
    if (!doc) return;
    st3_engine_state_t st;
    st3_engine_get_state(&st);
    int ord = st.order, row = st.row;
    bool playing = st.playing;
    if (st3_doc_write_back(doc) != 0) return;
    if (st3_engine_load_s3m_mem(doc->data, doc->len) != 0) return;
    if (preserve_pos && doc->pat_num > 0) {
        if (playing) st3_engine_play_at(ord, row);
        else st3_engine_goto(ord, row);
    }
}

static void reload_engine(st3_doc_t *doc) {
    reload_engine_preserve(doc, true);
}

static void save_and_reload(st3_doc_t *doc, const char *path) {
    if (!doc || !doc->data || !path) return;
    st3_engine_state_t st;
    st3_engine_get_state(&st);
    int ord = st.order, row = st.row;
    bool playing = st.playing;
    if (st3_doc_save_file(doc, path) == 0 && st3_engine_load_s3m_mem(doc->data, doc->len) == 0) {
        if (playing) st3_engine_play_at(ord, row);
        else st3_engine_goto(ord, row);
    }
}

static void handle_text_input(const SDL_Event *e, ui_t *ui) {
    if (!ui->input_active || ui->input_skip_text) return;
    size_t max_len = (ui->input_kind == 2 || ui->input_kind == 3) ? 28u : (sizeof(ui->input_buf) - 1u);
    size_t L = strlen(ui->input_buf);
    for (const char *p = e->text.text; *p && L < max_len; p++) {
        unsigned char ch = (unsigned char)*p;
        if (ch >= 0x20 && ch <= 0x7E) ui->input_buf[L++] = (char)ch;
    }
    ui->input_buf[L] = '\0';
}

static void handle_prompt_key(SDL_Keycode k, st3_doc_t *doc, ui_t *ui,
                              char *module_path_buf, size_t module_path_cap,
                              const char **module_path) {
    if (k == SDLK_ESCAPE) {
        prompt_close(ui);
        return;
    }
    if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
        int kind = ui->input_kind;
        int ins = ui->input_ins;
        char val[256];
        snprintf(val, sizeof(val), "%s", ui->input_buf);
        prompt_close(ui);
        if (kind == 1 && doc->data) { /* saveas */
            save_and_reload(doc, val);
        } else if (kind == 2 && doc->data) {
            memset(doc->name, 0, sizeof(doc->name));
            snprintf(doc->name, sizeof(doc->name), "%.28s", val);
            st3_doc_set_header(doc);
        } else if (kind == 3 && doc->data) {
            st3_doc_set_instrument_name(doc, ins, val);
        } else if (kind == 4) {
            if (val[0]) {
                st3_doc_t nd = {0};
                if (st3_doc_load_file(&nd, val) == 0 && st3_engine_load_s3m_file(val) == 0) {
                    st3_doc_free(doc);
                    *doc = nd;
                    snprintf(module_path_buf, module_path_cap, "%s", val);
                    *module_path = module_path_buf;
                    ui_reset_for_module(ui);
                } else {
                    st3_doc_free(&nd);
                }
            }
        }
        return;
    }
    if (k == SDLK_BACKSPACE) {
        size_t L = strlen(ui->input_buf);
        if (L) ui->input_buf[L - 1] = 0;
    }
}

static void handle_menu_key(SDL_Keycode k, st3_doc_t *doc, ui_t *ui, bool *running) {
    if (k == SDLK_ESCAPE) { ui->menu_open = false; return; }
    if (k == SDLK_UP) { ui->menu_sel = (ui->menu_sel + 2) % 3; return; }
    if (k == SDLK_DOWN) { ui->menu_sel = (ui->menu_sel + 1) % 3; return; }
    if (k == SDLK_l || (k == SDLK_RETURN && ui->menu_sel == 0)) {
        ui->menu_open = false;
        prompt_open(ui, 4, 0, "Load module", "");
        return;
    }
    if (k == SDLK_s || (k == SDLK_RETURN && ui->menu_sel == 1)) {
        ui->menu_open = false;
        if (doc->data) save_and_reload(doc, doc->path);
        return;
    }
    if (k == SDLK_q || (k == SDLK_RETURN && ui->menu_sel == 2)) {
        *running = false;
    }
}

static bool handle_global_ctrl_key(SDL_Keycode k, bool shift, st3_doc_t *doc, ui_t *ui,
                                   char *module_path_buf, size_t module_path_cap,
                                   const char **module_path) {
    if (k == SDLK_w) {
        if (doc->data) prompt_open(ui, 1, 0, "Save module as", doc->path[0] ? doc->path : "module.s3m");
        return true;
    }
    if (k == SDLK_r) {
        prompt_open(ui, 4, 0, "Load module", "");
        return true;
    }
    if (k == SDLK_n && !shift) {
        st3_doc_t nd = {0};
        if (st3_doc_new_empty(&nd) == 0) {
            st3_doc_free(doc);
            *doc = nd;
            st3_engine_load_s3m_mem(doc->data, doc->len);
            snprintf(module_path_buf, module_path_cap, "%s", "untitled.s3m");
            *module_path = module_path_buf;
            ui_reset_for_module(ui);
        }
        return true;
    }
    if (k == SDLK_n && shift) {
        if (doc->data) prompt_open(ui, 2, 0, "Song name", doc->name);
        return true;
    }
    if (k == SDLK_p) {
        if (doc->data) {
            int ords = 0;
            for (int i = 0; i < doc->ord_num; i++) {
                if (doc->orders[i] == 255) break;
                if (doc->orders[i] < 254) ords++;
            }
            int rows = ords * 64;
            int spd = doc->init_speed ? doc->init_speed : 6;
            int tmp = doc->init_tempo ? doc->init_tempo : 125;
            double sec = (tmp > 0) ? (rows * spd * 2.5 / tmp) : 0.0;
            char msg[128];
            snprintf(msg, sizeof(msg), "Approx length: %d orders, ~%02d:%02d", ords, (int)sec / 60, (int)sec % 60);
            fprintf(stderr, "%s\n", msg);
        }
        return true;
    }
    if (shift && k == SDLK_s) {
        if (doc->data) prompt_open(ui, 1, 0, "Save as", doc->path[0] ? doc->path : "module.s3m");
        return true;
    }
    if (k == SDLK_s) {
        if (doc->data) save_and_reload(doc, doc->path);
        return true;
    }
    if (k == SDLK_z && !shift) {
        ui_apply_undo(doc, ui, false);
        reload_engine(doc);
        return true;
    }
    if (k == SDLK_y || (shift && k == SDLK_z)) {
        ui_apply_undo(doc, ui, true);
        reload_engine(doc);
        return true;
    }
    return false;
}

static void handle_default_key(SDL_Keycode k, bool ctrl, bool shift, int nib, st3_doc_t *doc, ui_t *ui) {
    if ((ui->page == UI_PAGE_STATUS || ui->page == UI_PAGE_SETUP) && k >= SDLK_1 && k <= SDLK_8) {
        int idx = (int)(k - SDLK_1);
        const char *dn = st3_audio_device_name_at(idx);
        if (dn) {
            st3_audio_set_device(dn);
            st3_audio_reopen();
        }
        return;
    }

    if (ui->page == UI_PAGE_ORDERS && doc->data && !ctrl) {
        if ((k == SDLK_RETURN || k == SDLK_KP_ENTER) && ui->ord_row >= 0 && ui->ord_row < doc->ord_num) {
            uint8_t target = doc->orders[ui->ord_row];
            if (target < doc->pat_num) {
                ui->page = UI_PAGE_PATTERN;
                ui->cur_pat = target;
                ui->cur_row = 0;
                ui->top_row = 0;
                ui->hex_high = true;
            }
            return;
        }
        if (k == SDLK_s || k == SDLK_t || k == SDLK_g) {
            int kind = (k == SDLK_s) ? 0 : (k == SDLK_t) ? 1 : 2;
            uint8_t before = (kind == 0) ? doc->init_speed : (kind == 1) ? doc->init_tempo : doc->global_vol;
            int v = (int)before + (shift ? 1 : -1);
            if (kind == 0) { if (v < 1) v = 1; if (v > 255) v = 255; }
            else if (kind == 1) { if (v < 32) v = 32; if (v > 255) v = 255; }
            else { if (v < 0) v = 0; if (v > 64) v = 64; }
            if ((uint8_t)v != before) {
                undo_t u = {.kind = U_GLOB, .a = kind, .b = 0, .c = 0, .d = 0, .before = before, .after = (uint8_t)v};
                ui_undo_push(ui, u);
                if (kind == 0) doc->init_speed = (uint8_t)v;
                else if (kind == 1) doc->init_tempo = (uint8_t)v;
                else doc->global_vol = (uint8_t)v;
                st3_doc_set_header(doc);
                reload_engine(doc);
            }
            return;
        }
    }

    if (ui->page == UI_PAGE_INSTRUMENTS && doc->data && (k == SDLK_RETURN || k == SDLK_KP_ENTER)) {
        int ins = ui->ins_row + 1;
        if (ins >= 1 && ins <= doc->ins_num) {
            char prompt[64];
            snprintf(prompt, sizeof(prompt), "Ins %02d name", ins);
            prompt_open(ui, 3, ins, prompt, st3_doc_instrument_name(doc, ins));
        }
        return;
    }

    if (ui->page == UI_PAGE_ORDERS && doc->data && !ctrl && nib >= 0 && ui->ord_row < doc->ord_num) {
        uint8_t *ov = &doc->orders[ui->ord_row];
        uint8_t before = *ov;
        uint8_t after = ui->hex_high ? (uint8_t)((*ov & 0x0F) | ((nib & 0xF) << 4)) : (uint8_t)((*ov & 0xF0) | (nib & 0xF));
        if (before != after) {
            undo_t u = {.kind = U_ORDER, .a = ui->ord_row, .b = 0, .c = 0, .d = 0, .before = before, .after = after};
            ui_undo_push(ui, u);
            *ov = after;
            doc->dirty = true;
            reload_engine(doc);
        }
        ui->hex_high = !ui->hex_high;
        return;
    }

    if (ui->page == UI_PAGE_PATTERN && doc->data) {
        if (ui->cur_field == 0) {
            if (!ctrl) {
                uint8_t nk = ui_note_key(k, ui->base_oct);
                if (nk != ST3DOC_NOTE_NONE) {
                    st3_cell_t *c = st3_doc_cell(doc, ui->cur_pat, ui->cur_row, ui->cur_ch);
                    if (c) {
                        uint8_t before = c->note;
                        if (before != nk) {
                            ui_undo_push_cell(ui, ui->cur_pat, ui->cur_row, ui->cur_ch, 0, before, nk);
                            c->note = nk;
                            doc->dirty = true;
                            reload_engine(doc);
                        }
                    }
                    ui->cur_row = (ui->cur_row + ui->edit_step) % 64;
                } else if (k == SDLK_PERIOD) {
                    st3_cell_t *c = st3_doc_cell(doc, ui->cur_pat, ui->cur_row, ui->cur_ch);
                    if (c) {
                        uint8_t before = c->note;
                        if (before != ST3DOC_NOTE_CUT) {
                            ui_undo_push_cell(ui, ui->cur_pat, ui->cur_row, ui->cur_ch, 0, before, ST3DOC_NOTE_CUT);
                            c->note = ST3DOC_NOTE_CUT;
                            doc->dirty = true;
                            reload_engine(doc);
                        }
                    }
                    ui->cur_row = (ui->cur_row + ui->edit_step) % 64;
                }
            }
        } else if (ui->cur_field == 3) {
            if (!ctrl && k >= SDLK_a && k <= SDLK_z) {
                uint8_t cmd = (uint8_t)(k - SDLK_a + 1);
                st3_cell_t *c = st3_doc_cell(doc, ui->cur_pat, ui->cur_row, ui->cur_ch);
                if (c) {
                    uint8_t before = c->cmd;
                    if (before != cmd) {
                        ui_undo_push_cell(ui, ui->cur_pat, ui->cur_row, ui->cur_ch, 3, before, cmd);
                        c->cmd = cmd;
                        doc->dirty = true;
                        reload_engine(doc);
                    }
                }
                ui->cur_field = 4;
                ui->hex_high = true;
            }
        } else if (!ctrl && nib >= 0) {
            ui_edit_cell(doc, ui, nib, ui->hex_high);
            ui->hex_high = !ui->hex_high;
            if (ui->hex_high) reload_engine(doc);
        }
    }
}

static void handle_page_key(SDL_Keycode k, bool ctrl, bool shift, int nib, st3_doc_t *doc, ui_t *ui) {
    switch (k) {
    case SDLK_F1: ui->page = UI_PAGE_ORDERS; break;
    case SDLK_F2: ui->page = UI_PAGE_PATTERN; break;
    case SDLK_F3: ui->page = UI_PAGE_INSTRUMENTS; break;
    case SDLK_F4: ui->page = UI_PAGE_LIBRARY; break;
    case SDLK_F5:
        ui->page = UI_PAGE_INFO;
        {
            st3_engine_state_t t;
            st3_engine_get_state(&t);
            if (shift || !t.playing) st3_engine_play(0);
        }
        break;
    case SDLK_F6: {
        st3_engine_state_t t;
        st3_engine_get_state(&t);
        if (shift) st3_engine_play(t.order);
        else st3_engine_play(t.playing ? t.order : 0); /* MVP: plays from order; pattern-only play pending */
        break;
    }
    case SDLK_F7:
        if (shift) {
            if (ui->mark_set && ui->mark_row == ui->cur_row && ui->mark_pat == ui->cur_pat) ui->mark_set = false;
            else { ui->mark_row = ui->cur_row; ui->mark_pat = ui->cur_pat; ui->mark_set = true; }
        } else {
            st3_engine_state_t t;
            st3_engine_get_state(&t);
            int row = ui->mark_set ? ui->mark_row : ui->cur_row;
            st3_engine_play_at(t.order, row);
        }
        break;
    case SDLK_F8: st3_engine_stop(); break;
    case SDLK_F9: ui->page = shift ? UI_PAGE_SETUP : UI_PAGE_STATUS; break;
    case SDLK_F10: ui->page = UI_PAGE_HELP; break;
    case SDLK_SPACE: st3_engine_toggle_pause(); break;
    case SDLK_LEFT:
        if (ui->page == UI_PAGE_PATTERN) {
            if (ctrl) { if (doc->data && ui->cur_pat > 0) ui->cur_pat--; }
            else if (ui->cur_field > 0) ui->cur_field--;
            else if (ui->cur_ch > 0) { ui->cur_ch--; ui->cur_field = 4; }
            ui->hex_high = true;
        } else {
            st3_engine_state_t t;
            st3_engine_get_state(&t);
            st3_engine_goto(t.order > 0 ? t.order - 1 : 0, 0);
        }
        break;
    case SDLK_RIGHT:
        if (ui->page == UI_PAGE_PATTERN) {
            if (ctrl) { if (doc->data && ui->cur_pat + 1 < doc->pat_num) ui->cur_pat++; }
            else if (ui->cur_field < 4) ui->cur_field++;
            else if (ui->cur_ch < 31) { ui->cur_ch++; ui->cur_field = 0; }
            ui->hex_high = true;
        } else {
            st3_engine_state_t t;
            st3_engine_get_state(&t);
            st3_engine_goto(t.order + 1, 0);
        }
        break;
    case SDLK_LEFTBRACKET:
        if (ui->page == UI_PAGE_PATTERN && doc->data && ui->cur_pat > 0) { ui->cur_pat--; ui->hex_high = true; }
        break;
    case SDLK_RIGHTBRACKET:
        if (ui->page == UI_PAGE_PATTERN && doc->data && ui->cur_pat + 1 < doc->pat_num) { ui->cur_pat++; ui->hex_high = true; }
        break;
    case SDLK_UP:
        if (ui->page == UI_PAGE_ORDERS) { if (ui->ord_row > 0) ui->ord_row--; }
        else if (ui->page == UI_PAGE_INSTRUMENTS) { if (ui->ins_row > 0) ui->ins_row--; }
        else if (ui->cur_row > 0) ui->cur_row--;
        ui->hex_high = true;
        break;
    case SDLK_DOWN:
        if (ui->page == UI_PAGE_ORDERS) {
            int maxo = (doc->data && doc->ord_num > 0) ? (doc->ord_num - 1) : 0;
            if (ui->ord_row < maxo) ui->ord_row++;
        } else if (ui->page == UI_PAGE_INSTRUMENTS) {
            int maxi = (doc->data && doc->ins_num > 0) ? (doc->ins_num - 1) : 0;
            if (ui->ins_row < maxi) ui->ins_row++;
        } else if (ui->cur_row < 63) {
            ui->cur_row++;
        }
        ui->hex_high = true;
        break;
    case SDLK_PAGEUP:
        if (ui->page == UI_PAGE_ORDERS) ui->ord_row = ui->ord_row >= 16 ? ui->ord_row - 16 : 0;
        else if (ui->page == UI_PAGE_INSTRUMENTS) ui->ins_row = ui->ins_row >= 14 ? ui->ins_row - 14 : 0;
        else ui->cur_row = ui->cur_row >= 16 ? ui->cur_row - 16 : 0;
        ui->hex_high = true;
        break;
    case SDLK_PAGEDOWN:
        if (ui->page == UI_PAGE_ORDERS) {
            int maxo = (doc->data && doc->ord_num > 0) ? (doc->ord_num - 1) : 0;
            ui->ord_row = ui->ord_row + 16 <= maxo ? ui->ord_row + 16 : maxo;
        } else if (ui->page == UI_PAGE_INSTRUMENTS) {
            int maxi = (doc->data && doc->ins_num > 0) ? (doc->ins_num - 1) : 0;
            ui->ins_row = ui->ins_row + 14 <= maxi ? ui->ins_row + 14 : maxi;
        } else {
            ui->cur_row = ui->cur_row + 16 < 64 ? ui->cur_row + 16 : 63;
        }
        ui->hex_high = true;
        break;
    case SDLK_HOME:
        if (ui->page == UI_PAGE_PATTERN) ui->cur_row = 0;
        else if (ui->page == UI_PAGE_ORDERS) ui->ord_row = 0;
        else if (ui->page == UI_PAGE_INSTRUMENTS) ui->ins_row = 0;
        else st3_engine_goto(0, 0);
        ui->hex_high = true;
        break;
    case SDLK_END:
        if (ui->page == UI_PAGE_PATTERN) ui->cur_row = 63;
        else if (ui->page == UI_PAGE_ORDERS) ui->ord_row = (doc->data && doc->ord_num > 0) ? (doc->ord_num - 1) : 0;
        else if (ui->page == UI_PAGE_INSTRUMENTS) ui->ins_row = (doc->data && doc->ins_num > 0) ? (doc->ins_num - 1) : 0;
        ui->hex_high = true;
        break;
    case SDLK_TAB:
        ui->cur_ch = (ui->cur_ch + (shift ? -1 : 1) + 32) % 32;
        ui->hex_high = true;
        break;
    case SDLK_F11: if (ui->base_oct > 0) ui->base_oct--; break;
    case SDLK_F12: if (ui->base_oct < 7) ui->base_oct++; break;
    case SDLK_PLUS: case SDLK_KP_PLUS: case SDLK_EQUALS:
        if (ui->edit_step < 16) ui->edit_step++;
        break;
    case SDLK_MINUS: case SDLK_KP_MINUS:
        if (ui->edit_step > 0) ui->edit_step--;
        break;
    case SDLK_INSERT:
        if (ui->page == UI_PAGE_ORDERS && doc->data && doc->ord_num < ST3DOC_MAX_ORDERS) {
            int at = ui->ord_row < 0 ? 0 : ui->ord_row;
            if (at > doc->ord_num) at = doc->ord_num;
            for (int i = doc->ord_num; i > at; i--) doc->orders[i] = doc->orders[i - 1];
            doc->orders[at] = 0;
            doc->ord_num++;
            doc->dirty = true;
            reload_engine(doc);
        }
        break;
    case SDLK_DELETE:
        if (ui->page == UI_PAGE_ORDERS && doc->data && ui->ord_row < doc->ord_num && doc->ord_num > 1) {
            for (int i = ui->ord_row; i + 1 < doc->ord_num; i++) doc->orders[i] = doc->orders[i + 1];
            doc->ord_num--;
            if (ui->ord_row >= doc->ord_num) ui->ord_row = doc->ord_num - 1;
            doc->dirty = true;
            reload_engine(doc);
        } else if (ui->page == UI_PAGE_PATTERN && doc->data) {
            st3_cell_t *c = st3_doc_cell(doc, ui->cur_pat, ui->cur_row, ui->cur_ch);
            if (c) {
                uint8_t *f = ui_cell_field(c, ui->cur_field);
                uint8_t b = *f;
                uint8_t empty = (ui->cur_field == 0) ? ST3DOC_NOTE_NONE : (ui->cur_field == 2) ? ST3DOC_VOL_NONE : 0u;
                if (b != empty) {
                    ui_undo_push_cell(ui, ui->cur_pat, ui->cur_row, ui->cur_ch, ui->cur_field, b, empty);
                    *f = empty;
                    doc->dirty = true;
                    reload_engine(doc);
                }
            }
        }
        break;
    default:
        handle_default_key(k, ctrl, shift, nib, doc, ui);
        break;
    }
}

void ui_handle_event(const SDL_Event *e, st3_doc_t *doc, ui_t *ui,
                     char *module_path_buf, size_t module_path_cap,
                     const char **module_path, bool *running) {
    if (e->type == SDL_QUIT) {
        *running = false;
        return;
    }
    if (e->type == SDL_TEXTINPUT) {
        handle_text_input(e, ui);
        return;
    }
    if (e->type != SDL_KEYDOWN) return;

    SDL_Keymod mod = e->key.keysym.mod;
    bool ctrl = (mod & KMOD_CTRL) != 0;
    bool shift = (mod & KMOD_SHIFT) != 0;
    SDL_Keycode k = e->key.keysym.sym;
    int nib = ui_hex_nibble(k, mod);

    if (ctrl && k == SDLK_q) {
        *running = false;
        return;
    }
    if (ui->input_active) {
        handle_prompt_key(k, doc, ui, module_path_buf, module_path_cap, module_path);
        return;
    }
    if (ctrl && handle_global_ctrl_key(k, shift, doc, ui, module_path_buf, module_path_cap, module_path)) {
        return;
    }
    if (ui->menu_open) {
        handle_menu_key(k, doc, ui, running);
        return;
    }
    if (k == SDLK_ESCAPE) {
        ui->menu_open = true;
        ui->menu_sel = 0;
        return;
    }
    handle_page_key(k, ctrl, shift, nib, doc, ui);
}

void ui_end_frame_events(ui_t *ui) {
    ui->input_skip_text = false;
}
