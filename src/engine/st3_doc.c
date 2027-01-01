#include "st3_doc.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint16_t rd16(const uint8_t *p) { return (uint16_t)p[0] | ((uint16_t)p[1] << 8); }
static uint32_t rd32(const uint8_t *p) { return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24); }
static void wr16(uint8_t *p, uint16_t v) { p[0] = (uint8_t)(v & 0xFFu); p[1] = (uint8_t)((v >> 8) & 0xFFu); }
static void wr32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
    p[2] = (uint8_t)((v >> 16) & 0xFFu);
    p[3] = (uint8_t)((v >> 24) & 0xFFu);
}

void st3_doc_free(st3_doc_t *doc) {
    if (!doc) return;
    free(doc->data);
    free(doc->patterns);
    memset(doc, 0, sizeof(*doc));
}

static int parse_header(st3_doc_t *doc) {
    if (doc->len < 0x60) return -1;
    const uint8_t *d = doc->data;
    if (memcmp(d + 0x2C, "SCRM", 4) != 0) return -1;
    memcpy(doc->name, d, 28);
    doc->name[28] = 0;
    uint16_t ord_num = rd16(d + 0x20);
    uint16_t ins_num = rd16(d + 0x22);
    uint16_t pat_num = rd16(d + 0x24);
    if (ord_num > ST3DOC_MAX_ORDERS || ins_num > ST3DOC_MAX_INS || pat_num > ST3DOC_MAX_PAT) return -1;
    doc->ord_num = ord_num;
    doc->ins_num = ins_num;
    doc->pat_num = pat_num;
    doc->flags = rd16(d + 0x26);
    doc->cwtv = rd16(d + 0x28);
    doc->global_vol = d[0x30];
    doc->init_speed = d[0x31];
    doc->init_tempo = d[0x32];
    doc->master_vol = d[0x33];
    doc->ultraclick = d[0x34];
    memcpy(doc->channels, d + 0x40, 32);
    memset(doc->orders, 0xFF, sizeof(doc->orders));
    memset(doc->ins_ptr, 0, sizeof(doc->ins_ptr));
    memset(doc->pat_ptr, 0, sizeof(doc->pat_ptr));
    memset(doc->default_pan, 0, sizeof(doc->default_pan));

    size_t off = 0x60;
    for (uint16_t i = 0; i < doc->ord_num && off < doc->len; i++, off++) doc->orders[i] = d[off];
    for (uint16_t i = 0; i < doc->ins_num && off + 2 <= doc->len; i++, off += 2) doc->ins_ptr[i] = rd16(d + off);
    for (uint16_t i = 0; i < doc->pat_num && off + 2 <= doc->len; i++, off += 2) doc->pat_ptr[i] = rd16(d + off);

    if (d[0x35] == 252) {
        doc->has_default_pan = true;
        for (size_t i = 0; i < 32 && off < doc->len; i++, off++) doc->default_pan[i] = d[off];
    } else {
        doc->has_default_pan = false;
    }
    return 0;
}

int st3_doc_decode_patterns(st3_doc_t *doc) {
    if (!doc) return -1;
    free(doc->patterns);
    size_t count = (size_t)doc->pat_num * 64u * 32u;
    doc->patterns = (st3_cell_t *)calloc(count ? count : 1u, sizeof(st3_cell_t));
    if (!doc->patterns) return -1;
    for (size_t i = 0; i < count; i++) {
        doc->patterns[i].note = ST3DOC_NOTE_NONE;
        doc->patterns[i].vol = ST3DOC_VOL_NONE;
    }
    if (!doc->data) return 0;
    for (uint16_t p = 0; p < doc->pat_num; p++) {
        uint16_t pp = doc->pat_ptr[p];
        if (pp == 0) continue;
        size_t off = (size_t)pp * 16u;
        if (off + 2 > doc->len) continue;
        uint16_t packed_len = rd16(doc->data + off);
        if (packed_len < 2) continue;
        size_t end = off + (size_t)packed_len;
        if (end > doc->len) end = doc->len;
        size_t pos = off + 2;
        int row = 0;
        st3_cell_t *base = doc->patterns + (size_t)p * 64u * 32u;
        while (row < 64 && pos < end) {
            uint8_t b = doc->data[pos++];
            if (b == 0) { row++; continue; }
            uint8_t ch = b & 31u;
            st3_cell_t *c = base + (size_t)row * 32u + ch;
            if (b & 32u) { if (pos + 2 > end) break; c->note = doc->data[pos++]; c->ins = doc->data[pos++]; }
            if (b & 64u) { if (pos >= end) break; c->vol = doc->data[pos++]; }
            if (b & 128u) { if (pos + 2 > end) break; c->cmd = doc->data[pos++]; c->info = doc->data[pos++]; }
        }
    }
    return 0;
}

int st3_doc_load_mem(st3_doc_t *doc, const uint8_t *data, size_t len, const char *path) {
    if (!doc || !data || len == 0) return -1;
    memset(doc, 0, sizeof(*doc));
    doc->data = (uint8_t *)malloc(len);
    if (!doc->data) return -1;
    memcpy(doc->data, data, len);
    doc->len = len;
    if (path) snprintf(doc->path, sizeof(doc->path), "%s", path);
    if (parse_header(doc) != 0) { st3_doc_free(doc); return -1; }
    if (st3_doc_decode_patterns(doc) != 0) { st3_doc_free(doc); return -1; }
    doc->dirty = false;
    return 0;
}

int st3_doc_new_empty(st3_doc_t *doc) {
    if (!doc) return -1;
    uint8_t buf[0x70 + 2 + 64];
    memset(buf, 0, sizeof(buf));
    memcpy(buf, "Untitled", 8);
    buf[0x1C] = 0x1A;
    buf[0x1D] = 16;
    wr16(buf + 0x20, 2);       /* ord_num */
    wr16(buf + 0x22, 0);       /* ins_num */
    wr16(buf + 0x24, 1);       /* pat_num */
    wr16(buf + 0x26, 0);       /* flags */
    wr16(buf + 0x28, 0x1320);  /* cwtv */
    wr16(buf + 0x2A, 2);       /* ffv */
    memcpy(buf + 0x2C, "SCRM", 4);
    buf[0x30] = 64;            /* globalvol */
    buf[0x31] = 6;             /* initspeed */
    buf[0x32] = 125;           /* inittempo */
    buf[0x33] = 0x30;          /* mastermul */
    buf[0x34] = 16;            /* ultraclick */
    buf[0x35] = 0;             /* defaultpan252 */
    for (int i = 0; i < 8; i++) {
        buf[0x40 + i * 2] = (uint8_t)i;             /* L1..L8 */
        buf[0x40 + i * 2 + 1] = (uint8_t)(8 + i);   /* R1..R8 */
    }
    for (int i = 16; i < 32; i++) buf[0x40 + i] = 255;
    buf[0x60] = 0;
    buf[0x61] = 255;
    wr16(buf + 0x62, 7);       /* pat 0 para -> 0x70 */
    wr16(buf + 0x70, 2 + 64);  /* pat 0 length including prefix */
    return st3_doc_load_mem(doc, buf, sizeof(buf), "untitled.s3m");
}

int st3_doc_load_file(st3_doc_t *doc, const char *path) {
    if (!doc || !path) return -1;
    FILE *f = fopen(path, "rb");
    if (!f) return -1;
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return -1; }
    long sz = ftell(f);
    if (sz <= 0) { fclose(f); return -1; }
    if (fseek(f, 0, SEEK_SET) != 0) { fclose(f); return -1; }
    uint8_t *buf = (uint8_t *)malloc((size_t)sz);
    if (!buf) { fclose(f); return -1; }
    if (fread(buf, 1, (size_t)sz, f) != (size_t)sz) { fclose(f); free(buf); return -1; }
    fclose(f);
    int rc = st3_doc_load_mem(doc, buf, (size_t)sz, path);
    free(buf);
    return rc;
}

st3_cell_t *st3_doc_cell(st3_doc_t *doc, int pat, int row, int ch) {
    if (!doc || !doc->patterns) return NULL;
    if (pat < 0 || pat >= doc->pat_num || row < 0 || row >= 64 || ch < 0 || ch >= 32) return NULL;
    return doc->patterns + ((size_t)pat * 64u * 32u) + ((size_t)row * 32u) + (size_t)ch;
}

