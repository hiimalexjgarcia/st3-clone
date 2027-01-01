#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif

#include "app/ui_config.h"

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#endif

static int ci_strcmp(const char *a, const char *b) {
    while (*a && *b) {
        int ca = tolower((unsigned char)*a);
        int cb = tolower((unsigned char)*b);
        if (ca != cb) return (ca < cb) ? -1 : 1;
        a++;
        b++;
    }
    return ((unsigned char)*a < (unsigned char)*b) ? -1 : ((unsigned char)*a > (unsigned char)*b) ? 1 : 0;
}

static char *trim_ws(char *s) {
    while (*s && isspace((unsigned char)*s)) s++;
    size_t len = strlen(s);
    while (len > 0 && isspace((unsigned char)s[len - 1u])) {
        s[--len] = '\0';
    }
    return s;
}

static int join_two(const char *a, const char *b, char *out, size_t cap) {
    size_t al = strlen(a);
    size_t bl = strlen(b);
    if (al + bl + 1u > cap) return -1;
    memcpy(out, a, al);
    memcpy(out + al, b, bl);
    out[al + bl] = '\0';
    return 0;
}

static void copy_cfg_str(char *dst, size_t cap, const char *src) {
    if (!dst || cap == 0) return;
    if (!src) { dst[0] = '\0'; return; }
    size_t len = strlen(src);
    if (len >= cap) len = cap - 1u;
    memcpy(dst, src, len);
    dst[len] = '\0';
}

void st3_config_default_palette_rgb(uint8_t out[ST3_CUSTOM_COLORS][3]) {
    static const uint8_t DEF[ST3_CUSTOM_COLORS][3] = {
        { 0,  0,  0}, /* 0: well bg / black */
        {20, 17, 10}, /* 1: dark olive / bevel_lo */
        {41, 36, 21}, /* 2: tan olive / panel bg */
        {63, 55, 33}, /* 3: cream / bevel_hi / field_bg */
        {57,  0,  0}, /* 4: bright red / err_fg */
        { 0, 44,  0}, /* 5: green / well_hi */
        {63, 63,  0}, /* 6: bright yellow */
        {38, 37, 36}, /* 7: light grey / well_fg */
        { 5,  9, 22}, /* 8: dark blue / blk_bg */
        { 6, 12, 29}, /* 9: brighter blue / blk_beat */
        {18, 16, 15}, /* 10: beat16_bg */
        {12, 11, 10}, /* 11: beat4_bg */
        {34,  0,  0}, /* 12: dark red */
    };
    if (!out) return;
    memcpy(out, DEF, sizeof(DEF));
}

void st3_config_default_chords(st3_chord_t out[ST3_CHORD_COUNT]) {
    static const st3_chord_t DEF[ST3_CHORD_COUNT] = {
        {"Major",  {0,  4,  7, -1}},
        {"Minor",  {0,  3,  7, -1}},
        {"Major2", {0,  5,  9, -1}},
        {"Minor2", {0,  4,  8, -1}},
        {"Major3", {0,  4,  7, 12}},
        {"",       {-1, -1, -1, -1}},
        {"",       {-1, -1, -1, -1}},
    };
    if (!out) return;
    memcpy(out, DEF, sizeof(DEF));
}

const char *st3_chord_note_name(int8_t semi) {
    static const char *const NAMES[24] = {
        "C",  "C#", "D",  "D#", "E",  "F",  "F#", "G",  "G#", "A",  "A#", "B",
        "C2", "C#2","D2", "D#2","E2", "F2", "F#2","G2", "G#2","A2", "A#2","B2",
    };
    if (semi < 0 || semi >= 24) return "-";
    return NAMES[semi];
}

int8_t st3_chord_parse_note(const char *s) {
    if (!s) return -2;
    while (*s && isspace((unsigned char)*s)) s++;
    if (!*s || strcmp(s, "-") == 0) return -1;
    char ch = (char)toupper((unsigned char)*s++);
    int base = -1;
    switch (ch) {
    case 'C': base = 0; break;
    case 'D': base = 2; break;
    case 'E': base = 4; break;
    case 'F': base = 5; break;
    case 'G': base = 7; break;
    case 'A': base = 9; break;
    case 'B': base = 11; break;
    default: return -2;
    }
    if (*s == '#') {
        if (base == 4 || base == 11) return -2;
        base++;
        s++;
    }
    int oct = 0;
    if (*s == '2') {
        oct = 1;
        s++;
    } else if (*s == '1') {
        oct = 0;
        s++;
    }
    while (*s && isspace((unsigned char)*s)) s++;
    if (*s != '\0') return -2;
    return (int8_t)(base + oct * 12);
}

