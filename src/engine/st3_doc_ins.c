#include "st3_doc_internal.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const uint8_t *ins_block_const(const st3_doc_t *doc, int ins1) {
    if (!doc || !doc->data || ins1 < 1 || ins1 > doc->ins_num) return NULL;
    uint16_t pp = doc->ins_ptr[ins1 - 1];
    if (pp == 0) return NULL;
    size_t off = (size_t)pp * 16u;
    if (off + 80u > doc->len) return NULL;
    return doc->data + off;
}

static uint8_t *ins_block_mut(st3_doc_t *doc, int ins1) {
    return (uint8_t *)ins_block_const(doc, ins1);
}

static uint32_t clamp_c2spd(uint32_t c2spd) {
    if (c2spd < 1000u) return 1000u;
    if (c2spd > 65535u) return 65535u;
    return c2spd;
}

static int ensure_ins_slot(st3_doc_t *doc, int ins1) {
    if (!doc || !doc->data || ins1 < 1 || ins1 > ST3DOC_MAX_INS) return -1;
    while ((int)doc->ins_num < ins1) {
        if (st3_doc_add_instrument(doc, "") < 0) return -1;
    }
    return 0;
}

static uint8_t *get_pcm_mut(st3_doc_t *doc, int ins1, size_t *out_len) {
    if (out_len) *out_len = 0;
    const uint8_t *ib = ins_block_const(doc, ins1);
    if (!ib || ib[0] != 1) return NULL;
    uint32_t smem = ((uint32_t)ib[13] << 16) | (uint32_t)st3_rd16(ib + 14);
    if (smem == 0) return NULL;
    size_t soff = (size_t)smem * 16u;
    if (soff >= doc->len) return NULL;
    size_t avail = doc->len - soff;
    size_t slen = (size_t)st3_rd32(ib + 16);
    if (slen > avail) slen = avail;
    if (slen == 0) return NULL;
    if (out_len) *out_len = slen;
    return doc->data + soff;
}

const char *st3_doc_instrument_name(const st3_doc_t *doc, int ins1) {
    static char buf[29];
    buf[0] = 0;
    const uint8_t *ib = ins_block_const(doc, ins1);
    if (!ib) return buf;
    memcpy(buf, ib + 0x30u, 28u);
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
    uint8_t *ib = ins_block_mut(doc, ins1);
    if (!ib) return -1;
    memset(ib + 0x30u, 0, 28u);
    if (name) {
        for (size_t i = 0; i < 28u && name[i] != '\0'; i++) ib[0x30u + i] = (uint8_t)name[i];
    }
    doc->dirty = true;
    return 0;
}

int st3_doc_set_instrument_filename(st3_doc_t *doc, int ins1, const char *filename) {
    uint8_t *ib = ins_block_mut(doc, ins1);
    if (!ib) return -1;
    memset(ib + 1u, 0, 12u);
    if (filename) {
        for (size_t i = 0; i < 12u && filename[i] != '\0'; i++) {
            ib[1u + i] = (uint8_t)filename[i];
        }
    }
    doc->dirty = true;
    return 0;
}

const uint8_t *st3_doc_get_pcm_ptr(const st3_doc_t *doc, int ins1, size_t *out_len) {
    return get_pcm_mut((st3_doc_t *)doc, ins1, out_len);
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
    if (!out) return -1;
    const uint8_t *ib = ins_block_const(doc, ins1);
    if (!ib) return -1;
    memset(out, 0, sizeof(*out));
    out->type = ib[0];
    memcpy(out->filename, ib + 1u, 12u);
    out->filename[12] = '\0';
    memcpy(out->name, ib + 0x30u, 28u);
    out->name[28] = '\0';
    out->vol = ib[28];
    out->c2spd = st3_rd32(ib + 32);
    if (ib[0] == 1) {
        out->length = st3_rd32(ib + 16);
        out->lbeg = st3_rd32(ib + 20);
        out->lend = st3_rd32(ib + 24);
        out->flags = ib[31];
    } else if (ib[0] >= 2) {
        memcpy(out->adlib, ib + 16, 12);
    }
    return 0;
}

