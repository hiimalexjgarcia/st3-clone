#include "app/ui_input_internal.h"

#include <stdio.h>

#include "engine/st3_engine.h"

static uint8_t resolve_default_area_vol(const st3_doc_t *doc, const ui_t *ui) {
    if (ui->last_vol != ST3DOC_VOL_NONE && ui->last_vol <= 64u) return ui->last_vol;
    if (doc && ui->cur_ins >= 1 && ui->cur_ins <= doc->ins_num) {
        st3_ins_info_t info;
        if (st3_doc_get_instrument(doc, ui->cur_ins, &info) == 0 && info.type != 0u) {
            return (info.vol <= 64u) ? info.vol : 64u;
        }
    }
    return 64u;
}

static bool write_note_to_cell(st3_doc_t *doc, ui_t *ui, int ch, int row,
                               uint8_t nk, uint8_t ins_override) {
    st3_cell_t *c = st3_doc_cell(doc, ui->cur_pat, row, ch);
    uint8_t use_ins = ins_override ? ins_override : (uint8_t)ui->cur_ins;
    uint8_t aud_ins = use_ins;
    uint8_t aud_vol = ST3DOC_VOL_NONE;
    bool changed = false;
    if (c) {
        if (c->note != nk) {
            ui_undo_push_cell(ui, ui->cur_pat, row, ch, 0, c->note, nk);
            c->note = nk;
            changed = true;
        }
        bool fill_ins = (ins_override != 0) ||
                        ((ui->edit_mask & UI_EDIT_MASK_INS) &&
                         use_ins >= 1 && use_ins <= doc->ins_num);
        if (fill_ins && use_ins >= 1 && use_ins <= ST3DOC_MAX_INS && c->ins != use_ins) {
            ui_undo_push_cell(ui, ui->cur_pat, row, ch, 1, c->ins, use_ins);
            c->ins = use_ins;
            changed = true;
        }
        if ((ui->edit_mask & UI_EDIT_MASK_VOL) &&
            ui->last_vol != ST3DOC_VOL_NONE && c->vol != ui->last_vol) {
            ui_undo_push_cell(ui, ui->cur_pat, row, ch, 2, c->vol, ui->last_vol);
            c->vol = ui->last_vol;
            changed = true;
        }
        if ((ui->edit_mask & UI_EDIT_MASK_CMD) &&
            (ui->last_cmd != 0 || ui->last_info != 0)) {
            if (c->cmd != ui->last_cmd) {
                ui_undo_push_cell(ui, ui->cur_pat, row, ch, 3, c->cmd, ui->last_cmd);
                c->cmd = ui->last_cmd;
                changed = true;
            }
            if (c->info != ui->last_info) {
                ui_undo_push_cell(ui, ui->cur_pat, row, ch, 4, c->info, ui->last_info);
                c->info = ui->last_info;
                changed = true;
            }
        }
        if (c->ins) aud_ins = c->ins;
        aud_vol = c->vol;
    }
    if (aud_ins >= 1 && aud_ins <= doc->ins_num) {
        st3_engine_audition_note(ch, nk, aud_ins, aud_vol);
    }
    return changed;
}

static void advance_after_note_entry(ui_t *ui, int edit_ch, bool allow_poly) {
    ui->cur_row = (ui->cur_row + ui->edit_step) % 64;
    if (allow_poly && (ui->poly_mask & (1u << edit_ch)) != 0) {
        for (int step = 1; step < 32; step++) {
            int cand = (edit_ch + step) % 32;
            if ((ui->poly_mask & (1u << cand)) != 0) {
                ui->cur_ch = cand;
                ui_sync_pattern_scroll(ui);
                break;
            }
        }
    }
}

