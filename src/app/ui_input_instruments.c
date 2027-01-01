#include "app/ui_input_internal.h"

#include <stdio.h>
#include <string.h>

#include "app/ui_grid.h"
#include "engine/st3_engine.h"

static bool get_selected_ins(const st3_doc_t *doc, const ui_t *ui, int *out_sel, st3_ins_info_t *out_info) {
    int sel = ui ? (ui->ins_row + 1) : 0;
    if (out_sel) *out_sel = sel;
    if (out_info) memset(out_info, 0, sizeof(*out_info));
    if (!doc || !doc->data || !ui || sel < 1 || sel > (int)doc->ins_num || !out_info) return false;
    return st3_doc_get_instrument(doc, sel, out_info) == 0;
}

static void adjust_instrument_param(st3_doc_t *doc, ui_t *ui, int dir, bool shift) {
    int sel = 0;
    st3_ins_info_t info;
    if (!get_selected_ins(doc, ui, &sel, &info) || info.type == 0u) return;

    if (ui->f3_zone == F3_ZONE_LIST) {
        if (ui->f3_col == F3_COL_VOL) {
            int vol = (int)info.vol + dir * (shift ? 4 : 1);
            if (vol < 0) vol = 0;
            if (vol > 64) vol = 64;
            st3_doc_set_instrument_params(doc, sel, (uint8_t)vol, info.c2spd, info.lbeg, info.lend, info.flags);
            ui_input_sync_instrument(doc, sel);
        } else if (ui->f3_col == F3_COL_C4SPD) {
            uint32_t c2 = info.c2spd;
            if (shift) {
                int nc = (int)c2 + dir * 50;
                if (nc < 1000) nc = 1000;
                if (nc > 65535) nc = 65535;
                c2 = (uint32_t)nc;
            } else {
                uint32_t nc = (dir > 0) ? (c2 * 2u) : (c2 / 2u);
                if (nc < 1000u) nc = 1000u;
                if (nc > 65535u) nc = 65535u;
                c2 = nc;
            }
            st3_doc_set_instrument_params(doc, sel, info.vol, c2, info.lbeg, info.lend, info.flags);
            ui_input_sync_instrument(doc, sel);
        }
        return;
    }

    if (info.type == 1u) {
        int lbeg = (int)info.lbeg;
        int lend = (int)info.lend;
        uint8_t flags = info.flags;
        if (ui->ins_field == 1) flags ^= 1u;
        else if (ui->ins_field == 2) lbeg += dir * (shift ? 256 : 16);
        else if (ui->ins_field == 3) lend += dir * (shift ? 256 : 16);
        else return;
        if (lend < 0) lend = 0;
        if ((uint32_t)lend > info.length) lend = (int)info.length;
        if (lbeg < 0) lbeg = 0;
        if (lbeg > lend) lbeg = lend;
        st3_doc_set_instrument_params(doc, sel, info.vol, info.c2spd,
                                      (uint32_t)lbeg, (uint32_t)lend, flags);
        ui_input_sync_instrument(doc, sel);
    } else if (info.type >= 2u && info.type <= 7u && ui->ins_field >= 1 && ui->ins_field <= 26) {
        int step = (shift && (ui->ins_field == 11 || ui->ins_field == 12)) ? 4 : 1;
        ui_adlib_param_adjust(info.adlib, ui->ins_field, dir * step);
        st3_doc_set_adlib_bytes(doc, sel, info.adlib);
        ui_input_sync_instrument(doc, sel);
    }
}

