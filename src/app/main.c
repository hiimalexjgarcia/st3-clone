#include <SDL2/SDL.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "engine/st3_engine.h"
#include "engine/st3_doc.h"

#define COLS 80
#define ROWS 25
#define CW 8
#define CH 16

typedef struct { const char *name; const char *key; } Page;
static const Page PAGES[] = {
    {"Order List / Global Vars", "F1"},
    {"Pattern Editor", "F2"},
    {"Instrument List", "F3"},
    {"Instrument Library", "F4"},
    {"Info Screen", "F5"},
    {"Status / Setup", "F9"},
    {"Quick Help", "F10"},
};

/* 5x7 font for ASCII 32..126, each row in low 5 bits, bit 4 = left */
static const uint8_t FONT5X7[95][7] = {
    {0,0,0,0,0,0,0}, /* space */
    {0x04,0x04,0x04,0x04,0x04,0x00,0x04}, /* ! */
    {0x0A,0x0A,0x0A,0x00,0x00,0x00,0x00}, /* " */
    {0x0A,0x1F,0x0A,0x0A,0x1F,0x0A,0x00}, /* # */
    {0x04,0x0F,0x14,0x0E,0x05,0x1E,0x04}, /* $ */
    {0x18,0x19,0x02,0x04,0x08,0x13,0x03}, /* % */
    {0x0C,0x12,0x14,0x08,0x15,0x12,0x0D}, /* & */
    {0x0C,0x04,0x08,0x00,0x00,0x00,0x00}, /* ' */
    {0x02,0x04,0x08,0x08,0x08,0x04,0x02}, /* ( */
    {0x08,0x04,0x02,0x02,0x02,0x04,0x08}, /* ) */
    {0x00,0x04,0x15,0x0E,0x15,0x04,0x00}, /* * */
    {0x00,0x04,0x04,0x1F,0x04,0x04,0x00}, /* + */
    {0x00,0x00,0x00,0x00,0x0C,0x04,0x08}, /* , */
    {0x00,0x00,0x00,0x1F,0x00,0x00,0x00}, /* - */
    {0x00,0x00,0x00,0x00,0x00,0x0C,0x0C}, /* . */
    {0x00,0x01,0x02,0x04,0x08,0x10,0x00}, /* / */
    {0x0E,0x11,0x13,0x15,0x19,0x11,0x0E}, /* 0 */
    {0x04,0x0C,0x04,0x04,0x04,0x04,0x0E}, /* 1 */
    {0x0E,0x11,0x01,0x02,0x04,0x08,0x1F}, /* 2 */
    {0x1F,0x02,0x04,0x02,0x01,0x11,0x0E}, /* 3 */
    {0x02,0x06,0x0A,0x12,0x1F,0x02,0x02}, /* 4 */
    {0x1F,0x10,0x1E,0x01,0x01,0x11,0x0E}, /* 5 */
    {0x06,0x08,0x10,0x1E,0x11,0x11,0x0E}, /* 6 */
    {0x1F,0x01,0x02,0x04,0x08,0x08,0x08}, /* 7 */
    {0x0E,0x11,0x11,0x0E,0x11,0x11,0x0E}, /* 8 */
    {0x0E,0x11,0x11,0x0F,0x01,0x02,0x0C}, /* 9 */
    {0x00,0x0C,0x0C,0x00,0x0C,0x0C,0x00}, /* : */
    {0x00,0x0C,0x0C,0x00,0x0C,0x04,0x08}, /* ; */
    {0x02,0x04,0x08,0x10,0x08,0x04,0x02}, /* < */
    {0x00,0x00,0x1F,0x00,0x1F,0x00,0x00}, /* = */
    {0x08,0x04,0x02,0x01,0x02,0x04,0x08}, /* > */
    {0x0E,0x11,0x01,0x02,0x04,0x00,0x04}, /* ? */
    {0x0E,0x11,0x01,0x0D,0x15,0x15,0x0E}, /* @ */
    {0x0E,0x11,0x11,0x1F,0x11,0x11,0x11}, /* A */
    {0x1E,0x11,0x11,0x1E,0x11,0x11,0x1E}, /* B */
    {0x0E,0x11,0x10,0x10,0x10,0x11,0x0E}, /* C */
    {0x1C,0x12,0x11,0x11,0x11,0x12,0x1C}, /* D */
    {0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F}, /* E */
    {0x1F,0x10,0x10,0x1E,0x10,0x10,0x10}, /* F */
    {0x0E,0x11,0x10,0x17,0x11,0x11,0x0F}, /* G */
    {0x11,0x11,0x11,0x1F,0x11,0x11,0x11}, /* H */
    {0x0E,0x04,0x04,0x04,0x04,0x04,0x0E}, /* I */
    {0x07,0x02,0x02,0x02,0x02,0x12,0x0C}, /* J */
    {0x11,0x12,0x14,0x18,0x14,0x12,0x11}, /* K */
    {0x10,0x10,0x10,0x10,0x10,0x10,0x1F}, /* L */
    {0x11,0x1B,0x15,0x15,0x11,0x11,0x11}, /* M */
    {0x11,0x11,0x19,0x15,0x13,0x11,0x11}, /* N */
    {0x0E,0x11,0x11,0x11,0x11,0x11,0x0E}, /* O */
    {0x1E,0x11,0x11,0x1E,0x10,0x10,0x10}, /* P */
    {0x0E,0x11,0x11,0x11,0x15,0x12,0x0D}, /* Q */
    {0x1E,0x11,0x11,0x1E,0x14,0x12,0x11}, /* R */
    {0x0F,0x10,0x10,0x0E,0x01,0x01,0x1E}, /* S */
    {0x1F,0x04,0x04,0x04,0x04,0x04,0x04}, /* T */
    {0x11,0x11,0x11,0x11,0x11,0x11,0x0E}, /* U */
    {0x11,0x11,0x11,0x11,0x11,0x0A,0x04}, /* V */
    {0x11,0x11,0x11,0x15,0x15,0x15,0x0A}, /* W */
    {0x11,0x11,0x0A,0x04,0x0A,0x11,0x11}, /* X */
    {0x11,0x11,0x0A,0x04,0x04,0x04,0x04}, /* Y */
    {0x1F,0x01,0x02,0x04,0x08,0x10,0x1F}, /* Z */
    {0x0E,0x08,0x08,0x08,0x08,0x08,0x0E}, /* [ */
    {0x00,0x10,0x08,0x04,0x02,0x01,0x00}, /* \ */
    {0x0E,0x02,0x02,0x02,0x02,0x02,0x0E}, /* ] */
    {0x04,0x0A,0x11,0x00,0x00,0x00,0x00}, /* ^ */
    {0x00,0x00,0x00,0x00,0x00,0x00,0x1F}, /* _ */
    {0x08,0x04,0x02,0x00,0x00,0x00,0x00}, /* ` */
    {0x00,0x00,0x0E,0x01,0x0F,0x11,0x0F}, /* a */
    {0x10,0x10,0x16,0x19,0x11,0x11,0x1E}, /* b */
    {0x00,0x00,0x0E,0x10,0x10,0x11,0x0E}, /* c */
    {0x01,0x01,0x0D,0x13,0x11,0x11,0x0F}, /* d */
    {0x00,0x00,0x0E,0x11,0x1F,0x10,0x0E}, /* e */
    {0x06,0x09,0x08,0x1C,0x08,0x08,0x08}, /* f */
    {0x00,0x0F,0x11,0x11,0x0F,0x01,0x0E}, /* g */
    {0x10,0x10,0x16,0x19,0x11,0x11,0x11}, /* h */
    {0x04,0x00,0x0C,0x04,0x04,0x04,0x0E}, /* i */
    {0x02,0x00,0x06,0x02,0x02,0x12,0x0C}, /* j */
    {0x10,0x10,0x12,0x14,0x18,0x14,0x12}, /* k */
    {0x0C,0x04,0x04,0x04,0x04,0x04,0x0E}, /* l */
    {0x00,0x00,0x1A,0x15,0x15,0x11,0x11}, /* m */
    {0x00,0x00,0x16,0x19,0x11,0x11,0x11}, /* n */
    {0x00,0x00,0x0E,0x11,0x11,0x11,0x0E}, /* o */
    {0x00,0x00,0x1E,0x11,0x1E,0x10,0x10}, /* p */
    {0x00,0x00,0x0D,0x13,0x0F,0x01,0x01}, /* q */
    {0x00,0x00,0x16,0x19,0x10,0x10,0x10}, /* r */
    {0x00,0x00,0x0E,0x10,0x0E,0x01,0x1E}, /* s */
    {0x08,0x08,0x1C,0x08,0x08,0x09,0x06}, /* t */
    {0x00,0x00,0x11,0x11,0x11,0x13,0x0D}, /* u */
    {0x00,0x00,0x11,0x11,0x11,0x0A,0x04}, /* v */
    {0x00,0x00,0x11,0x11,0x15,0x15,0x0A}, /* w */
    {0x00,0x00,0x11,0x0A,0x04,0x0A,0x11}, /* x */
    {0x00,0x00,0x11,0x11,0x0F,0x01,0x0E}, /* y */
    {0x00,0x00,0x1F,0x02,0x04,0x08,0x1F}, /* z */
    {0x02,0x04,0x04,0x08,0x04,0x04,0x02}, /* { */
    {0x04,0x04,0x04,0x04,0x04,0x04,0x04}, /* | */
    {0x08,0x04,0x04,0x02,0x04,0x04,0x08}, /* } */
    {0x00,0x08,0x15,0x02,0x00,0x00,0x00}, /* ~ */
};

