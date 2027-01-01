#include "engine/st3_doc.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <unistd.h>
#endif

static uint16_t rd16(const uint8_t *p) { return (uint16_t)p[0] | ((uint16_t)p[1] << 8); }
static void wr16(uint8_t *p, uint16_t v) { p[0] = (uint8_t)(v & 0xFFu); p[1] = (uint8_t)((v >> 8) & 0xFFu); }
static void wr32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
    p[2] = (uint8_t)((v >> 16) & 0xFFu);
    p[3] = (uint8_t)((v >> 24) & 0xFFu);
}

#ifdef _WIN32
static int make_temp_path(char out_path[260]) {
    char dir[MAX_PATH];
    DWORD n = GetTempPathA((DWORD)sizeof(dir), dir);
    if (n == 0 || n >= (DWORD)sizeof(dir)) return -1;
    if (GetTempFileNameA(dir, "st3", 0, out_path) == 0) return -1;
    return 0;
}

static int write_temp_file(const uint8_t *data, size_t len, char out_path[260]) {
    if (make_temp_path(out_path) != 0) return -1;
    FILE *f = fopen(out_path, "wb");
    if (!f) { remove(out_path); return -1; }
    if (fwrite(data, 1, len, f) != len) { fclose(f); remove(out_path); return -1; }
    if (fclose(f) != 0) { remove(out_path); return -1; }
    return 0;
}
#else
static int make_temp_path(char out_path[260]) {
    strcpy(out_path, "/tmp/st3-doc-out-XXXXXX");
    int fd = mkstemp(out_path);
    if (fd < 0) return -1;
    close(fd);
    return 0;
}

static int write_temp_file(const uint8_t *data, size_t len, char out_path[260]) {
    strcpy(out_path, "/tmp/st3-doc-test-XXXXXX");
    int fd = mkstemp(out_path);
    if (fd < 0) return -1;
    FILE *f = fdopen(fd, "wb");
    if (!f) { close(fd); remove(out_path); return -1; }
    if (fwrite(data, 1, len, f) != len) { fclose(f); remove(out_path); return -1; }
    if (fclose(f) != 0) { remove(out_path); return -1; }
    return 0;
}
#endif

static int test_encode_decode_empty(void) {
    st3_doc_t doc;
    memset(&doc, 0, sizeof(doc));
    doc.pat_num = 1;
    doc.ord_num = 1;
    doc.orders[0] = 0;
    doc.data = (uint8_t *)calloc(1, 0x60);
    doc.len = 0x60;
    if (st3_doc_decode_patterns(&doc) != 0) { fprintf(stderr, "decode failed\n"); st3_doc_free(&doc); return 1; }

    st3_cell_t *empty = st3_doc_cell(&doc, 0, 1, 2);
    if (!empty || empty->note != ST3DOC_NOTE_NONE || empty->vol != ST3DOC_VOL_NONE || empty->ins != 0) {
        fprintf(stderr, "empty cell sentinel mismatch\n");
        st3_doc_free(&doc);
        return 1;
    }

    st3_cell_t *c = st3_doc_cell(&doc, 0, 0, 0);
    if (!c) { fprintf(stderr, "no cell\n"); st3_doc_free(&doc); return 1; }
    c->note = 0x34; c->ins = 1; c->vol = 2; c->cmd = 3; c->info = 4;

    uint8_t *out = NULL;
    size_t len = 0;
    if (st3_doc_encode_pattern(&doc, 0, &out, &len) != 0) { fprintf(stderr, "encode failed\n"); st3_doc_free(&doc); return 1; }

    st3_doc_t d2;
    memset(&d2, 0, sizeof(d2));
    d2.pat_num = 1;
    d2.ord_num = 1;
    d2.orders[0] = 0;
    size_t pat_off = 0x60;
    size_t pat_total = 2 + len;
    d2.data = (uint8_t *)calloc(1, pat_off + pat_total);
    d2.len = pat_off + pat_total;
    d2.pat_ptr[0] = (uint16_t)(pat_off / 16u);
    wr16(d2.data + pat_off, (uint16_t)pat_total); /* S3M length includes its 2-byte prefix */
    memcpy(d2.data + pat_off + 2, out, len);

    if (st3_doc_decode_patterns(&d2) != 0) {
        fprintf(stderr, "decode2 failed\n");
        free(out); st3_doc_free(&doc); st3_doc_free(&d2);
        return 1;
    }
    st3_cell_t *c2 = st3_doc_cell(&d2, 0, 0, 0);
    st3_cell_t *e2 = st3_doc_cell(&d2, 0, 63, 31);
    if (!c2 || c2->note != 0x34 || c2->ins != 1 || c2->vol != 2 || c2->cmd != 3 || c2->info != 4) {
        fprintf(stderr, "mismatch %02X %02X %02X %02X %02X\n",
                c2 ? c2->note : 0, c2 ? c2->ins : 0, c2 ? c2->vol : 0, c2 ? c2->cmd : 0, c2 ? c2->info : 0);
        free(out); st3_doc_free(&doc); st3_doc_free(&d2);
        return 1;
    }
    if (!e2 || e2->note != ST3DOC_NOTE_NONE || e2->vol != ST3DOC_VOL_NONE) {
        fprintf(stderr, "trailing empty cell mismatch\n");
        free(out); st3_doc_free(&doc); st3_doc_free(&d2);
        return 1;
    }
    free(out);
    st3_doc_free(&doc);
    st3_doc_free(&d2);
    return 0;
}

