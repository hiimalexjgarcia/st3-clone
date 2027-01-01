#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#define _XOPEN_SOURCE 700
#endif

#include "app/ui_browser.h"
#include "engine/st3_doc.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#define UI_PATH_SEP '\\'
#else
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#define UI_PATH_SEP '/'
#endif

static bool is_sep(char c) {
    return c == '/' || c == '\\';
}

static bool is_root_dir(const char *dir) {
    size_t len = strlen(dir);
#ifdef _WIN32
    if (len == 3u && isalpha((unsigned char)dir[0]) && dir[1] == ':' && is_sep(dir[2])) return true;
    return len == 1u && is_sep(dir[0]);
#else
    return len == 1u && dir[0] == '/';
#endif
}

static const char *last_sep(const char *s) {
    const char *p = NULL;
    for (; *s; s++) {
        if (is_sep(*s)) p = s;
    }
    return p;
}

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

static bool has_ext_ci(const char *name, const char *ext) {
    size_t nl = strlen(name);
    size_t el = strlen(ext);
    if (nl < el) return false;
    return ci_strcmp(name + nl - el, ext) == 0;
}

static bool matches_mode(int mode, const char *name) {
    if (mode == UI_BROWSE_SAMPLES) {
        return has_ext_ci(name, ".wav") || has_ext_ci(name, ".smp") || has_ext_ci(name, ".s3i");
    }
    if (mode == UI_BROWSE_EXPORT_WAV) {
        return has_ext_ci(name, ".wav");
    }
    return has_ext_ci(name, ".s3m");
}

static int join_path(const char *dir, const char *name, char *out, size_t cap) {
    size_t dl = strlen(dir);
    size_t nl = strlen(name);
    bool need_slash = (dl > 0 && !is_sep(dir[dl - 1u]));
    size_t total = dl + (need_slash ? 1u : 0u) + nl + 1u;
    if (total > cap) return -1;
    memcpy(out, dir, dl);
    size_t pos = dl;
    if (need_slash) out[pos++] = UI_PATH_SEP;
    memcpy(out + pos, name, nl);
    out[pos + nl] = '\0';
    return 0;
}

static void normalize_dir(char *dir) {
    size_t len = strlen(dir);
    while (len > 1u && is_sep(dir[len - 1u])) {
#ifdef _WIN32
        if (len == 3u && isalpha((unsigned char)dir[0]) && dir[1] == ':') break;
#endif
        dir[--len] = '\0';
    }
}

static int entry_cmp(const void *pa, const void *pb) {
    const ui_browser_entry_t *a = (const ui_browser_entry_t *)pa;
    const ui_browser_entry_t *b = (const ui_browser_entry_t *)pb;
    bool a_up = (strcmp(a->name, "..") == 0);
    bool b_up = (strcmp(b->name, "..") == 0);
    if (a_up != b_up) return a_up ? -1 : 1;
    if (a->is_dir != b->is_dir) return a->is_dir ? -1 : 1;
    return ci_strcmp(a->name, b->name);
}

static void set_status(ui_browser_t *b, const char *msg) {
    snprintf(b->status, sizeof(b->status), "%s", msg ? msg : "");
}

static bool path_is_dir(const char *path) {
#ifdef _WIN32
    DWORD attr = GetFileAttributesA(path);
    return attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY) != 0;
#else
    struct stat st;
    return stat(path, &st) == 0 && S_ISDIR(st.st_mode);
#endif
}

void ui_browser_init(ui_browser_t *b, int mode, const char *start_dir) {
    if (!b) return;
    memset(b, 0, sizeof(*b));
    b->mode = mode;

    bool set = false;
    if (start_dir && start_dir[0]) {
        if (path_is_dir(start_dir)) {
            if (strlen(start_dir) < sizeof(b->dir)) {
                strcpy(b->dir, start_dir);
                set = true;
            }
        } else {
            const char *slash = last_sep(start_dir);
            if (slash) {
                size_t dlen = (size_t)(slash - start_dir);
#ifdef _WIN32
                if (dlen == 0u || (dlen == 2u && isalpha((unsigned char)start_dir[0]) && start_dir[1] == ':')) {
                    dlen++;
                }
#else
                if (dlen == 0u) dlen = 1u;
#endif
                if (dlen < sizeof(b->dir)) {
                    memcpy(b->dir, start_dir, dlen);
                    b->dir[dlen] = '\0';
                    if (path_is_dir(b->dir)) set = true;
                }
            }
        }
    }
    if (!set) {
#ifdef _WIN32
        DWORD n = GetCurrentDirectoryA((DWORD)sizeof(b->dir), b->dir);
        if (n == 0 || n >= (DWORD)sizeof(b->dir)) strcpy(b->dir, ".");
#else
        if (!getcwd(b->dir, sizeof(b->dir))) {
            strcpy(b->dir, ".");
        }
#endif
    }
    normalize_dir(b->dir);
    ui_browser_refresh(b);
}

