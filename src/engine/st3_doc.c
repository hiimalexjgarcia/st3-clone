#include "st3_doc_internal.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
    uint16_t ord_num = st3_rd16(d + 0x20);
    uint16_t ins_num = st3_rd16(d + 0x22);
    uint16_t pat_num = st3_rd16(d + 0x24);
    if (ord_num > ST3DOC_MAX_ORDERS || ins_num > ST3DOC_MAX_INS || pat_num > ST3DOC_MAX_PAT) return -1;
    doc->ord_num = ord_num;
    doc->ins_num = ins_num;
    doc->pat_num = pat_num;
    doc->flags = st3_rd16(d + 0x26);
    doc->cwtv = st3_rd16(d + 0x28);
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
    for (uint16_t i = 0; i < doc->ins_num && off + 2 <= doc->len; i++, off += 2) doc->ins_ptr[i] = st3_rd16(d + off);
    for (uint16_t i = 0; i < doc->pat_num && off + 2 <= doc->len; i++, off += 2) doc->pat_ptr[i] = st3_rd16(d + off);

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
        uint16_t packed_len = st3_rd16(doc->data + off);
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
    st3_wr16(buf + 0x20, 2);       /* ord_num */
    st3_wr16(buf + 0x22, 0);       /* ins_num */
    st3_wr16(buf + 0x24, 1);       /* pat_num */
    st3_wr16(buf + 0x26, 0);       /* flags */
    st3_wr16(buf + 0x28, 0x1320);  /* cwtv */
    st3_wr16(buf + 0x2A, 2);       /* ffv */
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
    st3_wr16(buf + 0x62, 7);       /* pat 0 para -> 0x70 */
    st3_wr16(buf + 0x70, 2 + 64);  /* pat 0 length including prefix */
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
    st3_wr16(hdr + 0x20, doc->ord_num);
    st3_wr16(hdr + 0x22, doc->ins_num);
    st3_wr16(hdr + 0x24, doc->pat_num);
    st3_wr16(hdr + 0x26, doc->flags);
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
            uint32_t smem = ((uint32_t)ib[13] << 16) | (uint32_t)st3_rd16(ib + 14);
            if (smem != 0) {
                size_t soff = (size_t)smem * 16u;
                if (soff < doc->len) {
                    size_t avail = doc->len - soff;
                    size_t slen = (size_t)st3_rd32(ib + 16);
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
        st3_wr16(pb, (uint16_t)blen);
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
        st3_wr16(out + ins_ptr_off + (size_t)i * 2u, npara);
        if (npara) {
            size_t ioff = (size_t)npara * 16u;
            if (ioff + 80u <= n && out[ioff] == 1) {
                uint32_t spara = new_smp_para[i];
                out[ioff + 13] = (uint8_t)((spara >> 16) & 0xFFu);
                st3_wr16(out + ioff + 14, (uint16_t)(spara & 0xFFFFu));
            }
        }
    }
    for (uint16_t p = 0; p < doc->pat_num; p++) {
        st3_wr16(out + pat_ptr_off + (size_t)p * 2u, new_pat_ptr[p]);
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

int st3_doc_set_header(st3_doc_t *doc) {
    if (!doc || !doc->data || doc->len < 0x60) return -1;
    memset(doc->data, 0, 28);
    for (size_t i = 0; i < 28 && doc->name[i] != '\0'; i++) doc->data[i] = (uint8_t)doc->name[i];
    st3_wr16(doc->data + 0x26, doc->flags);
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
            size_t plen = (size_t)st3_rd16(doc->data + off);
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
                uint32_t smem = ((uint32_t)ib[13] << 16) | (uint32_t)st3_rd16(ib + 14);
                size_t soff = (size_t)smem * 16u;
                uint32_t raw_len = st3_rd32(ib + 16);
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
