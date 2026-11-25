#include "st3_doc.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint16_t rd16(const uint8_t *p) { return (uint16_t)p[0] | ((uint16_t)p[1] << 8); }
static uint32_t rd32(const uint8_t *p) { return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24); }
static void wr16(uint8_t *p, uint16_t v) { p[0] = v & 0xFF; p[1] = (v >> 8) & 0xFF; }

void st3_doc_free(st3_doc_t *doc) {
    if (!doc) return;
    free(doc->data);
    free(doc->patterns);
    memset(doc, 0, sizeof(*doc));
}

static int parse_header(st3_doc_t *doc) {
    if (doc->len < 0x60) return -1;
    const uint8_t *d = doc->data;
    memcpy(doc->name, d, 28); doc->name[28] = 0;
    doc->ord_num = rd16(d + 0x20);
    doc->ins_num = rd16(d + 0x22);
    doc->pat_num = rd16(d + 0x24);
    doc->global_vol = d[0x30];
    doc->init_speed = d[0x31];
    doc->init_tempo = d[0x32];
    doc->master_vol = d[0x33];
    if (doc->ord_num > ST3DOC_MAX_ORDERS) doc->ord_num = ST3DOC_MAX_ORDERS;
    if (doc->ins_num > ST3DOC_MAX_INS) doc->ins_num = ST3DOC_MAX_INS;
    if (doc->pat_num > ST3DOC_MAX_PAT) doc->pat_num = ST3DOC_MAX_PAT;
    size_t off = 0x60;
    for (uint16_t i = 0; i < doc->ord_num && off < doc->len; i++, off++) doc->orders[i] = d[off];
    for (uint16_t i = 0; i < doc->ins_num && off + 2 <= doc->len; i++, off += 2) doc->ins_ptr[i] = rd16(d + off);
    for (uint16_t i = 0; i < doc->pat_num && off + 2 <= doc->len; i++, off += 2) doc->pat_ptr[i] = rd16(d + off);
    return 0;
}

int st3_doc_decode_patterns(st3_doc_t *doc) {
    if (!doc) return -1;
    free(doc->patterns);
    size_t count = (size_t)doc->pat_num * 64 * 32;
    doc->patterns = (st3_cell_t *)calloc(count ? count : 1, sizeof(st3_cell_t));
    if (!doc->patterns) return -1;
    for (uint16_t p = 0; p < doc->pat_num; p++) {
        uint16_t pp = doc->pat_ptr[p];
        if (pp == 0) continue;
        size_t off = (size_t)pp * 16u;
        if (off + 2 > doc->len) continue;
        uint16_t packed_len = rd16(doc->data + off);
        size_t end = off + 2 + packed_len;
        if (end > doc->len) end = doc->len;
        size_t pos = off + 2;
        int row = 0;
        st3_cell_t *base = doc->patterns + (size_t)p * 64 * 32;
        while (row < 64 && pos < end) {
            uint8_t b = doc->data[pos++];
            if (b == 0) { row++; continue; }
            uint8_t ch = b & 31;
            st3_cell_t *c = base + row * 32 + ch;
            if (b & 32) { if (pos + 2 > end) break; c->note = doc->data[pos++]; c->ins = doc->data[pos++]; }
            if (b & 64) { if (pos >= end) break; c->vol = doc->data[pos++]; }
            if (b & 128) { if (pos + 2 > end) break; c->cmd = doc->data[pos++]; c->info = doc->data[pos++]; }
        }
    }
    return 0;
}

int st3_doc_load_file(st3_doc_t *doc, const char *path) {
    if (!doc || !path) return -1;
    memset(doc, 0, sizeof(*doc));
    FILE *f = fopen(path, "rb");
    if (!f) return -1;
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return -1; }
    long sz = ftell(f);
    if (sz <= 0) { fclose(f); return -1; }
    if (fseek(f, 0, SEEK_SET) != 0) { fclose(f); return -1; }
    doc->data = (uint8_t *)malloc((size_t)sz);
    if (!doc->data) { fclose(f); return -1; }
    if (fread(doc->data, 1, (size_t)sz, f) != (size_t)sz) { fclose(f); st3_doc_free(doc); return -1; }
    fclose(f);
    doc->len = (size_t)sz;
    snprintf(doc->path, sizeof(doc->path), "%s", path);
    if (parse_header(doc) != 0) { st3_doc_free(doc); return -1; }
    if (st3_doc_decode_patterns(doc) != 0) { st3_doc_free(doc); return -1; }
    doc->dirty = false;
    return 0;
}

