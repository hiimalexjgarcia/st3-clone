#include "engine/st3_doc.h"
#include "engine/st3_engine.h"

#include <SDL2/SDL.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
static int make_temp_wav_path(char out_path[260]) {
    char dir[MAX_PATH];
    DWORD n = GetTempPathA((DWORD)sizeof(dir), dir);
    if (n == 0 || n >= (DWORD)sizeof(dir)) return -1;
    if (GetTempFileNameA(dir, "swv", 0, out_path) == 0) return -1;
    return 0;
}
#else
#include <unistd.h>
static int make_temp_wav_path(char out_path[260]) {
    strcpy(out_path, "/tmp/st3-eng-wav-XXXXXX");
    int fd = mkstemp(out_path);
    if (fd < 0) return -1;
    close(fd);
    return 0;
}
#endif

static int check(int cond, const char *msg) {
    if (!cond) {
        fprintf(stderr, "FAIL: %s (last_err=%s)\n", msg, st3_engine_last_error());
        return 1;
    }
    return 0;
}

static int build_fx_doc(st3_doc_t *doc, int num_pats) {
    if (st3_doc_new_empty(doc) != 0) return -1;
    uint8_t sine[64];
    for (int i = 0; i < 64; i++) {
        int v = (i < 32) ? (128 + i * 3) : (128 + (63 - i) * 3 - 96);
        sine[i] = (uint8_t)v;
    }
    if (st3_doc_load_pcm_mem(doc, 1, sine, sizeof(sine), 8363u, "Sine") != 0) return -1;
    if (st3_doc_set_instrument_params(doc, 1, 64, 8363u, 0, 64, 1) != 0) return -1;
    while ((int)doc->pat_num < num_pats) {
        if (st3_doc_add_pattern(doc) < 0) return -1;
    }
    return 0;
}

static int load_and_start_fx(st3_doc_t *doc) {
    if (st3_doc_write_back(doc) != 0) return -1;
    if (st3_engine_load_s3m_mem(doc->data, doc->len) != 0) return -1;
    st3_engine_play_at(0, 0);
    return 0;
}

static int render_peak_chunks(int16_t *pcm, int total_frames) {
    int peak = 0;
    while (total_frames > 0) {
        int n = total_frames > 256 ? 256 : total_frames;
        st3_engine_lock();
        st3_engine_render(pcm, n);
        st3_engine_unlock();
        for (int i = 0; i < n * 2; i++) {
            int v = pcm[i] < 0 ? -pcm[i] : pcm[i];
            if (v > peak) peak = v;
        }
        total_frames -= n;
    }
    return peak;
}

static int render_span_chunks(int16_t *pcm, int total_frames) {
    int min_l = 32767, max_l = -32768;
    int min_r = 32767, max_r = -32768;
    while (total_frames > 0) {
        int n = total_frames > 256 ? 256 : total_frames;
        st3_engine_lock();
        st3_engine_render(pcm, n);
        st3_engine_unlock();
        for (int i = 0; i < n; i++) {
            int l = pcm[i * 2];
            int r = pcm[i * 2 + 1];
            if (l < min_l) min_l = l;
            if (l > max_l) max_l = l;
            if (r < min_r) min_r = r;
            if (r > max_r) max_r = r;
        }
        total_frames -= n;
    }
    int span_l = max_l - min_l;
    int span_r = max_r - min_r;
    return span_l > span_r ? span_l : span_r;
}