static int test_cell_sentinels_roundtrip(void) {
    st3_doc_t doc;
    memset(&doc, 0, sizeof(doc));
    doc.pat_num = 1;
    doc.ord_num = 1;
    doc.orders[0] = 0;
    doc.data = (uint8_t *)calloc(1, 0x60);
    doc.len = 0x60;
    if (st3_doc_decode_patterns(&doc) != 0) { st3_doc_free(&doc); return 1; }

    /* C-0 note with volume 0 */
    st3_cell_t *c0 = st3_doc_cell(&doc, 0, 0, 0);
    c0->note = 0x00; c0->ins = 1; c0->vol = 0x00;
    /* Instrument-only cell (note empty) */
    st3_cell_t *c1 = st3_doc_cell(&doc, 0, 1, 2);
    c1->note = ST3DOC_NOTE_NONE; c1->ins = 5; c1->vol = ST3DOC_VOL_NONE;
    /* Note cut */
    st3_cell_t *c2 = st3_doc_cell(&doc, 0, 2, 3);
    c2->note = ST3DOC_NOTE_CUT; c2->ins = 0; c2->vol = ST3DOC_VOL_NONE;
    /* Last row, last channel */
    st3_cell_t *c3 = st3_doc_cell(&doc, 0, 63, 31);
    c3->note = 0x4B; c3->ins = 2; c3->vol = 0x40; c3->cmd = 1; c3->info = 0x06;

    uint8_t *packed = NULL;
    size_t plen = 0;
    if (st3_doc_encode_pattern(&doc, 0, &packed, &plen) != 0) { st3_doc_free(&doc); return 1; }

    st3_doc_t d2;
    memset(&d2, 0, sizeof(d2));
    d2.pat_num = 1;
    d2.ord_num = 1;
    d2.data = (uint8_t *)calloc(1, 0x60 + 2 + plen);
    d2.len = 0x60 + 2 + plen;
    d2.pat_ptr[0] = 6; /* 0x60 */
    wr16(d2.data + 0x60, (uint16_t)(2 + plen));
    memcpy(d2.data + 0x62, packed, plen);
    free(packed);

    if (st3_doc_decode_patterns(&d2) != 0) { st3_doc_free(&doc); st3_doc_free(&d2); return 1; }

    st3_cell_t *r0 = st3_doc_cell(&d2, 0, 0, 0);
    st3_cell_t *r1 = st3_doc_cell(&d2, 0, 1, 2);
    st3_cell_t *r2 = st3_doc_cell(&d2, 0, 2, 3);
    st3_cell_t *r3 = st3_doc_cell(&d2, 0, 63, 31);
    st3_cell_t *re = st3_doc_cell(&d2, 0, 10, 10);
    int rc = 0;
    if (r0->note != 0x00 || r0->ins != 1 || r0->vol != 0x00) { fprintf(stderr, "C-0/vol0 mismatch\n"); rc = 1; }
    if (r1->note != ST3DOC_NOTE_NONE || r1->ins != 5 || r1->vol != ST3DOC_VOL_NONE) { fprintf(stderr, "ins-only mismatch\n"); rc = 1; }
    if (r2->note != ST3DOC_NOTE_CUT || r2->ins != 0 || r2->vol != ST3DOC_VOL_NONE) { fprintf(stderr, "notecut mismatch\n"); rc = 1; }
    if (r3->note != 0x4B || r3->ins != 2 || r3->vol != 0x40 || r3->cmd != 1 || r3->info != 0x06) { fprintf(stderr, "row63 ch31 mismatch\n"); rc = 1; }
    if (re->note != ST3DOC_NOTE_NONE || re->vol != ST3DOC_VOL_NONE) { fprintf(stderr, "empty mismatch\n"); rc = 1; }

    st3_doc_free(&doc);
    st3_doc_free(&d2);
    return rc;
}

static int test_invalid_headers(void) {
    uint8_t bad[0x80];
    memset(bad, 0, sizeof(bad));
    char path[260];

    /* Missing SCRM magic */
    if (write_temp_file(bad, sizeof(bad), path) != 0) return 1;
    st3_doc_t doc;
    int rc = st3_doc_load_file(&doc, path);
    remove(path);
    if (rc == 0) { fprintf(stderr, "expected failure on missing SCRM\n"); st3_doc_free(&doc); return 1; }

    /* ord_num > ST3DOC_MAX_ORDERS */
    memcpy(bad + 0x2C, "SCRM", 4);
    wr16(bad + 0x20, ST3DOC_MAX_ORDERS + 1);
    if (write_temp_file(bad, sizeof(bad), path) != 0) return 1;
    rc = st3_doc_load_file(&doc, path);
    remove(path);
    if (rc == 0) { fprintf(stderr, "expected failure on excessive ord_num\n"); st3_doc_free(&doc); return 1; }

    return 0;
}

static int test_write_back_full_and_double(void) {
    /* Layout: header 0x60 + 2 orders + 2 ins ptrs + 1 pat ptr + 32 pan bytes = 0xA0.
     * ins0 (PCM) at 0xA0 (80 bytes -> 0xF0)
     * ins1 (AdLib) at 0xF0 (80 bytes -> 0x140)
     * smp0 (32 bytes) at 0x140 (32 bytes -> 0x160)
     * pat0 (64 empty rows) at 0x160 (66 bytes -> 0x1A2) */
    uint8_t raw[0x1B0];
    memset(raw, 0, sizeof(raw));
    memcpy(raw, "FullSong", 8);
    raw[0x1C] = 0x1A; raw[0x1D] = 16;
    wr16(raw + 0x20, 2);
    wr16(raw + 0x22, 2);
    wr16(raw + 0x24, 1);
    wr16(raw + 0x28, 0x1320);
    wr16(raw + 0x2A, 2);
    memcpy(raw + 0x2C, "SCRM", 4);
    raw[0x30] = 64; raw[0x31] = 6; raw[0x32] = 125; raw[0x33] = 0x30; raw[0x34] = 16; raw[0x35] = 252;
    memset(raw + 0x40, 255, 32);
    raw[0x40] = 0;

    raw[0x60] = 0; raw[0x61] = 255;
    wr16(raw + 0x62, 0x0A); /* ins0 -> 0xA0 */
    wr16(raw + 0x64, 0x0F); /* ins1 -> 0xF0 */
    wr16(raw + 0x66, 0x16); /* pat0 -> 0x160 */
    for (int i = 0; i < 32; i++) raw[0x68 + i] = (uint8_t)(0x20 | (i & 0x0F));

    /* ins0: PCM 32 bytes at para 0x14 */
    raw[0xA0] = 1;
    raw[0xA0 + 13] = 0;
    wr16(raw + 0xA0 + 14, 0x14);
    wr32(raw + 0xA0 + 16, 32);
    raw[0xA0 + 28] = 64;
    memcpy(raw + 0xA0 + 0x30, "OrigPCM", 7);
    memcpy(raw + 0xA0 + 0x4C, "SCRS", 4);

    /* ins1: AdLib */
    raw[0xF0] = 2;
    raw[0xF0 + 28] = 60;
    memcpy(raw + 0xF0 + 0x30, "OrigADL", 7);
    memcpy(raw + 0xF0 + 0x4C, "SCRI", 4);

    /* sample payload */
    uint8_t sample[32];
    for (int i = 0; i < 32; i++) sample[i] = (uint8_t)(0x80 + i);
    memcpy(raw + 0x140, sample, 32);

    /* pat0: 64 empty rows */
    wr16(raw + 0x160, 2 + 64);

    char path[260], out_path[260];
    if (write_temp_file(raw, sizeof(raw), path) != 0) return 1;
    st3_doc_t doc;
    if (st3_doc_load_file(&doc, path) != 0) { remove(path); fprintf(stderr, "load full failed\n"); return 1; }
    remove(path);

    if (!doc.has_default_pan || doc.default_pan[5] != (0x20 | 5)) {
        fprintf(stderr, "pan load mismatch\n");
        st3_doc_free(&doc);
        return 1;
    }

    /* Grow ord_num (simulate order insert) and edit row 63 ch 31 */
    doc.orders[2] = 255;
    doc.orders[1] = 0;
    doc.ord_num = 3;
    st3_cell_t *c = st3_doc_cell(&doc, 0, 63, 31);
    c->note = 0x40; c->ins = 1; c->vol = 0x00; c->cmd = 2; c->info = 0x00;

    /* First write-back */
    if (st3_doc_write_back(&doc) != 0) { fprintf(stderr, "write_back 1 failed\n"); st3_doc_free(&doc); return 1; }

    /* Rename instrument AFTER first write-back (proves ins_ptr refresh) */
    if (st3_doc_set_instrument_name(&doc, 1, "RenamedPCM") != 0) {
        fprintf(stderr, "rename after wb1 failed\n");
        st3_doc_free(&doc);
        return 1;
    }
    if (st3_doc_set_instrument_name(&doc, 2, "RenamedADL") != 0) {
        fprintf(stderr, "rename adl after wb1 failed\n");
        st3_doc_free(&doc);
        return 1;
    }

    /* Second write-back via save_file */
    if (make_temp_path(out_path) != 0) { st3_doc_free(&doc); return 1; }
    if (st3_doc_save_file(&doc, out_path) != 0) {
        fprintf(stderr, "save_file failed\n");
        remove(out_path);
        st3_doc_free(&doc);
        return 1;
    }

    /* Verify encoded patDataLen prefix on disk == 2 + encoded_len */
    uint8_t *enc = NULL;
    size_t enc_len = 0;
    if (st3_doc_encode_pattern(&doc, 0, &enc, &enc_len) != 0) {
        remove(out_path);
        st3_doc_free(&doc);
        return 1;
    }
    size_t pat_off = (size_t)doc.pat_ptr[0] * 16u;
    uint16_t on_disk_plen = rd16(doc.data + pat_off);
    free(enc);
    st3_doc_free(&doc);
    if (on_disk_plen != (uint16_t)(2 + enc_len)) {
        fprintf(stderr, "patDataLen mismatch: got %u expected %u\n", (unsigned)on_disk_plen, (unsigned)(2 + enc_len));
        remove(out_path);
        return 1;
    }

    /* Reload and check everything */
    st3_doc_t d2;
    if (st3_doc_load_file(&d2, out_path) != 0) {
        fprintf(stderr, "reload full failed\n");
        remove(out_path);
        return 1;
    }
    remove(out_path);

    int rc = 0;
    if (d2.ord_num != 3 || d2.orders[0] != 0 || d2.orders[1] != 0 || d2.orders[2] != 255) {
        fprintf(stderr, "orders mismatch after reload\n"); rc = 1;
    }
    if (!d2.has_default_pan) { fprintf(stderr, "lost default_pan\n"); rc = 1; }
    for (int i = 0; i < 32; i++) {
        if (d2.default_pan[i] != (uint8_t)(0x20 | (i & 0x0F))) { fprintf(stderr, "pan[%d] mismatch\n", i); rc = 1; break; }
    }
    if (strcmp(st3_doc_instrument_name(&d2, 1), "RenamedPCM") != 0) { fprintf(stderr, "ins1 name mismatch\n"); rc = 1; }
    if (strcmp(st3_doc_instrument_name(&d2, 2), "RenamedADL") != 0) { fprintf(stderr, "ins2 name mismatch\n"); rc = 1; }

    size_t ioff = (size_t)d2.ins_ptr[0] * 16u;
    uint32_t smem = ((uint32_t)d2.data[ioff + 13] << 16) | (uint32_t)rd16(d2.data + ioff + 14);
    size_t soff = (size_t)smem * 16u;
    if (smem == 0 || soff + 32 > d2.len || memcmp(d2.data + soff, sample, 32) != 0) {
        fprintf(stderr, "sample payload mismatch\n"); rc = 1;
    }
    st3_cell_t *r = st3_doc_cell(&d2, 0, 63, 31);
    if (!r || r->note != 0x40 || r->ins != 1 || r->vol != 0x00 || r->cmd != 2 || r->info != 0x00) {
        fprintf(stderr, "row63 ch31 reload mismatch\n"); rc = 1;
    }
    st3_doc_free(&d2);
    return rc;
}