static void adjust_global_speed(st3_doc_t *doc, ui_t *ui, int delta) {
    if (!doc || !doc->data) return;
    uint8_t before = doc->init_speed;
    int v = (int)before + delta;
    if (v < 1) v = 1;
    if (v > 255) v = 255;
    if ((uint8_t)v != before) {
        undo_t u = {.kind = U_GLOB, .a = 0, .b = 0, .c = 0, .d = 0, .before = before, .after = (uint8_t)v};
        ui_undo_push(ui, u);
        doc->init_speed = (uint8_t)v;
        st3_doc_set_header(doc);
        ui_input_sync_globals(doc);
        snprintf(ui->notice, sizeof(ui->notice), "Speed: %02d", (int)doc->init_speed);
    }
}

static void switch_pattern_rel(const st3_doc_t *doc, ui_t *ui, int delta) {
    if (!doc || !doc->data || doc->pat_num == 0) return;
    int np = ui->cur_pat + delta;
    if (np < 0) np = 0;
    if (np >= (int)doc->pat_num) np = (int)doc->pat_num - 1;
    ui->cur_pat = np;
    ui->hex_high = true;
}

static bool handle_pattern_alt_key(SDL_Keycode k, st3_doc_t *doc, ui_t *ui) {
    if (!doc->data) return false;
    if (k >= SDLK_0 && k <= SDLK_8) {
        ui->edit_step = (int)(k - SDLK_0);
        snprintf(ui->notice, sizeof(ui->notice), "Cursor skip: %d", ui->edit_step);
        return true;
    }
    switch (k) {
    case SDLK_d: {
        int base_len = (ui->beat_rows > 0) ? (ui->beat_rows * 4) : 16;
        if (base_len > 64) base_len = 64;
        int new_len = base_len;
        if (ui->blk_active && ui->blk_pat == ui->cur_pat &&
            ui->blk_r0 == ui->cur_row && ui->blk_c0 == ui->cur_ch && ui->blk_c1 == ui->cur_ch) {
            int cur_len = ui->blk_r1 - ui->blk_r0 + 1;
            if (cur_len == base_len) new_len = base_len * 2;
            else if (cur_len == base_len * 2) new_len = 64;
            else new_len = base_len;
        }
        int r1 = ui->cur_row + new_len - 1;
        if (r1 > 63) r1 = 63;
        ui->blk_active = true;
        ui->blk_pat = ui->cur_pat;
        ui->blk_r0 = ui->cur_row;
        ui->blk_r1 = r1;
        ui->blk_c0 = ui->blk_c1 = ui->cur_ch;
        return true;
    }
    case SDLK_b: ui_block_begin(ui); return true;
    case SDLK_e: ui_block_end(ui); return true;
    case SDLK_l:
        if (ui->blk_active && ui->blk_pat == ui->cur_pat &&
            ui->blk_r0 == 0 && ui->blk_r1 == 63 &&
            ui->blk_c0 == ui->cur_ch && ui->blk_c1 == ui->cur_ch) {
            ui->blk_c0 = 0;
            ui->blk_c1 = 31;
        } else {
            ui->blk_active = true;
            ui->blk_pat = ui->cur_pat;
            ui->blk_r0 = 0;
            ui->blk_r1 = 63;
            ui->blk_c0 = ui->blk_c1 = ui->cur_ch;
        }
        return true;
    case SDLK_u:
        if (ui->blk_active) {
            ui_block_unmark(ui);
        } else {
            ui->clip_valid = false;
            ui->clip_whole_ch = false;
            ui->clip_whole_pat = false;
            ui_input_copy_str(ui->notice, sizeof(ui->notice), "Clipboard cleared");
        }
        return true;
    case SDLK_c: ui_block_copy(doc, ui); return true;
    case SDLK_p:
        ui_pattern_snapshot_save(doc, ui);
        if (ui_block_paste_mode(doc, ui, UI_PASTE_PASTE) > 0) ui_input_sync_pattern(doc, ui->cur_pat);
        return true;
    case SDLK_o:
        ui_pattern_snapshot_save(doc, ui);
        if (ui_block_paste_mode(doc, ui, UI_PASTE_OVERWRITE) > 0) ui_input_sync_pattern(doc, ui->cur_pat);
        return true;
    case SDLK_m:
        ui_pattern_snapshot_save(doc, ui);
        if (ui_block_paste_mode(doc, ui, UI_PASTE_MIX) > 0) ui_input_sync_pattern(doc, ui->cur_pat);
        return true;
    case SDLK_h:
        ui_pattern_snapshot_save(doc, ui);
        if (ui_block_paste_mode(doc, ui, UI_PASTE_NOTES_ONLY) > 0) ui_input_sync_pattern(doc, ui->cur_pat);
        return true;
    case SDLK_y:
        ui_pattern_snapshot_save(doc, ui);
        if (ui_block_swap(doc, ui) > 0) ui_input_sync_pattern(doc, ui->cur_pat);
        return true;
    case SDLK_z:
        if (ui->alt_repeat_key == SDLK_z) {
            ui->alt_repeat_key = 0;
            ui_pattern_snapshot_save(doc, ui);
            if (ui_block_clear(doc, ui) > 0) ui_input_sync_pattern(doc, ui->cur_pat);
        } else {
            ui->alt_repeat_key = SDLK_z;
            ui_input_copy_str(ui->notice, sizeof(ui->notice), "Press Alt+Z again to erase area");
        }
        return true;
    case SDLK_x:
        if (ui->alt_repeat_key == SDLK_x) {
            ui->alt_repeat_key = 0;
            ui_pattern_snapshot_save(doc, ui);
            if (ui_block_clear_cmd(doc, ui) > 0) ui_input_sync_pattern(doc, ui->cur_pat);
        } else {
            ui->alt_repeat_key = SDLK_x;
            ui_input_copy_str(ui->notice, sizeof(ui->notice), "Press Alt+X again to erase commands");
        }
        return true;
    case SDLK_q:
        ui_pattern_snapshot_save(doc, ui);
        if (ui_block_transpose(doc, ui, 1) > 0) ui_input_sync_pattern(doc, ui->cur_pat);
        return true;
    case SDLK_a:
        ui_pattern_snapshot_save(doc, ui);
        if (ui_block_transpose(doc, ui, -1) > 0) ui_input_sync_pattern(doc, ui->cur_pat);
        return true;
    case SDLK_v:
        ui_pattern_snapshot_save(doc, ui);
        if (ui_block_set_vol(doc, ui, resolve_default_area_vol(doc, ui), false) > 0) {
            ui_input_sync_pattern(doc, ui->cur_pat);
        }
        return true;
    case SDLK_w:
        ui_pattern_snapshot_save(doc, ui);
        if (ui_block_set_vol(doc, ui, resolve_default_area_vol(doc, ui), true) > 0) {
            ui_input_sync_pattern(doc, ui->cur_pat);
        }
        return true;
    case SDLK_s:
        ui_pattern_snapshot_save(doc, ui);
        if (ui_block_set_ins(doc, ui, (uint8_t)ui->cur_ins) > 0) ui_input_sync_pattern(doc, ui->cur_pat);
        return true;
    case SDLK_i:
        ui_pattern_snapshot_save(doc, ui);
        if (ui_block_scale_vol(doc, ui, 3, 2) > 0) ui_input_sync_pattern(doc, ui->cur_pat);
        return true;
    case SDLK_j:
        ui_pattern_snapshot_save(doc, ui);
        if (ui_block_scale_vol(doc, ui, 2, 3) > 0) ui_input_sync_pattern(doc, ui->cur_pat);
        return true;
    case SDLK_f:
        ui_pattern_snapshot_save(doc, ui);
        if (ui_block_double_len(doc, ui) > 0) ui_input_sync_pattern(doc, ui->cur_pat);
        return true;
    case SDLK_g:
        ui_pattern_snapshot_save(doc, ui);
        if (ui_block_halve_len(doc, ui) > 0) ui_input_sync_pattern(doc, ui->cur_pat);
        return true;
    case SDLK_k:
        ui_pattern_snapshot_save(doc, ui);
        if (ui_block_slide_vol(doc, ui) > 0) ui_input_sync_pattern(doc, ui->cur_pat);
        return true;
    case SDLK_n:
        ui->poly_mask ^= (1u << ui->cur_ch);
        return true;
    case SDLK_t:
        if (ui_toggle_stationary(ui) < 0) {
            ui_input_copy_str(ui->notice, sizeof(ui->notice), "Max 4 stationary channels (Alt+R resets)");
        }
        return true;
    case SDLK_r:
        ui_reset_stationary(ui);
        ui_input_copy_str(ui->notice, sizeof(ui->notice), "Stationary channels reset");
        return true;
    default:
        return false;
    }
}