static void init_empty_pattern(st3_cell_t *cells) {
    memset(cells, 0, 64u * 32u * sizeof(st3_cell_t));
    for (size_t i = 0; i < 64u * 32u; i++) {
        cells[i].note = ST3DOC_NOTE_NONE;
        cells[i].vol = ST3DOC_VOL_NONE;
    }
}

int st3_doc_add_pattern(st3_doc_t *doc) {
    if (!doc || !doc->data || doc->pat_num >= ST3DOC_MAX_PAT) return -1;
    uint16_t new_idx = doc->pat_num;
    size_t new_count = (size_t)(new_idx + 1u) * 64u * 32u;
    st3_cell_t *np = (st3_cell_t *)realloc(doc->patterns, new_count * sizeof(st3_cell_t));
    if (!np) return -1;
    doc->patterns = np;
    init_empty_pattern(doc->patterns + (size_t)new_idx * 64u * 32u);
    doc->pat_ptr[new_idx] = 0;
    doc->pat_num = (uint16_t)(new_idx + 1u);
    if (st3_doc_write_back(doc) != 0) {
        doc->pat_num = new_idx;
        return -1;
    }
    doc->dirty = true;
    return (int)new_idx;
}

int st3_doc_clone_pattern(st3_doc_t *doc, int src_pat) {
    if (!doc || !doc->data || !doc->patterns || src_pat < 0 || src_pat >= doc->pat_num) return -1;
    if (doc->pat_num >= ST3DOC_MAX_PAT) return -1;
    uint16_t new_idx = doc->pat_num;
    size_t new_count = (size_t)(new_idx + 1u) * 64u * 32u;
    st3_cell_t *np = (st3_cell_t *)realloc(doc->patterns, new_count * sizeof(st3_cell_t));
    if (!np) return -1;
    doc->patterns = np;
    memcpy(doc->patterns + (size_t)new_idx * 64u * 32u,
           doc->patterns + (size_t)src_pat * 64u * 32u,
           64u * 32u * sizeof(st3_cell_t));
    doc->pat_ptr[new_idx] = 0;
    doc->pat_num = (uint16_t)(new_idx + 1u);
    if (st3_doc_write_back(doc) != 0) {
        doc->pat_num = new_idx;
        return -1;
    }
    doc->dirty = true;
    return (int)new_idx;
}

int st3_doc_delete_pattern(st3_doc_t *doc, int pat) {
    if (!doc || !doc->data || !doc->patterns || doc->pat_num <= 1) return -1;
    if (pat < 0 || pat >= doc->pat_num) return -1;
    uint16_t old_num = doc->pat_num;
    uint16_t new_num = (uint16_t)(old_num - 1u);
    if (pat < (int)new_num) {
        memmove(doc->patterns + (size_t)pat * 64u * 32u,
                doc->patterns + (size_t)(pat + 1) * 64u * 32u,
                (size_t)(new_num - (uint16_t)pat) * 64u * 32u * sizeof(st3_cell_t));
        memmove(doc->pat_ptr + pat,
                doc->pat_ptr + pat + 1,
                (size_t)(new_num - (uint16_t)pat) * sizeof(uint16_t));
    }
    doc->pat_ptr[new_num] = 0;
    doc->pat_num = new_num;
    for (uint16_t i = 0; i < doc->ord_num; i++) {
        uint8_t ov = doc->orders[i];
        if (ov >= 254u) continue;
        if (ov > (uint8_t)pat) doc->orders[i] = (uint8_t)(ov - 1u);
        else if (ov == (uint8_t)pat && ov >= new_num) doc->orders[i] = (uint8_t)(new_num - 1u);
    }
    st3_doc_write_back(doc);
    doc->dirty = true;
    return 0;
}

int st3_doc_encode_pattern(const st3_doc_t *doc, int pat, uint8_t **out, size_t *out_len) {
    if (!doc || !doc->patterns || !out || !out_len || pat < 0 || pat >= doc->pat_num) return -1;
    size_t cap = 64u * 32u * 5u + 128u;
    uint8_t *buf = (uint8_t *)malloc(cap);
    if (!buf) return -1;
    size_t n = 0;
    const st3_cell_t *base = doc->patterns + (size_t)pat * 64u * 32u;
    for (int row = 0; row < 64; row++) {
        for (int ch = 0; ch < 32; ch++) {
            const st3_cell_t *c = base + (size_t)row * 32u + (size_t)ch;
            uint8_t mask = 0;
            if (c->note != ST3DOC_NOTE_NONE || c->ins != 0) mask |= 32u;
            if (c->vol != ST3DOC_VOL_NONE) mask |= 64u;
            if (c->cmd != 0 || c->info != 0) mask |= 128u;
            if (!mask) continue;
            if (n + 6u > cap) {
                size_t nc = cap * 2u;
                uint8_t *nb = (uint8_t *)realloc(buf, nc);
                if (!nb) { free(buf); return -1; }
                buf = nb;
                cap = nc;
            }
            buf[n++] = (uint8_t)(mask | (uint8_t)ch);
            if (mask & 32u) { buf[n++] = c->note; buf[n++] = c->ins; }
            if (mask & 64u) { buf[n++] = c->vol; }
            if (mask & 128u) { buf[n++] = c->cmd; buf[n++] = c->info; }
        }
        if (n + 1u > cap) {
            size_t nc = cap * 2u;
            uint8_t *nb = (uint8_t *)realloc(buf, nc);
            if (!nb) { free(buf); return -1; }
            buf = nb;
            cap = nc;
        }
        buf[n++] = 0;
    }
    *out = buf;
    *out_len = n;
    return 0;
}

typedef enum { BLK_INS = 0, BLK_PAT = 1, BLK_SMP = 2 } blk_kind_t;
typedef struct {
    blk_kind_t kind;
    uint16_t index;
    uint64_t sort_key;
    size_t len;
    uint8_t *data;
} blk_t;

static int blk_add(blk_t **a, size_t *n, size_t *c, blk_kind_t kind, uint16_t index, uint64_t sort_key, size_t len, uint8_t *data) {
    if (*n == *c) {
        size_t nc = *c ? *c * 2u : 64u;
        blk_t *na = (blk_t *)realloc(*a, nc * sizeof(blk_t));
        if (!na) return -1;
        *a = na;
        *c = nc;
    }
    (*a)[*n].kind = kind;
    (*a)[*n].index = index;
    (*a)[*n].sort_key = sort_key;
    (*a)[*n].len = len;
    (*a)[*n].data = data;
    (*n)++;
    return 0;
}

static int blk_cmp(const void *pa, const void *pb) {
    const blk_t *a = (const blk_t *)pa;
    const blk_t *b = (const blk_t *)pb;
    if (a->kind != b->kind) return (a->kind < b->kind) ? -1 : 1;
    if (a->sort_key != b->sort_key) return (a->sort_key < b->sort_key) ? -1 : 1;
    if (a->index != b->index) return (a->index < b->index) ? -1 : 1;
    return 0;
}

/* Rebuild S3M file: header + orders + parapointers + optional default pan,
 * then instrument headers, rebuilt patterns, and sample blocks (all paragraph-aligned). */
