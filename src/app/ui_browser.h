#ifndef ST3_UI_BROWSER_H
#define ST3_UI_BROWSER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define UI_BROWSE_SAMPLES 0
#define UI_BROWSE_LOAD_S3M 1
#define UI_BROWSE_SAVE_S3M 2
#define UI_BROWSE_EXPORT_WAV 3

#define UI_BROWSER_MAX_ENTRIES 512
#define UI_BROWSER_PATH_MAX 1024
#define UI_BROWSER_NAME_MAX 256

typedef struct {
    char name[UI_BROWSER_NAME_MAX];
    bool is_dir;
    uint32_t size;
    bool has_hdr;
    uint8_t ins_type;
    char ins_title[29];
    char ins_format[8];
    uint8_t ins_vol;
    uint32_t ins_c2spd;
} ui_browser_entry_t;

typedef struct {
    bool open;
    int mode;
    char dir[UI_BROWSER_PATH_MAX];
    ui_browser_entry_t entries[UI_BROWSER_MAX_ENTRIES];
    int count;
    int sel;
    int top;
    char status[128];
} ui_browser_t;

void ui_browser_init(ui_browser_t *b, int mode, const char *start_dir);
int ui_browser_refresh(ui_browser_t *b);
void ui_browser_move(ui_browser_t *b, int delta, int visible_rows);
int ui_browser_parent(ui_browser_t *b);
int ui_browser_chdir(ui_browser_t *b, const char *dir_path);
/* Returns 0 on directory change, 1 when a regular file is selected (path written to out_file), -1 on error. */
int ui_browser_enter(ui_browser_t *b, char *out_file, size_t out_cap);

#endif
