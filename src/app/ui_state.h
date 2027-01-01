#ifndef ST3_UI_STATE_H
#define ST3_UI_STATE_H

#include <SDL2/SDL_keycode.h>
#include <stdbool.h>
#include <stdint.h>

#include "app/ui_browser.h"
#include "app/ui_config.h"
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

#define F1_ZONE_ORDERS   0
#define F1_ZONE_CHANNELS 1
#define F1_ZONE_GLOBALS  2
#define F1_ZONE_SONG     3
#define F1_ZONE_COUNT    4

#define UI_EDIT_MASK_INS 0x01u
#define UI_EDIT_MASK_VOL 0x02u
#define UI_EDIT_MASK_CMD 0x04u

#define UI_MOD_WARN_NOTE 0x01u
#define UI_MOD_WARN_INS  0x02u
#define UI_MOD_WARN_VOL  0x04u
#define UI_MOD_WARN_CMD  0x08u

#define F3_ZONE_LIST   0
#define F3_ZONE_SUBWIN 1

#define F3_COL_NAME  0
#define F3_COL_TYPE  1
#define F3_COL_VOL   2
#define F3_COL_C4SPD 3
#define F3_COL_TM    4
#define F3_COL_T     5
#define F3_COL_COUNT 6

#define SETUP_ZONE_SETTINGS 0
#define SETUP_ZONE_COLORS   1
#define SETUP_ZONE_DIRS     2
#define SETUP_ZONE_CHORDS   3
#define SETUP_ZONE_COUNT    4

#define UI_HELP_GLOBAL     0
#define UI_HELP_F1         1
#define UI_HELP_F2_EFFECTS 2
#define UI_HELP_F2_KEYS1   3
#define UI_HELP_F2_KEYS2   4
#define UI_HELP_F3_F4      5
#define UI_HELP_COUNT      6

#define UI_MENU_SUB_NONE 0
#define UI_MENU_SUB_FILE 1
#define UI_MENU_SUB_PLAY 2
#define UI_MENU_SUB_MISC 3

#define UI_CONFIRM_NONE          0
#define UI_CONFIRM_QUIT_DIRTY    1
#define UI_CONFIRM_NEW_DIRTY     2
#define UI_CONFIRM_LOAD_DIRTY    3
#define UI_CONFIRM_OVERWRITE_S3M 4
#define UI_CONFIRM_OVERWRITE_WAV 5

#define UI_PASTE_PASTE      0
#define UI_PASTE_OVERWRITE  1
#define UI_PASTE_MIX        2
#define UI_PASTE_NOTES_ONLY 3

#define UI_INFO_BOTTOM_NONE          0
#define UI_INFO_BOTTOM_TRACK5        1
#define UI_INFO_BOTTOM_TRACK8        2
#define UI_INFO_BOTTOM_TRACK18       3
#define UI_INFO_BOTTOM_CH_SCOPE      4
#define UI_INFO_BOTTOM_OUT_SCOPE     5
#define UI_INFO_BOTTOM_NOTE_SPECTRUM 6
#define UI_INFO_BOTTOM_NOTE_DOTS8    7
#define UI_INFO_BOTTOM_VALUES        8
#define UI_INFO_BOTTOM_COUNT         9

typedef enum {
    UI_INPUT_NONE = 0,
    UI_INPUT_SAVE_AS = 1,
    UI_INPUT_SONG_NAME = 2,
    UI_INPUT_INS_NAME = 3,
    UI_INPUT_LOAD = 4,
    UI_INPUT_EXPORT_WAV = 5,
    UI_INPUT_BEAT_ROWS = 6,
    UI_INPUT_INS_FILENAME = 7,
    UI_INPUT_SAVE_INS_HDR = 8,
    UI_INPUT_SAVE_INS_RAW = 9,
    UI_INPUT_LIB_CHDIR = 10,
    UI_INPUT_EXCHANGE_INS = 11,
    UI_INPUT_SWAP_INS = 12,
    UI_INPUT_C4SPD_NOTE = 13,
    UI_INPUT_INS_NUM = 14,
    UI_INPUT_SETUP_INS_DIR = 15,
    UI_INPUT_SETUP_SONG_DIR = 16,
    UI_INPUT_SETUP_CHORD_NAME = 17,
    UI_INPUT_SETUP_CHORD_NOTE = 18
} ui_input_kind_t;

typedef enum {
    UI_INLINE_NONE = 0,
    UI_INLINE_F3_NAME,
    UI_INLINE_F3_FILENAME,
    UI_INLINE_F1_SONG,
    UI_INLINE_SETUP_INS_DIR,
    UI_INLINE_SETUP_SONG_DIR,
    UI_INLINE_SETUP_CHORD_NAME
} ui_inline_field_t;