int st3_doc_write_back(st3_doc_t *doc) {
    if (!doc || !doc->data || doc->len < 0x60) return -1;
    if (doc->ord_num > ST3DOC_MAX_ORDERS || doc->ins_num > ST3DOC_MAX_INS || doc->pat_num > ST3DOC_MAX_PAT) return -1;

    size_t ins_ptr_off = 0x60u + (size_t)doc->ord_num;
    size_t pat_ptr_off = ins_ptr_off + (size_t)doc->ins_num * 2u;
    size_t pan_off = pat_ptr_off + (size_t)doc->pat_num * 2u;
    size_t hdrsz = pan_off + (doc->has_default_pan ? 32u : 0u);

    uint8_t *hdr = (uint8_t *)calloc(1, hdrsz);
    if (!hdr) return -1;
    memcpy(hdr, doc->data, 0x60u);
    memset(hdr, 0, 28);
    for (size_t i = 0; i < 28 && doc->name[i] != '\0'; i++) hdr[i] = (uint8_t)doc->name[i];
    wr16(hdr + 0x20, doc->ord_num);
    wr16(hdr + 0x22, doc->ins_num);
    wr16(hdr + 0x24, doc->pat_num);
    wr16(hdr + 0x26, doc->flags);
    hdr[0x30] = doc->global_vol;
    hdr[0x31] = doc->init_speed;
    hdr[0x32] = doc->init_tempo;
    hdr[0x33] = doc->master_vol;
    hdr[0x34] = doc->ultraclick;
    hdr[0x35] = doc->has_default_pan ? 252u : 0u;
    memcpy(hdr + 0x40, doc->channels, 32);
    for (uint16_t i = 0; i < doc->ord_num; i++) hdr[0x60u + i] = doc->orders[i];
    if (doc->has_default_pan) memcpy(hdr + pan_off, doc->default_pan, 32);

    blk_t *blks = NULL;
    size_t bn = 0, bc = 0;
    uint8_t *out = NULL;

    /* Copy instrument blocks and PCM sample payloads. */
    for (uint16_t i = 0; i < doc->ins_num; i++) {
        uint16_t para = doc->ins_ptr[i];
        if (!para) continue;
        size_t off = (size_t)para * 16u;
        if (off + 80u > doc->len) continue;
        uint8_t *ib = (uint8_t *)malloc(80u);
        if (!ib) goto fail;
        memcpy(ib, doc->data + off, 80u);
        if (blk_add(&blks, &bn, &bc, BLK_INS, i, (uint64_t)off, 80u, ib) != 0) {
            free(ib);
            goto fail;
        }
        if (ib[0] == 1) {
            uint32_t smem = ((uint32_t)ib[13] << 16) | (uint32_t)rd16(ib + 14);
            if (smem != 0) {
                size_t soff = (size_t)smem * 16u;
                if (soff < doc->len) {
                    size_t avail = doc->len - soff;
                    size_t slen = (size_t)rd32(ib + 16);
                    if (ib[31] & 4u) slen = (slen > avail / 2u) ? avail : slen * 2u;
                    if (ib[31] & 2u) slen = (slen > avail / 2u) ? avail : slen * 2u;
                    size_t copy_len = slen < avail ? slen : avail;
                    if (copy_len > 0) {
                        uint8_t *sb = (uint8_t *)malloc(copy_len);
                        if (!sb) goto fail;
                        memcpy(sb, doc->data + soff, copy_len);
                        if (blk_add(&blks, &bn, &bc, BLK_SMP, i, (uint64_t)soff, copy_len, sb) != 0) {
                            free(sb);
                            goto fail;
                        }
                    }
                }
            }
        }
    }

    /* Rebuild pattern blocks (S3M length prefix includes its own 2 bytes). */
    for (uint16_t p = 0; p < doc->pat_num; p++) {
        uint8_t *packed = NULL;
        size_t plen = 0;
        if (st3_doc_encode_pattern(doc, p, &packed, &plen) != 0) goto fail;
        if (plen > 0xFFFFu - 2u) { free(packed); goto fail; }
        size_t blen = 2u + plen;
        uint8_t *pb = (uint8_t *)malloc(blen);
        if (!pb) { free(packed); goto fail; }
        wr16(pb, (uint16_t)blen);
        memcpy(pb + 2, packed, plen);
        free(packed);
        uint64_t sort_key = doc->pat_ptr[p]
            ? (uint64_t)doc->pat_ptr[p] * 16u
            : (UINT64_MAX - (uint64_t)(doc->pat_num - p));
        if (blk_add(&blks, &bn, &bc, BLK_PAT, p, sort_key, blen, pb) != 0) {
            free(pb);
            goto fail;
        }
    }

    if (bn > 1) qsort(blks, bn, sizeof(blk_t), blk_cmp);

    size_t cap = hdrsz + 16u;
    for (size_t i = 0; i < bn; i++) cap += blks[i].len + 31u;
    out = (uint8_t *)malloc(cap);
    if (!out) goto fail;
    memcpy(out, hdr, hdrsz);
    size_t n = hdrsz;

    uint16_t new_ins_ptr[ST3DOC_MAX_INS];
    uint16_t new_pat_ptr[ST3DOC_MAX_PAT];
    uint32_t new_smp_para[ST3DOC_MAX_INS];
    memset(new_ins_ptr, 0, sizeof(new_ins_ptr));
    memset(new_pat_ptr, 0, sizeof(new_pat_ptr));
    memset(new_smp_para, 0, sizeof(new_smp_para));

    for (size_t i = 0; i < bn; i++) {
        size_t align = (16u - (n % 16u)) % 16u;
        if (n + align + blks[i].len > cap) {
            size_t nc = (n + align + blks[i].len) * 2u;
            uint8_t *no = (uint8_t *)realloc(out, nc);
            if (!no) goto fail;
            out = no;
            cap = nc;
        }
        if (align) memset(out + n, 0, align);
        n += align;
        size_t para = n / 16u;
        if (blks[i].kind == BLK_INS) {
            if (para > 0xFFFFu) goto fail;
            new_ins_ptr[blks[i].index] = (uint16_t)para;
        } else if (blks[i].kind == BLK_PAT) {
            if (para > 0xFFFFu) goto fail;
            new_pat_ptr[blks[i].index] = (uint16_t)para;
        } else {
            if (para > 0xFFFFFFu) goto fail;
            new_smp_para[blks[i].index] = (uint32_t)para;
        }
        memcpy(out + n, blks[i].data, blks[i].len);
        n += blks[i].len;
    }

    for (uint16_t i = 0; i < doc->ins_num; i++) {
        uint16_t npara = new_ins_ptr[i];
        wr16(out + ins_ptr_off + (size_t)i * 2u, npara);
        if (npara) {
            size_t ioff = (size_t)npara * 16u;
            if (ioff + 80u <= n && out[ioff] == 1) {
                uint32_t spara = new_smp_para[i];
                out[ioff + 13] = (uint8_t)((spara >> 16) & 0xFFu);
                wr16(out + ioff + 14, (uint16_t)(spara & 0xFFFFu));
            }
        }
    }
    for (uint16_t p = 0; p < doc->pat_num; p++) {
        wr16(out + pat_ptr_off + (size_t)p * 2u, new_pat_ptr[p]);
    }

    for (size_t i = 0; i < bn; i++) free(blks[i].data);
    free(blks);
    free(hdr);
    free(doc->data);
    doc->data = out;
    doc->len = n;
    memcpy(doc->ins_ptr, new_ins_ptr, sizeof(new_ins_ptr));
    memcpy(doc->pat_ptr, new_pat_ptr, sizeof(new_pat_ptr));
    return 0;

fail:
    free(out);
    if (blks) {
        for (size_t i = 0; i < bn; i++) free(blks[i].data);
        free(blks);
    }
    free(hdr);
    return -1;
}

int st3_doc_save_file(st3_doc_t *doc, const char *path) {
    if (!doc || !path) return -1;
    if (st3_doc_write_back(doc) != 0) return -1;
    FILE *f = fopen(path, "wb");
    if (!f) return -1;
    if (fwrite(doc->data, 1, doc->len, f) != doc->len) { fclose(f); return -1; }
    fclose(f);
    if (path != doc->path) {
        size_t n = strlen(path);
        if (n >= sizeof(doc->path)) n = sizeof(doc->path) - 1u;
        memmove(doc->path, path, n);
        doc->path[n] = '\0';
    }
    doc->dirty = false;
    return 0;
}

const char *st3_doc_instrument_name(const st3_doc_t *doc, int ins1) {
    static char buf[29];
    buf[0] = 0;
    if (!doc || !doc->data || ins1 < 1 || ins1 > doc->ins_num) return buf;
    uint16_t pp = doc->ins_ptr[ins1 - 1];
    if (pp == 0) return buf;
    size_t off = (size_t)pp * 16u;
    if (off + 0x30u + 28u > doc->len) return buf;
    memcpy(buf, doc->data + off + 0x30u, 28u);
    buf[28] = 0;
    return buf;
}