static bool handle_instrument_alt_key(SDL_Keycode k, st3_doc_t *doc, ui_t *ui) {
    if (!doc || !doc->data) return false;
    int sel = 0;
    st3_ins_info_t info;
    bool has = get_selected_ins(doc, ui, &sel, &info);

    switch (k) {
    case SDLK_d:
        if (sel >= 1 && sel <= doc->ins_num && st3_doc_clear_instrument(doc, sel) == 0) {
            ui->ins_field = 0;
            ui_input_reload_engine(doc);
            snprintf(ui->notice, sizeof(ui->notice), "Cleared instrument %02d", sel);
        }
        return true;
    case SDLK_o:
        if (has && info.type != 0u) {
            ui_input_ensure_lib_browser(ui, doc);
            char base[64], init[256];
            ui_input_default_ins_filename(doc, sel, true, info.type, base, sizeof(base));
            ui_input_join_dir_file(ui->lib_browser.dir, base, init, sizeof(init));
            ui_input_prompt_open(ui, UI_INPUT_SAVE_INS_HDR, sel, "Save instrument (with header) to:", init);
        } else {
            ui_input_copy_str(ui->notice, sizeof(ui->notice), "Slot is empty");
        }
        return true;
    case SDLK_w:
        if (has && info.type == 1u) {
            ui_input_ensure_lib_browser(ui, doc);
            char base[64], init[256];
            ui_input_default_ins_filename(doc, sel, false, info.type, base, sizeof(base));
            ui_input_join_dir_file(ui->lib_browser.dir, base, init, sizeof(init));
            ui_input_prompt_open(ui, UI_INPUT_SAVE_INS_RAW, sel, "Save raw sample (no header) to:", init);
        } else {
            ui_input_copy_str(ui->notice, sizeof(ui->notice), "Raw save requires PCM sample");
        }
        return true;
    case SDLK_m: {
        int pct = 100;
        int rc = st3_doc_maximize_sample(doc, sel, &pct);
        if (rc > 0) {
            ui_input_reload_engine(doc);
            snprintf(ui->notice, sizeof(ui->notice), "Maximized sample (%d%%)", pct);
        } else if (rc == 0) {
            ui_input_copy_str(ui->notice, sizeof(ui->notice), "Sample already at max volume");
        } else {
            ui_input_copy_str(ui->notice, sizeof(ui->notice), "Maximize requires PCM sample");
        }
        return true;
    }
    case SDLK_a:
        if (st3_doc_flip_sample(doc, sel) == 0) {
            ui_input_reload_engine(doc);
            ui_input_copy_str(ui->notice, sizeof(ui->notice), "Flipped sample (Amiga/PC)");
        } else {
            ui_input_copy_str(ui->notice, sizeof(ui->notice), "Flip requires PCM sample");
        }
        return true;
    case SDLK_l:
        if (st3_doc_cut_sample_at_loop_end(doc, sel) == 0) {
            ui_input_reload_engine(doc);
            ui_input_copy_str(ui->notice, sizeof(ui->notice), "Cut sample at loop end");
        } else {
            ui_input_copy_str(ui->notice, sizeof(ui->notice), "Requires active loop < length");
        }
        return true;
    case SDLK_x: {
        char pr[80];
        snprintf(pr, sizeof(pr), "Enter instrument number to exchange instrument %d with:", sel);
        ui_input_prompt_open(ui, UI_INPUT_EXCHANGE_INS, sel, pr, "");
        return true;
    }
    case SDLK_s: {
        char pr[80];
        snprintf(pr, sizeof(pr), "Enter instrument number to swap instrument %d with:", sel);
        ui_input_prompt_open(ui, UI_INPUT_SWAP_INS, sel, pr, "");
        return true;
    }
    case SDLK_v: {
        size_t plen = 0;
        if (st3_doc_get_pcm_ptr(doc, sel, &plen) && plen > 0) {
            ui->f3_text_view = true;
            ui->f3_text_scroll = 0;
        } else {
            ui_input_copy_str(ui->notice, sizeof(ui->notice), "Text view requires PCM sample");
        }
        return true;
    }
    default:
        return false;
    }
}

static void clamp_f3_subwin_field(const st3_doc_t *doc, ui_t *ui) {
    st3_ins_info_t info;
    int maxf = 0;
    if (get_selected_ins(doc, ui, NULL, &info)) {
        if (info.type == 1u) maxf = 4;
        else if (info.type >= 2u && info.type <= 7u) maxf = 26;
    }
    if (ui->ins_field < 0) ui->ins_field = 0;
    if (ui->ins_field > maxf) ui->ins_field = maxf;
}