int st3_doc_set_instrument_params(st3_doc_t *doc, int ins1, uint8_t vol, uint32_t c2spd,
                                  uint32_t lbeg, uint32_t lend, uint8_t flags) {
    uint8_t *ib = ins_block_mut(doc, ins1);
    if (!ib) return -1;
    if (vol > 64u) vol = 64u;
    c2spd = clamp_c2spd(c2spd);
    ib[28] = vol;
    st3_wr32(ib + 32, c2spd);
    if (ib[0] == 1) {
        uint32_t len = st3_rd32(ib + 16);
        if (lend > len) lend = len;
        if (lbeg > lend) lbeg = lend;
        st3_wr32(ib + 20, lbeg);
        st3_wr32(ib + 24, lend);
        ib[31] = (uint8_t)((ib[31] & ~1u) | (flags & 1u));
    }
    doc->dirty = true;
    return 0;
}

int st3_doc_clear_instrument(st3_doc_t *doc, int ins1) {
    if (!doc || !doc->data || ins1 < 1 || ins1 > doc->ins_num) return -1;
    uint8_t *ib = ins_block_mut(doc, ins1);
    if (ib) memset(ib, 0, 80u);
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
    uint8_t *ib = ins_block_mut(doc, ins1);
    if (!ib) return -1;
    memset(ib, 0, 80u);
    ib[0] = 2;
    memcpy(ib + 16, default_patch, 12);
    ib[28] = 64;
    st3_wr32(ib + 32, 8363u);
    for (size_t i = 0; i < 28u && final_name[i] != '\0'; i++) {
        ib[0x30u + i] = (uint8_t)final_name[i];
    }
    memcpy(ib + 0x4Cu, "SCRI", 4);
    if (st3_doc_write_back(doc) != 0) return -1;
    doc->dirty = true;
    return 0;
}

int st3_doc_set_adlib_bytes(st3_doc_t *doc, int ins1, const uint8_t d00_d0b[12]) {
    if (!d00_d0b) return -1;
    uint8_t *ib = ins_block_mut(doc, ins1);
    if (!ib || ib[0] < 2) return -1;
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
    st3_wr16(ib + 14, (uint16_t)(smp_para & 0xFFFFu));
    st3_wr32(ib + 16, (uint32_t)len);
    st3_wr32(ib + 20, 0u);
    st3_wr32(ib + 24, (uint32_t)len);
    ib[28] = 64u;
    ib[31] = 0u;
    st3_wr32(ib + 32, c2spd);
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

typedef struct {
    uint16_t channels;
    uint16_t bits;
    uint32_t sample_rate;
    const uint8_t *data_ptr;
    size_t data_len;
} wav_info_t;

static bool parse_wav_chunks(const uint8_t *buf, size_t len, bool require_data_bytes, wav_info_t *out) {
    if (!buf || !out || len < 12u ||
        memcmp(buf, "RIFF", 4) != 0 || memcmp(buf + 8, "WAVE", 4) != 0) {
        return false;
    }
    bool have_fmt = false, have_data = false;
    uint16_t audio_fmt = 0, channels = 0, bits = 0;
    uint32_t sample_rate = 8363u;
    const uint8_t *data_ptr = NULL;
    size_t data_len = 0;

    size_t pos = 12u;
    while (pos + 8u <= len) {
        const uint8_t *cid = buf + pos;
        uint32_t csz = st3_rd32(buf + pos + 4u);
        pos += 8u;
        if (require_data_bytes && (size_t)csz > len - pos) break;
        if (memcmp(cid, "fmt ", 4) == 0 && csz >= 16u && pos + 16u <= len) {
            audio_fmt = st3_rd16(buf + pos);
            channels = st3_rd16(buf + pos + 2u);
            sample_rate = st3_rd32(buf + pos + 4u);
            bits = st3_rd16(buf + pos + 14u);
            have_fmt = true;
        } else if (memcmp(cid, "data", 4) == 0) {
            data_ptr = buf + pos;
            data_len = (size_t)csz;
            have_data = true;
            if (!require_data_bytes) break;
        }
        size_t step = (size_t)csz + ((size_t)csz & 1u);
        if (step > len - pos) break;
        pos += step;
    }

    if (!have_fmt || !have_data || audio_fmt != 1 ||
        (channels != 1 && channels != 2) || (bits != 8 && bits != 16)) {
        return false;
    }
    out->channels = channels;
    out->bits = bits;
    out->sample_rate = sample_rate;
    out->data_ptr = data_ptr;
    out->data_len = data_len;
    return true;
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
        out->c2spd = st3_rd32(buf + 32);
        out->length = st3_rd32(buf + 16);
        out->lbeg = st3_rd32(buf + 20);
        out->lend = st3_rd32(buf + 24);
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
        out->c2spd = st3_rd32(buf + 32);
        return 0;
    }
    wav_info_t wi;
    if (nread >= 44u && parse_wav_chunks(buf, nread, false, &wi)) {
        uint32_t bps = (uint32_t)(wi.bits / 8u) * (uint32_t)wi.channels;
        uint32_t frames = bps ? ((uint32_t)wi.data_len / bps) : 0u;
        if (frames > 64000u) frames = 64000u;
        out->has_header = true;
        out->type = 1u;
        strcpy(out->format, "WAV");
        out->vol = 64u;
        out->c2spd = clamp_c2spd(wi.sample_rate);
        out->length = frames;
        return 0;
    }

    out->has_header = false;
    out->type = 1u;
    strcpy(out->format, "RAW");
    out->vol = 64u;
    out->c2spd = 8363u;
    out->length = (sz > 64000L) ? 64000u : (uint32_t)sz;
    return 0;
}