static int test_s3m_effects_parity(int16_t *pcm) {
    st3_engine_state_t st;
    if (check(st3_engine_init(44100, 1024, 0) == 0, "fx init GUS")) return 1;

    /* 10a. Axx / Txx / Vxx */
    {
        st3_doc_t doc;
        if (check(build_fx_doc(&doc, 1) == 0, "fx ATV doc")) return 1;
        st3_cell_t *c0 = st3_doc_cell(&doc, 0, 0, 0);
        st3_cell_t *c1 = st3_doc_cell(&doc, 0, 0, 1);
        st3_cell_t *c2 = st3_doc_cell(&doc, 0, 0, 2);
        c0->cmd = 1; c0->info = 0x03; /* A03 */
        c1->cmd = 20; c1->info = 0x96; /* T96 (150 BPM) */
        c2->cmd = 22; c2->info = 0x20; /* V20 (32) */
        if (check(load_and_start_fx(&doc) == 0, "fx ATV start")) { st3_doc_free(&doc); return 1; }
        st3_doc_free(&doc);
        (void)render_peak_chunks(pcm, 1024);
        st3_engine_get_state(&st);
        if (check(st.speed == 3 && st.tempo == 150 && st.global_volume == 32, "A03/T96/V20 state")) return 1;

        /* Vxx applies on tick > 0 in ST3.21 (sotherjmp) and affects subsequent note triggers */
        if (check(build_fx_doc(&doc, 1) == 0, "fx V00 doc")) return 1;
        st3_cell_t *v0 = st3_doc_cell(&doc, 0, 0, 0);
        st3_cell_t *v1 = st3_doc_cell(&doc, 0, 0, 1);
        st3_cell_t *n = st3_doc_cell(&doc, 0, 1, 0);
        v0->cmd = 1; v0->info = 0x02; /* A02 */
        v1->cmd = 22; v1->info = 0x00; /* V00 */
        n->note = 0x40; n->ins = 1; n->vol = 64;
        if (check(load_and_start_fx(&doc) == 0, "fx V00 start")) { st3_doc_free(&doc); return 1; }
        st3_doc_free(&doc);
        /* song.np_row advances before row 1's donotes(), so wait for st.row >= 2
         * to guarantee row 1 triggered 1+ tick earlier and settled past the GUS 1->0 ramp */
        for (int i = 0; i < 60; i++) {
            (void)render_peak_chunks(pcm, 256);
            st3_engine_get_state(&st);
            if (st.row >= 2) break;
        }
        if (check(st.row >= 2 && st.global_volume == 0, "V00 reached row 2 with global_volume 0")) return 1;
        if (check(render_peak_chunks(pcm, 2048) <= 2, "V00 silences subsequent note")) return 1;

        if (check(build_fx_doc(&doc, 1) == 0, "fx V40 doc")) return 1;
        v0 = st3_doc_cell(&doc, 0, 0, 0);
        v1 = st3_doc_cell(&doc, 0, 0, 1);
        n = st3_doc_cell(&doc, 0, 1, 0);
        v0->cmd = 1; v0->info = 0x02; /* A02 */
        v1->cmd = 22; v1->info = 0x40; /* V40 */
        n->note = 0x40; n->ins = 1; n->vol = 64;
        if (check(load_and_start_fx(&doc) == 0, "fx V40 start")) { st3_doc_free(&doc); return 1; }
        st3_doc_free(&doc);
        for (int i = 0; i < 60; i++) {
            (void)render_peak_chunks(pcm, 256);
            st3_engine_get_state(&st);
            if (st.row >= 2) break;
        }
        if (check(st.row >= 2 && st.global_volume == 64, "V40 reached row 2 with global_volume 64")) return 1;
        if (check(render_peak_chunks(pcm, 2048) > 100, "V40 renders subsequent note loud")) return 1;
    }

    /* 10b. Cxx BCD pattern break */
    {
        st3_doc_t doc;
        if (check(build_fx_doc(&doc, 2) == 0, "fx Cxx doc")) return 1;
        doc.ord_num = 3;
        doc.orders[0] = 0; doc.orders[1] = 1; doc.orders[2] = 255;
        st3_doc_cell(&doc, 0, 0, 0)->cmd = 1;  st3_doc_cell(&doc, 0, 0, 0)->info = 0x01; /* A01 */
        st3_doc_cell(&doc, 0, 0, 1)->cmd = 3;  st3_doc_cell(&doc, 0, 0, 1)->info = 0x12; /* C12 (BCD 12) */
        if (check(load_and_start_fx(&doc) == 0, "fx Cxx start")) { st3_doc_free(&doc); return 1; }
        st3_doc_free(&doc);
        bool hit_pat1 = false;
        int first_row = -1;
        for (int i = 0; i < 100; i++) {
            (void)render_peak_chunks(pcm, 256);
            st3_engine_get_state(&st);
            if (st.pattern == 1) { hit_pat1 = true; first_row = st.row; break; }
        }
        if (check(hit_pat1 && st.order == 1 && first_row == 12, "C12 breaks to row 12 decimal")) return 1;
    }

    /* 10c. Bxx order jump */
    {
        st3_doc_t doc;
        if (check(build_fx_doc(&doc, 3) == 0, "fx Bxx doc")) return 1;
        doc.ord_num = 4;
        doc.orders[0] = 0; doc.orders[1] = 1; doc.orders[2] = 2; doc.orders[3] = 255;
        st3_doc_cell(&doc, 0, 0, 0)->cmd = 1; st3_doc_cell(&doc, 0, 0, 0)->info = 0x01; /* A01 */
        st3_doc_cell(&doc, 0, 0, 1)->cmd = 2; st3_doc_cell(&doc, 0, 0, 1)->info = 0x02; /* B02 */
        if (check(load_and_start_fx(&doc) == 0, "fx Bxx start")) { st3_doc_free(&doc); return 1; }
        st3_doc_free(&doc);
        bool jumped = false;
        for (int i = 0; i < 100; i++) {
            (void)render_peak_chunks(pcm, 256);
            st3_engine_get_state(&st);
            if (st.order != 0 || st.pattern != 0) { jumped = true; break; }
        }
        if (check(jumped && st.order == 2 && st.pattern == 2, "B02 jumps to order 2 pat 2")) return 1;
    }

    /* 10d. SCx note cut & D0x volume slide down */
    {
        st3_doc_t doc;
        if (check(build_fx_doc(&doc, 1) == 0, "fx SC1 doc")) return 1;
        st3_cell_t *r0 = st3_doc_cell(&doc, 0, 0, 0);
        r0->note = 0x40; r0->ins = 1; r0->vol = 64; r0->cmd = 1; r0->info = 0x06;
        st3_cell_t *r1 = st3_doc_cell(&doc, 0, 1, 0);
        r1->cmd = 19; r1->info = 0xC1; /* SC1 */
        if (check(load_and_start_fx(&doc) == 0, "fx SC1 start")) { st3_doc_free(&doc); return 1; }
        st3_doc_free(&doc);
        int row0_span = render_span_chunks(pcm, 1024);
        if (check(row0_span > 500, "SC1 oscillating on row 0")) return 1;
        for (int i = 0; i < 80; i++) {
            (void)render_peak_chunks(pcm, 256);
            st3_engine_get_state(&st);
            if (st.row >= 2) break;
        }
        if (check(render_span_chunks(pcm, 2048) <= 4, "SC1 stops oscillation after row 1 cut")) return 1;

        if (check(build_fx_doc(&doc, 1) == 0, "fx D0F doc")) return 1;
        r0 = st3_doc_cell(&doc, 0, 0, 0);
        r0->note = 0x40; r0->ins = 1; r0->vol = 64; r0->cmd = 4; r0->info = 0x0F; /* D0F */
        if (check(load_and_start_fx(&doc) == 0, "fx D0F start")) { st3_doc_free(&doc); return 1; }
        st3_doc_free(&doc);
        int tick0_peak = render_peak_chunks(pcm, 512);
        if (check(tick0_peak > 500, "D0F loud on tick 0")) return 1;
        for (int i = 0; i < 60; i++) {
            (void)render_peak_chunks(pcm, 256);
            st3_engine_get_state(&st);
            if (st.row >= 1) break;
        }
        if (check(render_peak_chunks(pcm, 2048) <= 2, "D0F slid volume to silence by row 1")) return 1;
    }

    /* 10e. SBx pattern loop */
    {
        st3_doc_t doc;
        if (check(build_fx_doc(&doc, 1) == 0, "fx SBx doc")) return 1;
        st3_doc_cell(&doc, 0, 0, 0)->cmd = 1;  st3_doc_cell(&doc, 0, 0, 0)->info = 0x01; /* A01 */
        st3_doc_cell(&doc, 0, 2, 0)->cmd = 19; st3_doc_cell(&doc, 0, 2, 0)->info = 0xB0; /* SB0 */
        st3_doc_cell(&doc, 0, 4, 0)->cmd = 19; st3_doc_cell(&doc, 0, 4, 0)->info = 0xB2; /* SB2 */
        if (check(load_and_start_fx(&doc) == 0, "fx SBx start")) { st3_doc_free(&doc); return 1; }
        st3_doc_free(&doc);
        int prev_row = -1;
        int visits_row2 = 0;
        for (int i = 0; i < 200; i++) {
            (void)render_peak_chunks(pcm, 256);
            st3_engine_get_state(&st);
            if (prev_row != 2 && st.row == 2) visits_row2++;
            prev_row = st.row;
            if (st.row >= 6) break;
        }
        if (check(visits_row2 == 3, "SB2 loops row 2..4 three times total")) return 1;
    }

    /* 10f. SDx note delay */
    {
        st3_doc_t doc;
        if (check(build_fx_doc(&doc, 1) == 0, "fx SD3 doc")) return 1;
        st3_cell_t *r0 = st3_doc_cell(&doc, 0, 0, 0);
        r0->note = 0x40; r0->ins = 1; r0->vol = 64; r0->cmd = 19; r0->info = 0xD3; /* SD3 */
        st3_doc_cell(&doc, 0, 0, 1)->cmd = 1; st3_doc_cell(&doc, 0, 0, 1)->info = 0x06; /* A06 */
        if (check(load_and_start_fx(&doc) == 0, "fx SD3 start")) { st3_doc_free(&doc); return 1; }
        st3_doc_free(&doc);
        int early_peak = render_peak_chunks(pcm, 1200);
        int late_peak = render_peak_chunks(pcm, 3000);
        if (check(early_peak <= 2, "SD3 silent before tick 3")) return 1;
        if (check(late_peak > 500, "SD3 triggers loud at tick 3")) return 1;
    }

    /* 10g. Exx / Fxx / EFx / FFx / EEx / FEx pitch slides */
    {
        st3_engine_telemetry_t tel;
        st3_doc_t doc;
        if (check(build_fx_doc(&doc, 1) == 0, "fx Exx/Fxx doc")) return 1;
        st3_cell_t *r0 = st3_doc_cell(&doc, 0, 0, 0);
        r0->note = 0x40; r0->ins = 1; r0->vol = 64; r0->cmd = 1; r0->info = 0x06; /* A06 */
        st3_cell_t *r1 = st3_doc_cell(&doc, 0, 1, 0);
        r1->cmd = 5; r1->info = 0x10; /* E10 down */
        st3_cell_t *r2 = st3_doc_cell(&doc, 0, 2, 0);
        r2->cmd = 6; r2->info = 0x20; /* F20 up */
        st3_cell_t *r3 = st3_doc_cell(&doc, 0, 3, 0);
        r3->cmd = 5; r3->info = 0xF4; /* EF4 fine down */
        st3_cell_t *r4 = st3_doc_cell(&doc, 0, 4, 0);
        r4->cmd = 6; r4->info = 0xF4; /* FF4 fine up */
        st3_cell_t *r5 = st3_doc_cell(&doc, 0, 5, 0);
        r5->cmd = 5; r5->info = 0xE8; /* EE8 extra fine down */
        st3_cell_t *r6 = st3_doc_cell(&doc, 0, 6, 0);
        r6->cmd = 6; r6->info = 0xE8; /* FE8 extra fine up */
        if (check(load_and_start_fx(&doc) == 0, "fx Exx/Fxx start")) { st3_doc_free(&doc); return 1; }
        st3_doc_free(&doc);
        (void)render_peak_chunks(pcm, 512);
        st3_engine_get_telemetry(&tel);
        uint16_t p0 = tel.ch[0].period;
        for (int i = 0; i < 60; i++) { (void)render_peak_chunks(pcm, 256); st3_engine_get_state(&st); if (st.row >= 2) break; }
        st3_engine_get_telemetry(&tel);
        uint16_t p_after_e = tel.ch[0].period;
        if (check(p0 > 0 && p_after_e > p0, "E10 increases period (lowers pitch)")) return 1;
        for (int i = 0; i < 60; i++) { (void)render_peak_chunks(pcm, 256); st3_engine_get_state(&st); if (st.row >= 3) break; }
        st3_engine_get_telemetry(&tel);
        uint16_t p_after_f = tel.ch[0].period;
        if (check(p_after_f < p_after_e, "F20 decreases period (raises pitch)")) return 1;
        for (int i = 0; i < 60; i++) { (void)render_peak_chunks(pcm, 256); st3_engine_get_state(&st); if (st.row >= 4) break; }
        st3_engine_get_telemetry(&tel);
        uint16_t p_after_ef = tel.ch[0].period;
        if (check(p_after_ef > p_after_f, "EF4 fine slide down increases period")) return 1;
        for (int i = 0; i < 60; i++) { (void)render_peak_chunks(pcm, 256); st3_engine_get_state(&st); if (st.row >= 5) break; }
        st3_engine_get_telemetry(&tel);
        uint16_t p_after_ff = tel.ch[0].period;
        if (check(p_after_ff < p_after_ef, "FF4 fine slide up decreases period")) return 1;
        for (int i = 0; i < 60; i++) { (void)render_peak_chunks(pcm, 256); st3_engine_get_state(&st); if (st.row >= 6) break; }
        st3_engine_get_telemetry(&tel);
        uint16_t p_after_ee = tel.ch[0].period;
        if (check(p_after_ee > p_after_ff, "EE8 extra-fine slide down increases period")) return 1;
        for (int i = 0; i < 60; i++) { (void)render_peak_chunks(pcm, 256); st3_engine_get_state(&st); if (st.row >= 7) break; }
        st3_engine_get_telemetry(&tel);
        if (check(tel.ch[0].period < p_after_ee, "FE8 extra-fine slide up decreases period")) return 1;
    }

    /* 10h. Gxx tone portamento, Lxy dual porta+volslide */
    {
        st3_engine_telemetry_t tel;
        st3_doc_t doc;
        if (check(build_fx_doc(&doc, 1) == 0, "fx Gxx/Lxy doc")) return 1;
        st3_cell_t *r0 = st3_doc_cell(&doc, 0, 0, 0);
        r0->note = 0x40; r0->ins = 1; r0->vol = 64; r0->cmd = 1; r0->info = 0x06;
        st3_cell_t *r1 = st3_doc_cell(&doc, 0, 1, 0);
        r1->note = 0x50; r1->cmd = 7; r1->info = 0x10; /* G10 up toward C-5 */
        st3_cell_t *r2 = st3_doc_cell(&doc, 0, 2, 0);
        r2->cmd = 12; r2->info = 0x04; /* L04 continue porta + vol down */
        if (check(load_and_start_fx(&doc) == 0, "fx Gxx/Lxy start")) { st3_doc_free(&doc); return 1; }
        st3_doc_free(&doc);
        (void)render_peak_chunks(pcm, 512);
        st3_engine_get_telemetry(&tel);
        uint16_t p0 = tel.ch[0].period;
        for (int i = 0; i < 60; i++) { (void)render_peak_chunks(pcm, 256); st3_engine_get_state(&st); if (st.row >= 2) break; }
        st3_engine_get_telemetry(&tel);
        uint16_t p1 = tel.ch[0].period;
        if (check(p1 < p0 && p1 > (uint16_t)(p0 / 2), "G10 slides toward target period")) return 1;
        for (int i = 0; i < 60; i++) { (void)render_peak_chunks(pcm, 256); st3_engine_get_state(&st); if (st.row >= 3) break; }
        st3_engine_get_telemetry(&tel);
        if (check(tel.ch[0].period < p1 && tel.ch[0].vol < 64, "L04 continues porta and slides vol down")) return 1;
    }

    /* 10i. Hxy vibrato, Kxy dual vib+volslide, Uxx fine vibrato */
    {
        st3_engine_telemetry_t tel;
        st3_doc_t doc;
        if (check(build_fx_doc(&doc, 1) == 0, "fx H/K/U doc")) return 1;
        st3_cell_t *r0 = st3_doc_cell(&doc, 0, 0, 0);
        r0->note = 0x40; r0->ins = 1; r0->vol = 64; r0->cmd = 8; r0->info = 0x8F; /* H8F */
        st3_doc_cell(&doc, 0, 0, 1)->cmd = 1; st3_doc_cell(&doc, 0, 0, 1)->info = 0x06;
        st3_cell_t *r1 = st3_doc_cell(&doc, 0, 1, 0);
        r1->cmd = 11; r1->info = 0x04; /* K04 continue vib + vol down */
        st3_cell_t *r2 = st3_doc_cell(&doc, 0, 2, 0);
        r2->cmd = 21; r2->info = 0x8F; /* U8F fine vibrato */
        if (check(load_and_start_fx(&doc) == 0, "fx H/K/U start")) { st3_doc_free(&doc); return 1; }
        st3_doc_free(&doc);
        bool vib_changed = false;
        uint16_t org_p = 0;
        for (int i = 0; i < 60; i++) {
            (void)render_peak_chunks(pcm, 256);
            st3_engine_get_telemetry(&tel);
            if (org_p == 0) org_p = tel.ch[0].org_period;
            if (tel.ch[0].period != org_p && tel.ch[0].period > 0) vib_changed = true;
            if (tel.row >= 2) break;
        }
        if (check(vib_changed, "H8F modulates period around org_period")) return 1;
        if (check(tel.ch[0].vol < 64, "K04 slides volume down")) return 1;
        bool uvib_changed = false;
        for (int i = 0; i < 60; i++) {
            (void)render_peak_chunks(pcm, 256);
            st3_engine_get_telemetry(&tel);
            if (tel.ch[0].period != org_p && tel.ch[0].period > 0) uvib_changed = true;
            if (tel.row >= 3) break;
        }
        if (check(uvib_changed, "U8F fine vibrato modulates period")) return 1;
    }

    /* 10j. Ixy tremor, Jxy arpeggio, Qxy retrig, Rxy tremolo */
    {
        st3_engine_telemetry_t tel;
        st3_doc_t doc;
        if (check(build_fx_doc(&doc, 1) == 0, "fx I/J/Q/R doc")) return 1;
        st3_cell_t *r0 = st3_doc_cell(&doc, 0, 0, 0);
        r0->note = 0x40; r0->ins = 1; r0->vol = 64; r0->cmd = 9; r0->info = 0x11; /* I11 */
        st3_doc_cell(&doc, 0, 0, 1)->cmd = 1; st3_doc_cell(&doc, 0, 0, 1)->info = 0x06;
        if (check(load_and_start_fx(&doc) == 0, "fx I11 start")) { st3_doc_free(&doc); return 1; }
        st3_doc_free(&doc);
        bool saw_on = false, saw_off = false;
        for (int i = 0; i < 40; i++) {
            (void)render_peak_chunks(pcm, 256);
            st3_engine_get_telemetry(&tel);
            if (tel.ch[0].m_vol > 0) saw_on = true;
            else saw_off = true;
            if (tel.row >= 1) break;
        }
        if (check(saw_on && saw_off, "I11 alternates audible and silent ticks")) return 1;

        if (check(build_fx_doc(&doc, 1) == 0, "fx J37 doc")) return 1;
        r0 = st3_doc_cell(&doc, 0, 0, 0);
        r0->note = 0x40; r0->ins = 1; r0->vol = 64; r0->cmd = 10; r0->info = 0x37; /* J37 */
        st3_doc_cell(&doc, 0, 0, 1)->cmd = 1; st3_doc_cell(&doc, 0, 0, 1)->info = 0x06;
        if (check(load_and_start_fx(&doc) == 0, "fx J37 start")) { st3_doc_free(&doc); return 1; }
        st3_doc_free(&doc);
        uint32_t min_spd = 0xFFFFFFFFu, max_spd = 0;
        for (int i = 0; i < 40; i++) {
            (void)render_peak_chunks(pcm, 256);
            st3_engine_get_telemetry(&tel);
            if (tel.ch[0].speed > 0 && tel.ch[0].speed < min_spd) min_spd = tel.ch[0].speed;
            if (tel.ch[0].speed > max_spd) max_spd = tel.ch[0].speed;
            if (tel.row >= 1) break;
        }
        if (check(max_spd > min_spd, "J37 arpeggio cycles mixing speed")) return 1;

        if (check(build_fx_doc(&doc, 1) == 0, "fx Q12/R8F doc")) return 1;
        r0 = st3_doc_cell(&doc, 0, 0, 0);
        r0->note = 0x40; r0->ins = 1; r0->vol = 64; r0->cmd = 17; r0->info = 0x12; /* Q12 (-1 vol every 2 ticks) */
        st3_doc_cell(&doc, 0, 0, 1)->cmd = 1; st3_doc_cell(&doc, 0, 0, 1)->info = 0x06;
        st3_cell_t *r1 = st3_doc_cell(&doc, 0, 1, 0);
        r1->note = 0x40; r1->ins = 1; r1->vol = 48; r1->cmd = 18; r1->info = 0x8F; /* R8F tremolo */
        if (check(load_and_start_fx(&doc) == 0, "fx Q12/R8F start")) { st3_doc_free(&doc); return 1; }
        st3_doc_free(&doc);
        for (int i = 0; i < 40; i++) { (void)render_peak_chunks(pcm, 256); st3_engine_get_state(&st); if (st.row >= 1) break; }
        st3_engine_get_telemetry(&tel);
        if (check(tel.ch[0].vol < 64, "Q12 retrig steps volume down")) return 1;
        uint8_t min_mv = 255, max_mv = 0;
        for (int i = 0; i < 40; i++) {
            (void)render_peak_chunks(pcm, 256);
            st3_engine_get_telemetry(&tel);
            if (tel.ch[0].m_vol < min_mv) min_mv = tel.ch[0].m_vol;
            if (tel.ch[0].m_vol > max_mv) max_mv = tel.ch[0].m_vol;
            if (tel.row >= 2) break;
        }
        if (check(max_mv > min_mv, "R8F tremolo modulates volume")) return 1;
    }

    /* 10k. Oxx sample offset, S8x panning, SEx pattern delay, Dx0/DFy/DxF */
    {
        st3_engine_telemetry_t tel;
        st3_doc_t doc;
        if (check(st3_doc_new_empty(&doc) == 0, "fx Oxx doc")) return 1;
        uint8_t big[1024];
        for (int i = 0; i < 1024; i++) big[i] = (uint8_t)(128 + ((i & 31) < 16 ? 50 : -50));
        if (check(st3_doc_load_pcm_mem(&doc, 1, big, sizeof(big), 8363u, "Big") == 0, "fx Oxx pcm")) return 1;
        if (check(st3_doc_set_instrument_params(&doc, 1, 64, 8363u, 0, 1024, 0) == 0, "fx Oxx params")) return 1;
        st3_cell_t *r0 = st3_doc_cell(&doc, 0, 0, 0);
        r0->note = 0x40; r0->ins = 1; r0->vol = 64; r0->cmd = 15; r0->info = 0x02; /* O02 -> pos 512 */
        st3_doc_cell(&doc, 0, 0, 1)->cmd = 19; st3_doc_cell(&doc, 0, 0, 1)->info = 0x8A; /* S8A pan */
        st3_doc_cell(&doc, 0, 1, 0)->cmd = 19; st3_doc_cell(&doc, 0, 1, 0)->info = 0xE2; /* SE2 delay */
        if (check(load_and_start_fx(&doc) == 0, "fx O02/S8A start")) { st3_doc_free(&doc); return 1; }
        st3_doc_free(&doc);
        (void)render_peak_chunks(pcm, 256);
        st3_engine_get_telemetry(&tel);
        if (check(tel.ch[0].pos >= 512, "O02 starts sample at offset >= 512")) return 1;
        if (check(tel.ch[1].pan == 0x0Au, "S8A sets channel pan to 0xA")) return 1;

        /* Dx0 / DFy / DxF */
        if (check(build_fx_doc(&doc, 1) == 0, "fx D slide doc")) return 1;
        r0 = st3_doc_cell(&doc, 0, 0, 0);
        r0->note = 0x40; r0->ins = 1; r0->vol = 20; r0->cmd = 4; r0->info = 0x40; /* D40 up */
        st3_doc_cell(&doc, 0, 0, 1)->cmd = 1; st3_doc_cell(&doc, 0, 0, 1)->info = 0x06;
        st3_doc_cell(&doc, 0, 1, 0)->cmd = 4; st3_doc_cell(&doc, 0, 1, 0)->info = 0xF5; /* DF5 fine down 5 */
        st3_doc_cell(&doc, 0, 2, 0)->cmd = 4; st3_doc_cell(&doc, 0, 2, 0)->info = 0x3F; /* D3F fine up 3 */
        if (check(load_and_start_fx(&doc) == 0, "fx D slide start")) { st3_doc_free(&doc); return 1; }
        st3_doc_free(&doc);
        for (int i = 0; i < 60; i++) { (void)render_peak_chunks(pcm, 256); st3_engine_get_state(&st); if (st.row >= 1) break; }
        st3_engine_get_telemetry(&tel);
        uint8_t v_up = tel.ch[0].vol;
        if (check(v_up > 20, "D40 slides volume up")) return 1;
        for (int i = 0; i < 60; i++) { (void)render_peak_chunks(pcm, 256); st3_engine_get_state(&st); if (st.row >= 2) break; }
        st3_engine_get_telemetry(&tel);
        uint8_t v_fdn = tel.ch[0].vol;
        if (check(v_fdn == (uint8_t)(v_up - 5), "DF5 fine vol down by 5")) return 1;
        for (int i = 0; i < 60; i++) { (void)render_peak_chunks(pcm, 256); st3_engine_get_state(&st); if (st.row >= 3) break; }
        st3_engine_get_telemetry(&tel);
        if (check(tel.ch[0].vol == (uint8_t)(v_fdn + 3), "D3F fine vol up by 3")) return 1;
    }

    st3_engine_shutdown();
    return 0;
}

