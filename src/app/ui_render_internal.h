#ifndef ST3_UI_RENDER_INTERNAL_H
#define ST3_UI_RENDER_INTERNAL_H

#include <SDL2/SDL.h>
#include <stdint.h>

#include "app/ui_state.h"
#include "engine/st3_doc.h"
#include "engine/st3_engine.h"

typedef struct {
    SDL_Color panel;
    SDL_Color bevel_hi;
    SDL_Color bevel_lo;
    SDL_Color panel_fg;
    SDL_Color panel_dim;
    SDL_Color well_bg;
    SDL_Color well_fg;
    SDL_Color well_hi;
    SDL_Color well_white;
    SDL_Color beat4_bg;
    SDL_Color beat16_bg;
    SDL_Color ch_hdr_bg;
    SDL_Color ch_hdr_fg;
    SDL_Color cur_bg;
    SDL_Color field_bg;
    SDL_Color field_fg;
    SDL_Color play_bg;
    SDL_Color blk_bg;
    SDL_Color blk_beat;
    SDL_Color err_fg;
    SDL_Color menu_bg;
    SDL_Color menu_sel;
} ui_palette_t;

const ui_palette_t *ui_render_palette(void);
#define PAL (*ui_render_palette())

SDL_Color ui_render_vga6_color(const uint8_t rgb[3]);
unsigned char ui_render_cell_char(char ch);
void ui_draw_inline_text_field(SDL_Renderer *r, int x, int y, int width, int max_chars,
                               const char *text, bool active, SDL_Color fg_idle, SDL_Color bg_idle);

void ui_render_orders_page(SDL_Renderer *r, const st3_engine_state_t *st, const st3_doc_t *doc, const ui_t *ui);
void ui_render_pattern_page(SDL_Renderer *r, const st3_engine_state_t *st, const st3_doc_t *doc, ui_t *ui);

void ui_render_instruments_page(SDL_Renderer *r, const st3_doc_t *doc, const ui_t *ui);
void ui_render_browser_entries(SDL_Renderer *r, const ui_browser_t *b, int x, int y,
                               int rows, int name_w, SDL_Color bg, SDL_Color fg,
                               SDL_Color dir_fg, SDL_Color sel_fg, SDL_Color sel_bg);
void ui_render_library_page(SDL_Renderer *r, const ui_t *ui);

void ui_render_info_page(SDL_Renderer *r, const st3_engine_state_t *st,
                         const st3_engine_telemetry_t *tel, const st3_doc_t *doc, const ui_t *ui);

void ui_render_status_page(SDL_Renderer *r, const st3_engine_state_t *st, const st3_doc_t *doc);
void ui_render_setup_page(SDL_Renderer *r, const st3_engine_state_t *st, const ui_t *ui);
void ui_render_help_page(SDL_Renderer *r, const ui_t *ui);
void ui_render_footer_and_overlays(SDL_Renderer *r, const ui_t *ui);

#endif