static int load_scrs_sample(st3_doc_t *doc, int ins1, const uint8_t *buf, size_t flen, const char *base) {
    uint32_t smem = ((uint32_t)buf[13] << 16) | (uint32_t)st3_rd16(buf + 14);
    size_t soff = (smem != 0 && (size_t)smem * 16u >= 80u && (size_t)smem * 16u < flen)
                ? (size_t)smem * 16u : 80u;
    size_t avail = flen - soff;
    uint32_t raw_len = st3_rd32(buf + 16);
    uint32_t lbeg = st3_rd32(buf + 20);
    uint32_t lend = st3_rd32(buf + 24);
    uint8_t vol = buf[28] > 64u ? 64u : buf[28];
    uint8_t sflags = buf[31];
    uint32_t c2spd = clamp_c2spd(st3_rd32(buf + 32));
    bool is16 = (sflags & 4u) != 0;
    bool is_st = (sflags & 2u) != 0;
    size_t bpc = is16 ? 2u : 1u;
    size_t denom = bpc * (is_st ? 2u : 1u);
    size_t max_frames = avail / denom;
    size_t frames = raw_len;
    if (frames > max_frames) frames = max_frames;
    if (frames > 64000u) frames = 64000u;
    if (frames == 0) return -1;

    uint8_t *pcm = (uint8_t *)malloc(frames);
    if (!pcm) return -1;
    const uint8_t *src = buf + soff;
    size_t r_off = (is_st && (size_t)raw_len <= max_frames) ? ((size_t)raw_len * bpc) : (frames * bpc);
    for (size_t i = 0; i < frames; i++) {
        if (!is16) {
            if (!is_st) pcm[i] = src[i];
            else pcm[i] = (uint8_t)(((unsigned)src[i] + (unsigned)src[r_off + i]) / 2u);
        } else {
            if (!is_st) {
                pcm[i] = (uint8_t)((st3_rd16(src + i * 2u) >> 8) ^ 0x80u);
            } else {
                int32_t l = (int16_t)st3_rd16(src + i * 2u);
                int32_t r = (int16_t)st3_rd16(src + r_off + i * 2u);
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
    if (rc == 0) {
        st3_doc_set_instrument_params(doc, ins1, vol, c2spd, lbeg, lend, sflags & 1u);
        st3_doc_set_instrument_filename(doc, ins1, fname[0] ? fname : base);
    }
    return rc;
}

static int load_scri_sample(st3_doc_t *doc, int ins1, const uint8_t *buf) {
    if (ensure_ins_slot(doc, ins1) != 0) return -1;
    uint8_t *ib = ins_block_mut(doc, ins1);
    if (!ib) return -1;
    memcpy(ib, buf, 80u);
    ib[13u] = 0;
    ib[14u] = 0;
    ib[15u] = 0;
    memcpy(ib + 0x4Cu, "SCRI", 4);
    if (st3_doc_write_back(doc) != 0) return -1;
    doc->dirty = true;
    return 0;
}

static int load_wav_sample(st3_doc_t *doc, int ins1, const wav_info_t *wi, const char *base) {
    size_t bps = (size_t)(wi->bits / 8u) * (size_t)wi->channels;
    size_t frames = wi->data_len / bps;
    if (frames == 0) return -1;
    if (frames > 64000u) frames = 64000u;

    uint8_t *pcm = (uint8_t *)malloc(frames);
    if (!pcm) return -1;
    for (size_t i = 0; i < frames; i++) {
        const uint8_t *sp = wi->data_ptr + i * bps;
        if (wi->bits == 8) {
            if (wi->channels == 1) pcm[i] = sp[0];
            else pcm[i] = (uint8_t)(((unsigned)sp[0] + (unsigned)sp[1]) / 2u);
        } else {
            if (wi->channels == 1) {
                pcm[i] = (uint8_t)((st3_rd16(sp) >> 8) ^ 0x80u);
            } else {
                int32_t l = (int16_t)st3_rd16(sp);
                int32_t r = (int16_t)st3_rd16(sp + 2u);
                int32_t avg = (l + r) / 2;
                pcm[i] = (uint8_t)((((uint32_t)(uint16_t)(int16_t)avg) >> 8) ^ 0x80u);
            }
        }
    }
    int rc = st3_doc_load_pcm_mem(doc, ins1, pcm, frames, wi->sample_rate, base);
    free(pcm);
    return rc;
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
    int rc = -1;
    wav_info_t wi;

    if (flen >= 80u && memcmp(buf + 0x4Cu, "SCRS", 4) == 0 && buf[0] == 1u) {
        rc = load_scrs_sample(doc, ins1, buf, flen, base);
    } else if (flen >= 80u && memcmp(buf + 0x4Cu, "SCRI", 4) == 0 && buf[0] >= 2u && buf[0] <= 7u) {
        rc = load_scri_sample(doc, ins1, buf);
    } else if (flen >= 12u && memcmp(buf, "RIFF", 4) == 0 && memcmp(buf + 8, "WAVE", 4) == 0) {
        if (parse_wav_chunks(buf, flen, true, &wi)) {
            rc = load_wav_sample(doc, ins1, &wi, base);
        }
    } else {
        /* Fallback: raw signed 8-bit .smp */
        size_t frames = flen > 64000u ? 64000u : flen;
        uint8_t *pcm = (uint8_t *)malloc(frames);
        if (pcm) {
            for (size_t i = 0; i < frames; i++) pcm[i] = (uint8_t)(buf[i] ^ 0x80u);
            rc = st3_doc_load_pcm_mem(doc, ins1, pcm, frames, 8363u, base);
            free(pcm);
        }
    }
    free(buf);
    return rc;
}

int st3_doc_save_sample_file(const st3_doc_t *doc, int ins1, const char *path, bool with_header) {
    if (!doc || !doc->data || !path || !path[0] || ins1 < 1 || ins1 > doc->ins_num) return -1;
    st3_ins_info_t info;
    if (st3_doc_get_instrument(doc, ins1, &info) != 0 || info.type == 0) return -1;

    if (with_header && info.type >= 2u && info.type <= 7u) {
        const uint8_t *ib = ins_block_const(doc, ins1);
        if (!ib) return -1;
        uint8_t hdr[80];
        memcpy(hdr, ib, 80u);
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
        st3_wr16(hdr + 14, 5u); /* offset 80 */
        st3_wr32(hdr + 16, (uint32_t)pcm_len);
        st3_wr32(hdr + 20, info.lbeg <= pcm_len ? info.lbeg : (uint32_t)pcm_len);
        st3_wr32(hdr + 24, info.lend <= pcm_len ? info.lend : (uint32_t)pcm_len);
        hdr[28] = info.vol;
        hdr[31] = info.flags & 1u;
        st3_wr32(hdr + 32, info.c2spd);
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
    uint8_t *ib = ins_block_mut(doc, ins1);
    if (!ib || ib[0] != 1u || (ib[31] & 1u) == 0) return -1;
    uint32_t len = st3_rd32(ib + 16);
    uint32_t lend = st3_rd32(ib + 24);
    if (lend == 0 || lend >= len) return -1;
    st3_wr32(ib + 16, lend);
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