static void draw_char(SDL_Renderer *r, int col, int row, unsigned char c, SDL_Color fg, SDL_Color bg) {
    SDL_Rect cell = {col * CW, row * CH, CW, CH};
    SDL_SetRenderDrawColor(r, bg.r, bg.g, bg.b, 255);
    SDL_RenderFillRect(r, &cell);
    if (c < 32 || c > 126) c = '?';
    const uint8_t *glyph = FONT5X7[c - 32];
    SDL_SetRenderDrawColor(r, fg.r, fg.g, fg.b, 255);
    for (int gy = 0; gy < 7; gy++) {
        uint8_t bits = glyph[gy];
        for (int gx = 0; gx < 5; gx++) {
            if (bits & (0x10 >> gx)) {
                SDL_Rect px = {col * CW + 1 + gx, row * CH + 2 + gy * 2, 1, 2};
                SDL_RenderFillRect(r, &px);
            }
        }
    }
}

static void draw_text(SDL_Renderer *r, int col, int row, SDL_Color fg, SDL_Color bg, const char *text) {
    for (int i = 0; text[i] && col + i < COLS; i++) draw_char(r, col + i, row, (unsigned char)text[i], fg, bg);
}

static void draw_hline(SDL_Renderer *r, int row, SDL_Color fg, SDL_Color bg) {
    for (int c = 0; c < COLS; c++) draw_char(r, c, row, '-', fg, bg);
}