int ui_browser_refresh(ui_browser_t *b) {
    if (!b || !b->dir[0]) return -1;

#ifdef _WIN32
    char pattern[UI_BROWSER_PATH_MAX];
    if (join_path(b->dir, "*", pattern, sizeof(pattern)) != 0) {
        b->count = 0;
        b->sel = 0;
        b->top = 0;
        set_status(b, "Path too long");
        return -1;
    }
    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA(pattern, &fd);
    if (h == INVALID_HANDLE_VALUE) {
        b->count = 0;
        b->sel = 0;
        b->top = 0;
        set_status(b, "Cannot open directory");
        return -1;
    }

    b->count = 0;
    if (!is_root_dir(b->dir) && b->count < UI_BROWSER_MAX_ENTRIES) {
        ui_browser_entry_t *up = &b->entries[b->count++];
        strcpy(up->name, "..");
        up->is_dir = true;
        up->size = 0;
    }

    do {
        const char *name = fd.cFileName;
        if (strcmp(name, ".") == 0 || strcmp(name, "..") == 0) continue;
        if (strlen(name) >= UI_BROWSER_NAME_MAX) continue;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            ui_browser_entry_t *e = &b->entries[b->count++];
            memset(e, 0, sizeof(*e));
            strcpy(e->name, name);
            e->is_dir = true;
        } else if (matches_mode(b->mode, name)) {
            ui_browser_entry_t *e = &b->entries[b->count++];
            memset(e, 0, sizeof(*e));
            strcpy(e->name, name);
            e->is_dir = false;
            e->size = (fd.nFileSizeHigh == 0) ? (uint32_t)fd.nFileSizeLow : 0u;
            char full[UI_BROWSER_PATH_MAX];
            if (b->mode == UI_BROWSE_SAMPLES && join_path(b->dir, name, full, sizeof(full)) == 0) {
                st3_sample_header_info_t hdr;
                if (st3_doc_inspect_sample_file(full, &hdr) == 0) {
                    e->has_hdr = hdr.has_header;
                    e->ins_type = hdr.type;
                    snprintf(e->ins_title, sizeof(e->ins_title), "%.28s", hdr.name);
                    snprintf(e->ins_format, sizeof(e->ins_format), "%.7s", hdr.format);
                    e->ins_vol = hdr.vol;
                    e->ins_c2spd = hdr.c2spd;
                }
            }
        }
    } while (b->count < UI_BROWSER_MAX_ENTRIES && FindNextFileA(h, &fd));
    FindClose(h);
#else
    DIR *d = opendir(b->dir);
    if (!d) {
        b->count = 0;
        b->sel = 0;
        b->top = 0;
        set_status(b, "Cannot open directory");
        return -1;
    }

    b->count = 0;
    if (!is_root_dir(b->dir) && b->count < UI_BROWSER_MAX_ENTRIES) {
        ui_browser_entry_t *up = &b->entries[b->count++];
        strcpy(up->name, "..");
        up->is_dir = true;
        up->size = 0;
    }

    struct dirent *de;
    char full[UI_BROWSER_PATH_MAX];
    while ((de = readdir(d)) != NULL && b->count < UI_BROWSER_MAX_ENTRIES) {
        const char *name = de->d_name;
        if (strcmp(name, ".") == 0 || strcmp(name, "..") == 0) continue;
        if (strlen(name) >= UI_BROWSER_NAME_MAX) continue;
        if (join_path(b->dir, name, full, sizeof(full)) != 0) continue;

        struct stat st;
        if (stat(full, &st) != 0) continue;
        if (S_ISDIR(st.st_mode)) {
            ui_browser_entry_t *e = &b->entries[b->count++];
            memset(e, 0, sizeof(*e));
            strcpy(e->name, name);
            e->is_dir = true;
        } else if (S_ISREG(st.st_mode) && matches_mode(b->mode, name)) {
            ui_browser_entry_t *e = &b->entries[b->count++];
            memset(e, 0, sizeof(*e));
            strcpy(e->name, name);
            e->is_dir = false;
            e->size = (st.st_size > 0 && (uint64_t)st.st_size <= UINT32_MAX) ? (uint32_t)st.st_size : 0u;
            if (b->mode == UI_BROWSE_SAMPLES) {
                st3_sample_header_info_t hdr;
                if (st3_doc_inspect_sample_file(full, &hdr) == 0) {
                    e->has_hdr = hdr.has_header;
                    e->ins_type = hdr.type;
                    snprintf(e->ins_title, sizeof(e->ins_title), "%.28s", hdr.name);
                    snprintf(e->ins_format, sizeof(e->ins_format), "%.7s", hdr.format);
                    e->ins_vol = hdr.vol;
                    e->ins_c2spd = hdr.c2spd;
                }
            }
        }
    }
    closedir(d);