static int test_telemetry_and_scopes(const char *note_path, int16_t *pcm) {
    st3_engine_telemetry_t tel;

    /* GUS & SBPro PCM telemetry */
    for (int sc = 0; sc <= 1; sc++) {
        if (check(st3_engine_init(44100, 1024, sc) == 0, "tel init")) return 1;
        if (check(st3_engine_load_s3m_file(note_path) == 0, "tel load note.s3m")) return 1;
        st3_engine_play_at(0, 0);
        (void)render_peak_chunks(pcm, 1024);
        st3_engine_get_telemetry(&tel);
        if (check(tel.playing && tel.active_ch_count >= 1, "tel playing & active_ch_count")) return 1;
        int c0 = tel.active_ch_map[0];
        if (check(tel.ch[c0].vu > 0 && tel.ch[c0].ins >= 1 && tel.ch[c0].hz > 0, "tel ch vu/ins/hz")) return 1;
        bool out_nz = false, wave_nz = false, spec_nz = false;
        for (int i = 0; i < ST3_SCOPE_SAMPLES; i++) {
            if (tel.out_l[i] != 0 || tel.out_r[i] != 0) out_nz = true;
            if (tel.ch[c0].wave[i] != 0) wave_nz = true;
        }
        for (int i = 0; i < 96; i++) {
            if (tel.note_spec[i] > 0) spec_nz = true;
        }
        if (check(out_nz && wave_nz && spec_nz, "tel out/wave/note_spec non-zero")) return 1;
        st3_engine_shutdown();
    }

    /* AdLib OPL2 telemetry */
    {
        st3_doc_t doc;
        if (check(st3_doc_new_empty(&doc) == 0, "tel adlib doc")) return 1;
        if (check(st3_doc_init_adlib(&doc, 1, "TestFM") == 0, "tel init_adlib")) { st3_doc_free(&doc); return 1; }
        doc.channels[0] = 16u; /* A1 */
        st3_cell_t *r0 = st3_doc_cell(&doc, 0, 0, 0);
        r0->note = 0x40; r0->ins = 1; r0->vol = 64;
        if (check(st3_doc_write_back(&doc) == 0, "tel adlib wb")) { st3_doc_free(&doc); return 1; }
        if (check(st3_engine_init(44100, 1024, 1) == 0, "tel adlib init")) { st3_doc_free(&doc); return 1; }
        if (check(st3_engine_load_s3m_mem(doc.data, doc.len) == 0, "tel adlib load")) { st3_doc_free(&doc); return 1; }
        st3_doc_free(&doc);
        st3_engine_play_at(0, 0);
        (void)render_peak_chunks(pcm, 1024);
        st3_engine_get_telemetry(&tel);
        bool wave_nz = false;
        for (int i = 0; i < ST3_SCOPE_SAMPLES; i++) {
            if (tel.ch[0].wave[i] != 0) wave_nz = true;
        }
        if (check(tel.ch[0].is_adlib && tel.ch[0].active && tel.ch[0].vu > 0 && wave_nz,
                  "tel adlib active/vu/wave")) return 1;
        st3_engine_shutdown();
    }
    return 0;
}

