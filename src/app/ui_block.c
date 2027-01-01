#include "app/ui_state.h"

#include <string.h>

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
    ui->clip_whole_ch = (r0 == 0 && r1 == 63 && c0 == c1);
    ui->clip_whole_pat = (r0 == 0 && r1 == 63 && c0 == 0 && c1 == 31);
    ui->clip_rows = rows;
    ui->clip_cols = cols;
    return idx;
}

static st3_cell_t empty_cell(void) {
    st3_cell_t e = {
        .note = ST3DOC_NOTE_NONE,
        .ins = 0,
        .vol = ST3DOC_VOL_NONE,
        .cmd = 0,
        .info = 0,
    };
    return e;
}

static void active_area_bounds(const ui_t *ui, int *r0, int *r1, int *c0, int *c1) {
    if (ui->blk_active && ui->blk_pat == ui->cur_pat) {
        block_bounds(ui, r0, r1, c0, c1);
    } else {
        *r0 = *r1 = ui->cur_row;
        *c0 = *c1 = ui->cur_ch;
    }
}

int ui_block_paste_mode(st3_doc_t *doc, ui_t *ui, int mode) {
    if (!doc || !ui || !ui->clip_valid || !doc->patterns) return -1;
    if (ui->cur_pat < 0 || ui->cur_pat >= doc->pat_num) return -1;
    int base_r = ui->cur_row;
    int base_c = ui->cur_ch;
    if ((mode == UI_PASTE_PASTE || mode == UI_PASTE_OVERWRITE) && ui->clip_whole_pat) {
        base_r = 0;
        base_c = 0;
    } else if (mode == UI_PASTE_OVERWRITE && ui->clip_whole_ch) {
        base_r = 0;
    }
    int changed = 0;
    for (int dr = 0; dr < ui->clip_rows; dr++) {
        int r = base_r + dr;
        if (r >= 64) break;
        for (int dc = 0; dc < ui->clip_cols; dc++) {
            int ch = base_c + dc;
            if (ch >= 32) break;
            st3_cell_t *dst = st3_doc_cell(doc, ui->cur_pat, r, ch);
            if (!dst) continue;
            st3_cell_t src = ui->clip[dr * ui->clip_cols + dc];
            st3_cell_t before = *dst;
            st3_cell_t after = before;
            if (mode == UI_PASTE_MIX) {
                if (after.note == ST3DOC_NOTE_NONE && src.note != ST3DOC_NOTE_NONE) after.note = src.note;
                if (after.ins == 0 && src.ins != 0) after.ins = src.ins;
                if (after.vol == ST3DOC_VOL_NONE && src.vol != ST3DOC_VOL_NONE) after.vol = src.vol;
                if (after.cmd == 0 && after.info == 0 && (src.cmd != 0 || src.info != 0)) {
                    after.cmd = src.cmd;
                    after.info = src.info;
                }
            } else if (mode == UI_PASTE_PASTE) {
                if (src.note != ST3DOC_NOTE_NONE) after.note = src.note;
                if (src.ins != 0) after.ins = src.ins;
                if (src.vol != ST3DOC_VOL_NONE) after.vol = src.vol;
                if (src.cmd != 0 || src.info != 0) {
                    after.cmd = src.cmd;
                    after.info = src.info;
                }
            } else if (mode == UI_PASTE_NOTES_ONLY) {
                after.note = src.note;
                after.ins = src.ins;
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

int ui_block_paste(st3_doc_t *doc, ui_t *ui, bool mix_only) {
    return ui_block_paste_mode(doc, ui, mix_only ? UI_PASTE_MIX : UI_PASTE_OVERWRITE);
}

int ui_block_clear(st3_doc_t *doc, ui_t *ui) {
    if (!doc || !ui || !doc->patterns || ui->cur_pat < 0 || ui->cur_pat >= doc->pat_num) return -1;
    int r0, r1, c0, c1;
    active_area_bounds(ui, &r0, &r1, &c0, &c1);
    st3_cell_t empty = empty_cell();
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

int ui_block_clear_cmd(st3_doc_t *doc, ui_t *ui) {
    if (!doc || !ui || !doc->patterns || ui->cur_pat < 0 || ui->cur_pat >= doc->pat_num) return -1;
    int r0, r1, c0, c1;
    active_area_bounds(ui, &r0, &r1, &c0, &c1);
    int changed = 0;
    for (int r = r0; r <= r1; r++) {
        for (int ch = c0; ch <= c1; ch++) {
            st3_cell_t *dst = st3_doc_cell(doc, ui->cur_pat, r, ch);
            if (!dst) continue;
            if (dst->cmd != 0 || dst->info != 0) {
                if (dst->cmd != 0) ui_undo_push_cell(ui, ui->cur_pat, r, ch, 3, dst->cmd, 0);
                if (dst->info != 0) ui_undo_push_cell(ui, ui->cur_pat, r, ch, 4, dst->info, 0);
                dst->cmd = 0;
                dst->info = 0;
                changed++;
            }
        }
    }
    if (changed > 0) doc->dirty = true;
    return changed;
}

int ui_block_swap(st3_doc_t *doc, ui_t *ui) {
    if (!doc || !ui || !doc->patterns || ui->cur_pat < 0 || ui->cur_pat >= doc->pat_num) return -1;
    int r0, r1, c0, c1;
    active_area_bounds(ui, &r0, &r1, &c0, &c1);
    int rows = r1 - r0 + 1;
    int cols = c1 - c0 + 1;
    int dr0 = ui->cur_row;
    int dc0 = ui->cur_ch;
    if (dr0 + rows > 64) rows = 64 - dr0;
    if (dc0 + cols > 32) cols = 32 - dc0;
    if (rows <= 0 || cols <= 0) return 0;
    if (dr0 == r0 && dc0 == c0) return 0;

    size_t count = (size_t)rows * (size_t)cols;
    st3_cell_t *src_buf = (st3_cell_t *)malloc(count * sizeof(st3_cell_t));
    st3_cell_t *dst_buf = (st3_cell_t *)malloc(count * sizeof(st3_cell_t));
    if (!src_buf || !dst_buf) {
        free(src_buf);
        free(dst_buf);
        return -1;
    }

    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < cols; j++) {
            src_buf[i * cols + j] = *st3_doc_cell(doc, ui->cur_pat, r0 + i, c0 + j);
            dst_buf[i * cols + j] = *st3_doc_cell(doc, ui->cur_pat, dr0 + i, dc0 + j);
        }
    }

    int changed = 0;
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < cols; j++) {
            st3_cell_t *sc = st3_doc_cell(doc, ui->cur_pat, r0 + i, c0 + j);
            st3_cell_t before = *sc;
            st3_cell_t after = dst_buf[i * cols + j];
            if (memcmp(&before, &after, sizeof(before)) != 0) {
                push_cell_diff_undo(ui, ui->cur_pat, r0 + i, c0 + j, &before, &after);
                *sc = after;
                changed++;
            }
        }
    }
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < cols; j++) {
            st3_cell_t *dc = st3_doc_cell(doc, ui->cur_pat, dr0 + i, dc0 + j);
            st3_cell_t before = *dc;
            st3_cell_t after = src_buf[i * cols + j];
            if (memcmp(&before, &after, sizeof(before)) != 0) {
                push_cell_diff_undo(ui, ui->cur_pat, dr0 + i, dc0 + j, &before, &after);
                *dc = after;
                changed++;
            }
        }
    }

    free(src_buf);
    free(dst_buf);
    if (changed > 0) doc->dirty = true;
    return changed;
}