#endif

    if (b->count > 1) qsort(b->entries, (size_t)b->count, sizeof(ui_browser_entry_t), entry_cmp);
    if (b->sel >= b->count) b->sel = b->count > 0 ? b->count - 1 : 0;
    if (b->sel < 0) b->sel = 0;
    if (b->top > b->sel) b->top = b->sel;
    if (b->top < 0) b->top = 0;

    snprintf(b->status, sizeof(b->status), "%d items", b->count);
    return 0;
}

void ui_browser_move(ui_browser_t *b, int delta, int visible_rows) {
    if (!b || b->count <= 0) return;
    if (visible_rows < 1) visible_rows = 1;
    b->sel += delta;
    if (b->sel < 0) b->sel = 0;
    if (b->sel >= b->count) b->sel = b->count - 1;
    if (b->sel < b->top) b->top = b->sel;
    if (b->sel >= b->top + visible_rows) b->top = b->sel - visible_rows + 1;
    if (b->top < 0) b->top = 0;
}

int ui_browser_parent(ui_browser_t *b) {
    if (!b || !b->dir[0]) return -1;
    if (is_root_dir(b->dir)) return 0;
    char *slash = (char *)last_sep(b->dir);
    if (!slash) {
#ifdef _WIN32
        char *resolved = _fullpath(NULL, "..", 0);
#else
        char *resolved = realpath("..", NULL);
#endif
        if (resolved && strlen(resolved) < sizeof(b->dir)) {
            strcpy(b->dir, resolved);
            free(resolved);
        } else {
            free(resolved);
            return -1;
        }
    } else if (slash == b->dir) {
        b->dir[1] = '\0';
#ifdef _WIN32
    } else if ((size_t)(slash - b->dir) == 2u && isalpha((unsigned char)b->dir[0]) && b->dir[1] == ':') {
        slash[1] = '\0';
#endif
    } else {
        *slash = '\0';
    }
    normalize_dir(b->dir);
    b->sel = 0;
    b->top = 0;
    return ui_browser_refresh(b);
}

int ui_browser_chdir(ui_browser_t *b, const char *dir_path) {
    if (!b || !dir_path || !dir_path[0]) {
        if (b) set_status(b, "Directory not found");
        return -1;
    }
    if (strlen(dir_path) >= sizeof(b->dir) || !path_is_dir(dir_path)) {
        set_status(b, "Directory not found");
        return -1;
    }
    char prev[UI_BROWSER_PATH_MAX];
    strcpy(prev, b->dir);
    strcpy(b->dir, dir_path);
    normalize_dir(b->dir);
    b->sel = 0;
    b->top = 0;
    if (ui_browser_refresh(b) != 0) {
        strcpy(b->dir, prev);
        ui_browser_refresh(b);
        set_status(b, "Directory not found");
        return -1;
    }
    return 0;
}

int ui_browser_enter(ui_browser_t *b, char *out_file, size_t out_cap) {
    if (!b || b->count <= 0 || b->sel < 0 || b->sel >= b->count) return -1;
    const ui_browser_entry_t *e = &b->entries[b->sel];
    if (strcmp(e->name, "..") == 0) {
        return ui_browser_parent(b);
    }
    char full[UI_BROWSER_PATH_MAX];
    if (join_path(b->dir, e->name, full, sizeof(full)) != 0) {
        set_status(b, "Path too long");
        return -1;
    }
    if (e->is_dir) {
        char prev[UI_BROWSER_PATH_MAX];
        strcpy(prev, b->dir);
        strcpy(b->dir, full);
        normalize_dir(b->dir);
        b->sel = 0;
        b->top = 0;
        if (ui_browser_refresh(b) != 0) {
            strcpy(b->dir, prev);
            ui_browser_refresh(b);
            set_status(b, "Cannot open directory");
            return -1;
        }
        return 0;
    }
    if (out_file && out_cap > 0) {
        if (strlen(full) >= out_cap) {
            set_status(b, "Path too long");
            return -1;
        }
        strcpy(out_file, full);
    }
    return 1;
}
