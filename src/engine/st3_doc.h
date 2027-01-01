#ifndef ST3_DOC_H
#define ST3_DOC_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define ST3DOC_MAX_ORDERS 256
#define ST3DOC_MAX_INS 99
#define ST3DOC_MAX_PAT 100

#define ST3DOC_NOTE_NONE 0xFFu
#define ST3DOC_NOTE_CUT  0xFEu
#define ST3DOC_VOL_NONE  0xFFu

typedef struct {
    uint8_t note, ins, vol, cmd, info;
} st3_cell_t;

typedef struct st3_doc {
    char path[1024];
    uint8_t *data;
    size_t len;
    bool dirty;

    char name[29];
    uint16_t ord_num, ins_num, pat_num;
    uint16_t flags, cwtv;
    uint8_t init_speed, init_tempo, global_vol, master_vol, ultraclick;
    uint8_t channels[32];
    bool has_default_pan;
    uint8_t default_pan[32];
    uint8_t orders[ST3DOC_MAX_ORDERS];
    uint16_t ins_ptr[ST3DOC_MAX_INS];
    uint16_t pat_ptr[ST3DOC_MAX_PAT];

    /* decoded patterns: pat_num * 64 rows * 32 channels */
    st3_cell_t *patterns; /* [pat][row][ch] */
} st3_doc_t;

typedef struct {
    uint8_t type;
    char filename[13];
    char name[29];
    uint8_t vol;
    uint32_t c2spd;
    uint32_t length;
    uint32_t lbeg;
    uint32_t lend;
    uint8_t flags;
    uint8_t adlib[12];
} st3_ins_info_t;

typedef struct {
    bool has_header;
    uint8_t type;      /* 0=unknown, 1=PCM (SCRS/WAV/RAW), 2..7=AdLib (SCRI) */
    char name[29];
    char format[16];   /* "SCRS", "SCRI", "WAV", "RAW" */
    uint8_t vol;
    uint32_t c2spd;
    uint32_t length;
    uint32_t lbeg;
    uint32_t lend;
    uint8_t flags;
} st3_sample_header_info_t;

int st3_doc_load_mem(st3_doc_t *doc, const uint8_t *data, size_t len, const char *path);
int st3_doc_new_empty(st3_doc_t *doc);
int st3_doc_load_file(st3_doc_t *doc, const char *path);
int st3_doc_save_file(st3_doc_t *doc, const char *path);
void st3_doc_free(st3_doc_t *doc);
int st3_doc_decode_patterns(st3_doc_t *doc);
int st3_doc_encode_pattern(const st3_doc_t *doc, int pat, uint8_t **out, size_t *out_len);
int st3_doc_write_back(st3_doc_t *doc); /* rebuild data from decoded state for save/reload */
st3_cell_t *st3_doc_cell(st3_doc_t *doc, int pat, int row, int ch);
int st3_doc_add_pattern(st3_doc_t *doc);
int st3_doc_clone_pattern(st3_doc_t *doc, int src_pat);
int st3_doc_delete_pattern(st3_doc_t *doc, int pat);
const char *st3_doc_instrument_name(const st3_doc_t *doc, int ins1);
int st3_doc_instrument_type(const st3_doc_t *doc, int ins1);
int st3_doc_set_instrument_name(st3_doc_t *doc, int ins1, const char *name);
int st3_doc_set_instrument_filename(st3_doc_t *doc, int ins1, const char *filename);
const uint8_t *st3_doc_get_pcm_ptr(const st3_doc_t *doc, int ins1, size_t *out_len);
int st3_doc_add_instrument(st3_doc_t *doc, const char *name);
int st3_doc_get_instrument(const st3_doc_t *doc, int ins1, st3_ins_info_t *out);
int st3_doc_set_instrument_params(st3_doc_t *doc, int ins1, uint8_t vol, uint32_t c2spd,
                                  uint32_t lbeg, uint32_t lend, uint8_t flags);
int st3_doc_clear_instrument(st3_doc_t *doc, int ins1);
int st3_doc_delete_instrument(st3_doc_t *doc, int ins1);
int st3_doc_init_adlib(st3_doc_t *doc, int ins1, const char *name);
int st3_doc_set_adlib_bytes(st3_doc_t *doc, int ins1, const uint8_t d00_d0b[12]);
int st3_doc_load_pcm_mem(st3_doc_t *doc, int ins1, const uint8_t *pcm_u8, size_t len,
                         uint32_t c2spd, const char *name);
int st3_doc_inspect_sample_file(const char *path, st3_sample_header_info_t *out);
int st3_doc_load_sample_file(st3_doc_t *doc, int ins1, const char *path);
int st3_doc_save_sample_file(const st3_doc_t *doc, int ins1, const char *path, bool with_header);
int st3_doc_maximize_sample(st3_doc_t *doc, int ins1, int *out_gain_pct);
int st3_doc_flip_sample(st3_doc_t *doc, int ins1);
int st3_doc_cut_sample_at_loop_end(st3_doc_t *doc, int ins1);
int st3_doc_exchange_instruments(st3_doc_t *doc, int ins_a, int ins_b, bool swap_patterns);
uint32_t st3_doc_c2spd_for_note(uint32_t cur_c2spd, uint8_t note);
int st3_doc_set_header(st3_doc_t *doc); /* apply header/globals/flags/ultraclick/channels to data buffer */
const char *st3_doc_channel_label(uint8_t ch_setting);

typedef struct {
    size_t pattern_bytes;
    size_t sample_bytes;
    size_t instrument_bytes;
    size_t header_bytes;
    size_t song_bytes;
    size_t total_file_bytes;
    int active_orders;
    int used_samples;
    int used_adlib;
} st3_doc_mem_stats_t;

typedef struct {
    int orders_played;
    int rows_played;
    int total_seconds;
    int minutes;
    int seconds;
    bool looped;
} st3_doc_length_info_t;

int st3_doc_memory_stats(const st3_doc_t *doc, st3_doc_mem_stats_t *out);
int st3_doc_approx_length(const st3_doc_t *doc, st3_doc_length_info_t *out);

#endif