int st3_doc_instrument_type(const st3_doc_t *doc, int ins1) {
    if (!doc || !doc->data || ins1 < 1 || ins1 > doc->ins_num) return -1;
    uint16_t pp = doc->ins_ptr[ins1 - 1];
    if (pp == 0) return -1;
    size_t off = (size_t)pp * 16u;
    if (off >= doc->len) return -1;
    return doc->data[off];
}

int st3_doc_set_instrument_name(st3_doc_t *doc, int ins1, const char *name) {
    if (!doc || !doc->data || ins1 < 1 || ins1 > doc->ins_num) return -1;
    uint16_t pp = doc->ins_ptr[ins1 - 1];
    if (pp == 0) return -1;
    size_t off = (size_t)pp * 16u;
    if (off + 0x30u + 28u > doc->len) return -1;
    memset(doc->data + off + 0x30u, 0, 28u);
    if (name) {
        for (size_t i = 0; i < 28u && name[i] != '\0'; i++) doc->data[off + 0x30u + i] = (uint8_t)name[i];
    }
    doc->dirty = true;
    return 0;
}

int st3_doc_set_instrument_filename(st3_doc_t *doc, int ins1, const char *filename) {
    if (!doc || !doc->data || ins1 < 1 || ins1 > doc->ins_num) return -1;
    uint16_t pp = doc->ins_ptr[ins1 - 1];
    if (pp == 0) return -1;
    size_t off = (size_t)pp * 16u;
    if (off + 13u > doc->len) return -1;
    memset(doc->data + off + 1u, 0, 12u);
    if (filename) {
        for (size_t i = 0; i < 12u && filename[i] != '\0'; i++) {
            doc->data[off + 1u + i] = (uint8_t)filename[i];
        }
    }
    doc->dirty = true;
    return 0;
}

static uint8_t *get_pcm_mut(st3_doc_t *doc, int ins1, size_t *out_len) {
    if (out_len) *out_len = 0;
    if (!doc || !doc->data || ins1 < 1 || ins1 > doc->ins_num) return NULL;
    uint16_t pp = doc->ins_ptr[ins1 - 1];
    if (pp == 0) return NULL;
    size_t off = (size_t)pp * 16u;
    if (off + 80u > doc->len) return NULL;
    const uint8_t *ib = doc->data + off;
    if (ib[0] != 1) return NULL;
    uint32_t smem = ((uint32_t)ib[13] << 16) | (uint32_t)rd16(ib + 14);
    if (smem == 0) return NULL;
    size_t soff = (size_t)smem * 16u;
    if (soff >= doc->len) return NULL;
    size_t avail = doc->len - soff;
    size_t slen = (size_t)rd32(ib + 16);
    if (slen > avail) slen = avail;
    if (slen == 0) return NULL;
    if (out_len) *out_len = slen;
    return doc->data + soff;
}

const uint8_t *st3_doc_get_pcm_ptr(const st3_doc_t *doc, int ins1, size_t *out_len) {
    return get_pcm_mut((st3_doc_t *)doc, ins1, out_len);
}

static int ensure_ins_slot(st3_doc_t *doc, int ins1) {
    if (!doc || !doc->data || ins1 < 1 || ins1 > ST3DOC_MAX_INS) return -1;
    while ((int)doc->ins_num < ins1) {
        if (st3_doc_add_instrument(doc, "") < 0) return -1;
    }
    return 0;
}

static uint32_t clamp_c2spd(uint32_t c2spd) {
    if (c2spd < 1000u) return 1000u;
    if (c2spd > 65535u) return 65535u;
    return c2spd;
}

int st3_doc_add_instrument(st3_doc_t *doc, const char *name) {
    if (!doc || !doc->data || doc->ins_num >= ST3DOC_MAX_INS) return -1;
    size_t align = (16u - (doc->len % 16u)) % 16u;
    size_t off = doc->len + align;
    size_t para = off / 16u;
    if (para == 0 || para > 0xFFFFu) return -1;
    uint8_t *nd = (uint8_t *)realloc(doc->data, off + 80u);
    if (!nd) return -1;
    doc->data = nd;
    if (align) memset(doc->data + doc->len, 0, align);
    memset(doc->data + off, 0, 80u);
    if (name) {
        for (size_t i = 0; i < 28u && name[i] != '\0'; i++) {
            doc->data[off + 0x30u + i] = (uint8_t)name[i];
        }
    }
    doc->len = off + 80u;
    uint16_t idx = doc->ins_num;
    doc->ins_ptr[idx] = (uint16_t)para;
    doc->ins_num = (uint16_t)(idx + 1u);
    if (st3_doc_write_back(doc) != 0) {
        doc->ins_num = idx;
        doc->ins_ptr[idx] = 0;
        return -1;
    }
    doc->dirty = true;
    return (int)(idx + 1u);
}

int st3_doc_get_instrument(const st3_doc_t *doc, int ins1, st3_ins_info_t *out) {
    if (!doc || !doc->data || !out || ins1 < 1 || ins1 > doc->ins_num) return -1;
    memset(out, 0, sizeof(*out));
    uint16_t pp = doc->ins_ptr[ins1 - 1];
    if (pp == 0) return -1;
    size_t off = (size_t)pp * 16u;
    if (off + 80u > doc->len) return -1;
    const uint8_t *ib = doc->data + off;
    out->type = ib[0];
    memcpy(out->filename, ib + 1u, 12u);
    out->filename[12] = '\0';
    memcpy(out->name, ib + 0x30u, 28u);
    out->name[28] = '\0';
    out->vol = ib[28];
    out->c2spd = rd32(ib + 32);
    if (ib[0] == 1) {
        out->length = rd32(ib + 16);
        out->lbeg = rd32(ib + 20);
        out->lend = rd32(ib + 24);
        out->flags = ib[31];
    } else if (ib[0] >= 2) {
        memcpy(out->adlib, ib + 16, 12);
    }
    return 0;
}

int st3_doc_set_instrument_params(st3_doc_t *doc, int ins1, uint8_t vol, uint32_t c2spd,
                                  uint32_t lbeg, uint32_t lend, uint8_t flags) {
    if (!doc || !doc->data || ins1 < 1 || ins1 > doc->ins_num) return -1;
    uint16_t pp = doc->ins_ptr[ins1 - 1];
    if (pp == 0) return -1;
    size_t off = (size_t)pp * 16u;
    if (off + 80u > doc->len) return -1;
    uint8_t *ib = doc->data + off;
    if (vol > 64u) vol = 64u;
    c2spd = clamp_c2spd(c2spd);
    ib[28] = vol;
    wr32(ib + 32, c2spd);
    if (ib[0] == 1) {
        uint32_t len = rd32(ib + 16);
        if (lend > len) lend = len;
        if (lbeg > lend) lbeg = lend;
        wr32(ib + 20, lbeg);
        wr32(ib + 24, lend);
        ib[31] = (uint8_t)((ib[31] & ~1u) | (flags & 1u));
    }
    doc->dirty = true;
    return 0;
}

int st3_doc_clear_instrument(st3_doc_t *doc, int ins1) {
    if (!doc || !doc->data || ins1 < 1 || ins1 > doc->ins_num) return -1;
    uint16_t pp = doc->ins_ptr[ins1 - 1];
    if (pp != 0) {
        size_t off = (size_t)pp * 16u;
        if (off + 80u <= doc->len) {
            memset(doc->data + off, 0, 80u);
        }
    }
    if (st3_doc_write_back(doc) != 0) return -1;
    doc->dirty = true;
    return 0;
}

int st3_doc_delete_instrument(st3_doc_t *doc, int ins1) {
    if (!doc || !doc->data || ins1 < 1 || ins1 > doc->ins_num) return -1;
    uint16_t old_num = doc->ins_num;
    uint16_t new_num = (uint16_t)(old_num - 1u);
    if (ins1 - 1 < (int)new_num) {
        memmove(doc->ins_ptr + (ins1 - 1),
                doc->ins_ptr + ins1,
                (size_t)(new_num - (uint16_t)(ins1 - 1)) * sizeof(uint16_t));
    }
    doc->ins_ptr[new_num] = 0;
    doc->ins_num = new_num;

    if (doc->patterns) {
        size_t total_cells = (size_t)doc->pat_num * 64u * 32u;
        uint8_t del_id = (uint8_t)ins1;
        for (size_t i = 0; i < total_cells; i++) {
            uint8_t ci = doc->patterns[i].ins;
            if (ci == del_id) doc->patterns[i].ins = 0;
            else if (ci > del_id) doc->patterns[i].ins = (uint8_t)(ci - 1u);
        }
    }
    if (st3_doc_write_back(doc) != 0) return -1;
    doc->dirty = true;
    return 0;
}