static void clamp_config(st3_config_t *cfg) {
    if (cfg->soundcard != -1 && cfg->soundcard != 0 && cfg->soundcard != 1) cfg->soundcard = 0;
    if (cfg->mix_rate < 8000) cfg->mix_rate = 8000;
    if (cfg->mix_rate > 192000) cfg->mix_rate = 192000;
    if (cfg->mix_buffer_frames < 128) cfg->mix_buffer_frames = 128;
    if (cfg->mix_buffer_frames > 8192) cfg->mix_buffer_frames = 8192;
    if (cfg->palette < 0 || cfg->palette >= ST3_PALETTE_COUNT) cfg->palette = ST3_PALETTE_ST3_CLASSIC;
    if (cfg->window_scale < 1) cfg->window_scale = 1;
    if (cfg->window_scale > 3) cfg->window_scale = 3;
    cfg->audio_device[sizeof(cfg->audio_device) - 1u] = '\0';
    cfg->song_dir[sizeof(cfg->song_dir) - 1u] = '\0';
    cfg->ins_dir[sizeof(cfg->ins_dir) - 1u] = '\0';
    for (int i = 0; i < ST3_CUSTOM_COLORS; i++) {
        for (int c = 0; c < 3; c++) {
            if (cfg->custom_rgb[i][c] > 63u) cfg->custom_rgb[i][c] = 63u;
        }
    }
    for (int i = 0; i < ST3_CHORD_COUNT; i++) {
        cfg->chords[i].name[sizeof(cfg->chords[i].name) - 1u] = '\0';
        for (int j = 0; j < ST3_CHORD_NOTES; j++) {
            if (cfg->chords[i].notes[j] < -1) cfg->chords[i].notes[j] = -1;
            if (cfg->chords[i].notes[j] > 23) cfg->chords[i].notes[j] = 23;
        }
    }
}

void st3_config_defaults(st3_config_t *cfg) {
    if (!cfg) return;
    memset(cfg, 0, sizeof(*cfg));
    cfg->soundcard = 0;
    cfg->mix_rate = 44100;
    cfg->mix_buffer_frames = 1024;
    cfg->palette = ST3_PALETTE_ST3_CLASSIC;
    cfg->font_bold = false;
    cfg->window_scale = 1;
    st3_config_default_palette_rgb(cfg->custom_rgb);
    st3_config_default_chords(cfg->chords);
}

int st3_config_default_path(char *out, size_t cap) {
    if (!out || cap == 0) return -1;
    const char *env = getenv("ST3_CONFIG_PATH");
    if (env && env[0]) {
        if (strlen(env) + 1u > cap) return -1;
        strcpy(out, env);
        return 0;
    }
#ifdef _WIN32
    const char *appdata = getenv("APPDATA");
    if (appdata && appdata[0]) {
        return join_two(appdata, "\\st3-clone\\config.ini", out, cap);
    }
#endif
    const char *xdg = getenv("XDG_CONFIG_HOME");
    if (xdg && xdg[0]) {
        return join_two(xdg, "/st3-clone/config.ini", out, cap);
    }
    const char *home = getenv("HOME");
    if (home && home[0]) {
        return join_two(home, "/.config/st3-clone/config.ini", out, cap);
    }
    const char *fallback = "./st3-clone.ini";
    if (strlen(fallback) + 1u > cap) return -1;
    strcpy(out, fallback);
    return 0;
}

static int parse_soundcard(const char *v) {
    if (ci_strcmp(v, "auto") == 0 || strcmp(v, "-1") == 0) return -1;
    if (ci_strcmp(v, "gus") == 0 || strcmp(v, "0") == 0) return 0;
    if (ci_strcmp(v, "sbpro") == 0 || ci_strcmp(v, "sb") == 0 || strcmp(v, "1") == 0) return 1;
    return 0;
}

static int parse_palette(const char *v) {
    if (ci_strcmp(v, "st3") == 0 || ci_strcmp(v, "st3_classic") == 0 ||
        ci_strcmp(v, "classic") == 0 || strcmp(v, "0") == 0) return ST3_PALETTE_ST3_CLASSIC;
    if (ci_strcmp(v, "st3_blue") == 0 || ci_strcmp(v, "blue") == 0 || strcmp(v, "1") == 0) return ST3_PALETTE_ST3_BLUE;
    if (ci_strcmp(v, "dark") == 0 || strcmp(v, "2") == 0) return ST3_PALETTE_DARK;
    if (ci_strcmp(v, "amber") == 0 || strcmp(v, "3") == 0) return ST3_PALETTE_AMBER;
    if (ci_strcmp(v, "green") == 0 || strcmp(v, "4") == 0) return ST3_PALETTE_GREEN;
    return atoi(v);
}