static int test_multiple_empty_patterns(void) {
    uint8_t raw[0x80];
    memset(raw, 0, sizeof(raw));
    wr16(raw + 0x20, 3);
    wr16(raw + 0x22, 0);
    wr16(raw + 0x24, 3);
    memcpy(raw + 0x2C, "SCRM", 4);
    raw[0x60] = 0; raw[0x61] = 1; raw[0x62] = 2;
    /* All three pat_ptr values left at 0 (empty). */

    char path[260];
    if (write_temp_file(raw, sizeof(raw), path) != 0) return 1;
    st3_doc_t doc;
    if (st3_doc_load_file(&doc, path) != 0) { remove(path); return 1; }
    remove(path);

    st3_doc_cell(&doc, 0, 0, 0)->note = 0x30;
    st3_doc_cell(&doc, 1, 0, 0)->note = 0x40;
    st3_doc_cell(&doc, 2, 0, 0)->note = 0x50;

    if (st3_doc_write_back(&doc) != 0) { st3_doc_free(&doc); return 1; }
    if (doc.pat_ptr[0] == 0 || doc.pat_ptr[1] == 0 || doc.pat_ptr[2] == 0 ||
        doc.pat_ptr[0] == doc.pat_ptr[1] || doc.pat_ptr[1] == doc.pat_ptr[2] || doc.pat_ptr[0] == doc.pat_ptr[2]) {
        fprintf(stderr, "empty pattern parapointer collision: %u %u %u\n",
                doc.pat_ptr[0], doc.pat_ptr[1], doc.pat_ptr[2]);
        st3_doc_free(&doc);
        return 1;
    }

    if (st3_doc_decode_patterns(&doc) != 0) { st3_doc_free(&doc); return 1; }
    int rc = 0;
    if (st3_doc_cell(&doc, 0, 0, 0)->note != 0x30 ||
        st3_doc_cell(&doc, 1, 0, 0)->note != 0x40 ||
        st3_doc_cell(&doc, 2, 0, 0)->note != 0x50) {
        fprintf(stderr, "distinct empty pattern notes lost\n");
        rc = 1;
    }
    st3_doc_free(&doc);
    return rc;
}

static int test_malformed_pcm_sample_safety(void) {
    uint8_t raw[0x120];
    memset(raw, 0, sizeof(raw));
    wr16(raw + 0x20, 1);
    wr16(raw + 0x22, 2);
    wr16(raw + 0x24, 0);
    memcpy(raw + 0x2C, "SCRM", 4);
    raw[0x60] = 255;
    wr16(raw + 0x61, 0x07); /* ins0 -> 0x70 */
    wr16(raw + 0x63, 0x0C); /* ins1 -> 0xC0 */

    /* ins0: slen = 0xFFFFFFF0, 16-bit + stereo flags, smem = 0x11 -> 0x110 (16 bytes available) */
    raw[0x70] = 1;
    raw[0x70 + 13] = 0;
    wr16(raw + 0x70 + 14, 0x11);
    wr32(raw + 0x70 + 16, 0xFFFFFFF0u);
    raw[0x70 + 31] = 6; /* stereo | 16-bit */

    /* ins1: smem = 0 with non-zero length */
    raw[0xC0] = 1;
    raw[0xC0 + 13] = 0;
    wr16(raw + 0xC0 + 14, 0);
    wr32(raw + 0xC0 + 16, 128);

    char path[260];
    if (write_temp_file(raw, sizeof(raw), path) != 0) return 1;
    st3_doc_t doc;
    if (st3_doc_load_file(&doc, path) != 0) { remove(path); return 1; }
    remove(path);

    int rc = 0;
    if (st3_doc_write_back(&doc) != 0) { fprintf(stderr, "malformed PCM write_back failed\n"); rc = 1; }
    else {
        size_t i1 = (size_t)doc.ins_ptr[1] * 16u;
        uint32_t smem1 = ((uint32_t)doc.data[i1 + 13] << 16) | (uint32_t)rd16(doc.data + i1 + 14);
        if (smem1 != 0) { fprintf(stderr, "expected smem1==0, got %u\n", (unsigned)smem1); rc = 1; }
    }
    st3_doc_free(&doc);
    return rc;
}

