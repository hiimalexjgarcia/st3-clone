#ifndef ST3_UI_CONFIG_H
#define ST3_UI_CONFIG_H

#include <stdbool.h>
#include <stddef.h>

#define ST3_PALETTE_ST3_CLASSIC 0
#define ST3_PALETTE_ST3_BLUE 1
#define ST3_PALETTE_DARK 2
#define ST3_PALETTE_AMBER 3
#define ST3_PALETTE_GREEN 4
#define ST3_PALETTE_COUNT 5

typedef struct {
    int soundcard; /* -1=Auto, 0=GUS, 1=SB Pro */
    int mix_rate;
    int mix_buffer_frames;
    int palette;
    bool font_bold;
    int window_scale; /* 1..3 */
    char audio_device[256];
} st3_config_t;

void st3_config_defaults(st3_config_t *cfg);
int st3_config_default_path(char *out, size_t cap);
int st3_config_load(st3_config_t *cfg, const char *path);
int st3_config_save(const st3_config_t *cfg, const char *path);
const char *st3_config_soundcard_name(int sc);
const char *st3_config_palette_name(int pal);

#endif