int st3_doc_init_adlib(st3_doc_t *doc, int ins1, const char *name) {
    static const uint8_t default_patch[12] = {
        0x01, 0x01, 0x10, 0x00, 0xF1, 0xF2, 0x22, 0x35, 0x00, 0x00, 0x04, 0x00
    };
    if (!doc || !doc->data || ins1 < 1) return -1;
    const char *final_name = (name && name[0]) ? name : "AdLib Synth";
    if (ensure_ins_slot(doc, ins1) != 0) return -1;
    uint16_t pp = doc->ins_ptr[ins1 - 1];
    if (pp == 0) return -1;
    size_t off = (size_t)pp * 16u;
    if (off + 80u > doc->len) return -1;
    uint8_t *ib = doc->data + off;
    memset(ib, 0, 80u);
    ib[0] = 2;
    memcpy(ib + 16, default_patch, 12);
    ib[28] = 64;
    wr32(ib + 32, 8363u);
    for (size_t i = 0; i < 28u && final_name[i] != '\0'; i++) {
        ib[0x30u + i] = (uint8_t)final_name[i];
    }
    memcpy(ib + 0x4Cu, "SCRI", 4);
    if (st3_doc_write_back(doc) != 0) return -1;
    doc->dirty = true;
    return 0;
}

int st3_doc_set_adlib_bytes(st3_doc_t *doc, int ins1, const uint8_t d00_d0b[12]) {
    if (!doc || !doc->data || !d00_d0b || ins1 < 1 || ins1 > doc->ins_num) return -1;
    uint16_t pp = doc->ins_ptr[ins1 - 1];
    if (pp == 0) return -1;
    size_t off = (size_t)pp * 16u;
    if (off + 80u > doc->len) return -1;
    uint8_t *ib = doc->data + off;
    if (ib[0] < 2) return -1;
    memcpy(ib + 16, d00_d0b, 12);
    doc->dirty = true;
    return 0;
}

int st3_doc_load_pcm_mem(st3_doc_t *doc, int ins1, const uint8_t *pcm_u8, size_t len,
                         uint32_t c2spd, const char *name) {
    if (!doc || !doc->data || !pcm_u8 || len == 0 || ins1 < 1) return -1;
    if (len > 64000u) len = 64000u;
    c2spd = clamp_c2spd(c2spd);
    char kept_name[29];
    memset(kept_name, 0, sizeof(kept_name));
    if (name && name[0]) {
        snprintf(kept_name, sizeof(kept_name), "%.28s", name);
    } else if (ins1 <= doc->ins_num) {
        snprintf(kept_name, sizeof(kept_name), "%.28s", st3_doc_instrument_name(doc, ins1));
    } else {
        snprintf(kept_name, sizeof(kept_name), "Sample");
    }
    if (ensure_ins_slot(doc, ins1) != 0) return -1;

    size_t hdr_align = (16u - (doc->len % 16u)) % 16u;
    size_t hdr_off = doc->len + hdr_align;
    size_t smp_off = hdr_off + 80u; /* 80 is divisible by 16 */
    size_t hdr_para = hdr_off / 16u;
    size_t smp_para = smp_off / 16u;
    if (hdr_para == 0 || hdr_para > 0xFFFFu || smp_para > 0xFFFFFFu) return -1;

    uint8_t *nd = (uint8_t *)realloc(doc->data, smp_off + len);
    if (!nd) return -1;
    doc->data = nd;
    if (hdr_align) memset(doc->data + doc->len, 0, hdr_align);
    uint8_t *ib = doc->data + hdr_off;
    memset(ib, 0, 80u);
    ib[0] = 1;
    for (size_t i = 0; i < 12u && kept_name[i] != '\0'; i++) ib[1u + i] = (uint8_t)kept_name[i];
    ib[13] = (uint8_t)((smp_para >> 16) & 0xFFu);
    wr16(ib + 14, (uint16_t)(smp_para & 0xFFFFu));
    wr32(ib + 16, (uint32_t)len);
    wr32(ib + 20, 0u);
    wr32(ib + 24, (uint32_t)len);
    ib[28] = 64u;
    ib[31] = 0u;
    wr32(ib + 32, c2spd);
    for (size_t i = 0; i < 28u && kept_name[i] != '\0'; i++) ib[0x30u + i] = (uint8_t)kept_name[i];
    memcpy(ib + 0x4Cu, "SCRS", 4);

    uint8_t *dst = doc->data + smp_off;
    if (doc->data[0x2A] == 1) {
        for (size_t i = 0; i < len; i++) dst[i] = (uint8_t)(pcm_u8[i] ^ 0x80u);
    } else {
        memcpy(dst, pcm_u8, len);
    }
    doc->len = smp_off + len;
    doc->ins_ptr[ins1 - 1] = (uint16_t)hdr_para;
    if (st3_doc_write_back(doc) != 0) return -1;
    doc->dirty = true;
    return 0;
}

static void extract_basename28(const char *path, char out[29]) {
    const char *base = path;
    for (const char *p = path; *p; p++) {
        if (*p == '/' || *p == '\\') base = p + 1;
    }
    snprintf(out, 29u, "%.28s", base);
}

int st3_doc_inspect_sample_file(const char *path, st3_sample_header_info_t *out) {
    if (!path || !path[0] || !out) return -1;
    memset(out, 0, sizeof(*out));
    FILE *f = fopen(path, "rb");
    if (!f) return -1;
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return -1; }
    long sz = ftell(f);
    if (sz < 0) { fclose(f); return -1; }
    if (fseek(f, 0, SEEK_SET) != 0) { fclose(f); return -1; }
    uint8_t buf[4096];
    size_t to_read = (size_t)sz < sizeof(buf) ? (size_t)sz : sizeof(buf);
    size_t nread = to_read ? fread(buf, 1, to_read, f) : 0;
    fclose(f);

    if (nread >= 80u && memcmp(buf + 0x4Cu, "SCRS", 4) == 0 && buf[0] == 1u) {
        out->has_header = true;
        out->type = 1u;
        strcpy(out->format, "SCRS");
        memcpy(out->name, buf + 0x30u, 28u);
        out->name[28] = '\0';
        out->vol = buf[28];
        out->c2spd = rd32(buf + 32);
        out->length = rd32(buf + 16);
        out->lbeg = rd32(buf + 20);
        out->lend = rd32(buf + 24);
        out->flags = buf[31];
        return 0;
    }
    if (nread >= 80u && memcmp(buf + 0x4Cu, "SCRI", 4) == 0 && buf[0] >= 2u && buf[0] <= 7u) {
        out->has_header = true;
        out->type = buf[0];
        strcpy(out->format, "SCRI");
        memcpy(out->name, buf + 0x30u, 28u);
        out->name[28] = '\0';
        out->vol = buf[28];
        out->c2spd = rd32(buf + 32);
        return 0;
    }
    if (nread >= 44u && memcmp(buf, "RIFF", 4) == 0 && memcmp(buf + 8, "WAVE", 4) == 0) {
        bool have_fmt = false, have_data = false;
        uint16_t audio_fmt = 0, channels = 0, bits = 0;
        uint32_t sample_rate = 8363u, data_len = 0;
        size_t pos = 12u;
        while (pos + 8u <= nread) {
            const uint8_t *cid = buf + pos;
            uint32_t csz = rd32(buf + pos + 4u);
            pos += 8u;
            if (memcmp(cid, "fmt ", 4) == 0 && csz >= 16u && pos + 16u <= nread) {
                audio_fmt = rd16(buf + pos);
                channels = rd16(buf + pos + 2u);
                sample_rate = rd32(buf + pos + 4u);
                bits = rd16(buf + pos + 14u);
                have_fmt = true;
            } else if (memcmp(cid, "data", 4) == 0) {
                data_len = csz;
                have_data = true;
                break;
            }
            size_t step = (size_t)csz + ((size_t)csz & 1u);
            if (step > nread - pos) break;
            pos += step;
        }
        if (have_fmt && have_data && audio_fmt == 1 && (channels == 1 || channels == 2) && (bits == 8 || bits == 16)) {
            uint32_t bps = (uint32_t)(bits / 8u) * (uint32_t)channels;
            uint32_t frames = bps ? (data_len / bps) : 0u;
            if (frames > 64000u) frames = 64000u;
            out->has_header = true;
            out->type = 1u;
            strcpy(out->format, "WAV");
            out->vol = 64u;
            out->c2spd = clamp_c2spd(sample_rate);
            out->length = frames;
            return 0;
        }
    }

    out->has_header = false;
    out->type = 1u;
    strcpy(out->format, "RAW");
    out->vol = 64u;
    out->c2spd = 8363u;
    out->length = (sz > 64000L) ? 64000u : (uint32_t)sz;
    return 0;
}