static int test_playback_parity_regressions(int16_t *pcm) {
    /* 1. High-frequency hz >= 65536 (dig.c:307) regression on SBPro & GUS */
    for (int sc = 1; sc >= 0; sc--) {
        if (check(st3_engine_init(44100, 1024, sc) == 0, "hf reg init")) return 1;
        st3_doc_t doc;
        if (check(st3_doc_new_empty(&doc) == 0, "hf reg new_empty")) return 1;
        uint8_t sine[64];
        for (int i = 0; i < 64; i++) {
            int v = (i < 32) ? (128 + i * 3) : (128 + (63 - i) * 3 - 96);
            sine[i] = (uint8_t)v;
        }
        if (check(st3_doc_load_pcm_mem(&doc, 1, sine, sizeof(sine), 16312u, "HiSine") == 0, "hf reg pcm")) {
            st3_doc_free(&doc); return 1;
        }
        if (check(st3_doc_set_instrument_params(&doc, 1, 64, 16312u, 0, 64, 1) == 0, "hf reg params")) {
            st3_doc_free(&doc); return 1;
        }
        st3_cell_t *c0 = st3_doc_cell(&doc, 0, 0, 0);
        c0->note = 0x67; c0->ins = 1; c0->vol = 64; /* G-6 */
        st3_cell_t *c1 = st3_doc_cell(&doc, 0, 1, 0);
        c1->note = 0x69; c1->ins = 1; c1->vol = 64; c1->cmd = 7; c1->info = 0x01; /* A-6 G01 */
        st3_cell_t *c2 = st3_doc_cell(&doc, 0, 2, 0);
        c2->cmd = 5; c2->info = 0xE4; /* EE4 */
        st3_cell_t *c3 = st3_doc_cell(&doc, 0, 3, 0);
        c3->cmd = 5; c3->info = 0x00; /* E00 */
        if (check(load_and_start_fx(&doc) == 0, "hf reg start")) { st3_doc_free(&doc); return 1; }
        st3_doc_free(&doc);

        int peak = render_peak_chunks(pcm, 4096);
        st3_engine_telemetry_t tel;
        st3_engine_get_telemetry(&tel);
        if (check(peak > 100, "hf reg non-silent")) return 1;
        if (check((tel.ch[0].speed >> 16) < 64u, "hf reg speed no overflow")) return 1;
        st3_engine_shutdown();
    }

    /* 2. GUS defaultpan252 track-to-channel mapping regression */
    {
        if (check(st3_engine_init(44100, 1024, 0) == 0, "pan reg init GUS")) return 1;
        st3_doc_t doc;
        if (check(st3_doc_new_empty(&doc) == 0, "pan reg new_empty")) return 1;
        uint8_t sine[64];
        for (int i = 0; i < 64; i++) {
            int v = (i < 32) ? (128 + i * 3) : (128 + (63 - i) * 3 - 96);
            sine[i] = (uint8_t)v;
        }
        if (check(st3_doc_load_pcm_mem(&doc, 1, sine, sizeof(sine), 8363u, "PanSine") == 0, "pan reg pcm")) {
            st3_doc_free(&doc); return 1;
        }
        if (check(st3_doc_set_instrument_params(&doc, 1, 64, 8363u, 0, 64, 1) == 0, "pan reg params")) {
            st3_doc_free(&doc); return 1;
        }
        doc.master_vol = 0x80u | 0x30u;
        doc.has_default_pan = true;
        doc.channels[0] = 0u; /* L1 */
        doc.default_pan[0] = 0x2Fu; /* hard right */
        doc.channels[1] = 8u; /* R1 */
        doc.default_pan[1] = 0x20u; /* hard left */
        st3_doc_set_header(&doc);

        st3_cell_t *c1 = st3_doc_cell(&doc, 0, 0, 1);
        c1->note = 0x40; c1->ins = 1; c1->vol = 64; /* C-4 on track 1 (hw 8) */
        if (check(load_and_start_fx(&doc) == 0, "pan reg start")) { st3_doc_free(&doc); return 1; }
        st3_doc_free(&doc);

        double sum_l = 0.0, sum_r = 0.0;
        int rem = 4096;
        while (rem > 0) {
            int n = rem > 256 ? 256 : rem;
            st3_engine_lock();
            st3_engine_render(pcm, n);
            st3_engine_unlock();
            for (int i = 0; i < n; i++) {
                double l = (double)pcm[i * 2];
                double r = (double)pcm[i * 2 + 1];
                sum_l += l * l;
                sum_r += r * r;
            }
            rem -= n;
        }
        st3_engine_telemetry_t tel;
        st3_engine_get_telemetry(&tel);
        if (check(sum_l > 0.0 && sum_l > sum_r * 9.0, "pan reg track 1 hard left on GUS")) return 1;
        if (check(tel.ch[1].pan == 0u, "pan reg telemetry ch[1].pan == 0")) return 1;
        st3_engine_shutdown();
    }
    return 0;
}

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "usage: test_engine note.s3m\n");
        return 2;
    }
    const char *note_path = argv[1];