static void handle_instruments_default_key(SDL_Keycode k, bool ctrl, bool alt, bool shift,
                                           st3_doc_t *doc, ui_t *ui) {
    if (!doc->data) return;
    int sel = ui->ins_row + 1;
    if (alt && !ctrl) {
        if (handle_instrument_alt_key(k, doc, ui)) ui->input_skip_text = true;
        return;
    }
    if (ctrl && !alt && k == SDLK_a) {
        ui->input_skip_text = true;
        if (st3_doc_init_adlib(doc, sel, NULL) == 0) {
            ui->ins_row = sel - 1;
            ui->cur_ins = sel;
            ui->ins_field = 0;
            ui_input_reload_engine(doc);
        }
        return;
    }
    if (ctrl && !alt && k == SDLK_l) {
        ui->input_skip_text = true;
        if (ui->cur_ins < 1) ui->cur_ins = 1;
        ui->f4_return_to_f3 = false;
        ui_input_ensure_lib_browser(ui, doc);
        ui->page = UI_PAGE_LIBRARY;
        return;
    }
    if (ctrl || alt) return;

    if (ui->f3_zone == F3_ZONE_LIST) {
        if (ui->f3_col == F3_COL_NAME) {
            if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
                if (shift) {
                    if (sel > (int)doc->ins_num && sel <= ST3DOC_MAX_INS) {
                        while ((int)doc->ins_num < sel) {
                            if (st3_doc_add_instrument(doc, "") < 0) break;
                        }
                    }
                    if (sel >= 1 && sel <= (int)doc->ins_num) {
                        char prompt[64];
                        snprintf(prompt, sizeof(prompt), "Ins %02d name", sel);
                        ui_input_prompt_open(ui, UI_INPUT_INS_NAME, sel, prompt, st3_doc_instrument_name(doc, sel));
                    }
                } else {
                    ui->cur_ins = sel;
                    ui->f4_return_to_f3 = true;
                    ui_input_ensure_lib_browser(ui, doc);
                    ui->page = UI_PAGE_LIBRARY;
                }
            }
            return;
        }
        if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
            if (shift) {
                if (sel >= 1 && sel <= doc->ins_num) {
                    char prompt[64];
                    snprintf(prompt, sizeof(prompt), "Ins %02d name", sel);
                    ui_input_prompt_open(ui, UI_INPUT_INS_NAME, sel, prompt, st3_doc_instrument_name(doc, sel));
                }
            } else if (ui->f3_col == F3_COL_TYPE) {
                ui->cur_ins = sel;
                ui->f4_return_to_f3 = true;
                ui_input_ensure_lib_browser(ui, doc);
                ui->page = UI_PAGE_LIBRARY;
            } else if (ui->f3_col == F3_COL_VOL) {
                st3_ins_info_t info;
                if (st3_doc_get_instrument(doc, sel, &info) == 0 && info.type != 0u) {
                    char init[16];
                    snprintf(init, sizeof(init), "%u", (unsigned)info.vol);
                    ui->input_sub = UI_INS_NUM_VOL;
                    ui_input_prompt_open(ui, UI_INPUT_INS_NUM, sel, "Set instrument volume (0..64):", init);
                }
            } else if (ui->f3_col == F3_COL_C4SPD) {
                st3_ins_info_t info;
                if (st3_doc_get_instrument(doc, sel, &info) == 0 && info.type != 0u) {
                    char init[16];
                    snprintf(init, sizeof(init), "%u", (unsigned)info.c2spd);
                    ui->input_sub = UI_INS_NUM_C2SPD;
                    ui_input_prompt_open(ui, UI_INPUT_INS_NUM, sel, "Set C4Spd (1000..65535):", init);
                }
            }
            return;
        }
        if (ui->f3_col == F3_COL_TM || ui->f3_col == F3_COL_T) {
            uint8_t nk = ui_note_key(k, ui->base_oct);
            if (nk != ST3DOC_NOTE_NONE && sel >= 1 && sel <= doc->ins_num) {
                int ch = 0;
                if (ui->f3_col == F3_COL_TM) {
                    ch = ui->f3_tm_ch;
                    ui->f3_tm_ch = (ui->f3_tm_ch + 1) % 8;
                }
                st3_engine_audition_note(ch, nk, (uint8_t)sel, ST3DOC_VOL_NONE);
                return;
            }
            if (k == SDLK_PERIOD) {
                st3_engine_stop_audition();
                return;
            }
            return;
        }
        if (ui->f3_col == F3_COL_TYPE && k == SDLK_a) {
            if (st3_doc_init_adlib(doc, sel, NULL) == 0) {
                ui->cur_ins = sel;
                ui->ins_field = 0;
                ui_input_reload_engine(doc);
            }
            return;
        }
        if (ui->f3_col == F3_COL_C4SPD) {
            if (k == SDLK_ASTERISK || k == SDLK_KP_MULTIPLY || (shift && k == SDLK_8)) {
                st3_ins_info_t info;
                if (st3_doc_get_instrument(doc, sel, &info) == 0 && info.type != 0u) {
                    st3_doc_set_instrument_params(doc, sel, info.vol, 8363u, info.lbeg, info.lend, info.flags);
                    ui_input_sync_instrument(doc, sel);
                }
                return;
            }
            if (k == SDLK_SLASH || k == SDLK_KP_DIVIDE) {
                st3_ins_info_t info;
                if (st3_doc_get_instrument(doc, sel, &info) == 0 && info.type != 0u) {
                    ui_input_prompt_open(ui, UI_INPUT_C4SPD_NOTE, sel, "Note to play at C-4 (e.g. A-4):", "");
                }
                return;
            }
        }
    } else { /* F3_ZONE_SUBWIN */
        if (ui->ins_field == 0) {
            return;
        }
        st3_ins_info_t info;
        bool has = get_selected_ins(doc, ui, NULL, &info);
        if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
            if (has && info.type == 1u) {
                if (ui->ins_field == 1) {
                    adjust_instrument_param(doc, ui, 1, false);
                } else if (ui->ins_field == 2 || ui->ins_field == 3) {
                    char init[16];
                    bool is_beg = (ui->ins_field == 2);
                    snprintf(init, sizeof(init), "%u", (unsigned)(is_beg ? info.lbeg : info.lend));
                    ui->input_sub = is_beg ? UI_INS_NUM_LBEG : UI_INS_NUM_LEND;
                    ui_input_prompt_open(ui, UI_INPUT_INS_NUM, sel,
                                         is_beg ? "Set loop start:" : "Set loop end:", init);
                } else if (ui->ins_field == 4) {
                    if (st3_doc_cut_sample_at_loop_end(doc, sel) == 0) {
                        ui_input_reload_engine(doc);
                        ui_input_copy_str(ui->notice, sizeof(ui->notice), "Cut sample at loop end");
                    } else {
                        ui_input_copy_str(ui->notice, sizeof(ui->notice), "Requires active loop < length");
                    }
                }
            } else if (has && info.type >= 2u && info.type <= 7u &&
                       (ui->ins_field == 1 || (ui->ins_field >= 19 && ui->ins_field <= 26))) {
                adjust_instrument_param(doc, ui, 1, false);
            }
            return;
        }
    }

    if (k == SDLK_t) {
        if (sel >= 1 && sel <= doc->ins_num) {
            if (shift) st3_engine_audition_loop(0, 0x40, (uint8_t)sel, ST3DOC_VOL_NONE);
            else st3_engine_audition_note(0, 0x40, (uint8_t)sel, ST3DOC_VOL_NONE);
        }
        return;
    }
    if (k == SDLK_PERIOD) {
        st3_engine_stop_audition();
    }
}

