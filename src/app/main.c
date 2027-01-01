#include <SDL2/SDL.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "app/ui_grid.h"
#include "app/ui_input.h"
#include "app/ui_render.h"
#include "app/ui_state.h"
#include "engine/st3_doc.h"
#include "engine/st3_engine.h"

int main(int argc, char **argv) {
    char module_path_buf[1024] = {0};
    const char *module_path = NULL;
    const char *wav_out = NULL;
    const char *save_out = NULL;
    int wav_seconds = 30;
    int wav_rate = 44100;
    int cli_soundcard = 0;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--render-wav") == 0 && i + 1 < argc) { wav_out = argv[++i]; continue; }
        if (strcmp(argv[i], "--save-s3m") == 0 && i + 1 < argc) { save_out = argv[++i]; continue; }
        if (strcmp(argv[i], "--wav-seconds") == 0 && i + 1 < argc) { wav_seconds = atoi(argv[++i]); continue; }
        if (strcmp(argv[i], "--wav-rate") == 0 && i + 1 < argc) { wav_rate = atoi(argv[++i]); continue; }
        if (strcmp(argv[i], "--soundcard") == 0 && i + 1 < argc) {
            const char *sc = argv[++i];
            if (strcmp(sc, "gus") == 0) cli_soundcard = 0;
            else if (strcmp(sc, "sbpro") == 0) cli_soundcard = 1;
            else if (strcmp(sc, "auto") == 0) cli_soundcard = -1;
            else { fprintf(stderr, "invalid --soundcard '%s' (expected gus|sbpro|auto)\n", sc); return 1; }
            continue;
        }
        if (strcmp(argv[i], "--help") == 0) {
            printf("Usage: st3-clone [module.s3m] [--render-wav out.wav] [--wav-seconds N] [--wav-rate Hz] [--soundcard gus|sbpro|auto] [--save-s3m out.s3m]\n");
            return 0;
        }
        if (!module_path) module_path = argv[i];
    }

    if (save_out) {
        if (!module_path) { fprintf(stderr, "--save-s3m requires module path\n"); return 1; }
        st3_doc_t d = {0};
        if (st3_doc_load_file(&d, module_path) != 0) { fprintf(stderr, "load failed: %s\n", module_path); return 1; }
        int rc = st3_doc_save_file(&d, save_out);
        st3_doc_free(&d);
        if (rc != 0) { fprintf(stderr, "save failed: %s\n", save_out); return 1; }
        printf("saved: %s\n", save_out);
        if (!wav_out) return 0;
    }

    if (wav_out) {
        if (!module_path) { fprintf(stderr, "--render-wav requires module path\n"); return 1; }
        extern bool renderToWavFlag;
        renderToWavFlag = true;
#ifdef SDL_MAIN_HANDLED
        SDL_SetMainReady();
#endif
        if (SDL_Init(0) != 0) { fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError()); return 1; }
        if (st3_engine_init(wav_rate, 1024, cli_soundcard) != 0) { fprintf(stderr, "%s\n", st3_engine_last_error()); SDL_Quit(); return 1; }
        if (st3_engine_load_s3m_file(module_path) != 0) { fprintf(stderr, "%s\n", st3_engine_last_error()); st3_engine_shutdown(); SDL_Quit(); return 1; }
        if (st3_engine_render_wav(wav_out, wav_rate, wav_seconds) != 0) { fprintf(stderr, "%s\n", st3_engine_last_error()); st3_engine_shutdown(); SDL_Quit(); return 1; }
        st3_engine_shutdown();
        SDL_Quit();
        printf("rendered: %s\n", wav_out);
        return 0;
    }

#ifdef SDL_MAIN_HANDLED
    SDL_SetMainReady();
#endif
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_TIMER) != 0) {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }
    st3_doc_t doc = {0};
    ui_t ui;
    ui_init(&ui);
    st3_config_default_path(ui.cfg_path, sizeof(ui.cfg_path));
    st3_config_load(&ui.cfg, ui.cfg_path);
    ui_grid_set_bold(ui.cfg.font_bold);

    SDL_Window *win = SDL_CreateWindow("st3-clone", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                       UI_COLS * UI_CW * ui.cfg.window_scale,
                                       UI_ROWS * UI_CH * ui.cfg.window_scale, SDL_WINDOW_SHOWN);
    SDL_Renderer *ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!win || !ren) {
        fprintf(stderr, "SDL window/renderer failed: %s\n", SDL_GetError());
        if (ren) SDL_DestroyRenderer(ren);
        if (win) SDL_DestroyWindow(win);
        SDL_Quit();
        return 1;
    }
    SDL_RenderSetLogicalSize(ren, UI_COLS * UI_CW, UI_ROWS * UI_CH);

    SDL_StopTextInput();

    const char *env_dev = SDL_getenv("ST3_AUDIO_DEVICE");
    if ((!env_dev || !env_dev[0]) && ui.cfg.audio_device[0]) {
        st3_audio_set_device(ui.cfg.audio_device);
    }
    if (st3_engine_init(ui.cfg.mix_rate, ui.cfg.mix_buffer_frames, ui.cfg.soundcard) != 0) {
        fprintf(stderr, "st3_engine_init warning: %s\n", st3_engine_last_error());
    }
    if (module_path) {
        if (st3_doc_load_file(&doc, module_path) != 0) {
            fprintf(stderr, "doc load failed: %s\n", module_path);
        }
        if (st3_engine_load_s3m_file(module_path) != 0) {
            fprintf(stderr, "load failed: %s: %s\n", module_path, st3_engine_last_error());
        }
    }

    bool running = true;
    while (running) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            ui_handle_event(&e, &doc, &ui, module_path_buf, sizeof(module_path_buf), &module_path, &running);
        }
        ui_end_frame_events(&ui);

        st3_engine_state_t st;
        static st3_engine_telemetry_t tel;
        st3_engine_get_state(&st);
        st3_engine_get_telemetry(&tel);
        if (st.playing) {
            ui.cur_row = st.row;
            ui.cur_pat = st.pattern;
            if (ui.cur_pat < 0) ui.cur_pat = 0;
            if (ui.cur_row < 0) ui.cur_row = 0;
            if (ui.cur_row > 63) ui.cur_row = 63;
        }
        if (ui.window_scale_dirty) {
            ui.window_scale_dirty = false;
            SDL_SetWindowSize(win, UI_COLS * UI_CW * ui.cfg.window_scale,
                              UI_ROWS * UI_CH * ui.cfg.window_scale);
        }
        ui_draw_page(ren, &st, &tel, &doc, &ui, module_path);
        SDL_RenderPresent(ren);
        SDL_Delay(16);
    }

    st3_doc_free(&doc);
    st3_engine_shutdown();
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