#ifdef SDL_MAIN_HANDLED
    SDL_SetMainReady();
#endif
    SDL_setenv("SDL_AUDIODRIVER", "dummy", 1);

    /* 1. Device-name ownership & reopen */
    char dev_buf[64];
    snprintf(dev_buf, sizeof(dev_buf), "nonexistent-st3-device-xyz");
    st3_audio_set_device(dev_buf);
    memset(dev_buf, 'A', sizeof(dev_buf) - 1);
    dev_buf[sizeof(dev_buf) - 1] = '\0';

    if (check(st3_engine_init(44100, 1024, 0) == 0, "init GUS")) return 1;
    if (check(strcmp(st3_audio_device_name(), "default") == 0, "fallback device name is default")) return 1;

    st3_engine_state_t st;
    st3_engine_get_state(&st);
    if (check(st.initialized && !st.module_loaded && !st.playing && !st.paused, "initial state idle")) return 1;

    st3_audio_reopen();
    if (check(strcmp(st3_audio_device_name(), "default") == 0, "reopen preserves default device")) return 1;

    /* 2. Pre-play GUS live-patch regression (before first zplaysong sets g_maxvoices) */
    if (check(st3_engine_load_s3m_file(note_path) == 0, "load note.s3m")) return 1;
    {
        uint8_t pre_ch[32];
        uint8_t pre_pan[32];
        memset(pre_ch, 255, sizeof(pre_ch));
        memset(pre_pan, 0, sizeof(pre_pan));
        pre_ch[0] = 0; pre_ch[1] = 8;
        pre_pan[0] = 0x23u; pre_pan[1] = 0x2Cu;
        if (check(st3_engine_patch_globals(7, 130, 50, "PrePlay") == 0, "pre-play patch_globals")) return 1;
        if (check(st3_engine_patch_header_opts(0x80u | 0x30u, 8u, 16u) == 0, "pre-play patch_header_opts")) return 1;
        if (check(st3_engine_patch_channels(pre_ch, true, pre_pan) == 0, "pre-play patch_channels")) return 1;
        st3_engine_get_state(&st);
        if (check(st.flags == 8 && !st.playing, "pre-play header flags updated while stopped")) return 1;
        st3_engine_toggle_mute(0);
        if (check(st3_engine_mute_mask() == 1u, "pre-play toggle_mute(0)")) return 1;
        st3_engine_solo_channel(0);
        st3_engine_clear_mutes();
        if (check(st3_engine_mute_mask() == 0u, "pre-play clear_mutes")) return 1;
        if (check(st3_engine_load_s3m_file(note_path) == 0, "reload note.s3m after pre-play patch")) return 1;
    }

    /* Repeated reloads while playing + load-failure recovery */
    st3_engine_play(0);
    for (int i = 0; i < 5; i++) {
        if (check(st3_engine_load_s3m_file(note_path) == 0, "reload note.s3m")) return 1;
        st3_engine_play(0);
    }

    uint8_t bad[16];
    memset(bad, 0xAA, sizeof(bad));
    if (check(st3_engine_load_s3m_mem(bad, sizeof(bad)) == -1, "invalid load fails")) return 1;
    st3_engine_get_state(&st);
    if (check(st.initialized && !st.module_loaded && !st.playing && !st.paused, "post-failure recovery state")) return 1;

    if (check(st3_engine_load_s3m_file(note_path) == 0, "reload after failure")) return 1;
    st3_engine_play_at(0, 0);

    int16_t pcm[1024 * 2];
    memset(pcm, 0, sizeof(pcm));
    st3_engine_lock();
    st3_engine_render(pcm, 1024);
    st3_engine_unlock();
    int max_abs = 0;
    for (int i = 0; i < 1024 * 2; i++) {
        int v = pcm[i] < 0 ? -pcm[i] : pcm[i];
        if (v > max_abs) max_abs = v;
    }
    if (check(max_abs > 100, "rendered audio non-silent")) return 1;

    /* 3. play_at, 0-based order, tick-0 pause, and stopped goto */
    st3_engine_play_at(0, 24);
    st3_engine_get_state(&st);
    if (check(st.playing && !st.paused && st.order == 0 && st.pattern == 0 && st.row == 24, "play_at(0,24) state")) return 1;

    st3_engine_toggle_pause();
    st3_engine_get_state(&st);
    if (check(!st.playing && st.paused, "pause on tick 0")) return 1;

    st3_engine_toggle_pause();
    st3_engine_get_state(&st);
    if (check(st.playing && !st.paused, "resume from pause")) return 1;

    st3_engine_stop();
    st3_engine_get_state(&st);
    if (check(!st.playing && !st.paused, "stop clears playing and paused")) return 1;

    st3_engine_toggle_pause();
    st3_engine_get_state(&st);
    if (check(!st.playing && !st.paused, "toggle_pause while stopped stays stopped")) return 1;

    st3_engine_goto(0, 12);
    st3_engine_get_state(&st);
    if (check(!st.playing && !st.paused && st.order == 0 && st.row == 12, "goto while stopped stays stopped at row 12")) return 1;

    /* 4. st3_doc_new_empty loads and plays cleanly */
    st3_doc_t empty_doc;
    if (check(st3_doc_new_empty(&empty_doc) == 0, "st3_doc_new_empty")) return 1;
    if (check(st3_engine_load_s3m_mem(empty_doc.data, empty_doc.len) == 0, "load empty_doc")) {
        st3_doc_free(&empty_doc);
        return 1;
    }
    st3_doc_free(&empty_doc);
    st3_engine_play_at(0, 0);
    st3_engine_get_state(&st);
    if (check(st.playing && !st.paused && st.order == 0 && st.row == 0, "empty_doc plays at (0,0)")) return 1;

    /* 5. Pattern-only loop (F6) + order restoration */
    {
        st3_doc_t doc;
        if (check(st3_doc_new_empty(&doc) == 0, "loop doc new_empty")) return 1;
        uint8_t sine[64];
        for (int i = 0; i < 64; i++) {
            int v = (i < 32) ? (128 + i * 3) : (128 + (63 - i) * 3 - 96);
            sine[i] = (uint8_t)v;
        }
        if (check(st3_doc_load_pcm_mem(&doc, 1, sine, sizeof(sine), 8363u, "Sine") == 0, "loop doc load pcm")) {
            st3_doc_free(&doc); return 1;
        }
        if (check(st3_doc_set_instrument_params(&doc, 1, 64, 8363u, 0, 64, 1) == 0, "loop doc loop on")) {
            st3_doc_free(&doc); return 1;
        }
        if (check(st3_doc_init_adlib(&doc, 2, "Synth") == 0, "loop doc init adlib")) {
            st3_doc_free(&doc); return 1;
        }
        int p1 = st3_doc_add_pattern(&doc);
        if (check(p1 == 1, "loop doc add pattern 1")) { st3_doc_free(&doc); return 1; }
        st3_cell_t *n = st3_doc_cell(&doc, 1, 0, 0);
        n->note = 0x40; n->ins = 1; n->vol = 64;
        if (check(st3_doc_write_back(&doc) == 0, "loop doc write_back")) { st3_doc_free(&doc); return 1; }
        if (check(st3_engine_load_s3m_mem(doc.data, doc.len) == 0, "loop doc load engine")) {
            st3_doc_free(&doc); return 1;
        }
        st3_doc_free(&doc);

        /* Play pattern 1 exclusively (order[0] is still pattern 0) */
        st3_engine_play_pattern(1, 0);
        bool saw_high_row = false, wrapped = false;
        for (int blk = 0; blk < 400; blk++) {
            st3_engine_lock();
            st3_engine_render(pcm, 1024);
            st3_engine_unlock();
            st3_engine_get_state(&st);
            if (check(st.playing && st.pattern_loop && st.pattern == 1, "pattern_loop stayed on pat 1")) return 1;
            if (st.row >= 55) saw_high_row = true;
            if (saw_high_row && st.row < 10) { wrapped = true; break; }
        }
        if (check(wrapped, "pattern_loop wrapped past row 63")) return 1;

        st3_engine_play(0);
        st3_engine_get_state(&st);
        if (check(!st.pattern_loop && st.pattern == 0 && st.order == 0, "play(0) restored order list")) return 1;

        /* 6. Live audition while stopped (PCM & AdLib) without advancing row/playing */
        st3_engine_stop();
        st3_engine_goto(0, 17);
        st3_engine_get_state(&st);
        int row_before = st.row;
        if (check(!st.playing && row_before == 17, "stopped at row 17 before audition")) return 1;

        st3_engine_audition_note(0, 0x40, 1, 64);
        int aud_pcm_max = 0;
        for (int blk = 0; blk < 4; blk++) {
            st3_engine_lock();
            st3_engine_render(pcm, 1024);
            st3_engine_unlock();
            for (int i = 0; i < 1024 * 2; i++) {
                int v = pcm[i] < 0 ? -pcm[i] : pcm[i];
                if (v > aud_pcm_max) aud_pcm_max = v;
            }
        }
        st3_engine_get_state(&st);
        if (check(aud_pcm_max > 100, "PCM audition non-silent")) return 1;
        if (check(!st.playing && st.row == row_before, "PCM audition kept stopped state and row")) return 1;

        st3_engine_stop();
        st3_engine_goto(0, 17);
        st3_engine_audition_note(0, 0x40, 2, 64);
        int aud_opl_max = 0;
        for (int blk = 0; blk < 8; blk++) {
            st3_engine_lock();
            st3_engine_render(pcm, 1024);
            st3_engine_unlock();
            for (int i = 0; i < 1024 * 2; i++) {
                int v = pcm[i] < 0 ? -pcm[i] : pcm[i];
                if (v > aud_opl_max) aud_opl_max = v;
            }
        }
        st3_engine_get_state(&st);
        if (check(aud_opl_max > 50, "AdLib audition non-silent")) return 1;
        if (check(!st.playing && st.row == row_before, "AdLib audition kept stopped state and row")) return 1;

        /* 6b. Loop audition, live loop patch while auditioning, stop-audition, Space-stops-audition, WAV export */
        st3_engine_stop();
        st3_engine_audition_loop(0, 0x40, 1, 64);
        st3_engine_get_state(&st);
        if (check(st.auditioning && !st.playing, "audition_loop sets auditioning")) return 1;
        int loop_aud_max = 0;
        for (int blk = 0; blk < 4; blk++) {
            st3_engine_lock();
            st3_engine_render(pcm, 1024);
            st3_engine_unlock();
            for (int i = 0; i < 1024 * 2; i++) {
                int v = pcm[i] < 0 ? -pcm[i] : pcm[i];
                if (v > loop_aud_max) loop_aud_max = v;
            }
        }
        if (check(loop_aud_max > 100, "loop audition non-silent")) return 1;

        if (check(st3_engine_patch_instrument_pcm(1, 56, 8363u, 8, 56, 1, "LoopPatch") == 0,
                  "live loop patch during audition")) return 1;
        int loop_patch_max = 0;
        for (int blk = 0; blk < 4; blk++) {
            st3_engine_lock();
            st3_engine_render(pcm, 1024);
            st3_engine_unlock();
            for (int i = 0; i < 1024 * 2; i++) {
                int v = pcm[i] < 0 ? -pcm[i] : pcm[i];
                if (v > loop_patch_max) loop_patch_max = v;
            }
        }
        if (check(loop_patch_max > 100, "loop audition non-silent after live patch")) return 1;

        st3_engine_stop_audition();
        st3_engine_get_state(&st);
        if (check(!st.auditioning && !st.playing, "stop_audition clears auditioning")) return 1;
        int after_stop_max = 0;
        for (int blk = 0; blk < 2; blk++) {
            st3_engine_lock();
            st3_engine_render(pcm, 1024);
            st3_engine_unlock();
            for (int i = 0; i < 1024 * 2; i++) {
                int v = pcm[i] < 0 ? -pcm[i] : pcm[i];
                if (v > after_stop_max) after_stop_max = v;
            }
        }
        if (check(after_stop_max <= 2, "silence after stop_audition")) return 1;

        st3_engine_audition_note(0, 0x40, 1, 64);
        st3_engine_get_state(&st);
        if (check(st.auditioning, "audition active before toggle_pause")) return 1;
        st3_engine_toggle_pause();
        st3_engine_get_state(&st);
        if (check(!st.auditioning && !st.playing, "toggle_pause stops audition")) return 1;

        char wav_path[260];
        if (check(make_temp_wav_path(wav_path) == 0, "make_temp_wav_path")) return 1;
        if (check(st3_engine_render_wav(wav_path, 44100, 1) == 0, "render_wav with open SDL audio")) {
            remove(wav_path);
            return 1;
        }
        FILE *wf = fopen(wav_path, "rb");
        uint8_t whdr[12] = {0};
        size_t got = 0;
        long wsize = 0;
        if (wf) {
            fseek(wf, 0, SEEK_END);
            wsize = ftell(wf);
            fseek(wf, 0, SEEK_SET);
            got = fread(whdr, 1, sizeof(whdr), wf);
            fclose(wf);
        }
        remove(wav_path);
        if (check(got == sizeof(whdr) && wsize > 44 &&
                  memcmp(whdr, "RIFF", 4) == 0 && memcmp(whdr + 8, "WAVE", 4) == 0,
                  "exported WAV header and size valid")) return 1;
    }

    /* 7. Mute / Solo / Clear mutes */
    if (check(st3_engine_load_s3m_file(note_path) == 0, "load note.s3m for mute test")) return 1;
    st3_engine_toggle_mute(0);
    if (check((st3_engine_mute_mask() & 1u) == 1u, "toggle_mute sets bit 0")) return 1;
    st3_engine_play_at(0, 0);
    int muted_max = 0;
    for (int blk = 0; blk < 2; blk++) {
        st3_engine_lock();
        st3_engine_render(pcm, 1024);
        st3_engine_unlock();
        for (int i = 0; i < 1024 * 2; i++) {
            int v = pcm[i] < 0 ? -pcm[i] : pcm[i];
            if (v > muted_max) muted_max = v;
        }
    }
    if (check(muted_max <= 2, "muted ch 0 outputs silence")) return 1;

    st3_engine_clear_mutes();
    if (check(st3_engine_mute_mask() == 0u, "clear_mutes zeroes mask")) return 1;
    st3_engine_solo_channel(0);
    uint32_t solo_mask = st3_engine_mute_mask();
    if (check((solo_mask & 1u) == 0u, "solo keeps ch 0 unmuted")) return 1;
    st3_engine_solo_channel(0);
    if (check(st3_engine_mute_mask() == 0u, "second solo clears mutes")) return 1;

    /* 8. Live in-memory patching while playing */
    {
        st3_doc_t doc;
        if (check(st3_doc_new_empty(&doc) == 0, "patch doc new_empty")) return 1;
        uint8_t sine[64];
        for (int i = 0; i < 64; i++) {
            int v = (i < 32) ? (128 + i * 3) : (128 + (63 - i) * 3 - 96);
            sine[i] = (uint8_t)v;
        }
        if (check(st3_doc_load_pcm_mem(&doc, 1, sine, sizeof(sine), 8363u, "Sine") == 0, "patch doc pcm")) {
            st3_doc_free(&doc); return 1;
        }
        if (check(st3_doc_set_instrument_params(&doc, 1, 64, 8363u, 0, 64, 1) == 0, "patch doc loop on")) {
            st3_doc_free(&doc); return 1;
        }
        if (check(st3_doc_init_adlib(&doc, 2, "Synth") == 0, "patch doc adlib")) {
            st3_doc_free(&doc); return 1;
        }
        int p1 = st3_doc_add_pattern(&doc);
        if (check(p1 == 1, "patch doc add pat 1")) { st3_doc_free(&doc); return 1; }
        if (check(st3_doc_write_back(&doc) == 0, "patch doc wb")) { st3_doc_free(&doc); return 1; }
        if (check(st3_engine_load_s3m_mem(doc.data, doc.len) == 0, "patch doc load")) {
            st3_doc_free(&doc); return 1;
        }

        /* Start playing empty pattern 0 */
        st3_engine_play_at(0, 0);
        st3_engine_get_state(&st);
        if (check(st.playing && st.row == 0 && st.pattern == 0, "playing empty pat 0")) {
            st3_doc_free(&doc); return 1;
        }

        /* Patch note at row 4 ch 0 while playing */
        st3_cell_t *c = st3_doc_cell(&doc, 0, 4, 0);
        c->note = 0x40; c->ins = 1; c->vol = 64;
        uint8_t *packed = NULL;
        size_t plen = 0;
        if (check(st3_doc_encode_pattern(&doc, 0, &packed, &plen) == 0, "encode patched pat")) {
            st3_doc_free(&doc); return 1;
        }
        int prc = st3_engine_patch_pattern(0, packed, plen);
        free(packed);
        if (check(prc == 0, "st3_engine_patch_pattern ok")) { st3_doc_free(&doc); return 1; }

        st3_engine_get_state(&st);
        if (check(st.playing && st.row == 0 && st.pattern == 0, "patch kept playback position")) {
            st3_doc_free(&doc); return 1;
        }

        int patch_max = 0;
        for (int blk = 0; blk < 40; blk++) {
            st3_engine_lock();
            st3_engine_render(pcm, 1024);
            st3_engine_unlock();
            for (int i = 0; i < 1024 * 2; i++) {
                int v = pcm[i] < 0 ? -pcm[i] : pcm[i];
                if (v > patch_max) patch_max = v;
            }
        }
        if (check(patch_max > 100, "live patched note rendered audio")) {
            st3_doc_free(&doc); return 1;
        }

        /* Live globals patch */
        if (check(st3_engine_patch_globals(3, 140, 48, "LiveName") == 0, "patch_globals ok")) {
            st3_doc_free(&doc); return 1;
        }
        st3_engine_get_state(&st);
        if (check(st.speed == 3 && st.tempo == 140 && st.global_volume == 48 &&
                  strcmp(st.module_name, "LiveName") == 0, "patch_globals state updated")) {
            st3_doc_free(&doc); return 1;
        }

        /* Live orders patch (normal + while pattern_loop active) */
        st3_engine_play_pattern(0, 0);
        uint8_t new_ord[2] = {1, 255};
        if (check(st3_engine_patch_orders(new_ord, 2) == 0, "patch_orders during loop")) {
            st3_doc_free(&doc); return 1;
        }
        st3_engine_get_state(&st);
        if (check(st.pattern_loop && st.pattern == 0, "pattern_loop stayed on pat 0")) {
            st3_doc_free(&doc); return 1;
        }
        st3_engine_play(0);
        st3_engine_get_state(&st);
        if (check(!st.pattern_loop && st.pattern == 1, "patched order active after leaving loop")) {
            st3_doc_free(&doc); return 1;
        }

        /* Live PCM instrument patch: loop toggle off, adjust params, re-enable */
        if (check(st3_engine_patch_instrument_pcm(1, 50, 12000u, 4, 60, 0, "SineOff") == 0, "patch pcm loop off")) {
            st3_doc_free(&doc); return 1;
        }
        if (check(st3_engine_patch_instrument_pcm(1, 64, 8363u, 0, 64, 1, "SineOn") == 0, "patch pcm loop on")) {
            st3_doc_free(&doc); return 1;
        }
        st3_engine_stop();
        st3_engine_audition_note(0, 0x40, 1, 64);
        int pcm_after = 0;
        for (int blk = 0; blk < 4; blk++) {
            st3_engine_lock();
            st3_engine_render(pcm, 1024);
            st3_engine_unlock();
            for (int i = 0; i < 1024 * 2; i++) {
                int v = pcm[i] < 0 ? -pcm[i] : pcm[i];
                if (v > pcm_after) pcm_after = v;
            }
        }
        if (check(pcm_after > 100, "patched PCM audition non-silent")) {
            st3_doc_free(&doc); return 1;
        }

        /* Live AdLib patch + audition */
        uint8_t adl_patch[12] = {0x01, 0x01, 0x08, 0x00, 0xF1, 0xF2, 0x22, 0x35, 0x00, 0x00, 0x02, 0x00};
        if (check(st3_engine_patch_instrument_adlib(2, 60, 8363u, adl_patch, "Lead2") == 0, "patch adlib ok")) {
            st3_doc_free(&doc); return 1;
        }
        st3_engine_stop();
        st3_engine_audition_note(0, 0x40, 2, 60);
        int opl_after = 0;
        for (int blk = 0; blk < 8; blk++) {
            st3_engine_lock();
            st3_engine_render(pcm, 1024);
            st3_engine_unlock();
            for (int i = 0; i < 1024 * 2; i++) {
                int v = pcm[i] < 0 ? -pcm[i] : pcm[i];
                if (v > opl_after) opl_after = v;
            }
        }
        if (check(opl_after > 50, "patched AdLib audition non-silent")) {
            st3_doc_free(&doc); return 1;
        }

        /* Live header options & channel/pan patching */
        if (check(st3_engine_patch_header_opts(0x80u | 0x42u, 8u | 16u | 64u, 24u) == 0, "patch header opts ok")) {
            st3_doc_free(&doc); return 1;
        }
        st3_engine_get_state(&st);
        if (check(st.master_vol == 0x42 && st.stereo && st.flags == (8u | 16u | 64u) && st.ultraclick == 24,
                  "patched header opts reflected in state")) {
            st3_doc_free(&doc); return 1;
        }
        if (check(st3_engine_patch_header_opts(0x30u, 0u, 32u) == 0, "patch header opts mono ok")) {
            st3_doc_free(&doc); return 1;
        }
        st3_engine_get_state(&st);
        if (check(st.master_vol == 0x30 && !st.stereo && st.flags == 0u && st.ultraclick == 32,
                  "patched header opts mono reflected in state")) {
            st3_doc_free(&doc); return 1;
        }
        uint8_t ch_map[32];
        uint8_t ch_pan[32];
        memset(ch_map, 255, sizeof(ch_map));
        memset(ch_pan, 0, sizeof(ch_pan));
        ch_map[0] = 0; ch_map[1] = 8; ch_map[2] = 16;
        ch_pan[0] = 0x23u; ch_pan[1] = 0x2Cu;
        if (check(st3_engine_patch_channels(ch_map, true, ch_pan) == 0, "patch channels ok")) {
            st3_doc_free(&doc); return 1;
        }

        /* Soundcard preference & reinit preserving mute_mask */
        st3_engine_set_soundcard(-1);
        if (check(st3_engine_soundcard_pref() == -1, "soundcard_pref auto")) {
            st3_doc_free(&doc); return 1;
        }
        st3_engine_set_soundcard(1);
        if (check(st3_engine_soundcard_pref() == 1, "soundcard_pref sbpro")) {
            st3_doc_free(&doc); return 1;
        }
        st3_engine_toggle_mute(2);
        uint32_t m_before = st3_engine_mute_mask();
        if (check(st3_engine_reinit(48000, 512, 1) == 0, "reinit 48000/512/SBPRO")) {
            st3_doc_free(&doc); return 1;
        }
        if (check(st3_engine_mute_mask() == m_before, "reinit preserves mute_mask")) {
            st3_doc_free(&doc); return 1;
        }
        if (check(st3_engine_load_s3m_mem(doc.data, doc.len) == 0, "load after reinit")) {
            st3_doc_free(&doc); return 1;
        }
        st3_doc_free(&doc);
        st3_engine_get_state(&st);
        if (check(st.soundcard == 1 && st.soundcard_pref == 1 && st.mix_rate == 48000, "reinit state updated")) return 1;
        st3_engine_play_at(0, 0);
        st3_engine_get_state(&st);
        if (check(st.playing, "plays after reinit")) return 1;
    }

    /* 9. soundcard selection (SOUNDCARD_SBPRO == 1) */
    st3_engine_shutdown();
    if (check(st3_engine_init(44100, 1024, 1) == 0, "init SBPRO")) return 1;
    if (check(st3_engine_load_s3m_file(note_path) == 0, "load note.s3m SBPRO")) return 1;
    st3_engine_get_state(&st);
    if (check(st.soundcard == 1, "soundcard honored as SBPRO")) return 1;

    st3_engine_shutdown();
    if (test_telemetry_and_scopes(note_path, pcm) != 0) return 1;
    if (test_s3m_effects_parity(pcm) != 0) return 1;
    if (test_playback_parity_regressions(pcm) != 0) return 1;
    SDL_Quit();
    printf("ok\n");
    return 0;
}