st3_cell_t *st3_doc_cell(st3_doc_t *doc, int pat, int row, int ch) {
    if (!doc || !doc->patterns) return NULL;
    if (pat < 0 || pat >= doc->pat_num || row < 0 || row >= 64 || ch < 0 || ch >= 32) return NULL;
    return doc->patterns + ((size_t)pat * 64 * 32) + ((size_t)row * 32) + ch;
}

int st3_doc_encode_pattern(const st3_doc_t *doc, int pat, uint8_t **out, size_t *out_len) {
    if (!doc || !doc->patterns || !out || !out_len || pat < 0 || pat >= doc->pat_num) return -1;
    size_t cap = 64 * 32 * 5 + 128;
    uint8_t *buf = (uint8_t *)malloc(cap);
    if (!buf) return -1;
    size_t n = 0;
    const st3_cell_t *base = doc->patterns + (size_t)pat * 64 * 32;
    for (int row = 0; row < 64; row++) {
        for (int ch = 0; ch < 32; ch++) {
            const st3_cell_t *c = base + row * 32 + ch;
            uint8_t mask = 0;
            if (c->note || c->ins) mask |= 32;
            if (c->vol) mask |= 64;
            if (c->cmd || c->info) mask |= 128;
            if (!mask) continue;
            if (n + 6 > cap) { size_t nc = cap * 2; uint8_t *nb = (uint8_t *)realloc(buf, nc); if (!nb) { free(buf); return -1; } buf = nb; cap = nc; }
            buf[n++] = mask | (uint8_t)ch;
            if (mask & 32) { buf[n++] = c->note; buf[n++] = c->ins; }
            if (mask & 64) { buf[n++] = c->vol; }
            if (mask & 128) { buf[n++] = c->cmd; buf[n++] = c->info; }
        }
        if (n + 1 > cap) { size_t nc = cap * 2; uint8_t *nb = (uint8_t *)realloc(buf, nc); if (!nb) { free(buf); return -1; } buf = nb; cap = nc; }
        buf[n++] = 0;
    }
    *out = buf; *out_len = n;
    return 0;
}

typedef struct { uint32_t old_off; uint32_t len; uint8_t *data; } blk_t;
static int blk_add(blk_t **a, size_t *n, size_t *c, uint32_t off, uint32_t len, uint8_t *data) {
    if (*n == *c) { size_t nc = *c ? *c * 2 : 64; blk_t *na = (blk_t*)realloc(*a, nc*sizeof(blk_t)); if(!na) return -1; *a=na; *c=nc; }
    (*a)[*n].old_off=off; (*a)[*n].len=len; (*a)[*n].data=data; (*n)++; return 0;
}

/* Rebuild S3M file: header + orders + parapointers, then instrument/sample blocks (copied),
 * then rebuilt pattern blocks. All blocks paragraph-aligned. */