int st3_doc_load_sample_file(st3_doc_t *doc, int ins1, const char *path) {
    if (!doc || !doc->data || !path || !path[0] || ins1 < 1) return -1;
    FILE *f = fopen(path, "rb");
    if (!f) return -1;
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return -1; }
    long sz = ftell(f);
    if (sz <= 0 || sz > 64L * 1024L * 1024L) { fclose(f); return -1; }
    if (fseek(f, 0, SEEK_SET) != 0) { fclose(f); return -1; }
    uint8_t *buf = (uint8_t *)malloc((size_t)sz);
    if (!buf) { fclose(f); return -1; }
    if (fread(buf, 1, (size_t)sz, f) != (size_t)sz) { free(buf); fclose(f); return -1; }
    fclose(f);

    char base[29];
    extract_basename28(path, base);

    size_t flen = (size_t)sz;
    if (flen >= 80u && memcmp(buf + 0x4Cu, "SCRS", 4) == 0 && buf[0] == 1u) {
        uint32_t smem = ((uint32_t)buf[13] << 16) | (uint32_t)rd16(buf + 14);
        size_t soff = (smem != 0 && (size_t)smem * 16u >= 80u && (size_t)smem * 16u < flen)
                    ? (size_t)smem * 16u : 80u;
        size_t avail = flen - soff;
        uint32_t raw_len = rd32(buf + 16);
        uint32_t lbeg = rd32(buf + 20);
        uint32_t lend = rd32(buf + 24);
        uint8_t vol = buf[28] > 64u ? 64u : buf[28];
        uint8_t sflags = buf[31];
        uint32_t c2spd = clamp_c2spd(rd32(buf + 32));
        bool is16 = (sflags & 4u) != 0;
        bool is_st = (sflags & 2u) != 0;
        size_t bpc = is16 ? 2u : 1u;
        size_t denom = bpc * (is_st ? 2u : 1u);
        size_t max_frames = avail / denom;
        size_t frames = raw_len;
        if (frames > max_frames) frames = max_frames;
        if (frames > 64000u) frames = 64000u;
        if (frames == 0) { free(buf); return -1; }

        uint8_t *pcm = (uint8_t *)malloc(frames);
        if (!pcm) { free(buf); return -1; }
        const uint8_t *src = buf + soff;
        size_t r_off = (is_st && (size_t)raw_len <= max_frames) ? ((size_t)raw_len * bpc) : (frames * bpc);
        for (size_t i = 0; i < frames; i++) {
            if (!is16) {
                if (!is_st) pcm[i] = src[i];
                else pcm[i] = (uint8_t)(((unsigned)src[i] + (unsigned)src[r_off + i]) / 2u);
            } else {
                if (!is_st) {
                    pcm[i] = (uint8_t)((rd16(src + i * 2u) >> 8) ^ 0x80u);
                } else {
                    int32_t l = (int16_t)rd16(src + i * 2u);
                    int32_t r = (int16_t)rd16(src + r_off + i * 2u);
                    int32_t avg = (l + r) / 2;
                    pcm[i] = (uint8_t)((((uint32_t)(uint16_t)(int16_t)avg) >> 8) ^ 0x80u);
                }
            }
        }
        char sname[29], fname[13];
        memcpy(sname, buf + 0x30u, 28u);
        sname[28] = '\0';
        memcpy(fname, buf + 1u, 12u);
        fname[12] = '\0';
        int rc = st3_doc_load_pcm_mem(doc, ins1, pcm, frames, c2spd, sname[0] ? sname : base);
        free(pcm);
        free(buf);
        if (rc == 0) {
            st3_doc_set_instrument_params(doc, ins1, vol, c2spd, lbeg, lend, sflags & 1u);
            st3_doc_set_instrument_filename(doc, ins1, fname[0] ? fname : base);
        }
        return rc;
    }

    if (flen >= 80u && memcmp(buf + 0x4Cu, "SCRI", 4) == 0 && buf[0] >= 2u && buf[0] <= 7u) {
        if (ensure_ins_slot(doc, ins1) != 0) { free(buf); return -1; }
        uint16_t pp = doc->ins_ptr[ins1 - 1];
        if (pp == 0) { free(buf); return -1; }
        size_t off = (size_t)pp * 16u;
        if (off + 80u > doc->len) { free(buf); return -1; }
        memcpy(doc->data + off, buf, 80u);
        doc->data[off + 13u] = 0;
        doc->data[off + 14u] = 0;
        doc->data[off + 15u] = 0;
        memcpy(doc->data + off + 0x4Cu, "SCRI", 4);
        free(buf);
        if (st3_doc_write_back(doc) != 0) return -1;
        doc->dirty = true;
        return 0;
    }

    if (flen >= 12u && memcmp(buf, "RIFF", 4) == 0 && memcmp(buf + 8, "WAVE", 4) == 0) {
        bool have_fmt = false, have_data = false;
        uint16_t audio_fmt = 0, channels = 0, bits = 0;
        uint32_t sample_rate = 8363u;
        const uint8_t *data_ptr = NULL;
        size_t data_len = 0;

        size_t pos = 12u;
        while (pos + 8u <= flen) {
            const uint8_t *cid = buf + pos;
            uint32_t csz = rd32(buf + pos + 4u);
            pos += 8u;
            if ((size_t)csz > flen - pos) break;
            if (memcmp(cid, "fmt ", 4) == 0 && csz >= 16u) {
                audio_fmt = rd16(buf + pos);
                channels = rd16(buf + pos + 2u);
                sample_rate = rd32(buf + pos + 4u);
                bits = rd16(buf + pos + 14u);
                have_fmt = true;
            } else if (memcmp(cid, "data", 4) == 0) {
                data_ptr = buf + pos;
                data_len = (size_t)csz;
                have_data = true;
            }
            size_t step = (size_t)csz + ((size_t)csz & 1u);
            if (step > flen - pos) break;
            pos += step;
        }

        if (!have_fmt || !have_data || audio_fmt != 1 ||
            (channels != 1 && channels != 2) || (bits != 8 && bits != 16)) {
            free(buf);
            return -1;
        }
        size_t bps = (size_t)(bits / 8u) * (size_t)channels;
        size_t frames = data_len / bps;
        if (frames == 0) { free(buf); return -1; }
        if (frames > 64000u) frames = 64000u;

        uint8_t *pcm = (uint8_t *)malloc(frames);
        if (!pcm) { free(buf); return -1; }
        for (size_t i = 0; i < frames; i++) {
            const uint8_t *sp = data_ptr + i * bps;
            if (bits == 8) {
                if (channels == 1) pcm[i] = sp[0];
                else pcm[i] = (uint8_t)(((unsigned)sp[0] + (unsigned)sp[1]) / 2u);
            } else {
                if (channels == 1) {
                    pcm[i] = (uint8_t)((rd16(sp) >> 8) ^ 0x80u);
                } else {
                    int32_t l = (int16_t)rd16(sp);
                    int32_t r = (int16_t)rd16(sp + 2u);
                    int32_t avg = (l + r) / 2;
                    pcm[i] = (uint8_t)((((uint32_t)(uint16_t)(int16_t)avg) >> 8) ^ 0x80u);
                }
            }
        }
        int rc = st3_doc_load_pcm_mem(doc, ins1, pcm, frames, sample_rate, base);
        free(pcm);
        free(buf);
        return rc;
    }

    /* Fallback: raw signed 8-bit .smp */
    size_t frames = flen > 64000u ? 64000u : flen;
    uint8_t *pcm = (uint8_t *)malloc(frames);
    if (!pcm) { free(buf); return -1; }
    for (size_t i = 0; i < frames; i++) pcm[i] = (uint8_t)(buf[i] ^ 0x80u);
    int rc = st3_doc_load_pcm_mem(doc, ins1, pcm, frames, 8363u, base);
    free(pcm);
    free(buf);
    return rc;
}

