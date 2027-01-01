#ifndef ST3_UI_GRID_H
#define ST3_UI_GRID_H

#include <SDL2/SDL.h>
#include <stdbool.h>

#define UI_COLS 80
#define UI_ROWS 50
#define UI_CW 8
#define UI_CH 8
#define UI_LIB_VISIBLE_ROWS 24
#define UI_DIALOG_VISIBLE_ROWS 22

/* CP437 box-drawing, block, shade, arrow, and punctuation glyph bytes */
#define UI_GLYPH_ARROW_R   0x10u
#define UI_GLYPH_ARROW_L   0x11u
#define UI_GLYPH_ARROW_U   0x1Eu
#define UI_GLYPH_ARROW_D   0x1Fu
#define UI_GLYPH_SHADE1    0xB0u
#define UI_GLYPH_SHADE2    0xB1u
#define UI_GLYPH_SHADE3    0xB2u
#define UI_GLYPH_VLINE     0xB3u
#define UI_GLYPH_TEE_L     0xB4u
#define UI_GLYPH_CORNER_UR 0xBFu
#define UI_GLYPH_CORNER_LL 0xC0u
#define UI_GLYPH_TEE_U     0xC1u
#define UI_GLYPH_TEE_D     0xC2u
#define UI_GLYPH_TEE_R     0xC3u
#define UI_GLYPH_HLINE     0xC4u
#define UI_GLYPH_CROSS     0xC5u
#define UI_GLYPH_CORNER_LR 0xD9u
#define UI_GLYPH_CORNER_UL 0xDAu
#define UI_GLYPH_BLOCK     0xDBu
#define UI_GLYPH_HALF_B    0xDCu
#define UI_GLYPH_HALF_L    0xDDu
#define UI_GLYPH_HALF_R    0xDEu
#define UI_GLYPH_HALF_T    0xDFu
#define UI_GLYPH_MDOT      0xFAu
#define UI_GLYPH_CHECK     0xFBu
#define UI_GLYPH_SQUARE    0xFEu

void ui_grid_set_bold(bool bold);
void ui_draw_char(SDL_Renderer *r, int col, int row, unsigned char c, SDL_Color fg, SDL_Color bg);
void ui_draw_text(SDL_Renderer *r, int col, int row, SDL_Color fg, SDL_Color bg, const char *text);
void ui_draw_text_n(SDL_Renderer *r, int col, int row, int max_cols, SDL_Color fg, SDL_Color bg, const char *text);
void ui_fill_cells(SDL_Renderer *r, int col, int row, int cols, int rows, SDL_Color bg);
void ui_draw_hline(SDL_Renderer *r, int row, SDL_Color fg, SDL_Color bg);
void ui_draw_bevel_frame(SDL_Renderer *r, int col, int row, int cols, int rows,
                         SDL_Color fill, SDL_Color light, SDL_Color dark, bool sunken, int thickness);
void ui_draw_well(SDL_Renderer *r, int col, int row, int cols, int rows,
                  SDL_Color well_bg, SDL_Color light, SDL_Color dark);
void ui_draw_dotted_title(SDL_Renderer *r, int row, int col_start, int col_end,
                          SDL_Color line_fg, SDL_Color title_fg, SDL_Color bg, const char *title);
void ui_draw_channel_sep(SDL_Renderer *r, int col, int row, int rows, SDL_Color bar, SDL_Color bg);

#endif