static bool parse_bool(const char *v) {
    return strcmp(v, "1") == 0 || ci_strcmp(v, "true") == 0 ||
           ci_strcmp(v, "yes") == 0 || ci_strcmp(v, "bold") == 0;
}

int st3_config_load(st3_config_t *cfg, const char *path) {
    if (!cfg) return -1;
    st3_config_defaults(cfg);
    if (!path || !path[0]) return -1;
    FILE *f = fopen(path, "r");
    if (!f) return -1;

    char line[512];
    while (fgets(line, sizeof(line), f)) {
        char *s = trim_ws(line);
        if (!*s || *s == '#' || *s == ';') continue;
        char *eq = strchr(s, '=');
        if (!eq) continue;
        *eq = '\0';
        char *k = trim_ws(s);
        char *v = trim_ws(eq + 1);
        if (ci_strcmp(k, "soundcard") == 0) {
            cfg->soundcard = parse_soundcard(v);
        } else if (ci_strcmp(k, "mix_rate") == 0) {
            cfg->mix_rate = atoi(v);
        } else if (ci_strcmp(k, "mix_buffer_frames") == 0) {
            cfg->mix_buffer_frames = atoi(v);
        } else if (ci_strcmp(k, "palette") == 0) {
            cfg->palette = parse_palette(v);
        } else if (ci_strcmp(k, "font_bold") == 0) {
            cfg->font_bold = parse_bool(v);
        } else if (ci_strcmp(k, "window_scale") == 0) {
            cfg->window_scale = atoi(v);
        } else if (ci_strcmp(k, "audio_device") == 0) {
            copy_cfg_str(cfg->audio_device, sizeof(cfg->audio_device), v);
        } else if (ci_strcmp(k, "song_dir") == 0) {
            copy_cfg_str(cfg->song_dir, sizeof(cfg->song_dir), v);
        } else if (ci_strcmp(k, "ins_dir") == 0) {
            copy_cfg_str(cfg->ins_dir, sizeof(cfg->ins_dir), v);
        } else if (strlen(k) == 8u &&
                   tolower((unsigned char)k[0]) == 'c' &&
                   tolower((unsigned char)k[1]) == 'o' &&
                   tolower((unsigned char)k[2]) == 'l' &&
                   tolower((unsigned char)k[3]) == 'o' &&
                   tolower((unsigned char)k[4]) == 'r' &&
                   k[5] == '_' &&
                   isdigit((unsigned char)k[6]) &&
                   isdigit((unsigned char)k[7])) {
            int idx = (k[6] - '0') * 10 + (k[7] - '0');
            if (idx >= 0 && idx < ST3_CUSTOM_COLORS) {
                int r = 0, g = 0, b = 0;
                if (sscanf(v, "%d , %d , %d", &r, &g, &b) == 3) {
                    if (r < 0) r = 0;
                    if (r > 63) r = 63;
                    if (g < 0) g = 0;
                    if (g > 63) g = 63;
                    if (b < 0) b = 0;
                    if (b > 63) b = 63;
                    cfg->custom_rgb[idx][0] = (uint8_t)r;
                    cfg->custom_rgb[idx][1] = (uint8_t)g;
                    cfg->custom_rgb[idx][2] = (uint8_t)b;
                }
            }
        } else if (strlen(k) == 7u &&
                   tolower((unsigned char)k[0]) == 'c' &&
                   tolower((unsigned char)k[1]) == 'h' &&
                   tolower((unsigned char)k[2]) == 'o' &&
                   tolower((unsigned char)k[3]) == 'r' &&
                   tolower((unsigned char)k[4]) == 'd' &&
                   k[5] == '_' &&
                   k[6] >= '0' && k[6] < '0' + ST3_CHORD_COUNT) {
            int idx = k[6] - '0';
            char *bar = strchr(v, '|');
            if (bar) {
                *bar = '\0';
                copy_cfg_str(cfg->chords[idx].name, sizeof(cfg->chords[idx].name), trim_ws(v));
                char *p = bar + 1;
                for (int j = 0; j < ST3_CHORD_NOTES; j++) {
                    char *comma = strchr(p, ',');
                    if (comma) *comma = '\0';
                    int8_t semi = st3_chord_parse_note(trim_ws(p));
                    cfg->chords[idx].notes[j] = (semi >= -1 && semi <= 23) ? semi : -1;
                    if (!comma) {
                        for (int rem = j + 1; rem < ST3_CHORD_NOTES; rem++) {
                            cfg->chords[idx].notes[rem] = -1;
                        }
                        break;
                    }
                    p = comma + 1;
                }
            }
        }
    }
    fclose(f);
    clamp_config(cfg);
    return 0;
}