int st3_doc_save_sample_file(const st3_doc_t *doc, int ins1, const char *path, bool with_header) {
    if (!doc || !doc->data || !path || !path[0] || ins1 < 1 || ins1 > doc->ins_num) return -1;
    st3_ins_info_t info;
    if (st3_doc_get_instrument(doc, ins1, &info) != 0) return -1;
    if (info.type == 0) return -1;

    if (with_header && info.type >= 2u && info.type <= 7u) {
        uint16_t pp = doc->ins_ptr[ins1 - 1];
        size_t off = (size_t)pp * 16u;
        if (pp == 0 || off + 80u > doc->len) return -1;
        uint8_t hdr[80];
        memcpy(hdr, doc->data + off, 80u);
        hdr[13] = 0; hdr[14] = 0; hdr[15] = 0;
        memcpy(hdr + 0x4Cu, "SCRI", 4);
        FILE *f = fopen(path, "wb");
        if (!f) return -1;
        bool ok = (fwrite(hdr, 1, 80u, f) == 80u);
        if (fclose(f) != 0) ok = false;
        return ok ? 0 : -1;
    }

    if (info.type != 1u) return -1;
    size_t pcm_len = 0;
    const uint8_t *pcm = st3_doc_get_pcm_ptr(doc, ins1, &pcm_len);
    if (!with_header && (!pcm || pcm_len == 0)) return -1;

    FILE *f = fopen(path, "wb");
    if (!f) return -1;
    bool ok = true;
    if (with_header) {
        uint8_t hdr[80];
        memset(hdr, 0, sizeof(hdr));
        hdr[0] = 1u;
        for (size_t i = 0; i < 12u && info.filename[i] != '\0'; i++) hdr[1u + i] = (uint8_t)info.filename[i];
        hdr[13] = 0;
        wr16(hdr + 14, 5u); /* offset 80 */
        wr32(hdr + 16, (uint32_t)pcm_len);
        wr32(hdr + 20, info.lbeg <= pcm_len ? info.lbeg : (uint32_t)pcm_len);
        wr32(hdr + 24, info.lend <= pcm_len ? info.lend : (uint32_t)pcm_len);
        hdr[28] = info.vol;
        hdr[31] = info.flags & 1u;
        wr32(hdr + 32, info.c2spd);
        for (size_t i = 0; i < 28u && info.name[i] != '\0'; i++) hdr[0x30u + i] = (uint8_t)info.name[i];
        memcpy(hdr + 0x4Cu, "SCRS", 4);
        if (fwrite(hdr, 1, 80u, f) != 80u) ok = false;
    }
    if (ok && pcm && pcm_len > 0) {
        if (doc->data[0x2A] == 1u) {
            uint8_t tmp[512];
            size_t pos = 0;
            while (pos < pcm_len && ok) {
                size_t chunk = pcm_len - pos;
                if (chunk > sizeof(tmp)) chunk = sizeof(tmp);
                for (size_t i = 0; i < chunk; i++) tmp[i] = (uint8_t)(pcm[pos + i] ^ 0x80u);
                if (fwrite(tmp, 1, chunk, f) != chunk) ok = false;
                pos += chunk;
            }
        } else {
            if (fwrite(pcm, 1, pcm_len, f) != pcm_len) ok = false;
        }
    }
    if (fclose(f) != 0) ok = false;
    return ok ? 0 : -1;
}

int st3_doc_maximize_sample(st3_doc_t *doc, int ins1, int *out_gain_pct) {
    if (out_gain_pct) *out_gain_pct = 100;
    size_t len = 0;
    uint8_t *pcm = get_pcm_mut(doc, ins1, &len);
    if (!pcm || len == 0) return -1;
    bool is_signed = (doc->data[0x2A] == 1u);
    int max_abs = 0;
    for (size_t i = 0; i < len; i++) {
        int s = is_signed ? (int)(int8_t)pcm[i] : ((int)pcm[i] - 128);
        int a = s < 0 ? -s : s;
        if (a > max_abs) max_abs = a;
    }
    if (max_abs == 0 || max_abs >= 127) return 0;
    for (size_t i = 0; i < len; i++) {
        int s = is_signed ? (int)(int8_t)pcm[i] : ((int)pcm[i] - 128);
        int s2 = (s * 127) / max_abs;
        if (s2 < -128) s2 = -128;
        if (s2 > 127) s2 = 127;
        pcm[i] = is_signed ? (uint8_t)(int8_t)s2 : (uint8_t)(s2 + 128);
    }
    if (out_gain_pct) *out_gain_pct = (127 * 100) / max_abs;
    doc->dirty = true;
    return 1;
}

int st3_doc_flip_sample(st3_doc_t *doc, int ins1) {
    size_t len = 0;
    uint8_t *pcm = get_pcm_mut(doc, ins1, &len);
    if (!pcm || len == 0) return -1;
    for (size_t i = 0; i < len; i++) pcm[i] ^= 0x80u;
    doc->dirty = true;
    return 0;
}

int st3_doc_cut_sample_at_loop_end(st3_doc_t *doc, int ins1) {
    if (!doc || !doc->data || ins1 < 1 || ins1 > doc->ins_num) return -1;
    uint16_t pp = doc->ins_ptr[ins1 - 1];
    if (pp == 0) return -1;
    size_t off = (size_t)pp * 16u;
    if (off + 80u > doc->len) return -1;
    uint8_t *ib = doc->data + off;
    if (ib[0] != 1u || (ib[31] & 1u) == 0) return -1;
    uint32_t len = rd32(ib + 16);
    uint32_t lend = rd32(ib + 24);
    if (lend == 0 || lend >= len) return -1;
    wr32(ib + 16, lend);
    if (st3_doc_write_back(doc) != 0) return -1;
    doc->dirty = true;
    return 0;
}

int st3_doc_exchange_instruments(st3_doc_t *doc, int ins_a, int ins_b, bool swap_patterns) {
    if (!doc || !doc->data) return -1;
    if (ins_a < 1 || ins_a > ST3DOC_MAX_INS || ins_b < 1 || ins_b > ST3DOC_MAX_INS) return -1;
    if (ins_a == ins_b) return 0;
    int max_ins = ins_a > ins_b ? ins_a : ins_b;
    if (ensure_ins_slot(doc, max_ins) != 0) return -1;
    uint16_t tmp = doc->ins_ptr[ins_a - 1];
    doc->ins_ptr[ins_a - 1] = doc->ins_ptr[ins_b - 1];
    doc->ins_ptr[ins_b - 1] = tmp;
    if (swap_patterns && doc->patterns) {
        size_t total = (size_t)doc->pat_num * 64u * 32u;
        uint8_t a = (uint8_t)ins_a;
        uint8_t b = (uint8_t)ins_b;
        for (size_t i = 0; i < total; i++) {
            if (doc->patterns[i].ins == a) doc->patterns[i].ins = b;
            else if (doc->patterns[i].ins == b) doc->patterns[i].ins = a;
        }
    }
    if (st3_doc_write_back(doc) != 0) return -1;
    doc->dirty = true;
    return 0;
}

