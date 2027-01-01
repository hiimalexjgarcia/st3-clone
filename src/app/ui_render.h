#ifndef ST3_UI_RENDER_H
#define ST3_UI_RENDER_H

#include <SDL2/SDL.h>

#include "app/ui_state.h"
#include "engine/st3_doc.h"
#include "engine/st3_engine.h"

void ui_draw_page(SDL_Renderer *r, const st3_engine_state_t *st, const st3_engine_telemetry_t *tel,
                  const st3_doc_t *doc, ui_t *ui, const char *loaded_path);

#endif