int st3_doc_write_back(st3_doc_t *doc) {
    if (!doc || !doc->data) return -1;
    size_t hdrsz = 0x60 + (size_t)doc->ord_num + (size_t)doc->ins_num * 2 + (size_t)doc->pat_num * 2;
    if (hdrsz > doc->len) return -1;

    uint8_t *hdr = (uint8_t*)malloc(hdrsz);
    if (!hdr) return -1;
    memcpy(hdr, doc->data, hdrsz);
    memcpy(hdr, doc->name, 28);
    wr16(hdr+0x20, doc->ord_num); wr16(hdr+0x22, doc->ins_num); wr16(hdr+0x24, doc->pat_num);
    hdr[0x30]=doc->global_vol; hdr[0x31]=doc->init_speed; hdr[0x32]=doc->init_tempo; hdr[0x33]=doc->master_vol;
    for (uint16_t i=0;i<doc->ord_num;i++) hdr[0x60+i]=doc->orders[i];

    blk_t *blks=NULL; size_t bn=0, bc=0;
    /* copy instrument blocks + sample data blocks */
    uint16_t *ins_paras = (uint16_t*)(hdr + 0x60 + doc->ord_num);
    for (uint16_t i=0;i<doc->ins_num;i++) {
        uint16_t para = doc->ins_ptr[i];
        wr16((uint8_t*)(ins_paras+i), 0);
        if (!para) continue;
        uint32_t off = (uint32_t)para * 16u;
        if (off + 80 > doc->len) continue;
        uint8_t *ib = (uint8_t*)malloc(80);
        if (!ib) { goto fail; }
        memcpy(ib, doc->data+off, 80);
        /* placeholder para; we'll set after layout */
        if (blk_add(&blks,&bn,&bc,off,80,ib)!=0) { free(ib); goto fail; }
        size_t ins_blk_idx = bn-1;

        if (ib[0] == 1) { /* PCM sample */
            uint32_t slen = rd32(ib+16);
            if (ib[31] & 4) slen *= 2;
            uint32_t smem = ((uint32_t)ib[13] << 16) | rd16(ib+14);
            uint32_t soff = smem << 4;
            uint32_t copy_len = slen + 16;
            if (copy_len > 0 && soff < doc->len) {
                if (soff + copy_len > doc->len) copy_len = (uint32_t)(doc->len - soff);
                uint8_t *sb = (uint8_t*)malloc(copy_len);
                if (!sb) goto fail;
                memcpy(sb, doc->data+soff, copy_len);
                if (blk_add(&blks,&bn,&bc,soff,copy_len,sb)!=0) { free(sb); goto fail; }
                /* store link: instrument block index -> sample block index in high bits of old_off? easier: fixup later */
                blks[ins_blk_idx].old_off = off; /* keep */
                blks[bn-1].old_off = soff;
                /* mark instrument as having sample: use len high watermark hack not good. */
                /* We'll fix up by scanning: for each ins block with type==1, find its sample block by original soff */
            }
        }
    }

    /* rebuild pattern blocks */
    uint16_t *pat_paras = (uint16_t*)(hdr + 0x60 + doc->ord_num + (size_t)doc->ins_num*2);
    for (uint16_t p=0;p<doc->pat_num;p++) {
        wr16((uint8_t*)(pat_paras+p), 0);
        uint8_t *packed=NULL; size_t plen=0;
        if (st3_doc_encode_pattern(doc,p,&packed,&plen)!=0) goto fail;
        uint32_t blen = (uint32_t)(2+plen);
        uint8_t *pb=(uint8_t*)malloc(blen);
        if(!pb){free(packed); goto fail;}
        wr16(pb,(uint16_t)plen); memcpy(pb+2,packed,plen); free(packed);
        uint32_t old = doc->pat_ptr[p] ? (uint32_t)doc->pat_ptr[p]*16u : 0xFFFFFFFFu;
        if (blk_add(&blks,&bn,&bc,old,blen,pb)!=0){free(pb); goto fail;}
    }

    /* sort blocks by old_off for stable layout */
    for (size_t i=0;i<bn;i++) for (size_t j=i+1;j<bn;j++) if (blks[j].old_off < blks[i].old_off) { blk_t t=blks[i]; blks[i]=blks[j]; blks[j]=t; }

    size_t cap = hdrsz + 16;
    for (size_t i=0;i<bn;i++) cap += ((size_t)blks[i].len + 15) + 16;
    uint8_t *out=(uint8_t*)malloc(cap);
    if(!out) goto fail;
    memcpy(out,hdr,hdrsz);
    size_t n=hdrsz;

    /* record new paras by original offset */
    typedef struct { uint32_t old_off; uint16_t para; } pm_t;
    pm_t *pm=(pm_t*)malloc(bn*sizeof(pm_t));
    if(!pm){free(out); goto fail;}
    for (size_t i=0;i<bn;i++) {
        size_t align=(16-(n%16))%16; for(size_t k=0;k<align;k++) out[n+k]=0; n+=align;
        pm[i].old_off=blks[i].old_off; pm[i].para=(uint16_t)(n/16);
        if (n+blks[i].len>cap){cap=(n+blks[i].len)*2; uint8_t*no=(uint8_t*)realloc(out,cap); if(!no){free(pm);free(out);goto fail;} out=no;}
        memcpy(out+n, blks[i].data, blks[i].len);
        n += blks[i].len;
    }

    /* patch instrument paras */
    for (uint16_t i=0;i<doc->ins_num;i++) {
        uint16_t para=doc->ins_ptr[i]; uint16_t npara=0;
        if (para) {
            uint32_t o=(uint32_t)para*16u;
            for(size_t j=0;j<bn;j++) if(pm[j].old_off==o){ npara=pm[j].para; break; }
        }
        wr16(out + 0x60 + doc->ord_num + (size_t)i*2, npara);
        /* patch sample pointer inside instrument block */
        if (npara) {
            size_t ioff = (size_t)npara*16u;
            if (ioff+80 <= n && out[ioff]==1) {
                uint32_t smem = ((uint32_t)out[ioff+13]<<16) | rd16(out+ioff+14);
                uint32_t soff_old = smem<<4;
                uint16_t spara=0;
                for(size_t j=0;j<bn;j++) if(pm[j].old_off==soff_old){ spara=pm[j].para; break; }
                if (spara) { wr16(out+ioff+14, spara); out[ioff+13]=0; }
            }
        }
    }
    /* patch pattern paras */
    for (uint16_t p=0;p<doc->pat_num;p++) {
        uint16_t para=doc->pat_ptr[p]; uint16_t npara=0;
        uint32_t o = para ? (uint32_t)para*16u : 0xFFFFFFFFu;
        for(size_t j=0;j<bn;j++) if(pm[j].old_off==o){ npara=pm[j].para; break; }
        wr16(out + 0x60 + doc->ord_num + (size_t)doc->ins_num*2 + (size_t)p*2, npara);
    }

    free(pm);
    for(size_t i=0;i<bn;i++) free(blks[i].data);
    free(blks); free(hdr);
    free(doc->data); doc->data=out; doc->len=n;
    return 0;
fail:
    if(blks){for(size_t i=0;i<bn;i++) free(blks[i].data); free(blks);}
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
    snprintf(doc->path, sizeof(doc->path), "%s", path);
    doc->dirty = false;
    return 0;
}