static int test_new_empty_and_load_mem(void) {
    st3_doc_t doc;
    if (st3_doc_new_empty(&doc) != 0) { fprintf(stderr, "new_empty failed\n"); return 1; }
    int rc = 0;
    if (doc.ord_num != 2 || doc.pat_num != 1 || doc.ins_num != 0 || doc.has_default_pan) {
        fprintf(stderr, "new_empty header fields mismatch\n");
        rc = 1;
    }
    if (memcmp(doc.data + 0x2C, "SCRM", 4) != 0 || doc.data[0x35] != 0) {
        fprintf(stderr, "new_empty SCRM/pan mismatch\n");
        rc = 1;
    }
    for (int i = 0; i < 16; i++) {
        uint8_t expect = (uint8_t)((i & 1) ? (8 + i / 2) : (i / 2)); /* L1, R1, ..., L8, R8 */
        if (doc.data[0x40 + i] != expect) { fprintf(stderr, "ch %d not enabled\n", i); rc = 1; break; }
    }
    for (int i = 16; i < 32; i++) {
        if (doc.data[0x40 + i] != 255) { fprintf(stderr, "ch %d not disabled\n", i); rc = 1; break; }
    }

    st3_cell_t *c = st3_doc_cell(&doc, 0, 0, 0);
    if (!c) { st3_doc_free(&doc); return 1; }
    c->note = 0x40; c->cmd = 1; c->info = 0x06;
    if (st3_doc_write_back(&doc) != 0) { fprintf(stderr, "new_empty write_back failed\n"); st3_doc_free(&doc); return 1; }

    st3_doc_t d2;
    if (st3_doc_load_mem(&d2, doc.data, doc.len, "mem.s3m") != 0) {
        fprintf(stderr, "load_mem failed\n");
        st3_doc_free(&doc);
        return 1;
    }
    st3_cell_t *c2 = st3_doc_cell(&d2, 0, 0, 0);
    if (!c2 || c2->note != 0x40 || c2->cmd != 1 || c2->info != 0x06) {
        fprintf(stderr, "load_mem roundtrip mismatch\n");
        rc = 1;
    }
    st3_doc_free(&d2);
    st3_doc_free(&doc);
    return rc;
}

static int test_pattern_add_clone_delete(void) {
    st3_doc_t doc;
    if (st3_doc_new_empty(&doc) != 0) return 1;
    st3_doc_cell(&doc, 0, 0, 0)->note = 0x40;

    int p1 = st3_doc_add_pattern(&doc);
    if (p1 != 1 || doc.pat_num != 2) { fprintf(stderr, "add_pattern failed\n"); st3_doc_free(&doc); return 1; }
    st3_doc_cell(&doc, 1, 2, 1)->note = 0x52;

    int p2 = st3_doc_clone_pattern(&doc, 0);
    if (p2 != 2 || doc.pat_num != 3) { fprintf(stderr, "clone_pattern failed\n"); st3_doc_free(&doc); return 1; }
    if (st3_doc_cell(&doc, 2, 0, 0)->note != 0x40) { fprintf(stderr, "cloned note mismatch\n"); st3_doc_free(&doc); return 1; }
    st3_doc_cell(&doc, 2, 5, 0)->note = 0x60;

    doc.ord_num = 4;
    doc.orders[0] = 2;
    doc.orders[1] = 1;
    doc.orders[2] = 0;
    doc.orders[3] = 255;

    if (st3_doc_delete_pattern(&doc, 1) != 0) { fprintf(stderr, "delete pat 1 failed\n"); st3_doc_free(&doc); return 1; }
    int rc = 0;
    if (doc.pat_num != 2 || doc.orders[0] != 1 || doc.orders[1] != 1 || doc.orders[2] != 0 || doc.orders[3] != 255) {
        fprintf(stderr, "delete remap mismatch: pat_num=%u ord=%u,%u,%u,%u\n",
                doc.pat_num, doc.orders[0], doc.orders[1], doc.orders[2], doc.orders[3]);
        rc = 1;
    }
    if (st3_doc_cell(&doc, 1, 5, 0)->note != 0x60) {
        fprintf(stderr, "shifted pattern note mismatch\n");
        rc = 1;
    }

    if (st3_doc_delete_pattern(&doc, 1) != 0 || doc.pat_num != 1 || doc.orders[0] != 0 || doc.orders[1] != 0) {
        fprintf(stderr, "delete last-idx clamp mismatch\n");
        rc = 1;
    }
    if (st3_doc_delete_pattern(&doc, 0) == 0) {
        fprintf(stderr, "expected min-1 delete guard\n");
        rc = 1;
    }

    st3_doc_t d2;
    if (st3_doc_load_mem(&d2, doc.data, doc.len, "pat.s3m") != 0) {
        fprintf(stderr, "reload after delete failed\n");
        st3_doc_free(&doc);
        return 1;
    }
    if (d2.pat_num != 1 || st3_doc_cell(&d2, 0, 0, 0)->note != 0x40) {
        fprintf(stderr, "reloaded surviving pattern mismatch\n");
        rc = 1;
    }
    st3_doc_free(&d2);
    st3_doc_free(&doc);
    return rc;
}