void ui_input_handle_instruments_text_view_key(SDL_Keycode k, bool ctrl, bool alt,
                                               st3_doc_t *doc, ui_t *ui) {
    if (k == SDLK_ESCAPE || (alt && !ctrl && k == SDLK_v)) {
        ui->f3_text_view = false;
    } else if (k == SDLK_UP) {
        if (ui->f3_text_scroll > 0) ui->f3_text_scroll--;
    } else if (k == SDLK_DOWN) {
        ui->f3_text_scroll++;
    } else if (k == SDLK_PAGEUP) {
        ui->f3_text_scroll = ui->f3_text_scroll >= 16 ? ui->f3_text_scroll - 16 : 0;
    } else if (k == SDLK_PAGEDOWN) {
        ui->f3_text_scroll += 16;
    } else if (k == SDLK_HOME) {
        ui->f3_text_scroll = 0;
    } else if (alt && !ctrl && k == SDLK_a) {
        if (st3_doc_flip_sample(doc, ui->ins_row + 1) == 0) {
            ui_input_reload_engine(doc);
            ui_input_copy_str(ui->notice, sizeof(ui->notice), "Flipped sample (Amiga/PC)");
        }
    }
}

void ui_input_handle_instruments_key(SDL_Keycode k, bool ctrl, bool alt, bool shift,
                                     int nib, st3_doc_t *doc, ui_t *ui) {
    (void)nib;
    ui_inline_field_t inl = ui_inline_field(doc, ui);
    switch (k) {
    case SDLK_BACKSPACE:
        if (!ctrl && !alt && inl != UI_INLINE_NONE) ui_input_inline_backspace(doc, ui);
        break;
    case SDLK_SPACE:
        if (!ctrl && !alt && inl != UI_INLINE_NONE) {
            break;
        }
        if (!ctrl && !alt && ui->f3_zone == F3_ZONE_SUBWIN) {
            int sel = 0;
            st3_ins_info_t info;
            if (get_selected_ins(doc, ui, &sel, &info)) {
                if (info.type == 1u && ui->ins_field == 1) {
                    adjust_instrument_param(doc, ui, 1, false);
                } else if (info.type == 1u && ui->ins_field == 4) {
                    if (st3_doc_cut_sample_at_loop_end(doc, sel) == 0) {
                        ui_input_reload_engine(doc);
                        ui_input_copy_str(ui->notice, sizeof(ui->notice), "Cut sample at loop end");
                    } else {
                        ui_input_copy_str(ui->notice, sizeof(ui->notice), "Requires active loop < length");
                    }
                } else if (info.type >= 2u && info.type <= 7u &&
                           (ui->ins_field == 1 || (ui->ins_field >= 19 && ui->ins_field <= 26))) {
                    adjust_instrument_param(doc, ui, 1, false);
                } else {
                    st3_engine_toggle_pause();
                }
            } else {
                st3_engine_toggle_pause();
            }
        } else {
            st3_engine_toggle_pause();
        }
        break;
    case SDLK_LEFT:
        if (ui->f3_zone == F3_ZONE_LIST) {
            if (ui->f3_col > 0) ui->f3_col--;
        } else {
            int sel = 0;
            st3_ins_info_t info;
            if (get_selected_ins(doc, ui, &sel, &info)) {
                if (info.type == 1u && ui->ins_field >= 1 && ui->ins_field <= 3) {
                    adjust_instrument_param(doc, ui, -1, shift);
                } else if (info.type >= 2u && info.type <= 7u) {
                    if (ui->ins_field == 1 || ui->ins_field == 2) {
                        adjust_instrument_param(doc, ui, -1, shift);
                    } else if (ui->ins_field >= 3 && ui->ins_field <= 26) {
                        ui->ins_field = 3 + ((ui->ins_field - 3) ^ 1);
                    }
                }
            }
        }
        ui->hex_high = true;
        break;
    case SDLK_RIGHT:
        if (ui->f3_zone == F3_ZONE_LIST) {
            if (ui->f3_col + 1 < F3_COL_COUNT) ui->f3_col++;
        } else {
            int sel = 0;
            st3_ins_info_t info;
            if (get_selected_ins(doc, ui, &sel, &info)) {
                if (info.type == 1u && ui->ins_field >= 1 && ui->ins_field <= 3) {
                    adjust_instrument_param(doc, ui, 1, shift);
                } else if (info.type >= 2u && info.type <= 7u) {
                    if (ui->ins_field == 1 || ui->ins_field == 2) {
                        adjust_instrument_param(doc, ui, 1, shift);
                    } else if (ui->ins_field >= 3 && ui->ins_field <= 26) {
                        ui->ins_field = 3 + ((ui->ins_field - 3) ^ 1);
                    }
                }
            }
        }
        ui->hex_high = true;
        break;
    case SDLK_UP:
        if (ui->f3_zone == F3_ZONE_LIST) {
            if (ui->ins_row > 0) ui->ins_row--;
            ui->cur_ins = ui->ins_row + 1;
            ui->ins_field = 0;
        } else {
            st3_ins_info_t info;
            if (get_selected_ins(doc, ui, NULL, &info) &&
                info.type >= 2u && info.type <= 7u) {
                if (ui->ins_field >= 5) ui->ins_field -= 2;
                else if (ui->ins_field == 3 || ui->ins_field == 4) ui->ins_field = 2;
                else if (ui->ins_field > 0) ui->ins_field--;
            } else if (ui->ins_field > 0) {
                ui->ins_field--;
            }
        }
        ui->hex_high = true;
        break;
    case SDLK_DOWN:
        if (ui->f3_zone == F3_ZONE_LIST) {
            if (ui->ins_row + 1 < ST3DOC_MAX_INS) ui->ins_row++;
            ui->cur_ins = ui->ins_row + 1;
            ui->ins_field = 0;
        } else {
            int sel = 0;
            st3_ins_info_t info;
            if (get_selected_ins(doc, ui, &sel, &info)) {
                if (info.type == 1u) {
                    if (ui->ins_field < 4) ui->ins_field++;
                } else if (info.type >= 2u && info.type <= 7u) {
                    if (ui->ins_field < 3) ui->ins_field++;
                    else if (ui->ins_field + 2 <= 26) ui->ins_field += 2;
                }
            }
        }
        ui->hex_high = true;
        break;
    case SDLK_PAGEUP:
        if (ui->f3_zone == F3_ZONE_LIST) {
            ui->ins_row = ui->ins_row >= 16 ? ui->ins_row - 16 : 0;
            ui->cur_ins = ui->ins_row + 1;
            ui->ins_field = 0;
        } else {
            ui->ins_field = 0;
        }
        ui->hex_high = true;
        break;
    case SDLK_PAGEDOWN:
        if (ui->f3_zone == F3_ZONE_LIST) {
            ui->ins_row = ui->ins_row + 16 < ST3DOC_MAX_INS ? ui->ins_row + 16 : (ST3DOC_MAX_INS - 1);
            ui->cur_ins = ui->ins_row + 1;
            ui->ins_field = 0;
        } else {
            int sel = 0;
            st3_ins_info_t info;
            if (get_selected_ins(doc, ui, &sel, &info)) {
                ui->ins_field = (info.type == 1u) ? 4 : (info.type >= 2u && info.type <= 7u) ? 26 : 0;
            }
        }
        ui->hex_high = true;
        break;
    case SDLK_HOME:
        if (ui->f3_zone == F3_ZONE_LIST) {
            ui->ins_row = 0;
            ui->cur_ins = 1;
            ui->ins_field = 0;
        } else {
            ui->ins_field = 0;
        }
        ui->hex_high = true;
        break;
    case SDLK_END:
        if (ui->f3_zone == F3_ZONE_LIST) {
            ui->ins_row = ST3DOC_MAX_INS - 1;
            ui->cur_ins = ST3DOC_MAX_INS;
            ui->ins_field = 0;
        } else {
            int sel = 0;
            st3_ins_info_t info;
            if (get_selected_ins(doc, ui, &sel, &info)) {
                ui->ins_field = (info.type == 1u) ? 4 : (info.type >= 2u && info.type <= 7u) ? 26 : 0;
            }
        }
        ui->hex_high = true;
        break;
    case SDLK_TAB:
        ui->f3_zone = (ui->f3_zone == F3_ZONE_LIST) ? F3_ZONE_SUBWIN : F3_ZONE_LIST;
        clamp_f3_subwin_field(doc, ui);
        ui->hex_high = true;
        break;
    case SDLK_PLUS: case SDLK_KP_PLUS: case SDLK_EQUALS:
        if (inl == UI_INLINE_NONE) adjust_instrument_param(doc, ui, 1, shift);
        break;
    case SDLK_MINUS: case SDLK_KP_MINUS:
        if (inl == UI_INLINE_NONE) adjust_instrument_param(doc, ui, -1, shift);
        break;
    case SDLK_INSERT:
        if (doc->data) {
            int ni = st3_doc_add_instrument(doc, "New Instrument");
            if (ni >= 1) {
                ui->ins_row = ni - 1;
                ui->cur_ins = ni;
                ui->ins_field = 0;
                ui_input_reload_engine(doc);
            }
        }
        break;
    case SDLK_DELETE:
        if (doc->data && doc->ins_num > 0) {
            int sel = ui->ins_row + 1;
            if (sel >= 1 && sel <= doc->ins_num) {
                if (ctrl) {
                    if (st3_doc_delete_instrument(doc, sel) == 0) {
                        if (doc->ins_num == 0) {
                            ui->ins_row = 0;
                            ui->cur_ins = 1;
                        } else {
                            if (ui->ins_row >= doc->ins_num) ui->ins_row = doc->ins_num - 1;
                            if (ui->cur_ins > doc->ins_num) ui->cur_ins = doc->ins_num;
                        }
                        ui->ins_field = 0;
                        ui_input_reload_engine(doc);
                        snprintf(ui->notice, sizeof(ui->notice), "Deleted instrument %02d", sel);
                    }
                } else {
                    if (st3_doc_clear_instrument(doc, sel) == 0) {
                        ui->ins_field = 0;
                        ui_input_reload_engine(doc);
                        snprintf(ui->notice, sizeof(ui->notice), "Cleared instrument %02d", sel);
                    }
                }
            }
        }
        break;
    default:
        handle_instruments_default_key(k, ctrl, alt, shift, doc, ui);
        break;
    }
}

