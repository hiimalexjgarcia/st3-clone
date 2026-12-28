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
            size_t vl = strlen(v);
            if (vl >= sizeof(cfg->audio_device)) vl = sizeof(cfg->audio_device) - 1u;
            memcpy(cfg->audio_device, v, vl);
            cfg->audio_device[vl] = '\0';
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
                "audio_device=%s\n",
                soundcard_token(c.soundcard),
                c.mix_rate,
                c.mix_buffer_frames,
                palette_token(c.palette),
                c.font_bold ? 1 : 0,
                c.window_scale,
                c.audio_device) < 0) {
        rc = -1;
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