const char *st3_doc_instrument_name(const st3_doc_t *doc, int ins1) {
    static char buf[29];
    buf[0] = 0;
    if (!doc || ins1 < 1 || ins1 > doc->ins_num) return buf;
    uint16_t pp = doc->ins_ptr[ins1 - 1];
    size_t off = (size_t)pp * 16u;
    if (off + 0x30 + 28 > doc->len) return buf;
    memcpy(buf, doc->data + off + 0x30, 28);
    buf[28] = 0;
    return buf;
}

int st3_doc_instrument_type(const st3_doc_t *doc, int ins1) {
    if (!doc || ins1 < 1 || ins1 > doc->ins_num) return -1;
    uint16_t pp = doc->ins_ptr[ins1 - 1];
    size_t off = (size_t)pp * 16u;
    if (off >= doc->len) return -1;
    return doc->data[off];
}

int st3_doc_set_instrument_name(st3_doc_t *doc, int ins1, const char *name) {
    if (!doc || !doc->data || ins1 < 1 || ins1 > doc->ins_num) return -1;
    uint16_t pp = doc->ins_ptr[ins1 - 1];
    size_t off = (size_t)pp * 16u;
    if (off + 0x30 + 28 > doc->len) return -1;
    memset(doc->data + off + 0x30, 0, 28);
    if (name) {
        size_t n = strlen(name); if (n > 28) n = 28;
        memcpy(doc->data + off + 0x30, name, n);
    }
    doc->dirty = true;
    return 0;
}

int st3_doc_set_header(st3_doc_t *doc) {
    if (!doc || !doc->data || doc->len < 0x60) return -1;
    memset(doc->data, 0, 28);
    memcpy(doc->data, doc->name, 28);
    doc->data[0x30]=doc->global_vol; doc->data[0x31]=doc->init_speed; doc->data[0x32]=doc->init_tempo; doc->data[0x33]=doc->master_vol;
    doc->dirty = true;
    return 0;
}