void ui_input_handle_library_key(SDL_Keycode k, bool ctrl, bool alt, bool shift,
                                 st3_doc_t *doc, ui_t *ui) {
    switch (k) {
    case SDLK_SPACE:
        st3_engine_toggle_pause();
        break;
    case SDLK_LEFT:
        if (ui->cur_ins > 1) ui->cur_ins--;
        ui->hex_high = true;
        break;
    case SDLK_RIGHT: {
        int max_slot = (doc && doc->ins_num < ST3DOC_MAX_INS) ? (int)doc->ins_num + 1 : ST3DOC_MAX_INS;
        if (ui->cur_ins < max_slot) ui->cur_ins++;
        ui->hex_high = true;
        break;
    }
    case SDLK_UP:
        ui_browser_move(&ui->lib_browser, -1, UI_LIB_VISIBLE_ROWS);
        ui->hex_high = true;
        break;
    case SDLK_DOWN:
        ui_browser_move(&ui->lib_browser, 1, UI_LIB_VISIBLE_ROWS);
        ui->hex_high = true;
        break;
    case SDLK_PAGEUP:
        ui_browser_move(&ui->lib_browser, -UI_LIB_VISIBLE_ROWS, UI_LIB_VISIBLE_ROWS);
        ui->hex_high = true;
        break;
    case SDLK_PAGEDOWN:
        ui_browser_move(&ui->lib_browser, UI_LIB_VISIBLE_ROWS, UI_LIB_VISIBLE_ROWS);
        ui->hex_high = true;
        break;
    case SDLK_HOME:
        ui_browser_move(&ui->lib_browser, -UI_BROWSER_MAX_ENTRIES, UI_LIB_VISIBLE_ROWS);
        ui->hex_high = true;
        break;
    case SDLK_END:
        ui_browser_move(&ui->lib_browser, UI_BROWSER_MAX_ENTRIES, UI_LIB_VISIBLE_ROWS);
        ui->hex_high = true;
        break;
    case SDLK_TAB:
        ui->cur_ch = (ui->cur_ch + (shift ? -1 : 1) + 32) % 32;
        ui_sync_pattern_scroll(ui);
        ui->hex_high = true;
        break;
    case SDLK_PLUS: case SDLK_KP_PLUS: case SDLK_EQUALS:
        if (ui->edit_step < 16) ui->edit_step++;
        break;
    case SDLK_MINUS: case SDLK_KP_MINUS:
        if (ui->edit_step > 0) ui->edit_step--;
        break;
    default:
        if (!ctrl) {
            if (alt && k == SDLK_g) {
                ui_input_prompt_open(ui, UI_INPUT_LIB_CHDIR, 0,
                                     "Enter directory to change to:", ui->lib_browser.dir);
                return;
            }
            if (alt) return;
            if (k == SDLK_BACKSPACE) { ui_browser_parent(&ui->lib_browser); return; }
            if (k == SDLK_r) { ui_browser_refresh(&ui->lib_browser); return; }
            if ((k == SDLK_RETURN || k == SDLK_KP_ENTER) && doc->data) {
                char picked[UI_BROWSER_PATH_MAX];
                if (ui_browser_enter(&ui->lib_browser, picked, sizeof(picked)) == 1) {
                    if (st3_doc_load_sample_file(doc, ui->cur_ins, picked) == 0) {
                        if (ui->cur_ins <= doc->ins_num) ui->ins_row = ui->cur_ins - 1;
                        ui->ins_field = 0;
                        snprintf(ui->lib_browser.status, sizeof(ui->lib_browser.status),
                                 "Loaded -> Ins %02d", ui->cur_ins);
                        ui_input_reload_engine(doc);
                        if (ui->f4_return_to_f3) {
                            ui->f4_return_to_f3 = false;
                            ui->page = UI_PAGE_INSTRUMENTS;
                        }
                    } else {
                        snprintf(ui->lib_browser.status, sizeof(ui->lib_browser.status),
                                 "Load failed (SCRS/SCRI, WAV PCM 8/16, or raw .smp)");
                    }
                }
            }
        }
        break;
    }
}