static void draw_page(SDL_Renderer *r, int page, const st3_engine_state_t *st, const char *loaded_path) {
    SDL_Color fg = {198, 198, 198, 255};
    SDL_Color hi = {120, 220, 255, 255};
    SDL_Color dim = {120, 120, 120, 255};
    SDL_Color bg = {0, 0, 32, 255};
    SDL_Color barbg = {20, 40, 80, 255};
    char line[128];

    SDL_SetRenderDrawColor(r, bg.r, bg.g, bg.b, 255);
    SDL_RenderClear(r);
    for (int y = 0; y < ROWS; y++) for (int x = 0; x < COLS; x++) draw_char(r, x, y, ' ', fg, bg);

    snprintf(line, sizeof(line), " Scream Tracker 3 Clone | %s (%s) | Esc:Menu Ctrl+Q:Quit F6:Play F7:Pause F8:Stop ", PAGES[page].name, PAGES[page].key);
    for (int x = 0; x < COLS; x++) draw_char(r, x, 0, ' ', hi, barbg);
    draw_text(r, 0, 0, hi, barbg, line);

    snprintf(line, sizeof(line), "Module: %-28.28s Order:%03d Pat:%03d Row:%02d Spd:%02d Tmp:%03d Vol:%02d",
             st->module_loaded ? st->module_name : "<none>", st->order, st->pattern, st->row, st->speed, st->tempo, st->global_volume);
    draw_text(r, 0, 2, fg, bg, line);
    snprintf(line, sizeof(line), "Engine: %s  Mix:%d/%d  Card:%d  PCM:%d OPL:%d  %s%s  Err:%s",
             st->initialized ? "ready" : "init-fail", st->mix_rate, st->mix_buffer_frames, st->soundcard,
             st->pcm_voices, st->opl_voices, st->playing ? "PLAY" : "STOP", st->paused ? " PAUSED" : "", st3_engine_last_error());
    draw_text(r, 0, 3, dim, bg, line);
    if (loaded_path && *loaded_path) { snprintf(line, sizeof(line), "File: %.73s", loaded_path); draw_text(r, 0, 4, dim, bg, line); }
    draw_hline(r, 5, dim, bg);

    switch (page) {
    case 0:
        draw_text(r, 2, 7, hi, bg, "Orders                  Global Variables");
        for (int i=0;i<10;i++) {
            int ord = st->order - 2 + i;
            char b[40];
            if (ord < 0) snprintf(b,sizeof(b),"    --");
            else snprintf(b,sizeof(b)," %02X %02X%s", ord, ord /* placeholder pattern */, ord==st->order?"<":" ");
            draw_text(r, 2, 8+i, ord==st->order?hi:fg, bg, b);
        }
        snprintf(line,sizeof(line),"Tempo: %3d  Speed: %2d", st->tempo, st->speed); draw_text(r, 28, 8, fg, bg, line);
        snprintf(line,sizeof(line),"Global Vol: %02X", st->global_volume); draw_text(r, 28, 9, fg, bg, line);
        snprintf(line,sizeof(line),"Order: %02X  Pattern: %02X  Row: %02X", st->order, st->pattern, st->row); draw_text(r, 28,10, fg, bg, line);
        draw_text(r, 2,19, dim, bg, "Left/Right: order  Home: restart  F6 play F7/Space pause F8 stop");
        break;
    case 1:
        draw_text(r, 2, 7, hi, bg, "Row  Ch01  Ch02  Ch03  Ch04  Ch05  Ch06  Ch07  Ch08");
        draw_text(r, 2, 8, fg, bg, "00 | ... .. .. | ... .. .. | ... .. .. | ... .. ..");
        draw_text(r, 2, 9, fg, bg, "01 | ... .. .. | ... .. .. | ... .. .. | ... .. ..");
        draw_text(r, 2,11, dim, bg, "Pattern editor will bind to st3_engine state and S3M cells.");
        break;
    case 2:
        draw_text(r, 2, 7, hi, bg, "Instrument List");
        draw_text(r, 2, 8, fg, bg, "01  <empty sample/instrument slot>");
        draw_text(r, 2,10, dim, bg, "S3M sample + AdLib instrument editing planned.");
        break;
    case 3:
        draw_text(r, 2, 7, hi, bg, "Instrument Library");
        draw_text(r, 2, 8, fg, bg, "Directory browser to be integrated from Schism/file widget layer.");
        break;
    case 4:
        draw_text(r, 2, 7, hi, bg, "Info Screen");
        draw_text(r, 2, 8, fg, bg, "Song message / technical info / scopes planned.");
        break;
    case 5:
        draw_text(r, 2, 7, hi, bg, "Status / Setup");
        draw_text(r, 2, 8, fg, bg, "Audio device, mix rate, soundcard mode, keymap, palette.");
        break;
    case 6:
        draw_text(r, 2, 7, hi, bg, "Quick Help");
        draw_text(r, 2, 8, fg, bg, "F1-F5/F9/F10 switch pages   Ctrl+Q quit   Esc menu(planned)");
        draw_text(r, 2,10, dim, bg, "Reference: ST3.DOC/TECH.DOC + DOSBox captures (not redistributed).");
        break;
    default: break;
    }
    draw_text(r, 0, ROWS - 2, dim, bg, "F6 play F7/Space pause F8 stop Left/Right order Home restart Ctrl+Q quit");
}