static int test_instrument_sample_and_adlib(void) {
    st3_doc_t doc;
    if (st3_doc_new_empty(&doc) != 0) return 1;
    int rc = 0;

    int ins1 = st3_doc_add_instrument(&doc, "Empty1");
    if (ins1 != 1 || doc.ins_num != 1) { fprintf(stderr, "add_instrument failed\n"); st3_doc_free(&doc); return 1; }

    /* Build 16-bit stereo PCM WAV (16 frames, 22050 Hz) */
    uint8_t wav[44 + 16 * 4];
    memset(wav, 0, sizeof(wav));
    memcpy(wav, "RIFF", 4);
    wr32(wav + 4, (uint32_t)(sizeof(wav) - 8));
    memcpy(wav + 8, "WAVE", 4);
    memcpy(wav + 12, "fmt ", 4);
    wr32(wav + 16, 16);
    wr16(wav + 20, 1);      /* PCM */
    wr16(wav + 22, 2);      /* stereo */
    wr32(wav + 24, 22050);  /* sample rate */
    wr32(wav + 28, 22050 * 4);
    wr16(wav + 32, 4);
    wr16(wav + 34, 16);     /* bits */
    memcpy(wav + 36, "data", 4);
    wr32(wav + 40, 16 * 4);
    for (int i = 0; i < 16; i++) {
        int16_t l = (i == 0) ? 32767 : (i == 1) ? -32768 : 32767;
        int16_t r = (i == 0) ? 32767 : (i == 1) ? -32768 : -32768;
        wr16(wav + 44 + i * 4, (uint16_t)l);
        wr16(wav + 44 + i * 4 + 2, (uint16_t)r);
    }
    char wav_path[260];
    if (write_temp_file(wav, sizeof(wav), wav_path) != 0) { st3_doc_free(&doc); return 1; }
    if (st3_doc_load_sample_file(&doc, 1, wav_path) != 0) {
        fprintf(stderr, "load wav failed\n");
        remove(wav_path);
        st3_doc_free(&doc);
        return 1;
    }
    remove(wav_path);

    st3_ins_info_t info;
    if (st3_doc_get_instrument(&doc, 1, &info) != 0 || info.type != 1 || info.length != 16 || info.c2spd != 22050) {
        fprintf(stderr, "wav info mismatch: t=%u len=%u c2=%u\n", info.type, info.length, info.c2spd);
        rc = 1;
    } else {
        size_t ioff = (size_t)doc.ins_ptr[0] * 16u;
        uint32_t smem = ((uint32_t)doc.data[ioff + 13] << 16) | rd16(doc.data + ioff + 14);
        size_t soff = (size_t)smem * 16u;
        if (soff + 16 > doc.len || doc.data[soff] != 0xFF || doc.data[soff + 1] != 0x00 || doc.data[soff + 2] != 0x80) {
            fprintf(stderr, "wav downmix mismatch: %02X %02X %02X\n",
                    soff + 2 < doc.len ? doc.data[soff] : 0,
                    soff + 2 < doc.len ? doc.data[soff + 1] : 0,
                    soff + 2 < doc.len ? doc.data[soff + 2] : 0);
            rc = 1;
        }
    }

    /* Raw signed 8-bit .smp with auto-add on slot 2 */
    uint8_t smp[4] = {0x00, 0x7F, 0x80, 0xFF};
    char smp_path[260];
    if (write_temp_file(smp, sizeof(smp), smp_path) != 0) { st3_doc_free(&doc); return 1; }
    if (st3_doc_load_sample_file(&doc, 2, smp_path) != 0) {
        fprintf(stderr, "load smp failed\n");
        remove(smp_path);
        st3_doc_free(&doc);
        return 1;
    }
    remove(smp_path);

    if (st3_doc_get_instrument(&doc, 2, &info) != 0 || info.type != 1 || info.length != 4 || info.c2spd != 8363) {
        fprintf(stderr, "smp info mismatch\n");
        rc = 1;
    } else {
        size_t ioff = (size_t)doc.ins_ptr[1] * 16u;
        uint32_t smem = ((uint32_t)doc.data[ioff + 13] << 16) | rd16(doc.data + ioff + 14);
        size_t soff = (size_t)smem * 16u;
        uint8_t exp[4] = {0x80, 0xFF, 0x00, 0x7F};
        if (soff + 4 > doc.len || memcmp(doc.data + soff, exp, 4) != 0) {
            fprintf(stderr, "smp payload mismatch\n");
            rc = 1;
        }
    }

    /* Params clamping */
    if (st3_doc_set_instrument_params(&doc, 1, 99, 500, 2, 100, 1) != 0) rc = 1;
    if (st3_doc_get_instrument(&doc, 1, &info) != 0 ||
        info.vol != 64 || info.c2spd != 1000 || info.lbeg != 2 || info.lend != 16 || (info.flags & 1u) != 1u) {
        fprintf(stderr, "set_instrument_params clamp mismatch\n");
        rc = 1;
    }

    /* AdLib auto-add & D00..D0B editing */
    if (st3_doc_init_adlib(&doc, 3, "Lead") != 0) { fprintf(stderr, "init_adlib failed\n"); st3_doc_free(&doc); return 1; }
    if (st3_doc_get_instrument(&doc, 3, &info) != 0 || info.type != 2 || info.vol != 64 ||
        info.c2spd != 8363 || strcmp(info.name, "Lead") != 0) {
        fprintf(stderr, "init_adlib info mismatch\n");
        rc = 1;
    }
    uint8_t custom[12] = {0x21, 0x22, 0x08, 0x00, 0xF0, 0xF1, 0x11, 0x22, 0x01, 0x02, 0x06, 0x00};
    if (st3_doc_set_adlib_bytes(&doc, 3, custom) != 0) rc = 1;
    if (st3_doc_write_back(&doc) != 0) rc = 1;

    st3_doc_t d2;
    if (st3_doc_load_mem(&d2, doc.data, doc.len, "ins.s3m") != 0) {
        fprintf(stderr, "reload ins failed\n");
        st3_doc_free(&doc);
        return 1;
    }
    if (d2.ins_num != 3 ||
        st3_doc_get_instrument(&d2, 1, &info) != 0 || info.vol != 64 || info.lbeg != 2 || info.lend != 16 ||
        st3_doc_get_instrument(&d2, 3, &info) != 0 || info.type != 2 || memcmp(info.adlib, custom, 12) != 0) {
        fprintf(stderr, "reload ins roundtrip mismatch\n");
        rc = 1;
    }
    st3_doc_free(&d2);
    st3_doc_free(&doc);
    return rc;
}

