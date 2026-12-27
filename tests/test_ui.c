#include "app/ui_state.h"

#include <stdio.h>
#include <string.h>

static int check(int cond, const char *msg) {
    if (!cond) {
        fprintf(stderr, "FAIL: %s\n", msg);
        return 1;
    }
    return 0;
}

static int test_cell_text(void) {
    char out[16];
    st3_cell_t c = {
        .note = ST3DOC_NOTE_NONE,
        .ins = 0,
        .vol = ST3DOC_VOL_NONE,
        .cmd = 0,
        .info = 0,
    };

    ui_cell_text(&c, out);
    if (check(strcmp(out, "... .. .. ...") == 0 && strlen(out) == 13, "empty cell text")) return 1;

    c.note = ST3DOC_NOTE_CUT;
    ui_cell_text(&c, out);
    if (check(strcmp(out, "^^^ .. .. ...") == 0 && strlen(out) == 13, "note cut text")) return 1;

    c.note = 0x00; /* C-0 */
    c.ins = 1;
    c.vol = 0x00;
    c.cmd = 1;     /* A */
    c.info = 0x06;
    ui_cell_text(&c, out);
    if (check(strcmp(out, "C-0 01 00 A06") == 0 && strlen(out) == 13, "C-0 vol 00 A06 text")) return 1;

    c.note = 0x4B; /* B-4 */
    c.ins = 0;
    c.vol = ST3DOC_VOL_NONE;
    c.cmd = 0;
    c.info = 0;
    ui_cell_text(&c, out);
    if (check(strcmp(out, "B-4 .. .. ...") == 0 && strlen(out) == 13, "B-4 text")) return 1;

    return 0;
}

static int test_note_key(void) {
    if (check(ui_note_key(SDLK_z, 4) == 0x40, "z -> C-4")) return 1;
    if (check(ui_note_key(SDLK_m, 4) == 0x4B, "m -> B-4")) return 1;
    if (check(ui_note_key(SDLK_q, 4) == 0x50, "q -> C-5")) return 1;
    if (check(ui_note_key(SDLK_p, 7) == 0x74, "octave clamp at 7")) return 1;
    if (check(ui_note_key(SDLK_1, 4) == ST3DOC_NOTE_NONE, "1 unmapped")) return 1;
    if (check(ui_note_key(SDLK_a, 4) == ST3DOC_NOTE_NONE, "a unmapped")) return 1;
    return 0;
}

static int test_edit_cell_and_undo(void) {
    st3_doc_t doc;
    if (check(st3_doc_new_empty(&doc) == 0, "new_empty")) return 1;

    ui_t ui;
    ui_init(&ui);
    ui.page = UI_PAGE_PATTERN;
    ui.cur_pat = 0;
    ui.cur_row = 3;
    ui.cur_ch = 2;
    ui.cur_field = 2; /* vol */

    st3_cell_t *c = st3_doc_cell(&doc, 0, 3, 2);
    if (check(c != NULL && c->vol == ST3DOC_VOL_NONE, "initial vol none")) {
        st3_doc_free(&doc);
        return 1;
    }

    /* High nibble 2, low nibble 5 from ST3DOC_VOL_NONE -> 0x20 -> 0x25 */
    ui_edit_cell(&doc, &ui, 0x2, true);
    ui_edit_cell(&doc, &ui, 0x5, false);
    if (check(c->vol == 0x25, "vol edit 2,5 -> 0x25")) { st3_doc_free(&doc); return 1; }
    if (check(ui.undo_len == 2 && ui.undo_pos == 2, "two undo records pushed")) { st3_doc_free(&doc); return 1; }

    /* Clamp volume > 64 (0x40) */
    ui_edit_cell(&doc, &ui, 0x7, true);
    if (check(c->vol == 64, "vol clamped to 64")) { st3_doc_free(&doc); return 1; }

    /* Undo all the way back to ST3DOC_VOL_NONE, then redo */
    ui.cur_pat = 0;
    ui.cur_row = 0;
    ui.cur_ch = 0;
    ui.cur_field = 0;
    ui_apply_undo(&doc, &ui, false);
    if (check(c->vol == 0x25 && ui.cur_row == 3 && ui.cur_ch == 2 && ui.cur_field == 2, "undo clamp restores 0x25 and cursor")) {
        st3_doc_free(&doc);
        return 1;
    }
    ui_apply_undo(&doc, &ui, false);
    ui_apply_undo(&doc, &ui, false);
    if (check(c->vol == ST3DOC_VOL_NONE, "undo restores ST3DOC_VOL_NONE")) { st3_doc_free(&doc); return 1; }

    ui_apply_undo(&doc, &ui, true);
    ui_apply_undo(&doc, &ui, true);
    if (check(c->vol == 0x25, "redo restores 0x25")) { st3_doc_free(&doc); return 1; }

    /* Order undo/redo updates ord_row without clobbering F2 cur_row */
    ui.cur_row = 11;
    ui.ord_row = 0;
    ui.page = UI_PAGE_ORDERS;
    uint8_t before_ord = doc.orders[0];
    undo_t u = {.kind = U_ORDER, .a = 0, .b = 0, .c = 0, .d = 0, .before = before_ord, .after = 0x05};
    ui_undo_push(&ui, u);
    doc.orders[0] = 0x05;
    ui.ord_row = 1;
    ui_apply_undo(&doc, &ui, false);
    if (check(doc.orders[0] == before_ord && ui.ord_row == 0 && ui.cur_row == 11, "order undo preserves cur_row")) {
        st3_doc_free(&doc);
        return 1;
    }
    ui_apply_undo(&doc, &ui, true);
    if (check(doc.orders[0] == 0x05 && ui.ord_row == 0 && ui.cur_row == 11, "order redo preserves cur_row")) {
        st3_doc_free(&doc);
        return 1;
    }

    st3_doc_free(&doc);
    return 0;
}

int main(void) {
    if (test_cell_text() != 0) return 1;
    if (test_note_key() != 0) return 1;
    if (test_edit_cell_and_undo() != 0) return 1;
    printf("ok\n");
    return 0;
}