int main(int argc, char **argv) {
    const char *module_path = NULL;
    const char *wav_out = NULL;
    int wav_seconds = 30;
    int wav_rate = 44100;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--render-wav") == 0 && i + 1 < argc) { wav_out = argv[++i]; continue; }
        if (strcmp(argv[i], "--wav-seconds") == 0 && i + 1 < argc) { wav_seconds = atoi(argv[++i]); continue; }
        if (strcmp(argv[i], "--wav-rate") == 0 && i + 1 < argc) { wav_rate = atoi(argv[++i]); continue; }
        if (strcmp(argv[i], "--help") == 0) {
            printf("Usage: st3-clone [module.s3m] [--render-wav out.wav] [--wav-seconds N] [--wav-rate Hz]\n");
            return 0;
        }
        if (!module_path) module_path = argv[i];
    }
    if (wav_out) {
        if (!module_path) { fprintf(stderr, "--render-wav requires module path\n"); return 1; }
        extern bool renderToWavFlag;
        renderToWavFlag = true;
        if (SDL_Init(0) != 0) { fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError()); return 1; }
        if (st3_engine_init(wav_rate, 1024, 0) != 0) { fprintf(stderr, "%s\n", st3_engine_last_error()); SDL_Quit(); return 1; }
        if (st3_engine_load_s3m_file(module_path) != 0) { fprintf(stderr, "%s\n", st3_engine_last_error()); st3_engine_shutdown(); SDL_Quit(); return 1; }
        st3_engine_play(0);
        if (st3_engine_render_wav(wav_out, wav_rate, wav_seconds) != 0) { fprintf(stderr, "%s\n", st3_engine_last_error()); st3_engine_shutdown(); SDL_Quit(); return 1; }
        st3_engine_shutdown();
        SDL_Quit();
        printf("rendered: %s\n", wav_out);
        return 0;
    }
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_TIMER) != 0) {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }
    SDL_Window *win = SDL_CreateWindow("st3-clone", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                       COLS * CW, ROWS * CH, SDL_WINDOW_SHOWN);
    SDL_Renderer *ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!win || !ren) {
        fprintf(stderr, "SDL window/renderer failed: %s\n", SDL_GetError());
        if (ren) SDL_DestroyRenderer(ren);
        if (win) SDL_DestroyWindow(win);
        SDL_Quit();
        return 1;
    }

    st3_doc_t doc = {0};
    if (st3_engine_init(44100, 1024, 0) != 0)
        fprintf(stderr, "st3_engine_init warning: %s\n", st3_engine_last_error());
    if (module_path) {
        if (st3_doc_load_file(&doc, module_path) != 0)
            fprintf(stderr, "doc load failed: %s\n", module_path);
        if (st3_engine_load_s3m_file(module_path) != 0)
            fprintf(stderr, "load failed: %s: %s\n", module_path, st3_engine_last_error());
    }

    bool running = true;
    int page = 0;
    while (running) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) running = false;
            if (e.type == SDL_KEYDOWN) {
                SDL_Keymod mod = e.key.keysym.mod;
                bool ctrl = (mod & KMOD_CTRL) != 0;
                switch (e.key.keysym.sym) {
                case SDLK_q: if (ctrl) running = false; break;
                case SDLK_F1: page = 0; break;
                case SDLK_F2: page = 1; break;
                case SDLK_F3: page = 2; break;
                case SDLK_F4: page = 3; break;
                case SDLK_F5: page = 4; break;
                case SDLK_F6: st3_engine_play(0); break;
                case SDLK_F7: st3_engine_toggle_pause(); break;
                case SDLK_F8: st3_engine_stop(); break;
                case SDLK_F9: page = 5; break;
                case SDLK_F10: page = 6; break;
                case SDLK_SPACE: st3_engine_toggle_pause(); break;
                case SDLK_LEFT: { st3_engine_state_t t; st3_engine_get_state(&t); st3_engine_goto(t.order>0?t.order-1:0,0); } break;
                case SDLK_RIGHT:{ st3_engine_state_t t; st3_engine_get_state(&t); st3_engine_goto(t.order+1,0); } break;
                case SDLK_HOME:  st3_engine_goto(0,0); break;
                default: break;
                }
            }
        }
        st3_engine_state_t st;
        st3_engine_get_state(&st);
        draw_page(ren, page, &st, module_path);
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