static int test_clear_and_delete_instrument(void) {
    st3_doc_t doc;
    if (st3_doc_new_empty(&doc) != 0) return 1;
    int rc = 0;

    uint8_t pcm[32];
    memset(pcm, 0xA0, sizeof(pcm));
    if (st3_doc_load_pcm_mem(&doc, 1, pcm, sizeof(pcm), 8363u, "InsOne") != 0 ||
        st3_doc_init_adlib(&doc, 2, "InsTwo") != 0 ||
        st3_doc_load_pcm_mem(&doc, 3, pcm, sizeof(pcm), 11025u, "InsThree") != 0) {
        fprintf(stderr, "clear/del setup failed\n");
        st3_doc_free(&doc);
        return 1;
    }

    st3_doc_cell(&doc, 0, 0, 0)->ins = 1;
    st3_doc_cell(&doc, 0, 1, 0)->ins = 2;
    st3_doc_cell(&doc, 0, 2, 0)->ins = 3;

    /* Clear slot 1: keeps ins_num == 3 and slots 2..3 intact */
    if (st3_doc_clear_instrument(&doc, 1) != 0) {
        fprintf(stderr, "clear_instrument failed\n");
        st3_doc_free(&doc);
        return 1;
    }
    st3_ins_info_t info;
    if (doc.ins_num != 3 ||
        st3_doc_get_instrument(&doc, 1, &info) != 0 || info.type != 0 || info.name[0] != '\0' ||
        st3_doc_get_instrument(&doc, 2, &info) != 0 || info.type != 2 || strcmp(info.name, "InsTwo") != 0 ||
        st3_doc_get_instrument(&doc, 3, &info) != 0 || info.type != 1 || strcmp(info.name, "InsThree") != 0) {
        fprintf(stderr, "clear_instrument state mismatch\n");
        rc = 1;
    }

    /* Delete slot 2: shifts slot 3 -> 2, remaps pattern ins 2->0, 3->2 */
    if (st3_doc_delete_instrument(&doc, 2) != 0) {
        fprintf(stderr, "delete_instrument(2) failed\n");
        st3_doc_free(&doc);
        return 1;
    }
    if (doc.ins_num != 2 ||
        st3_doc_get_instrument(&doc, 2, &info) != 0 || info.type != 1 || strcmp(info.name, "InsThree") != 0 ||
        st3_doc_cell(&doc, 0, 0, 0)->ins != 1 ||
        st3_doc_cell(&doc, 0, 1, 0)->ins != 0 ||
        st3_doc_cell(&doc, 0, 2, 0)->ins != 2) {
        fprintf(stderr, "delete_instrument remap mismatch\n");
        rc = 1;
    }

    /* Reload roundtrip */
    st3_doc_t d2;
    if (st3_doc_load_mem(&d2, doc.data, doc.len, "delins.s3m") != 0) {
        fprintf(stderr, "reload after delete_instrument failed\n");
        st3_doc_free(&doc);
        return 1;
    }
    if (d2.ins_num != 2 ||
        st3_doc_cell(&d2, 0, 1, 0)->ins != 0 ||
        st3_doc_cell(&d2, 0, 2, 0)->ins != 2 ||
        st3_doc_get_instrument(&d2, 2, &info) != 0 || strcmp(info.name, "InsThree") != 0) {
        fprintf(stderr, "reload delete_instrument mismatch\n");
        rc = 1;
    }
    st3_doc_free(&d2);

    /* Delete down to 0 instruments */
    if (st3_doc_delete_instrument(&doc, 2) != 0 || st3_doc_delete_instrument(&doc, 1) != 0 || doc.ins_num != 0) {
        fprintf(stderr, "delete down to 0 failed\n");
        rc = 1;
    }
    if (st3_doc_delete_instrument(&doc, 1) == 0) {
        fprintf(stderr, "expected failure deleting from empty ins list\n");
        rc = 1;
    }

    st3_doc_free(&doc);
    return rc;
}

static int test_save_file_in_place_path(void) {
    st3_doc_t doc;
    if (st3_doc_new_empty(&doc) != 0) return 1;

    char save_path[260];
    if (make_temp_path(save_path) != 0) {
        fprintf(stderr, "make_temp_path failed\n");
        st3_doc_free(&doc);
        return 1;
    }

    int rc = 0;
    if (st3_doc_save_file(&doc, save_path) != 0 ||
        strcmp(doc.path, save_path) != 0 ||
        doc.dirty) {
        fprintf(stderr, "initial save_file failed: path='%s' dirty=%d\n", doc.path, (int)doc.dirty);
        rc = 1;
        goto cleanup;
    }

    st3_doc_cell(&doc, 0, 0, 0)->note = 0x42;
    doc.dirty = true;
    if (st3_doc_save_file(&doc, doc.path) != 0 ||
        strcmp(doc.path, save_path) != 0 ||
        doc.dirty) {
        fprintf(stderr, "in-place save_file failed: path='%s' dirty=%d\n", doc.path, (int)doc.dirty);
        rc = 1;
        goto cleanup;
    }

    st3_doc_t reloaded;
    if (st3_doc_load_file(&reloaded, doc.path) != 0) {
        fprintf(stderr, "reload after in-place save_file failed: path='%s'\n", doc.path);
        rc = 1;
        goto cleanup;
    }
    if (st3_doc_cell(&reloaded, 0, 0, 0)->note != 0x42) {
        fprintf(stderr, "reloaded note mismatch: 0x%02X\n", st3_doc_cell(&reloaded, 0, 0, 0)->note);
        rc = 1;
    }
    st3_doc_free(&reloaded);

cleanup:
    st3_doc_free(&doc);
    remove(save_path);
    return rc;
}

static int test_header_opts_and_channels(void) {
    st3_doc_t doc;
    if (st3_doc_new_empty(&doc) != 0) return 1;
    int rc = 0;

    if (strcmp(st3_doc_channel_label(0), "L1") != 0 ||
        strcmp(st3_doc_channel_label(7), "L8") != 0 ||
        strcmp(st3_doc_channel_label(8), "R1") != 0 ||
        strcmp(st3_doc_channel_label(15), "R8") != 0 ||
        strcmp(st3_doc_channel_label(16), "A1") != 0 ||
        strcmp(st3_doc_channel_label(24), "A9") != 0 ||
        strcmp(st3_doc_channel_label(25), "BD") != 0 ||
        strcmp(st3_doc_channel_label(255), "(--)") != 0) {
        fprintf(stderr, "channel_label mismatch\n");
        rc = 1;
    }

    if (doc.channels[0] != 0 || doc.channels[1] != 8 || doc.channels[2] != 1 || doc.channels[16] != 255) {
        fprintf(stderr, "default interleaved channels mismatch\n");
        rc = 1;
    }

    doc.flags = 8u | 16u | 64u;
    doc.ultraclick = 24u;
    doc.master_vol = 0x80u | 0x45u;
    doc.channels[4] = 16u; /* A1 */
    doc.channels[5] = 255u;
    doc.has_default_pan = true;
    doc.default_pan[0] = 0x20u | 0x03u;
    doc.default_pan[1] = 0x20u | 0x0Cu;

    if (st3_doc_set_header(&doc) != 0 || st3_doc_write_back(&doc) != 0) {
        fprintf(stderr, "set_header/write_back failed\n");
        st3_doc_free(&doc);
        return 1;
    }

    st3_doc_t d2;
    if (st3_doc_load_mem(&d2, doc.data, doc.len, "hdr.s3m") != 0) {
        fprintf(stderr, "reload hdr.s3m failed\n");
        st3_doc_free(&doc);
        return 1;
    }
    if (d2.flags != (8u | 16u | 64u) ||
        d2.ultraclick != 24u ||
        d2.master_vol != (0x80u | 0x45u) ||
        d2.channels[4] != 16u ||
        d2.channels[5] != 255u ||
        !d2.has_default_pan ||
        d2.default_pan[0] != 0x23u ||
        d2.default_pan[1] != 0x2Cu) {
        fprintf(stderr, "header opts/channels roundtrip mismatch\n");
        rc = 1;
    }
    st3_doc_free(&d2);
    st3_doc_free(&doc);
    return rc;
}