static void handle_pattern_clear_field(st3_doc_t *doc, ui_t *ui) {
    st3_cell_t *c = st3_doc_cell(doc, ui->cur_pat, ui->cur_row, ui->cur_ch);
    if (c) {
        bool changed = false;
        if (ui->cur_field == 0) {
            if (c->note != ST3DOC_NOTE_NONE) {
                ui_undo_push_cell(ui, ui->cur_pat, ui->cur_row, ui->cur_ch, 0, c->note, ST3DOC_NOTE_NONE);
                c->note = ST3DOC_NOTE_NONE;
                changed = true;
            }
            if ((ui->edit_mask & UI_EDIT_MASK_INS) && c->ins != 0) {
                ui_undo_push_cell(ui, ui->cur_pat, ui->cur_row, ui->cur_ch, 1, c->ins, 0);
                c->ins = 0;
                changed = true;
            }
            if ((ui->edit_mask & UI_EDIT_MASK_VOL) && c->vol != ST3DOC_VOL_NONE) {
                ui_undo_push_cell(ui, ui->cur_pat, ui->cur_row, ui->cur_ch, 2, c->vol, ST3DOC_VOL_NONE);
                c->vol = ST3DOC_VOL_NONE;
                changed = true;
            }
            if ((ui->edit_mask & UI_EDIT_MASK_CMD) && (c->cmd != 0 || c->info != 0)) {
                if (c->cmd != 0) ui_undo_push_cell(ui, ui->cur_pat, ui->cur_row, ui->cur_ch, 3, c->cmd, 0);
                if (c->info != 0) ui_undo_push_cell(ui, ui->cur_pat, ui->cur_row, ui->cur_ch, 4, c->info, 0);
                c->cmd = 0;
                c->info = 0;
                changed = true;
            }
        } else {
            uint8_t *f = ui_cell_field(c, ui->cur_field);
            uint8_t empty = (ui->cur_field == 2) ? ST3DOC_VOL_NONE : 0u;
            if (*f != empty) {
                ui_undo_push_cell(ui, ui->cur_pat, ui->cur_row, ui->cur_ch, ui->cur_field, *f, empty);
                *f = empty;
                changed = true;
            }
        }
        if (changed) {
            doc->dirty = true;
            ui_input_sync_pattern(doc, ui->cur_pat);
        }
    }
    ui->cur_row = (ui->cur_row + ui->edit_step) % 64;
}

