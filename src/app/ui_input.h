#ifndef ST3_UI_INPUT_H
#define ST3_UI_INPUT_H

#include <SDL2/SDL.h>
#include <stdbool.h>
#include <stddef.h>

#include "app/ui_state.h"
#include "engine/st3_doc.h"

void ui_handle_event(const SDL_Event *e, st3_doc_t *doc, ui_t *ui,
                     char *module_path_buf, size_t module_path_cap,
                     const char **module_path, bool *running);
void ui_end_frame_events(ui_t *ui);

#endif
