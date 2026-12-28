#ifndef ST3_UI_GRID_H
#define ST3_UI_GRID_H

#include <SDL2/SDL.h>
#include <stdbool.h>

#define UI_COLS 80
#define UI_ROWS 25
#define UI_CW 8
#define UI_CH 16

void ui_grid_set_bold(bool bold);
void ui_draw_char(SDL_Renderer *r, int col, int row, unsigned char c, SDL_Color fg, SDL_Color bg);
void ui_draw_text(SDL_Renderer *r, int col, int row, SDL_Color fg, SDL_Color bg, const char *text);
void ui_draw_hline(SDL_Renderer *r, int row, SDL_Color fg, SDL_Color bg);

#endif