static void handle_pattern_default_key(SDL_Keycode k, bool ctrl, bool alt, bool shift,
                                       int nib, st3_doc_t *doc, ui_t *ui) {
    if (!doc->data) return;
    if (alt && !ctrl) {
        handle_pattern_alt_key(k, doc, ui);
        return;
    }
    if (ctrl && !alt) {
        if (k == SDLK_b) {
            ui_input_prompt_open(ui, UI_INPUT_BEAT_ROWS, 0, "Enter distance between dark edit bars:", "");
            return;
        }
        if (k >= SDLK_1 && k <= SDLK_9) {
            ui->beat_rows = (int)(k - SDLK_0);
            snprintf(ui->notice, sizeof(ui->notice), "Beat bars: every %d / %d rows",
                     ui->beat_rows, ui->beat_rows * 4);
            return;
        }
        if (k == SDLK_0) {
            ui->beat_rows = 0;
            ui_input_copy_str(ui->notice, sizeof(ui->notice), "Beat bars: off");
            return;
        }
        return;
    }
    if (ctrl || alt) return;
    if (k == SDLK_LESS || (shift && k == SDLK_COMMA)) {
        if (ui->cur_ins > 1) ui->cur_ins--;
        return;
    }
    if (k == SDLK_GREATER || (shift && k == SDLK_PERIOD)) {
        if (ui->cur_ins < ST3DOC_MAX_INS) ui->cur_ins++;
        return;
    }
    if (k == SDLK_ASTERISK || k == SDLK_KP_MULTIPLY || (shift && k == SDLK_8)) {
        if (ui->base_oct < 7) ui->base_oct++;
        return;
    }
    if (k == SDLK_SLASH || k == SDLK_KP_DIVIDE) {
        if (ui->base_oct > 0) ui->base_oct--;
        return;
    }
    if (k == SDLK_COLON || (shift && k == SDLK_SEMICOLON)) {
        ui->chord_idx = -1;
        ui_input_copy_str(ui->notice, sizeof(ui->notice), "Chord mode: off");
        return;
    }
    if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
        if (!shift) {
            const st3_cell_t *c = st3_doc_cell(doc, ui->cur_pat, ui->cur_row, ui->cur_ch);
            if (c) {
                if (c->note != ST3DOC_NOTE_NONE && c->note != ST3DOC_NOTE_CUT) ui->last_note = c->note;
                if (c->ins >= 1 && c->ins <= ST3DOC_MAX_INS) ui->cur_ins = c->ins;
                if (c->vol != ST3DOC_VOL_NONE) ui->last_vol = c->vol;
                if (c->cmd != 0 || c->info != 0) {
                    ui->last_cmd = c->cmd;
                    ui->last_info = c->info;
                }
                ui_input_copy_str(ui->notice, sizeof(ui->notice), "Picked up defaults from cursor");
            }
        }
        return;
    }
    if (shift) {
        int cidx = ui_chord_select_key(k);
        if (cidx >= 0 && cidx < ST3_CHORD_COUNT) {
            ui->chord_idx = cidx;
            snprintf(ui->notice, sizeof(ui->notice), "Chord: %s",
                     ui->cfg.chords[cidx].name[0] ? ui->cfg.chords[cidx].name : "custom");
            return;
        }
        if (ui->cur_field == 0) {
            int dins = ui_default_note_ins_key(k);
            if (dins > 0) {
                int edit_ch = ui->cur_ch;
                if (write_note_to_cell(doc, ui, edit_ch, ui->cur_row, ui->last_note, (uint8_t)dins)) {
                    doc->dirty = true;
                    ui_input_sync_pattern(doc, ui->cur_pat);
                }
                advance_after_note_entry(ui, edit_ch, true);
                return;
            }
        }
        return;
    }
    if (k == SDLK_COMMA) {
        if (ui->cur_field == 1) ui->edit_mask ^= UI_EDIT_MASK_INS;
        else if (ui->cur_field == 2) ui->edit_mask ^= UI_EDIT_MASK_VOL;
        else if (ui->cur_field == 3 || ui->cur_field == 4) ui->edit_mask ^= UI_EDIT_MASK_CMD;
        return;
    }
    if (k == SDLK_PERIOD) {
        handle_pattern_clear_field(doc, ui);
        return;
    }
    if (ui->cur_field == 0) {
        if (k == SDLK_1) {
            st3_cell_t *c = st3_doc_cell(doc, ui->cur_pat, ui->cur_row, ui->cur_ch);
            if (c && c->note != ST3DOC_NOTE_CUT) {
                ui_undo_push_cell(ui, ui->cur_pat, ui->cur_row, ui->cur_ch, 0, c->note, ST3DOC_NOTE_CUT);
                c->note = ST3DOC_NOTE_CUT;
                doc->dirty = true;
                ui_input_sync_pattern(doc, ui->cur_pat);
            }
            advance_after_note_entry(ui, ui->cur_ch, true);
            return;
        }
        if (k == SDLK_4) {
            const st3_cell_t *c = st3_doc_cell(doc, ui->cur_pat, ui->cur_row, ui->cur_ch);
            if (c && c->note != ST3DOC_NOTE_NONE && c->note != ST3DOC_NOTE_CUT) {
                uint8_t ains = c->ins ? c->ins : (uint8_t)ui->cur_ins;
                if (ains >= 1 && ains <= doc->ins_num) {
                    st3_engine_audition_note(ui->cur_ch, c->note, ains, c->vol);
                }
            }
            int step = (ui->edit_step > 0) ? ui->edit_step : 1;
            ui->cur_row = (ui->cur_row + step) % 64;
            return;
        }
        if (k == SDLK_8) {
            for (int ch = 0; ch < 32; ch++) {
                const st3_cell_t *c = st3_doc_cell(doc, ui->cur_pat, ui->cur_row, ch);
                if (!c || c->note == ST3DOC_NOTE_NONE || c->note == ST3DOC_NOTE_CUT) continue;
                uint8_t ains = c->ins ? c->ins : (uint8_t)ui->cur_ins;
                if (ains >= 1 && ains <= doc->ins_num) {
                    st3_engine_audition_note(ch, c->note, ains, c->vol);
                }
            }
            int step = (ui->edit_step > 0) ? ui->edit_step : 1;
            ui->cur_row = (ui->cur_row + step) % 64;
            return;
        }
        uint8_t nk = ui_note_key(k, ui->base_oct);
        if (nk != ST3DOC_NOTE_NONE) {
            ui->last_note = nk;
            if (ui->chord_idx >= 0 && ui->chord_idx < ST3_CHORD_COUNT) {
                const st3_chord_t *ch_def = &ui->cfg.chords[ui->chord_idx];
                int base_semi = (ch_def->notes[0] >= 0) ? (int)ch_def->notes[0] : 0;
                int base_lin = (int)(nk >> 4) * 12 + (int)(nk & 0x0Fu);
                bool changed = false;
                for (int j = 0; j < ST3_CHORD_NOTES; j++) {
                    if (ch_def->notes[j] < 0) continue;
                    int tch = ui->cur_ch + j;
                    if (tch >= 32) break;
                    int lin = base_lin + ((int)ch_def->notes[j] - base_semi);
                    if (lin < 0) lin = 0;
                    if (lin > 95) lin = 95;
                    uint8_t cn = (uint8_t)(((lin / 12) << 4) | (lin % 12));
                    if (write_note_to_cell(doc, ui, tch, ui->cur_row, cn, 0)) changed = true;
                }
                if (changed) {
                    doc->dirty = true;
                    ui_input_sync_pattern(doc, ui->cur_pat);
                }
                advance_after_note_entry(ui, ui->cur_ch, false);
            } else {
                int edit_ch = ui->cur_ch;
                if (write_note_to_cell(doc, ui, edit_ch, ui->cur_row, nk, 0)) {
                    doc->dirty = true;
                    ui_input_sync_pattern(doc, ui->cur_pat);
                }
                advance_after_note_entry(ui, edit_ch, true);
            }
        }
    } else if (ui->cur_field == 3) {
        if (k >= SDLK_a && k <= SDLK_z) {
            uint8_t cmd = (uint8_t)(k - SDLK_a + 1);
            st3_cell_t *c = st3_doc_cell(doc, ui->cur_pat, ui->cur_row, ui->cur_ch);
            if (c) {
                uint8_t before = c->cmd;
                if (before != cmd) {
                    ui_undo_push_cell(ui, ui->cur_pat, ui->cur_row, ui->cur_ch, 3, before, cmd);
                    c->cmd = cmd;
                    doc->dirty = true;
                    ui_input_sync_pattern(doc, ui->cur_pat);
                }
                ui->last_cmd = cmd;
                ui->last_info = c->info;
            }
            ui->cur_field = 4;
            ui->hex_high = true;
        }
    } else if (nib >= 0) {
        ui_edit_cell(doc, ui, nib, ui->hex_high);
        st3_cell_t *c = st3_doc_cell(doc, ui->cur_pat, ui->cur_row, ui->cur_ch);
        if (c) {
            if (ui->cur_field == 1 && c->ins >= 1 && c->ins <= doc->ins_num) ui->cur_ins = c->ins;
            else if (ui->cur_field == 2) ui->last_vol = c->vol;
            else if (ui->cur_field == 4) { ui->last_cmd = c->cmd; ui->last_info = c->info; }
        }
        ui->hex_high = !ui->hex_high;
        ui_input_sync_pattern(doc, ui->cur_pat);
    }
}