static int ensure_parent_dirs(const char *path) {
    size_t len = strlen(path);
    char *tmp = (char *)malloc(len + 1u);
    if (!tmp) return -1;
    memcpy(tmp, path, len + 1u);

    for (size_t i = 1u; i < len; i++) {
        if (tmp[i] == '/' || tmp[i] == '\\') {
#ifdef _WIN32
            if (i == 2u && isalpha((unsigned char)tmp[0]) && tmp[1] == ':') continue;
            tmp[i] = '\0';
            if (_mkdir(tmp) != 0 && errno != EEXIST) {
                free(tmp);
                return -1;
            }
            tmp[i] = path[i];
#else
            tmp[i] = '\0';
            if (mkdir(tmp, 0755) != 0 && errno != EEXIST) {
                free(tmp);
                return -1;
            }
            tmp[i] = '/';
#endif
        }
    }
    free(tmp);
    return 0;
}

static const char *soundcard_token(int sc) {
    if (sc == -1) return "auto";
    if (sc == 1) return "sbpro";
    return "gus";
}

static const char *palette_token(int pal) {
    switch (pal) {
    case ST3_PALETTE_ST3_BLUE: return "st3_blue";
    case ST3_PALETTE_DARK: return "dark";
    case ST3_PALETTE_AMBER: return "amber";
    case ST3_PALETTE_GREEN: return "green";
    default: return "st3";
    }
}

int st3_config_save(const st3_config_t *cfg, const char *path) {
    if (!cfg || !path || !path[0]) return -1;
    st3_config_t c = *cfg;
    clamp_config(&c);
    if (ensure_parent_dirs(path) != 0) return -1;

    FILE *f = fopen(path, "w");
    if (!f) return -1;
    int rc = 0;
    if (fprintf(f,
                "# st3-clone configuration\n"
                "soundcard=%s\n"
                "mix_rate=%d\n"
                "mix_buffer_frames=%d\n"
                "palette=%s\n"
                "font_bold=%d\n"
                "window_scale=%d\n"
                "audio_device=%s\n"
                "song_dir=%s\n"
                "ins_dir=%s\n",
                soundcard_token(c.soundcard),
                c.mix_rate,
                c.mix_buffer_frames,
                palette_token(c.palette),
                c.font_bold ? 1 : 0,
                c.window_scale,
                c.audio_device,
                c.song_dir,
                c.ins_dir) < 0) {
        rc = -1;
    }
    for (int i = 0; rc == 0 && i < ST3_CUSTOM_COLORS; i++) {
        if (fprintf(f, "color_%02d=%u,%u,%u\n", i,
                    (unsigned)c.custom_rgb[i][0],
                    (unsigned)c.custom_rgb[i][1],
                    (unsigned)c.custom_rgb[i][2]) < 0) {
            rc = -1;
        }
    }
    for (int i = 0; rc == 0 && i < ST3_CHORD_COUNT; i++) {
        if (fprintf(f, "chord_%d=%s|%s,%s,%s,%s\n", i,
                    c.chords[i].name,
                    st3_chord_note_name(c.chords[i].notes[0]),
                    st3_chord_note_name(c.chords[i].notes[1]),
                    st3_chord_note_name(c.chords[i].notes[2]),
                    st3_chord_note_name(c.chords[i].notes[3])) < 0) {
            rc = -1;
        }
    }
    if (fclose(f) != 0) rc = -1;
    return rc;
}

const char *st3_config_soundcard_name(int sc) {
    if (sc == -1) return "Auto";
    if (sc == 1) return "SB Pro";
    return "GUS";
}

const char *st3_config_palette_name(int pal) {
    switch (pal) {
    case ST3_PALETTE_ST3_BLUE: return "ST3 Blue";
    case ST3_PALETTE_DARK: return "Dark Slate";
    case ST3_PALETTE_AMBER: return "Amber CRT";
    case ST3_PALETTE_GREEN: return "Green CRT";
    default: return "ST3 Classic";
    }
}