typedef enum {
    UI_INS_NUM_VOL = 0,
    UI_INS_NUM_C2SPD = 1,
    UI_INS_NUM_LBEG = 2,
    UI_INS_NUM_LEND = 3
} ui_ins_num_sub_t;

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
    int pat_left_ch;
    int beat_rows;
    uint8_t edit_mask;
    uint8_t last_note;
    uint8_t last_vol;
    uint8_t last_cmd;
    uint8_t last_info;
    int chord_idx;
    int alt_repeat_key;
    uint32_t poly_mask;
    int stat_count;
    int stat_ch[4];
    int ord_row; /* F1 order list cursor */
    int f1_zone;
    int f1_ch_row;
    bool f1_ch_pan;
    int f1_var_row;
    bool mod_edit_mode;
    int ins_row; /* F3 instrument list cursor */
    int cur_ins; /* 1-based active instrument for F2 auto-fill / F4 target */
    int ins_field; /* F3 subwindow editor field */
    int f3_zone;
    int f3_col;
    int f3_tm_ch;
    bool f3_text_view;
    int f3_text_scroll;
    bool f4_return_to_f3;
    int base_oct;
    int edit_step;
    bool hex_high;
    /* F2 block selection & clipboard */
    bool blk_active;
    int blk_pat, blk_r0, blk_r1, blk_c0, blk_c1;
    bool clip_valid;
    bool clip_whole_ch;
    bool clip_whole_pat;
    int clip_rows, clip_cols;
    st3_cell_t clip[64 * 32];
    bool pat_snap_valid;
    int pat_snap_pat;
    st3_cell_t pat_snap[64 * 32];
    /* File browsers */
    ui_browser_t lib_browser;
    ui_browser_t file_dialog;
    /* Setup / persistent config */
    st3_config_t cfg;
    char cfg_path[1024];
    int setup_zone;
    int setup_row;
    int setup_color_row;
    int setup_color_chan;
    int setup_dir_row;
    int setup_chord_row;
    int setup_chord_col;
    char setup_status[128];
    bool window_scale_dirty;
    int help_page;
    int help_prev_page;
    int info_eq_channels;
    int info_bottom_mode;
    int info_ch_scroll;
    undo_t undo[UNDO_MAX];
    int undo_len, undo_pos;
    /* input prompt */
    bool input_active;
    bool input_skip_text;
    bool text_input_on;
    char input_buf[256];
    char input_prompt[64];
    int input_kind; /* ui_input_kind_t */
    int input_ins;
    int input_sub;  /* ui_ins_num_sub_t for UI_INPUT_INS_NUM */
    char notice[128];
    bool mark_set;
    int mark_pat;
    int mark_row;
    bool menu_open;
    int menu_sel;
    int menu_sub;
    int menu_sub_sel;
    int confirm_kind;
    int confirm_sel;
    char confirm_msg[96];
    char confirm_path[UI_BROWSER_PATH_MAX];
    bool length_modal_open;
    st3_doc_length_info_t length_info;
} ui_t;

void ui_init(ui_t *ui);
void ui_reset_for_module(ui_t *ui);
void ui_undo_push(ui_t *ui, undo_t u);
void ui_undo_push_cell(ui_t *ui, int pat, int row, int ch, int field, uint8_t before, uint8_t after);
uint8_t *ui_cell_field(st3_cell_t *c, int field);
int ui_apply_undo(st3_doc_t *doc, ui_t *ui, bool redo);
int ui_active_order_count(const st3_doc_t *doc);
const char *ui_path_basename(const char *path);
void ui_note_text(uint8_t note, char out[4]);
void ui_cell_text(const st3_cell_t *c, char out[14]);
int ui_hex_nibble(SDL_Keycode k, SDL_Keymod mod);
uint8_t ui_note_key(SDL_Keycode k, int base_oct);
void ui_edit_cell(st3_doc_t *doc, ui_t *ui, int nibble, bool high);
void ui_block_begin(ui_t *ui);
void ui_block_end(ui_t *ui);
void ui_block_unmark(ui_t *ui);
bool ui_block_contains(const ui_t *ui, int pat, int row, int ch);
int ui_block_copy(const st3_doc_t *doc, ui_t *ui);
int ui_block_paste(st3_doc_t *doc, ui_t *ui, bool mix_only);
int ui_block_paste_mode(st3_doc_t *doc, ui_t *ui, int mode);
int ui_block_clear(st3_doc_t *doc, ui_t *ui);
int ui_block_clear_cmd(st3_doc_t *doc, ui_t *ui);
int ui_block_swap(st3_doc_t *doc, ui_t *ui);
int ui_block_transpose(st3_doc_t *doc, ui_t *ui, int semitones);
int ui_block_set_vol(st3_doc_t *doc, ui_t *ui, uint8_t vol, bool notes_only);
int ui_block_set_ins(st3_doc_t *doc, ui_t *ui, uint8_t ins);
int ui_block_scale_vol(st3_doc_t *doc, ui_t *ui, int num, int den);
int ui_block_double_len(st3_doc_t *doc, ui_t *ui);
int ui_block_halve_len(st3_doc_t *doc, ui_t *ui);
int ui_block_slide_vol(st3_doc_t *doc, ui_t *ui);
int ui_pattern_insert_row(st3_doc_t *doc, ui_t *ui, int pat, int row, uint32_t ch_mask);
int ui_pattern_delete_row(st3_doc_t *doc, ui_t *ui, int pat, int row, uint32_t ch_mask);
void ui_pattern_snapshot_save(const st3_doc_t *doc, ui_t *ui);
int ui_pattern_snapshot_restore(st3_doc_t *doc, ui_t *ui);
uint32_t ui_chord_channel_mask(const ui_t *ui);
int ui_default_note_ins_key(SDL_Keycode k);
int ui_chord_select_key(SDL_Keycode k);
void ui_sync_pattern_scroll(ui_t *ui);
int ui_toggle_stationary(ui_t *ui);
void ui_reset_stationary(ui_t *ui);
uint8_t ui_cell_mod_warn(const st3_cell_t *c);
uint8_t ui_parse_note_text(const char *s);
int ui_adlib_param_get(const uint8_t d[12], int field);
void ui_adlib_param_adjust(uint8_t d[12], int field, int delta);
ui_inline_field_t ui_inline_field(const st3_doc_t *doc, const ui_t *ui);

#endif