static int test_scrs_scri_and_sample_tools(void) {
    st3_doc_t doc;
    if (st3_doc_new_empty(&doc) != 0) return 1;
    int rc = 0;

    /* Quiet PCM sample (amplitude +/-32 around 128) with loop */
    uint8_t pcm[64];
    for (int i = 0; i < 64; i++) {
        pcm[i] = (uint8_t)((i & 1) ? (128 + 32) : (128 - 32));
    }
    if (st3_doc_load_pcm_mem(&doc, 1, pcm, sizeof(pcm), 11025u, "LoopBass") != 0 ||
        st3_doc_set_instrument_filename(&doc, 1, "BASS.SMP") != 0 ||
        st3_doc_set_instrument_params(&doc, 1, 50u, 11025u, 8u, 40u, 1u) != 0) {
        fprintf(stderr, "scrs setup failed\n");
        st3_doc_free(&doc);
        return 1;
    }

    char smp_path[260], raw_path[260], s3i_path[260];
    if (make_temp_path(smp_path) != 0 || make_temp_path(raw_path) != 0 || make_temp_path(s3i_path) != 0) {
        st3_doc_free(&doc);
        return 1;
    }

    /* Save SCRS with header + inspect + reload into slot 2 */
    if (st3_doc_save_sample_file(&doc, 1, smp_path, true) != 0) {
        fprintf(stderr, "save SCRS failed\n"); rc = 1; goto done;
    }
    st3_sample_header_info_t hdr;
    if (st3_doc_inspect_sample_file(smp_path, &hdr) != 0 ||
        !hdr.has_header || hdr.type != 1u || strcmp(hdr.format, "SCRS") != 0 ||
        strcmp(hdr.name, "LoopBass") != 0 || hdr.vol != 50u || hdr.c2spd != 11025u ||
        hdr.lbeg != 8u || hdr.lend != 40u || (hdr.flags & 1u) != 1u) {
        fprintf(stderr, "inspect SCRS mismatch\n"); rc = 1; goto done;
    }
    if (st3_doc_load_sample_file(&doc, 2, smp_path) != 0) {
        fprintf(stderr, "reload SCRS failed\n"); rc = 1; goto done;
    }
    st3_ins_info_t info;
    if (st3_doc_get_instrument(&doc, 2, &info) != 0 ||
        info.type != 1u || strcmp(info.name, "LoopBass") != 0 || strcmp(info.filename, "BASS.SMP") != 0 ||
        info.vol != 50u || info.c2spd != 11025u || info.lbeg != 8u || info.lend != 40u ||
        (info.flags & 1u) != 1u || info.length != 64u) {
        fprintf(stderr, "SCRS roundtrip info mismatch\n"); rc = 1; goto done;
    }
    size_t plen = 0;
    const uint8_t *pptr = st3_doc_get_pcm_ptr(&doc, 2, &plen);
    if (!pptr || plen != 64u || memcmp(pptr, pcm, 64u) != 0) {
        fprintf(stderr, "SCRS PCM roundtrip mismatch\n"); rc = 1; goto done;
    }

    /* Save raw (no header) + inspect RAW */
    if (st3_doc_save_sample_file(&doc, 1, raw_path, false) != 0) {
        fprintf(stderr, "save raw failed\n"); rc = 1; goto done;
    }
    if (st3_doc_inspect_sample_file(raw_path, &hdr) != 0 ||
        hdr.has_header || strcmp(hdr.format, "RAW") != 0 || hdr.length != 64u) {
        fprintf(stderr, "inspect RAW mismatch\n"); rc = 1; goto done;
    }

    /* Save & reload SCRI AdLib instrument */
    if (st3_doc_init_adlib(&doc, 3, "FMBell") != 0 ||
        st3_doc_set_instrument_filename(&doc, 3, "BELL.S3I") != 0) {
        fprintf(stderr, "SCRI setup failed\n"); rc = 1; goto done;
    }
    uint8_t patch[12] = {0x21, 0x22, 0x05, 0x01, 0xF2, 0xE3, 0x34, 0x45, 0x01, 0x02, 0x07, 0x00};
    st3_doc_set_adlib_bytes(&doc, 3, patch);
    if (st3_doc_save_sample_file(&doc, 3, s3i_path, true) != 0 ||
        st3_doc_inspect_sample_file(s3i_path, &hdr) != 0 ||
        !hdr.has_header || hdr.type != 2u || strcmp(hdr.format, "SCRI") != 0 ||
        strcmp(hdr.name, "FMBell") != 0) {
        fprintf(stderr, "save/inspect SCRI mismatch\n"); rc = 1; goto done;
    }
    if (st3_doc_load_sample_file(&doc, 5, s3i_path) != 0 || doc.ins_num != 5 ||
        st3_doc_get_instrument(&doc, 5, &info) != 0 ||
        info.type != 2u || strcmp(info.name, "FMBell") != 0 || strcmp(info.filename, "BELL.S3I") != 0 ||
        memcmp(info.adlib, patch, 12) != 0) {
        fprintf(stderr, "reload SCRI auto-grow mismatch\n"); rc = 1; goto done;
    }

    /* Maximize sample: scales 32 -> 127, second call returns 0 */
    int gain = 0;
    if (st3_doc_maximize_sample(&doc, 1, &gain) != 1 || gain <= 100) {
        fprintf(stderr, "maximize expected >100%%, got %d\n", gain); rc = 1; goto done;
    }
    pptr = st3_doc_get_pcm_ptr(&doc, 1, &plen);
    if (!pptr || pptr[0] != 1u || pptr[1] != 255u) {
        fprintf(stderr, "maximize peak mismatch: %u %u\n", pptr ? pptr[0] : 0, pptr ? pptr[1] : 0);
        rc = 1; goto done;
    }
    if (st3_doc_maximize_sample(&doc, 1, &gain) != 0) {
        fprintf(stderr, "second maximize should return 0\n"); rc = 1; goto done;
    }

    /* Flip sample: single flip XORs 0x80, double flip is identity */
    uint8_t orig0 = pptr[0];
    if (st3_doc_flip_sample(&doc, 1) != 0) { rc = 1; goto done; }
    pptr = st3_doc_get_pcm_ptr(&doc, 1, &plen);
    if (!pptr || pptr[0] != (uint8_t)(orig0 ^ 0x80u)) {
        fprintf(stderr, "flip single mismatch\n"); rc = 1; goto done;
    }
    if (st3_doc_flip_sample(&doc, 1) != 0) { rc = 1; goto done; }
    pptr = st3_doc_get_pcm_ptr(&doc, 1, &plen);
    if (!pptr || pptr[0] != orig0) {
        fprintf(stderr, "flip double mismatch\n"); rc = 1; goto done;
    }

    /* Cut sample at loop end (40 < 64); rejects when loop off */
    if (st3_doc_cut_sample_at_loop_end(&doc, 2) != 0 ||
        st3_doc_get_instrument(&doc, 2, &info) != 0 || info.length != 40u) {
        fprintf(stderr, "cut at loop end failed\n"); rc = 1; goto done;
    }
    st3_doc_set_instrument_params(&doc, 2, info.vol, info.c2spd, info.lbeg, info.lend, 0u);
    if (st3_doc_cut_sample_at_loop_end(&doc, 2) == 0) {
        fprintf(stderr, "expected cut failure when loop off\n"); rc = 1; goto done;
    }

    /* Exchange (no pattern swap) vs Swap (pattern swap + auto-grow past ins_num) */
    st3_doc_cell(&doc, 0, 0, 0)->ins = 1;
    st3_doc_cell(&doc, 0, 1, 0)->ins = 3;
    if (st3_doc_exchange_instruments(&doc, 1, 3, false) != 0 ||
        st3_doc_get_instrument(&doc, 1, &info) != 0 || strcmp(info.name, "FMBell") != 0 ||
        st3_doc_get_instrument(&doc, 3, &info) != 0 || strcmp(info.name, "LoopBass") != 0 ||
        st3_doc_cell(&doc, 0, 0, 0)->ins != 1 || st3_doc_cell(&doc, 0, 1, 0)->ins != 3) {
        fprintf(stderr, "exchange without pattern swap mismatch\n"); rc = 1; goto done;
    }
    if (st3_doc_exchange_instruments(&doc, 1, 7, true) != 0 || doc.ins_num != 7 ||
        st3_doc_get_instrument(&doc, 7, &info) != 0 || strcmp(info.name, "FMBell") != 0 ||
        st3_doc_cell(&doc, 0, 0, 0)->ins != 7) {
        fprintf(stderr, "swap with pattern remap + auto-grow mismatch\n"); rc = 1; goto done;
    }

    /* C4Spd note math */
    uint32_t c4 = st3_doc_c2spd_for_note(8363u, 0x40);
    uint32_t c5 = st3_doc_c2spd_for_note(8363u, 0x50);
    uint32_t c3 = st3_doc_c2spd_for_note(8363u, 0x30);
    uint32_t a4 = st3_doc_c2spd_for_note(8363u, 0x49);
    if (c4 != 8363u || c5 != 16726u || c3 != 4181u || a4 < 14080u || a4 > 14105u) {
        fprintf(stderr, "c2spd_for_note mismatch: c4=%u c5=%u c3=%u a4=%u\n", c4, c5, c3, a4);
        rc = 1;
    }

done:
    remove(smp_path);
    remove(raw_path);
    remove(s3i_path);
    st3_doc_free(&doc);
    return rc;
}