uint32_t st3_doc_c2spd_for_note(uint32_t cur_c2spd, uint8_t note) {
    static const uint32_t PERIODS[12] = {
        1712u, 1616u, 1524u, 1440u, 1356u, 1280u, 1208u, 1140u, 1076u, 1016u, 960u, 907u
    };
    uint32_t base = clamp_c2spd(cur_c2spd);
    uint8_t oct = (uint8_t)(note >> 4);
    uint8_t sem = (uint8_t)(note & 0x0Fu);
    if (oct > 7u || sem > 11u) return base;
    uint64_t num = (uint64_t)base * 1712u * (1ULL << oct);
    uint64_t den = (uint64_t)PERIODS[sem] * 16u;
    uint64_t spd = num / den;
    if (spd < 1000u) return 1000u;
    if (spd > 65535u) return 65535u;
    return (uint32_t)spd;
}

int st3_doc_set_header(st3_doc_t *doc) {
    if (!doc || !doc->data || doc->len < 0x60) return -1;
    memset(doc->data, 0, 28);
    for (size_t i = 0; i < 28 && doc->name[i] != '\0'; i++) doc->data[i] = (uint8_t)doc->name[i];
    wr16(doc->data + 0x26, doc->flags);
    doc->data[0x30] = doc->global_vol;
    doc->data[0x31] = doc->init_speed;
    doc->data[0x32] = doc->init_tempo;
    doc->data[0x33] = doc->master_vol;
    doc->data[0x34] = doc->ultraclick;
    memcpy(doc->data + 0x40, doc->channels, 32);
    doc->dirty = true;
    return 0;
}

const char *st3_doc_channel_label(uint8_t ch_setting) {
    static const char *const LABELS[30] = {
        "L1", "L2", "L3", "L4", "L5", "L6", "L7", "L8",
        "R1", "R2", "R3", "R4", "R5", "R6", "R7", "R8",
        "A1", "A2", "A3", "A4", "A5", "A6", "A7", "A8", "A9",
        "BD", "SD", "TM", "CY", "HH",
    };
    if (ch_setting >= 128u || ch_setting >= 30u) return "(--)";
    return LABELS[ch_setting];
}

static size_t packed_pattern_size(const st3_doc_t *doc, int pat) {
    if (doc->patterns && pat >= 0 && pat < doc->pat_num) {
        size_t n = 2u; /* 2-byte S3M packed length prefix */
        const st3_cell_t *base = doc->patterns + (size_t)pat * 64u * 32u;
        for (int row = 0; row < 64; row++) {
            for (int ch = 0; ch < 32; ch++) {
                const st3_cell_t *c = base + (size_t)row * 32u + (size_t)ch;
                uint8_t mask = 0;
                if (c->note != ST3DOC_NOTE_NONE || c->ins != 0) mask |= 32u;
                if (c->vol != ST3DOC_VOL_NONE) mask |= 64u;
                if (c->cmd != 0 || c->info != 0) mask |= 128u;
                if (!mask) continue;
                n += 1u;
                if (mask & 32u) n += 2u;
                if (mask & 64u) n += 1u;
                if (mask & 128u) n += 2u;
            }
            n += 1u; /* row terminator 0 */
        }
        return n;
    }
    if (doc->data && pat >= 0 && pat < doc->pat_num) {
        uint16_t pp = doc->pat_ptr[pat];
        size_t off = (size_t)pp * 16u;
        if (pp != 0 && off + 2u <= doc->len) {
            size_t plen = (size_t)rd16(doc->data + off);
            if (plen > doc->len - off) plen = doc->len - off;
            return plen;
        }
    }
    return 0u;
}

int st3_doc_memory_stats(const st3_doc_t *doc, st3_doc_mem_stats_t *out) {
    if (!doc || !out) return -1;
    memset(out, 0, sizeof(*out));
    for (int i = 0; i < (int)doc->ord_num && i < ST3DOC_MAX_ORDERS; i++) {
        uint8_t ov = doc->orders[i];
        if (ov == 255u) break;
        if (ov < 254u) out->active_orders++;
    }
    for (int p = 0; p < (int)doc->pat_num; p++) {
        out->pattern_bytes += packed_pattern_size(doc, p);
    }
    if (doc->data) {
        for (int ins = 1; ins <= (int)doc->ins_num && ins <= ST3DOC_MAX_INS; ins++) {
            uint16_t pp = doc->ins_ptr[ins - 1];
            size_t off = (size_t)pp * 16u;
            if (pp == 0 || off + 80u > doc->len) continue;
            const uint8_t *ib = doc->data + off;
            uint8_t type = ib[0];
            if (type == 1u) {
                out->used_samples++;
                uint32_t smem = ((uint32_t)ib[13] << 16) | (uint32_t)rd16(ib + 14);
                size_t soff = (size_t)smem * 16u;
                uint32_t raw_len = rd32(ib + 16);
                uint8_t sflags = ib[31];
                size_t bpc = ((sflags & 4u) ? 2u : 1u) * ((sflags & 2u) ? 2u : 1u);
                if (smem != 0 && soff < doc->len) {
                    uint64_t need = (uint64_t)raw_len * (uint64_t)bpc;
                    size_t avail = doc->len - soff;
                    out->sample_bytes += (need <= (uint64_t)avail) ? (size_t)need : avail;
                }
            } else if (type >= 2u && type <= 7u) {
                out->used_adlib++;
            }
        }
    }
    out->instrument_bytes = (size_t)doc->ins_num * 80u;
    out->header_bytes = 0x60u + (size_t)doc->ord_num + (size_t)doc->ins_num * 2u +
                        (size_t)doc->pat_num * 2u + (doc->has_default_pan ? 32u : 0u);
    out->song_bytes = out->pattern_bytes + out->sample_bytes;
    out->total_file_bytes = doc->len;
    return 0;
}

int st3_doc_approx_length(const st3_doc_t *doc, st3_doc_length_info_t *out) {
    if (!doc || !out) return -1;
    memset(out, 0, sizeof(*out));
    if (doc->ord_num == 0) return 0;

    bool visited[ST3DOC_MAX_ORDERS];
    memset(visited, 0, sizeof(visited));

    int spd = doc->init_speed ? (int)doc->init_speed : 6;
    int tmp = (doc->init_tempo >= 0x20u) ? (int)doc->init_tempo : 125;
    double sec = 0.0;
    int oi = 0;
    int start_row = 0;
    int steps = 0;

    while (oi >= 0 && oi < (int)doc->ord_num && oi < ST3DOC_MAX_ORDERS && steps < ST3DOC_MAX_ORDERS) {
        uint8_t ov = doc->orders[oi];
        if (ov == 255u) break;
        if (ov == 254u) {
            oi++;
            steps++;
            continue;
        }
        if (visited[oi]) {
            out->looped = true;
            break;
        }
        visited[oi] = true;
        steps++;
        out->orders_played++;

        if (!doc->patterns || ov >= doc->pat_num) {
            oi++;
            start_row = 0;
            continue;
        }

        int next_oi = oi + 1;
        int next_row = 0;
        int r = start_row;
        start_row = 0;
        const st3_cell_t *pbase = doc->patterns + (size_t)ov * 64u * 32u;

        while (r < 64) {
            int jump_ord = -1;
            int brk_row = -1;
            const st3_cell_t *rbase = pbase + (size_t)r * 32u;
            for (int ch = 0; ch < 32; ch++) {
                uint8_t cmd = rbase[ch].cmd;
                uint8_t info = rbase[ch].info;
                if (cmd == 1u && info > 0u) spd = (int)info;
                else if (cmd == 20u && info >= 0x20u) tmp = (int)info;
                else if (cmd == 2u) jump_ord = (int)info;
                else if (cmd == 3u) {
                    int bcd = ((int)(info >> 4) * 10) + (int)(info & 0x0Fu);
                    if (bcd > 63) bcd = 63;
                    brk_row = bcd;
                }
            }
            if (tmp > 0) sec += (double)spd * 2.5 / (double)tmp;
            out->rows_played++;
            if (jump_ord >= 0 || brk_row >= 0) {
                if (jump_ord >= 0) next_oi = jump_ord;
                if (brk_row >= 0) next_row = brk_row;
                break;
            }
            r++;
        }
        oi = next_oi;
        start_row = next_row;
    }

    out->total_seconds = (int)sec;
    out->minutes = out->total_seconds / 60;
    out->seconds = out->total_seconds % 60;
    return 0;
}
