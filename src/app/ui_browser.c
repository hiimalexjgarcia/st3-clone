#define _POSIX_C_SOURCE 200809L
#define _XOPEN_SOURCE 700

#include "app/ui_browser.h"

#include <ctype.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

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
        return has_ext_ci(name, ".wav") || has_ext_ci(name, ".smp");
    }
    return has_ext_ci(name, ".s3m");
}

static int join_path(const char *dir, const char *name, char *out, size_t cap) {
    size_t dl = strlen(dir);
    size_t nl = strlen(name);
    bool need_slash = (dl > 0 && dir[dl - 1] != '/');
    size_t total = dl + (need_slash ? 1u : 0u) + nl + 1u;
    if (total > cap) return -1;
    memcpy(out, dir, dl);
    size_t pos = dl;
    if (need_slash) out[pos++] = '/';
    memcpy(out + pos, name, nl);
    out[pos + nl] = '\0';
    return 0;
}

static void normalize_dir(char *dir) {
    size_t len = strlen(dir);
    while (len > 1u && dir[len - 1u] == '/') {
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

void ui_browser_init(ui_browser_t *b, int mode, const char *start_dir) {
    if (!b) return;
    memset(b, 0, sizeof(*b));
    b->mode = mode;

    bool set = false;
    if (start_dir && start_dir[0]) {
        struct stat st;
        if (stat(start_dir, &st) == 0 && S_ISDIR(st.st_mode)) {
            if (strlen(start_dir) < sizeof(b->dir)) {
                strcpy(b->dir, start_dir);
                set = true;
            }
        } else {
            const char *slash = strrchr(start_dir, '/');
            if (slash) {
                size_t dlen = (slash == start_dir) ? 1u : (size_t)(slash - start_dir);
                if (dlen < sizeof(b->dir)) {
                    memcpy(b->dir, start_dir, dlen);
                    b->dir[dlen] = '\0';
                    if (stat(b->dir, &st) == 0 && S_ISDIR(st.st_mode)) set = true;
                }
            }
        }
    }
    if (!set) {
        if (!getcwd(b->dir, sizeof(b->dir))) {
            strcpy(b->dir, ".");
        }
    }
    normalize_dir(b->dir);
    ui_browser_refresh(b);
}

int ui_browser_refresh(ui_browser_t *b) {
    if (!b || !b->dir[0]) return -1;
    DIR *d = opendir(b->dir);
    if (!d) {
        b->count = 0;
        b->sel = 0;
        b->top = 0;
        set_status(b, "Cannot open directory");
        return -1;
    }

    b->count = 0;
    if (strcmp(b->dir, "/") != 0 && b->count < UI_BROWSER_MAX_ENTRIES) {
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
            strcpy(e->name, name);
            e->is_dir = true;
            e->size = 0;
        } else if (S_ISREG(st.st_mode) && matches_mode(b->mode, name)) {
            ui_browser_entry_t *e = &b->entries[b->count++];
            strcpy(e->name, name);
            e->is_dir = false;
            e->size = (st.st_size > 0 && (uint64_t)st.st_size <= UINT32_MAX) ? (uint32_t)st.st_size : 0u;
        }
    }
    closedir(d);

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
    if (strcmp(b->dir, "/") == 0) return 0;
    char *slash = strrchr(b->dir, '/');
    if (!slash) {
        char *resolved = realpath("..", NULL);
        if (resolved && strlen(resolved) < sizeof(b->dir)) {
            strcpy(b->dir, resolved);
            free(resolved);
        } else {
            free(resolved);
            return -1;
        }
    } else if (slash == b->dir) {
        b->dir[1] = '\0';
    } else {
        *slash = '\0';
    }
    normalize_dir(b->dir);
    b->sel = 0;
    b->top = 0;
    return ui_browser_refresh(b);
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