int ui_block_transpose(st3_doc_t *doc, ui_t *ui, int semitones) {
    if (!doc || !ui || !doc->patterns || ui->cur_pat < 0 || ui->cur_pat >= doc->pat_num) return -1;
    int r0, r1, c0, c1;
    active_area_bounds(ui, &r0, &r1, &c0, &c1);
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

int ui_block_set_vol(st3_doc_t *doc, ui_t *ui, uint8_t vol, bool notes_only) {
    if (!doc || !ui || !doc->patterns || ui->cur_pat < 0 || ui->cur_pat >= doc->pat_num) return -1;
    if (vol > 64u) vol = 64u;
    int r0, r1, c0, c1;
    active_area_bounds(ui, &r0, &r1, &c0, &c1);
    int changed = 0;
    for (int r = r0; r <= r1; r++) {
        for (int ch = c0; ch <= c1; ch++) {
            st3_cell_t *c = st3_doc_cell(doc, ui->cur_pat, r, ch);
            if (!c) continue;
            if (notes_only && (c->note == ST3DOC_NOTE_NONE || c->note == ST3DOC_NOTE_CUT)) continue;
            if (c->vol != vol) {
                ui_undo_push_cell(ui, ui->cur_pat, r, ch, 2, c->vol, vol);
                c->vol = vol;
                changed++;
            }
        }
    }
    if (changed > 0) doc->dirty = true;
    return changed;
}

int ui_block_set_ins(st3_doc_t *doc, ui_t *ui, uint8_t ins) {
    if (!doc || !ui || !doc->patterns || ui->cur_pat < 0 || ui->cur_pat >= doc->pat_num) return -1;
    int r0, r1, c0, c1;
    active_area_bounds(ui, &r0, &r1, &c0, &c1);
    int changed = 0;
    for (int r = r0; r <= r1; r++) {
        for (int ch = c0; ch <= c1; ch++) {
            st3_cell_t *c = st3_doc_cell(doc, ui->cur_pat, r, ch);
            if (!c) continue;
            bool has_note = (c->note != ST3DOC_NOTE_NONE && c->note != ST3DOC_NOTE_CUT);
            if (!has_note && c->ins == 0) continue;
            if (c->ins != ins) {
                ui_undo_push_cell(ui, ui->cur_pat, r, ch, 1, c->ins, ins);
                c->ins = ins;
                changed++;
            }
        }
    }
    if (changed > 0) doc->dirty = true;
    return changed;
}

int ui_block_scale_vol(st3_doc_t *doc, ui_t *ui, int num, int den) {
    if (!doc || !ui || !doc->patterns || den <= 0 || ui->cur_pat < 0 || ui->cur_pat >= doc->pat_num) return -1;
    int r0, r1, c0, c1;
    active_area_bounds(ui, &r0, &r1, &c0, &c1);
    int changed = 0;
    for (int r = r0; r <= r1; r++) {
        for (int ch = c0; ch <= c1; ch++) {
            st3_cell_t *c = st3_doc_cell(doc, ui->cur_pat, r, ch);
            if (!c) continue;
            int base = -1;
            if (c->vol <= 64u) {
                base = (int)c->vol;
            } else if (c->note != ST3DOC_NOTE_NONE && c->note != ST3DOC_NOTE_CUT &&
                       c->ins >= 1u && c->ins <= doc->ins_num) {
                st3_ins_info_t info;
                if (st3_doc_get_instrument(doc, c->ins, &info) == 0 && info.type != 0u) {
                    base = (info.vol <= 64u) ? (int)info.vol : 64;
                }
            }
            if (base < 0) continue;
            int nv = (base * num) / den;
            if (nv < 0) nv = 0;
            if (nv > 64) nv = 64;
            if (c->vol != (uint8_t)nv) {
                ui_undo_push_cell(ui, ui->cur_pat, r, ch, 2, c->vol, (uint8_t)nv);
                c->vol = (uint8_t)nv;
                changed++;
            }
        }
    }
    if (changed > 0) doc->dirty = true;
    return changed;
}

int ui_block_double_len(st3_doc_t *doc, ui_t *ui) {
    if (!doc || !ui || !doc->patterns || ui->cur_pat < 0 || ui->cur_pat >= doc->pat_num) return -1;
    int r0, r1, c0, c1;
    active_area_bounds(ui, &r0, &r1, &c0, &c1);
    int span = 64 - r0;
    int cols = c1 - c0 + 1;
    if (span <= 0 || cols <= 0) return 0;

    st3_cell_t *buf = (st3_cell_t *)malloc((size_t)span * (size_t)cols * sizeof(st3_cell_t));
    if (!buf) return -1;
    st3_cell_t empty = empty_cell();
    for (int i = 0; i < span * cols; i++) buf[i] = empty;

    for (int dr = 0; dr <= r1 - r0; dr++) {
        int out_dr = dr * 2;
        if (out_dr >= span) break;
        for (int j = 0; j < cols; j++) {
            buf[out_dr * cols + j] = *st3_doc_cell(doc, ui->cur_pat, r0 + dr, c0 + j);
        }
    }

    int changed = 0;
    for (int dr = 0; dr < span; dr++) {
        for (int j = 0; j < cols; j++) {
            st3_cell_t *dst = st3_doc_cell(doc, ui->cur_pat, r0 + dr, c0 + j);
            st3_cell_t before = *dst;
            st3_cell_t after = buf[dr * cols + j];
            if (memcmp(&before, &after, sizeof(before)) != 0) {
                push_cell_diff_undo(ui, ui->cur_pat, r0 + dr, c0 + j, &before, &after);
                *dst = after;
                changed++;
            }
        }
    }
    free(buf);
    if (ui->blk_active && ui->blk_pat == ui->cur_pat) {
        int nr1 = r0 + (r1 - r0) * 2;
        if (nr1 > 63) nr1 = 63;
        ui->blk_r0 = r0;
        ui->blk_r1 = nr1;
    }
    if (changed > 0) doc->dirty = true;
    return changed;
}

int ui_block_halve_len(st3_doc_t *doc, ui_t *ui) {
    if (!doc || !ui || !doc->patterns || ui->cur_pat < 0 || ui->cur_pat >= doc->pat_num) return -1;
    int r0, r1, c0, c1;
    active_area_bounds(ui, &r0, &r1, &c0, &c1);
    int len = r1 - r0 + 1;
    int cols = c1 - c0 + 1;
    if (len <= 0 || cols <= 0) return 0;

    st3_cell_t *buf = (st3_cell_t *)malloc((size_t)len * (size_t)cols * sizeof(st3_cell_t));
    if (!buf) return -1;
    st3_cell_t empty = empty_cell();
    for (int i = 0; i < len * cols; i++) buf[i] = empty;

    for (int i = 0; i < len; i++) {
        int sr = r0 + i * 2;
        if (sr >= 64) break;
        for (int j = 0; j < cols; j++) {
            buf[i * cols + j] = *st3_doc_cell(doc, ui->cur_pat, sr, c0 + j);
        }
    }

    int changed = 0;
    for (int i = 0; i < len; i++) {
        if (r0 + i >= 64) break;
        for (int j = 0; j < cols; j++) {
            st3_cell_t *dst = st3_doc_cell(doc, ui->cur_pat, r0 + i, c0 + j);
            st3_cell_t before = *dst;
            st3_cell_t after = buf[i * cols + j];
            if (memcmp(&before, &after, sizeof(before)) != 0) {
                push_cell_diff_undo(ui, ui->cur_pat, r0 + i, c0 + j, &before, &after);
                *dst = after;
                changed++;
            }
        }
    }
    free(buf);
    if (changed > 0) doc->dirty = true;
    return changed;
}

int ui_block_slide_vol(st3_doc_t *doc, ui_t *ui) {
    if (!doc || !ui || !doc->patterns || ui->cur_pat < 0 || ui->cur_pat >= doc->pat_num) return -1;
    int r0, r1, c0, c1;
    active_area_bounds(ui, &r0, &r1, &c0, &c1);
    if (r1 <= r0) return 0;
    int span = r1 - r0;
    int changed = 0;
    for (int ch = c0; ch <= c1; ch++) {
        const st3_cell_t *cs = st3_doc_cell(doc, ui->cur_pat, r0, ch);
        const st3_cell_t *ce = st3_doc_cell(doc, ui->cur_pat, r1, ch);
        if (!cs || !ce || cs->vol > 64u || ce->vol > 64u) continue;
        int v0 = (int)cs->vol;
        int v1 = (int)ce->vol;
        for (int r = r0; r <= r1; r++) {
            int dr = r - r0;
            int v = (v0 * (span - dr) + v1 * dr + span / 2) / span;
            if (v < 0) v = 0;
            if (v > 64) v = 64;
            st3_cell_t *dst = st3_doc_cell(doc, ui->cur_pat, r, ch);
            if (dst && dst->vol != (uint8_t)v) {
                ui_undo_push_cell(ui, ui->cur_pat, r, ch, 2, dst->vol, (uint8_t)v);
                dst->vol = (uint8_t)v;
                changed++;
            }
        }
    }
    if (changed > 0) doc->dirty = true;
    return changed;
}

int ui_pattern_insert_row(st3_doc_t *doc, ui_t *ui, int pat, int row, uint32_t ch_mask) {
    if (!doc || !ui || !doc->patterns || pat < 0 || pat >= doc->pat_num || row < 0 || row >= 64) return -1;
    st3_cell_t empty = empty_cell();
    int changed = 0;
    for (int ch = 0; ch < 32; ch++) {
        if ((ch_mask & (1u << ch)) == 0) continue;
        for (int r = 63; r > row; r--) {
            st3_cell_t *dst = st3_doc_cell(doc, pat, r, ch);
            st3_cell_t *src = st3_doc_cell(doc, pat, r - 1, ch);
            if (memcmp(dst, src, sizeof(*dst)) != 0) {
                push_cell_diff_undo(ui, pat, r, ch, dst, src);
                *dst = *src;
                changed++;
            }
        }
        st3_cell_t *top = st3_doc_cell(doc, pat, row, ch);
        if (memcmp(top, &empty, sizeof(empty)) != 0) {
            push_cell_diff_undo(ui, pat, row, ch, top, &empty);
            *top = empty;
            changed++;
        }
    }
    if (changed > 0) doc->dirty = true;
    return changed;
}

int ui_pattern_delete_row(st3_doc_t *doc, ui_t *ui, int pat, int row, uint32_t ch_mask) {
    if (!doc || !ui || !doc->patterns || pat < 0 || pat >= doc->pat_num || row < 0 || row >= 64) return -1;
    st3_cell_t empty = empty_cell();
    int changed = 0;
    for (int ch = 0; ch < 32; ch++) {
        if ((ch_mask & (1u << ch)) == 0) continue;
        for (int r = row; r < 63; r++) {
            st3_cell_t *dst = st3_doc_cell(doc, pat, r, ch);
            st3_cell_t *src = st3_doc_cell(doc, pat, r + 1, ch);
            if (memcmp(dst, src, sizeof(*dst)) != 0) {
                push_cell_diff_undo(ui, pat, r, ch, dst, src);
                *dst = *src;
                changed++;
            }
        }
        st3_cell_t *bot = st3_doc_cell(doc, pat, 63, ch);
        if (memcmp(bot, &empty, sizeof(empty)) != 0) {
            push_cell_diff_undo(ui, pat, 63, ch, bot, &empty);
            *bot = empty;
            changed++;
        }
    }
    if (changed > 0) doc->dirty = true;
    return changed;
}

void ui_pattern_snapshot_save(const st3_doc_t *doc, ui_t *ui) {
    if (!doc || !ui || !doc->patterns || ui->cur_pat < 0 || ui->cur_pat >= doc->pat_num) return;
    memcpy(ui->pat_snap, doc->patterns + (size_t)ui->cur_pat * 64u * 32u,
           64u * 32u * sizeof(st3_cell_t));
    ui->pat_snap_valid = true;
    ui->pat_snap_pat = ui->cur_pat;
}

int ui_pattern_snapshot_restore(st3_doc_t *doc, ui_t *ui) {
    if (!doc || !ui || !doc->patterns || !ui->pat_snap_valid) return -1;
    if (ui->cur_pat < 0 || ui->cur_pat >= doc->pat_num) return -1;
    memcpy(doc->patterns + (size_t)ui->cur_pat * 64u * 32u,
           ui->pat_snap, 64u * 32u * sizeof(st3_cell_t));
    doc->dirty = true;
    return 0;
}

