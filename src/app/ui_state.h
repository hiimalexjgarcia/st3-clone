#ifndef ST3_UI_STATE_H
#define ST3_UI_STATE_H

#include <SDL2/SDL_keycode.h>
#include <stdbool.h>
#include <stdint.h>

#include "engine/st3_doc.h"

#define UI_PAGE_ORDERS 0
#define UI_PAGE_PATTERN 1
#define UI_PAGE_INSTRUMENTS 2
#define UI_PAGE_LIBRARY 3
#define UI_PAGE_INFO 4
#define UI_PAGE_STATUS 5
#define UI_PAGE_HELP 6
#define UI_PAGE_SETUP 7
#define UI_PAGE_COUNT 8

typedef struct {
    const char *name;
    const char *key;
} ui_page_info_t;

const ui_page_info_t *ui_page_info(int page);

typedef enum { U_CELL = 0, U_ORDER = 1, U_GLOB = 2 } undo_kind_t;
typedef struct {
    undo_kind_t kind;
    int a, b, c, d;
    int before, after;
} undo_t;
#define UNDO_MAX 2048

typedef struct {
    int page;
    int cur_pat, cur_row, cur_ch, cur_field; /* F2: field 0=note 1=ins 2=vol 3=cmd 4=info */
    int top_row;
    int ord_row; /* F1 order list cursor */
    int ins_row; /* F3 instrument list cursor */
    int base_oct;
    int edit_step;
    bool hex_high;
    undo_t undo[UNDO_MAX];
    int undo_len, undo_pos;
    /* input prompt */
    bool input_active;
    bool input_skip_text;
    char input_buf[256];
    char input_prompt[64];
    int input_kind; /* 1=saveas,2=songname,3=insname,4=load */
    int input_ins;
    bool mark_set;
    int mark_pat;
    int mark_row;
    bool menu_open;
    int menu_sel;
} ui_t;

void ui_init(ui_t *ui);
void ui_reset_for_module(ui_t *ui);
void ui_undo_push(ui_t *ui, undo_t u);
void ui_undo_push_cell(ui_t *ui, int pat, int row, int ch, int field, uint8_t before, uint8_t after);
uint8_t *ui_cell_field(st3_cell_t *c, int field);
void ui_apply_undo(st3_doc_t *doc, ui_t *ui, bool redo);
void ui_cell_text(const st3_cell_t *c, char out[14]);
int ui_hex_nibble(SDL_Keycode k, SDL_Keymod mod);
uint8_t ui_note_key(SDL_Keycode k, int base_oct);
void ui_edit_cell(st3_doc_t *doc, ui_t *ui, int nibble, bool high);

#endif