void ui_input_handle_pattern_key(SDL_Keycode k, bool ctrl, bool alt, bool shift,
                                 int nib, st3_doc_t *doc, ui_t *ui) {
    switch (k) {
    case SDLK_SPACE:
        st3_engine_toggle_pause();
        break;
    case SDLK_LEFT:
        if (ctrl) { if (doc->data && ui->cur_pat > 0) ui->cur_pat--; }
        else if (ui->cur_field > 0) ui->cur_field--;
        else if (ui->cur_ch > 0) { ui->cur_ch--; ui->cur_field = 4; ui_sync_pattern_scroll(ui); }
        ui->hex_high = true;
        break;
    case SDLK_RIGHT:
        if (ctrl) { if (doc->data && ui->cur_pat + 1 < doc->pat_num) ui->cur_pat++; }
        else if (ui->cur_field < 4) ui->cur_field++;
        else if (ui->cur_ch < 31) { ui->cur_ch++; ui->cur_field = 0; ui_sync_pattern_scroll(ui); }
        ui->hex_high = true;
        break;
    case SDLK_LEFTBRACKET:
        if (doc->data) {
            if (shift) adjust_global_speed(doc, ui, -1);
            else switch_pattern_rel(doc, ui, -1);
        }
        break;
    case SDLK_RIGHTBRACKET:
        if (doc->data) {
            if (shift) adjust_global_speed(doc, ui, 1);
            else switch_pattern_rel(doc, ui, 1);
        }
        break;
    case '{':
        if (doc->data) adjust_global_speed(doc, ui, -1);
        break;
    case '}':
        if (doc->data) adjust_global_speed(doc, ui, 1);
        break;
    case SDLK_BACKSPACE:
        if (!ctrl && !alt) {
            int step = (ui->edit_step > 0) ? ui->edit_step : 1;
            ui->cur_row = (ui->cur_row - step + 64) % 64;
            if ((ui->poly_mask & (1u << ui->cur_ch)) != 0) {
                for (int s = 1; s < 32; s++) {
                    int cand = (ui->cur_ch - s + 32) % 32;
                    if ((ui->poly_mask & (1u << cand)) != 0) {
                        ui->cur_ch = cand;
                        ui_sync_pattern_scroll(ui);
                        break;
                    }
                }
            }
            ui->hex_high = true;
        } else {
            handle_pattern_default_key(k, ctrl, alt, shift, nib, doc, ui);
        }
        break;
    case SDLK_UP: {
        int step = (ui->edit_step > 0) ? ui->edit_step : 1;
        ui->cur_row = (ui->cur_row >= step) ? (ui->cur_row - step) : 0;
        ui->hex_high = true;
        break;
    }
    case SDLK_DOWN: {
        int step = (ui->edit_step > 0) ? ui->edit_step : 1;
        ui->cur_row = (ui->cur_row + step < 64) ? (ui->cur_row + step) : 63;
        ui->hex_high = true;
        break;
    }
    case SDLK_PAGEUP: {
        int step = (ui->beat_rows > 0) ? (ui->beat_rows * 4) : 16;
        if (step > 64) step = 64;
        ui->cur_row = ui->cur_row >= step ? ui->cur_row - step : 0;
        ui->hex_high = true;
        break;
    }
    case SDLK_PAGEDOWN: {
        int step = (ui->beat_rows > 0) ? (ui->beat_rows * 4) : 16;
        if (step > 64) step = 64;
        ui->cur_row = ui->cur_row + step < 64 ? ui->cur_row + step : 63;
        ui->hex_high = true;
        break;
    }
    case SDLK_HOME:
        if (ctrl) {
            if (ui->cur_row > 0) ui->cur_row--;
        } else if (ui->cur_field != 0) {
            ui->cur_field = 0;
        } else if (ui->cur_row != 0) {
            ui->cur_row = 0;
        } else {
            ui->cur_ch = 0;
            ui_sync_pattern_scroll(ui);
        }
        ui->hex_high = true;
        break;
    case SDLK_END:
        if (ctrl) {
            if (ui->cur_row < 63) ui->cur_row++;
        } else if (ui->cur_field != 4) {
            ui->cur_field = 4;
        } else if (ui->cur_row != 63) {
            ui->cur_row = 63;
        } else {
            int last_ch = 31;
            if (doc && doc->data) {
                last_ch = 0;
                for (int c = 0; c < 32; c++) {
                    if (doc->channels[c] < 128u) last_ch = c;
                }
            }
            ui->cur_ch = last_ch;
            ui_sync_pattern_scroll(ui);
        }
        ui->hex_high = true;
        break;
    case SDLK_TAB:
        ui->cur_ch = (ui->cur_ch + (shift ? -1 : 1) + 32) % 32;
        ui_sync_pattern_scroll(ui);
        ui->hex_high = true;
        break;
    case SDLK_PLUS: case SDLK_KP_PLUS: case SDLK_EQUALS:
        switch_pattern_rel(doc, ui, shift ? 4 : 1);
        break;
    case SDLK_MINUS: case SDLK_KP_MINUS:
        switch_pattern_rel(doc, ui, shift ? -4 : -1);
        break;
    case SDLK_INSERT:
        if (ctrl && doc->data) {
            int np = st3_doc_add_pattern(doc);
            if (np >= 0) {
                ui->cur_pat = np;
                ui->cur_row = 0;
                ui->top_row = 0;
                ui->blk_active = false;
                ui_input_reload_engine(doc);
            }
        } else if (!ctrl && !alt && doc->data) {
            uint32_t mask = shift ? 0xFFFFFFFFu : ui_chord_channel_mask(ui);
            if (shift) ui_pattern_snapshot_save(doc, ui);
            if (ui_pattern_insert_row(doc, ui, ui->cur_pat, ui->cur_row, mask) > 0) {
                ui_input_sync_pattern(doc, ui->cur_pat);
            }
        }
        break;
    case SDLK_DELETE:
        if (doc->data) {
            if (ctrl) {
                if (st3_doc_delete_pattern(doc, ui->cur_pat) == 0) {
                    if (ui->cur_pat >= doc->pat_num) ui->cur_pat = doc->pat_num - 1;
                    ui->blk_active = false;
                    ui_input_reload_engine(doc);
                }
            } else {
                uint32_t mask = shift ? 0xFFFFFFFFu : ui_chord_channel_mask(ui);
                if (shift) ui_pattern_snapshot_save(doc, ui);
                if (ui_pattern_delete_row(doc, ui, ui->cur_pat, ui->cur_row, mask) > 0) {
                    ui_input_sync_pattern(doc, ui->cur_pat);
                }
            }
        }
        break;
    default:
        handle_pattern_default_key(k, ctrl, alt, shift, nib, doc, ui);
        break;
    }
}
