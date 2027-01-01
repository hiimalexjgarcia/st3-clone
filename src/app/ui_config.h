#ifndef ST3_UI_CONFIG_H
#define ST3_UI_CONFIG_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define ST3_PALETTE_ST3_CLASSIC 0
#define ST3_PALETTE_ST3_BLUE 1
#define ST3_PALETTE_DARK 2
#define ST3_PALETTE_AMBER 3
#define ST3_PALETTE_GREEN 4
#define ST3_PALETTE_COUNT 5

#define ST3_CUSTOM_COLORS 13
#define ST3_CHORD_COUNT 7
#define ST3_CHORD_NOTES 4

typedef struct {
    char name[12];
    int8_t notes[ST3_CHORD_NOTES]; /* -1=empty, 0..11=C..B, 12..23=C2..B2 */
} st3_chord_t;

typedef struct {
    int soundcard; /* -1=Auto, 0=GUS, 1=SB Pro */
    int mix_rate;
    int mix_buffer_frames;
    int palette;
    bool font_bold;
    int window_scale; /* 1..3 */
    char audio_device[256];
    uint8_t custom_rgb[ST3_CUSTOM_COLORS][3]; /* 6-bit VGA 0..63 */
    char song_dir[256];
    char ins_dir[256];
    st3_chord_t chords[ST3_CHORD_COUNT];
} st3_config_t;

void st3_config_defaults(st3_config_t *cfg);
void st3_config_default_palette_rgb(uint8_t out[ST3_CUSTOM_COLORS][3]);
void st3_config_default_chords(st3_chord_t out[ST3_CHORD_COUNT]);
const char *st3_chord_note_name(int8_t semi);
int8_t st3_chord_parse_note(const char *s);
int st3_config_default_path(char *out, size_t cap);
int st3_config_load(st3_config_t *cfg, const char *path);
int st3_config_save(const st3_config_t *cfg, const char *path);
const char *st3_config_soundcard_name(int sc);
const char *st3_config_palette_name(int pal);

#endif