static int test_memory_stats_and_approx_length(void) {
    st3_doc_t doc;
    if (st3_doc_new_empty(&doc) != 0) return 1;
    int rc = 0;

    uint8_t pcm[128];
    memset(pcm, 0x80, sizeof(pcm));
    if (st3_doc_load_pcm_mem(&doc, 1, pcm, sizeof(pcm), 8363u, "Pcm1") != 0 ||
        st3_doc_init_adlib(&doc, 2, "Fm2") != 0) {
        fprintf(stderr, "stats setup failed\n");
        st3_doc_free(&doc);
        return 1;
    }

    int p1 = st3_doc_add_pattern(&doc);
    if (p1 != 1) {
        fprintf(stderr, "stats add_pattern failed\n");
        st3_doc_free(&doc);
        return 1;
    }
    /* Order list: 0, 254 (skip), 1, 255 (end) */
    doc.ord_num = 4;
    doc.orders[0] = 0;
    doc.orders[1] = 254;
    doc.orders[2] = 1;
    doc.orders[3] = 255;
    doc.init_speed = 6;
    doc.init_tempo = 125;

    st3_doc_mem_stats_t ms;
    if (st3_doc_memory_stats(&doc, &ms) != 0 ||
        ms.active_orders != 2 || ms.used_samples != 1 || ms.used_adlib != 1 ||
        ms.sample_bytes != 128u || ms.instrument_bytes != 160u ||
        ms.pattern_bytes < 2u * 66u || ms.song_bytes != ms.pattern_bytes + ms.sample_bytes ||
        ms.total_file_bytes != doc.len) {
        fprintf(stderr, "memory_stats mismatch: ord=%d smp=%d adl=%d sbytes=%zu pbytes=%zu\n",
                ms.active_orders, ms.used_samples, ms.used_adlib, ms.sample_bytes, ms.pattern_bytes);
        rc = 1;
    }

    /* Pattern 0: A05 (speed 5), TFA (250 BPM) at row 0, C10 (BCD row 10) at row 15 => 16 rows */
    st3_doc_cell(&doc, 0, 0, 0)->cmd = 1;  st3_doc_cell(&doc, 0, 0, 0)->info = 5;
    st3_doc_cell(&doc, 0, 0, 1)->cmd = 20; st3_doc_cell(&doc, 0, 0, 1)->info = 250;
    st3_doc_cell(&doc, 0, 15, 0)->cmd = 3; st3_doc_cell(&doc, 0, 15, 0)->info = 0x10;
    /* Pattern 1 starts at row 10 (54 rows), B00 at row 63 loops back to order 0 */
    st3_doc_cell(&doc, 1, 63, 0)->cmd = 2; st3_doc_cell(&doc, 1, 63, 0)->info = 0;

    st3_doc_length_info_t li;
    if (st3_doc_approx_length(&doc, &li) != 0 ||
        !li.looped || li.orders_played != 2 || li.rows_played != (16 + 54) ||
        li.total_seconds != 3 || li.minutes != 0 || li.seconds != 3) {
        /* 70 * 5 * 2.5 / 250 = 3.5 -> 3s */
        fprintf(stderr, "approx_length mismatch: loop=%d ord=%d rows=%d tot=%d (%d:%02d)\n",
                li.looped ? 1 : 0, li.orders_played, li.rows_played,
                li.total_seconds, li.minutes, li.seconds);
        rc = 1;
    }

    /* Non-looping case with 255 end */
    st3_doc_cell(&doc, 1, 63, 0)->cmd = 0; st3_doc_cell(&doc, 1, 63, 0)->info = 0;
    if (st3_doc_approx_length(&doc, &li) != 0 || li.looped || li.orders_played != 2) {
        fprintf(stderr, "approx_length non-loop mismatch: loop=%d ord=%d\n",
                li.looped ? 1 : 0, li.orders_played);
        rc = 1;
    }

    st3_doc_free(&doc);
    return rc;
}

int main(void) {
    if (test_encode_decode_empty() != 0) return 1;
    if (test_cell_sentinels_roundtrip() != 0) return 1;
    if (test_invalid_headers() != 0) return 1;
    if (test_write_back_full_and_double() != 0) return 1;
    if (test_multiple_empty_patterns() != 0) return 1;
    if (test_malformed_pcm_sample_safety() != 0) return 1;
    if (test_new_empty_and_load_mem() != 0) return 1;
    if (test_pattern_add_clone_delete() != 0) return 1;
    if (test_instrument_sample_and_adlib() != 0) return 1;
    if (test_clear_and_delete_instrument() != 0) return 1;
    if (test_save_file_in_place_path() != 0) return 1;
    if (test_header_opts_and_channels() != 0) return 1;
    if (test_scrs_scri_and_sample_tools() != 0) return 1;
    if (test_memory_stats_and_approx_length() != 0) return 1;
    printf("ok\n");
    return 0;
}
