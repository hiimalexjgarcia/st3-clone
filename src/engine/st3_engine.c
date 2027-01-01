#include "st3_engine.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "dig.h"
#include "dig_gus.h"
#include "digcmd.h"
#include "digdata.h"
#include "digread.h"
#include "mixer/sbpro.h"
#include "st3_mixer_hooks.h"
#include <SDL2/SDL.h>

static char g_last_error[256] = "ok";
static bool g_initialized = false;
static bool g_module_loaded = false;
static bool g_paused = false;
static bool g_pattern_loop = false;
static bool g_auditioning = false;
static int g_audition_saved_pat = 0;
static uint8_t g_saved_order[MAX_ORDERS];
static uint8_t g_saved_channels[32];
static uint32_t g_mute_mask = 0;
static int g_mix_rate = 44100;
static int g_mix_buffer_frames = 1024;
static int g_soundcard = SOUNDCARD_GUS;
static int g_last_tempo = 125;

#define ST3_OUT_RING_CAP 512
static int16_t g_out_ring_l[ST3_OUT_RING_CAP];
static int16_t g_out_ring_r[ST3_OUT_RING_CAP];
static uint32_t g_out_ring_pos = 0;
static uint8_t g_ch_vu[32];
static uint8_t g_note_spec[96];
static float g_adl_phase[9];
static int g_loop_count = 0;
static int g_prev_ord = -1;

static void reset_telemetry_locked(void) {
    memset(g_out_ring_l, 0, sizeof(g_out_ring_l));
    memset(g_out_ring_r, 0, sizeof(g_out_ring_r));
    g_out_ring_pos = 0;
    memset(g_ch_vu, 0, sizeof(g_ch_vu));
    memset(g_note_spec, 0, sizeof(g_note_spec));
    memset(g_adl_phase, 0, sizeof(g_adl_phase));
    g_loop_count = 0;
    g_prev_ord = -1;
}

static void restore_order_if_looping_locked(void) {
    if (!g_pattern_loop) return;
    memcpy(song.order, g_saved_order, MAX_ORDERS);
    song.order[MAX_ORDERS] = 255;
    g_pattern_loop = false;
}

static void end_audition_locked(void) {
    if (!g_auditioning) return;
    song.np_pat = (int16_t)g_audition_saved_pat;
    g_auditioning = false;
    audio.playing = false;
    shutupsounds();
}

static void apply_mute_mask_locked(void) {
    if (!g_module_loaded) return;
    bool silenced_any = false;
    for (int ch = 0; ch < 32; ch++) {
        uint8_t base = g_saved_channels[ch];
        if (base & 0x80u) {
            song.header.channel[ch] = base;
            continue;
        }
        if (g_mute_mask & (1u << ch)) {
            song.header.channel[ch] = (uint8_t)(base | 0x80u);
            if (audio.playing) {
                int hw = base & 0x7Fu;
                if (hw < ACHANNELS) {
                    zchn_t *zc = &song._zchn[hw];
                    if (zc->achannelused) {
                        zc->avol = 0;
                        if (hw >= 16 && hw <= 24) zc->addherzretrigvol = 1;
                        setvol(zc);
                        silenced_any = true;
                    }
                }
            }
        } else {
            song.header.channel[ch] = base;
        }
    }
    if (silenced_any && audio.playing) updateregs();
}

static void set_error(const char *msg) {
    if (!msg) msg = "unknown error";
    snprintf(g_last_error, sizeof(g_last_error), "%s", msg);
}

static void free_song_allocs(void) {
    for (int i = 0; i < MAX_PATTERNS; i++) {
        free(song.patp[i]);
        song.patp[i] = NULL;
    }
    for (int i = 0; i < MAX_INSTRUMENTS; i++) {
        if (song.ins[i].type == 1 && song.ins[i].baseptr != NULL) {
            free(song.ins[i].baseptr);
            song.ins[i].baseptr = NULL;
        }
    }
    memset(song.ins, 0, sizeof(song.ins));
    song.np_patseg = NULL;
    song.np_patoff = -1;
    song.adlibused = false;
    song.moduleLoaded = false;
}

const char *st3_engine_last_error(void) { return g_last_error; }

int st3_engine_init(int mix_rate, int mix_buffer_frames, int soundcard) {
    if (g_initialized) return 0;
    if (mix_rate <= 0) mix_rate = 44100;
    if (mix_buffer_frames <= 0) mix_buffer_frames = 1024;
    if (soundcard != SOUNDCARD_GUS && soundcard != SOUNDCARD_SBPRO && soundcard != -1) {
        soundcard = SOUNDCARD_GUS;
    }
    g_mix_rate = mix_rate;
    g_mix_buffer_frames = mix_buffer_frames;
    g_soundcard = soundcard;
    if (!initMusic(mix_rate, mix_buffer_frames)) {
        set_error("initMusic failed");
        return -1;
    }
    lockMixer();
    audio.playing = false;
    audio.samplesPerTickInt = 0;
    audio.samplesPerTickFrac = 0;
    audio.fMixingVol = 32767.0f;
    unlockMixer();
    g_module_loaded = false;
    g_paused = false;
    g_pattern_loop = false;
    g_auditioning = false;
    g_audition_saved_pat = 0;
    g_mute_mask = 0;
    memset(g_saved_order, 0xFF, sizeof(g_saved_order));
    memset(g_saved_channels, 0xFF, sizeof(g_saved_channels));
    reset_telemetry_locked();
    g_initialized = true;
    set_error("ok");
    return 0;
}

void st3_engine_shutdown(void) {
    if (!g_initialized) return;
    closeMusic();
    g_initialized = false;
    g_module_loaded = false;
    g_paused = false;
    g_pattern_loop = false;
    g_auditioning = false;
    g_audition_saved_pat = 0;
    g_mute_mask = 0;
    reset_telemetry_locked();
}

void st3_engine_set_soundcard(int soundcard) {
    if (soundcard != SOUNDCARD_GUS && soundcard != SOUNDCARD_SBPRO && soundcard != -1) {
        return;
    }
    g_soundcard = soundcard;
}

int st3_engine_soundcard_pref(void) {
    return g_soundcard;
}

int st3_engine_reinit(int mix_rate, int mix_buffer_frames, int soundcard) {
    uint32_t saved_mute = g_mute_mask;
    if (g_initialized) st3_engine_shutdown();
    int rc = st3_engine_init(mix_rate, mix_buffer_frames, soundcard);
    if (rc == 0) g_mute_mask = saved_mute;
    return rc;
}

int st3_engine_patch_pattern(int pat, const uint8_t *packed, size_t packed_len) {
    if (!g_initialized || !g_module_loaded) return -1;
    if (pat < 0 || pat >= MAX_PATTERNS || !packed || packed_len == 0 || packed_len > 0x7FFDu) {
        return -1;
    }
    uint8_t *copy = (uint8_t *)calloc(1, packed_len + 2u);
    if (!copy) return -1;
    memcpy(copy, packed, packed_len);

    lockMixer();
    if (!g_module_loaded || pat >= (int)song.header.patnum) {
        unlockMixer();
        free(copy);
        return -1;
    }
    uint8_t *old = song.patp[pat];
    song.patp[pat] = copy;
    if (song.np_pat == pat || song.np_patseg == old) {
        song.np_patseg = copy;
        song.np_patoff = -1;
    }
    unlockMixer();
    free(old);
    return 0;
}

int st3_engine_patch_orders(const uint8_t *orders, uint16_t ord_num) {
    if (!g_initialized || !g_module_loaded || !orders || ord_num > MAX_ORDERS) return -1;
    lockMixer();
    if (!g_module_loaded) {
        unlockMixer();
        return -1;
    }
    memset(g_saved_order, 255, sizeof(g_saved_order));
    if (ord_num > 0) memcpy(g_saved_order, orders, ord_num);
    song.header.ordnum = ord_num;
    if (!g_pattern_loop) {
        memset(song.order, 255, sizeof(song.order));
        if (ord_num > 0) memcpy(song.order, orders, ord_num);
        if (song.np_ord > (int16_t)ord_num) song.np_ord = (int16_t)ord_num;
    }
    unlockMixer();
    return 0;
}

int st3_engine_patch_globals(uint8_t init_speed, uint8_t init_tempo, uint8_t global_vol, const char *name) {
    if (!g_initialized || !g_module_loaded) return -1;
    uint8_t gvol = global_vol > 64u ? 64u : global_vol;
    lockMixer();
    if (!g_module_loaded) {
        unlockMixer();
        return -1;
    }
    song.header.initspeed = init_speed;
    song.header.inittempo = init_tempo;
    song.header.globalvol = gvol;
    if (name) {
        memset(song.header.name, 0, sizeof(song.header.name));
        for (size_t i = 0; i < 27u && name[i] != '\0'; i++) {
            song.header.name[i] = name[i];
        }
    }
    g_last_tempo = init_tempo ? init_tempo : 125;
    if (audio.playing) {
        if (init_speed > 0) setspeed(init_speed);
        if (audio.bpm2SamplesPerTickInt[g_last_tempo] != 0) settempo((uint8_t)g_last_tempo);
        setglobalvol((int8_t)gvol);
        for (int i = 0; i < ACHANNELS; i++) {
            if (song._zchn[i].achannelused) {
                if (i >= 16 && i <= 24) song._zchn[i].addherzretrigvol = 1;
                setvol(&song._zchn[i]);
            }
        }
        updateregs();
    }
    unlockMixer();
    return 0;
}

int st3_engine_patch_header_opts(uint8_t master_vol, uint16_t flags, uint8_t ultraclick) {
    if (!g_initialized || !g_module_loaded) return -1;
    lockMixer();
    if (!g_module_loaded) {
        unlockMixer();
        return -1;
    }
    song.header.mastermul = master_vol;
    bool stereo = (master_vol & 0x80u) != 0;
    song.stereomode = stereo;
    uint8_t mm = master_vol & 0x7Fu;
    if (mm < 16u) mm = 16u;
    if (stereo) {
        uint16_t smm = (uint16_t)(((uint16_t)mm * 11u) >> 3);
        smm = (smm > 2u) ? (uint16_t)(smm - 2u) : 0u;
        if (smm > 127u) smm = 127u;
        audio.mastermul = (uint8_t)smm;
    } else {
        audio.mastermul = mm;
    }
    if (audio.playing) {
        if (audio.soundcardtype == SOUNDCARD_SBPRO) {
            SBPro_Init(audio.outputFreq, stereo ? 210u : 233u);
        } else if (audio.soundcardtype == SOUNDCARD_GUS) {
            gcmd_setstereo();
        }
    }

    song.header.flags = flags;
    song.masterflags = flags;
    song.fastvolslide = !!(flags & 64u);
    song.oldstvib = !!(flags & 1u);
    if (flags & 16u) {
        song.amigalimits = true;
        song.aspdmin = 453;
        song.aspdmax = 3424;
    } else {
        song.amigalimits = false;
        song.aspdmin = 64;
        song.aspdmax = 32767;
    }
    if (ultraclick == 16u || ultraclick == 24u || ultraclick == 32u) {
        song.header.ultraclick = ultraclick;
    }
    if (audio.playing) updateregs();
    unlockMixer();
    return 0;
}

int st3_engine_patch_channels(const uint8_t channels[32], bool has_default_pan, const uint8_t default_pan[32]) {
    if (!g_initialized || !g_module_loaded || !channels) return -1;
    lockMixer();
    if (!g_module_loaded) {
        unlockMixer();
        return -1;
    }
    memcpy(g_saved_channels, channels, 32);
    apply_mute_mask_locked();
    song.header.defaultpan252 = has_default_pan ? 252u : 0u;
    if (has_default_pan && default_pan) {
        memcpy(song.defaultpan, default_pan, 32);
    } else {
        memset(song.defaultpan, 0, 32);
    }
    for (int i = 0; i < 32; i++) {
        if (has_default_pan && default_pan && (default_pan[i] & 0x20u)) {
            song._zchn[i].apanpos = (uint8_t)(0xF0u | (default_pan[i] & 0x0Fu));
        } else {
            song._zchn[i].apanpos = 0;
        }
    }
    if (audio.playing) updateregs();
    unlockMixer();
    return 0;
}

int st3_engine_patch_instrument_pcm(int ins1, uint8_t vol, uint32_t c2spd,
                                    uint32_t lbeg, uint32_t lend, uint8_t flags, const char *name) {
    if (!g_initialized || !g_module_loaded || ins1 < 1 || ins1 > MAX_INSTRUMENTS) return -1;
    if (vol > 64u) vol = 64u;
    if (c2spd < 1000u) c2spd = 1000u;
    if (c2spd > 65535u) c2spd = 65535u;
    lockMixer();
    if (!g_module_loaded || ins1 > (int)song.header.insnum) {
        unlockMixer();
        return -1;
    }
    ds_smp *ins = &song.ins[ins1 - 1];
    if (ins->type != 1) {
        unlockMixer();
        return -1;
    }
    ins->vol = vol;
    ins->c2spd = c2spd;
    if (name) {
        memset(ins->name, 0, sizeof(ins->name));
        for (size_t i = 0; i < 28u && name[i] != '\0'; i++) ins->name[i] = name[i];
    }
    if (ins->baseptr != NULL && ins->length > 0) {
        int8_t *p = ins->baseptr;
        if (lend > ins->length) lend = ins->length;
        if (lbeg > lend) lbeg = lend;
        if (lend <= lbeg) flags &= (uint8_t)~1u;

        if (ins->lend512 > 0) {
            for (uint32_t i = ins->lend512; i < ins->length; i++) p[i] = p[i + 512];
            ins->lend512 = 0;
        }
        ins->lbeg = lbeg;
        ins->lend = lend;
        ins->flags = (uint8_t)((ins->flags & ~1u) | (flags & 1u));

        if (ins->flags & 1u) {
            for (int64_t i = (int64_t)ins->length - 1; i >= (int64_t)ins->lend; i--) {
                p[i + 512] = p[i];
            }
            for (uint32_t i = 0; i < 512u; i++) {
                p[ins->lend + i] = p[ins->lbeg + i];
            }
            ins->lend512 = (uint16_t)ins->lend;

            uint32_t step = ins->lend - ins->lbeg;
            uint32_t eff_end = ins->lend;
            if (eff_end <= 500u && step > 0u) {
                do {
                    eff_end += step;
                } while (eff_end < 500u && eff_end + step <= 65535u);
                if (eff_end > ins->lend) eff_end -= step;
            }
            if (eff_end > 65535u) eff_end = 65535u;
            bool touched = false;
            for (int i = 0; i < 16; i++) {
                zchn_t *zc = &song._zchn[i];
                if (zc->achannelused && zc->lastins == (uint8_t)ins1 && zc->m_base == ins->baseptr) {
                    zc->m_loop = (uint16_t)ins->lbeg;
                    zc->m_end = eff_end;
                    if (zc->m_pos >= eff_end) {
                        zc->m_pos = zc->m_loop;
                        zc->m_poslow = 0;
                    }
                    touched = true;
                }
            }
            if (touched && audio.playing) updateregs();
        } else {
            int8_t *tail = p + ins->length;
            int8_t a = tail[-1];
            for (uint32_t i = 0; i < 512u; i++) {
                *tail++ = a;
                if (a > 0) {
                    a -= 4;
                    if (a < 0) a = 0;
                } else if (a < 0) {
                    a += 4;
                    if (a > 0) a = 0;
                }
            }
            for (int i = 0; i < 16; i++) {
                zchn_t *zc = &song._zchn[i];
                if (zc->achannelused && zc->lastins == (uint8_t)ins1 && zc->m_base == ins->baseptr) {
                    zc->m_loop = 65535u;
                    zc->m_end = (uint16_t)(ins->length + 32u);
                }
            }
        }
    }
    unlockMixer();
    return 0;
}

int st3_engine_patch_instrument_adlib(int ins1, uint8_t vol, uint32_t c2spd,
                                      const uint8_t d00_d0b[12], const char *name) {
    if (!g_initialized || !g_module_loaded || ins1 < 1 || ins1 > MAX_INSTRUMENTS || !d00_d0b) return -1;
    if (vol > 64u) vol = 64u;
    if (c2spd < 1000u) c2spd = 1000u;
    if (c2spd > 65535u) c2spd = 65535u;
    lockMixer();
    if (!g_module_loaded || ins1 > (int)song.header.insnum) {
        unlockMixer();
        return -1;
    }
    ds_adl *adl = (ds_adl *)&song.ins[ins1 - 1];
    if (adl->type < 2 || adl->type > 7) {
        unlockMixer();
        return -1;
    }
    adl->vol = vol;
    adl->c2spd = c2spd;
    memcpy(&adl->D00, d00_d0b, 12);
    if (name) {
        memset(adl->name, 0, sizeof(adl->name));
        for (size_t i = 0; i < 28u && name[i] != '\0'; i++) adl->name[i] = name[i];
    }
    for (int i = 16; i < 25; i++) {
        if (song._zchn[i].lastadlins == (uint8_t)ins1) {
            song._zchn[i].lastadlins = 101;
        }
    }
    unlockMixer();
    return 0;
}

int st3_engine_load_s3m_mem(const uint8_t *data, size_t len) {
    if (!g_initialized) {
        set_error("engine not initialized");
        return -1;
    }
    if (!data || len == 0 || len > (size_t)0x7fffffff) {
        set_error("invalid module buffer");
        return -1;
    }
    lockMixer();
    audio.playing = false;
    g_paused = false;
    g_pattern_loop = false;
    g_auditioning = false;
    g_audition_saved_pat = 0;
    shutupsounds();
    free_song_allocs();
    unlockMixer();

    /* Call unlocked: audio.playing is false (musmixer outputs silence), and on failure
     * load_st3_from_ram() calls closeMusic()/SDL_CloseAudioDevice(). */
    bool ok = load_st3_from_ram(data, (uint32_t)len, g_soundcard);
    if (!ok) {
        g_module_loaded = false;
        g_paused = false;
        g_pattern_loop = false;
        g_auditioning = false;
        g_audition_saved_pat = 0;
        if (!initMusic(g_mix_rate, g_mix_buffer_frames)) {
            g_initialized = false;
            set_error("load failed and engine re-init failed");
            return -1;
        }
        lockMixer();
        audio.playing = false;
        audio.fMixingVol = 32767.0f;
        unlockMixer();
        set_error("load_st3_from_ram failed");
        return -1;
    }
    lockMixer();
    g_module_loaded = true;
    g_paused = false;
    g_pattern_loop = false;
    g_auditioning = false;
    g_audition_saved_pat = 0;
    memcpy(g_saved_order, song.order, MAX_ORDERS);
    memcpy(g_saved_channels, song.header.channel, 32);
    apply_mute_mask_locked();
    g_last_tempo = song.header.inittempo ? song.header.inittempo : 125;
    reset_telemetry_locked();
    unlockMixer();
    set_error("ok");
    return 0;
}

int st3_engine_load_s3m_file(const char *path) {
    if (!path) {
        set_error("null path");
        return -1;
    }
    FILE *f = fopen(path, "rb");
    if (!f) {
        set_error("failed to open file");
        return -1;
    }
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); set_error("seek failed"); return -1; }
    long sz = ftell(f);
    if (sz <= 0) { fclose(f); set_error("empty or invalid file"); return -1; }
    if (fseek(f, 0, SEEK_SET) != 0) { fclose(f); set_error("seek failed"); return -1; }
    uint8_t *buf = (uint8_t *)malloc((size_t)sz);
    if (!buf) { fclose(f); set_error("out of memory"); return -1; }
    size_t n = fread(buf, 1, (size_t)sz, f);
    fclose(f);
    if (n != (size_t)sz) {
        free(buf);
        set_error("short read");
        return -1;
    }
    int rc = st3_engine_load_s3m_mem(buf, n);
    free(buf);
    return rc;
}

void st3_engine_play_at(int order, int row) {
    if (!g_initialized || !g_module_loaded) return;
    if (order < 0) order = 0;
    if (order > 255) order = 255;
    if (row < 0) row = 0;
    if (row > 63) row = 63;
    lockMixer();
    end_audition_locked();
    restore_order_if_looping_locked();
    apply_mute_mask_locked();
    if (zplaysong((int16_t)order)) {
        song.np_row = (int16_t)row;
        song.np_patoff = -1;
        audio.playing = true;
        g_paused = false;
        reset_telemetry_locked();
    }
    unlockMixer();
}

void st3_engine_play(int order) {
    st3_engine_play_at(order, 0);
}

void st3_engine_play_pattern(int pattern, int row) {
    if (!g_initialized || !g_module_loaded) return;
    lockMixer();
    if (song.header.patnum == 0) {
        unlockMixer();
        return;
    }
    if (pattern < 0) pattern = 0;
    if (pattern >= (int)song.header.patnum) pattern = (int)song.header.patnum - 1;
    if (row < 0) row = 0;
    if (row > 63) row = 63;
    end_audition_locked();
    if (!g_pattern_loop) {
        memcpy(g_saved_order, song.order, MAX_ORDERS);
    }
    song.order[0] = (uint8_t)pattern;
    memset(song.order + 1, 255, MAX_ORDERS);
    g_pattern_loop = true;
    apply_mute_mask_locked();
    if (zplaysong(0)) {
        song.np_row = (int16_t)row;
        song.np_patoff = -1;
        audio.playing = true;
        g_paused = false;
        reset_telemetry_locked();
    } else {
        restore_order_if_looping_locked();
    }
    unlockMixer();
}

void st3_engine_stop(void) {
    if (!g_initialized) return;
    lockMixer();
    end_audition_locked();
    restore_order_if_looping_locked();
    shutupsounds();
    audio.playing = false;
    g_paused = false;
    reset_telemetry_locked();
    unlockMixer();
}

void st3_engine_toggle_pause(void) {
    if (!g_initialized || !g_module_loaded) return;
    lockMixer();
    if (g_auditioning) {
        end_audition_locked();
        unlockMixer();
        return;
    }
    if (audio.playing) {
        audio.playing = false;
        g_paused = true;
    } else if (g_paused) {
        audio.playing = true;
        g_paused = false;
    }
    unlockMixer();
}

void st3_engine_goto(int order, int row) {
    if (!g_initialized || !g_module_loaded) return;
    if (order < 0) order = 0;
    if (order > 255) order = 255;
    if (row < 0) row = 0;
    if (row > 63) row = 63;
    lockMixer();
    end_audition_locked();
    restore_order_if_looping_locked();
    apply_mute_mask_locked();
    if (audio.playing && audio.samplesPerTickInt != 0) {
        zgotosong((int16_t)order, (int16_t)row);
    } else {
        if (zplaysong((int16_t)order)) {
            song.np_row = (int16_t)row;
            song.np_patoff = -1;
        }
        audio.playing = false;
    }
    unlockMixer();
}

void st3_engine_toggle_mute(int ch) {
    if (ch < 0 || ch >= 32) return;
    if (!g_initialized) return;
    lockMixer();
    g_mute_mask ^= (1u << ch);
    apply_mute_mask_locked();
    unlockMixer();
}

void st3_engine_solo_channel(int ch) {
    if (ch < 0 || ch >= 32) return;
    if (!g_initialized) return;
    lockMixer();
    uint32_t active_mask = 0;
    if (g_module_loaded) {
        for (int i = 0; i < 32; i++) {
            if (!(g_saved_channels[i] & 0x80u)) active_mask |= (1u << i);
        }
    }
    if (active_mask == 0) active_mask = 0xFFFFFFFFu;
    uint32_t desired = active_mask & ~(1u << ch);
    if ((g_mute_mask & active_mask) == desired) g_mute_mask = 0;
    else g_mute_mask = desired;
    apply_mute_mask_locked();
    unlockMixer();
}

void st3_engine_clear_mutes(void) {
    if (!g_initialized) return;
    lockMixer();
    g_mute_mask = 0;
    apply_mute_mask_locked();
    unlockMixer();
}

uint32_t st3_engine_mute_mask(void) {
    if (!g_initialized) return g_mute_mask;
    lockMixer();
    uint32_t m = g_mute_mask;
    unlockMixer();
    return m;
}

static void audition_note_impl(int ch, uint8_t note, uint8_t ins, uint8_t vol, bool from_loop) {
    if (!g_initialized || !g_module_loaded) return;
    if (note == 0xFFu) return;
    if (ch < 0 || ch >= 32) ch = 0;
    if (ins < 1 || ins > MAX_INSTRUMENTS) return;

    lockMixer();
    if (ins > song.header.insnum) {
        unlockMixer();
        return;
    }
    const ds_smp *si = &song.ins[ins - 1];
    if (si->type == 1) {
        if (!si->baseptr || si->length == 0) {
            unlockMixer();
            return;
        }
    } else if (si->type != 2) {
        unlockMixer();
        return;
    }

    if (!audio.playing) {
        if (audio.samplesPerTickInt == 0) {
            if (!zplaysong(0)) {
                unlockMixer();
                return;
            }
            shutupsounds();
        }
        g_audition_saved_pat = song.np_pat;
        song.np_pat = 255;
        g_auditioning = true;
        audio.playing = true;
    }

    uint8_t hw = 0;
    if (si->type == 2) {
        hw = 16;
    } else {
        uint8_t mapped = g_saved_channels[ch];
        if (!(mapped & 0x80u) && mapped <= 15u) hw = mapped;
        else hw = 0;
    }

    zchn_t *z = &song._zchn[hw];
    z->channelnum = hw;
    z->note = note;
    z->ins = ins;
    z->vol = vol;
    z->cmd = 0;
    z->info = 0;
    donewnote(hw, false);
    if (from_loop && si->type == 1 && (si->flags & 1u) && si->lend > si->lbeg) {
        z->m_pos = si->lbeg;
        z->m_poslow = 0;
        z->m_oldpos = 0xFFFFFFFFu;
    }
    updateregs();
    unlockMixer();
}

void st3_engine_audition_note(int ch, uint8_t note, uint8_t ins, uint8_t vol) {
    audition_note_impl(ch, note, ins, vol, false);
}

void st3_engine_audition_loop(int ch, uint8_t note, uint8_t ins, uint8_t vol) {
    audition_note_impl(ch, note, ins, vol, true);
}

void st3_engine_stop_audition(void) {
    if (!g_initialized) return;
    lockMixer();
    end_audition_locked();
    unlockMixer();
}

void st3_engine_record_output(const int16_t *stereo_interleaved, int frames) {
    if (!stereo_interleaved || frames <= 0) return;
    for (int i = 0; i < frames; i++) {
        uint32_t idx = g_out_ring_pos % ST3_OUT_RING_CAP;
        g_out_ring_l[idx] = stereo_interleaved[i * 2];
        g_out_ring_r[idx] = stereo_interleaved[i * 2 + 1];
        g_out_ring_pos++;
    }
}

void st3_engine_render(int16_t *stereo_interleaved, int frames) {
    if (!stereo_interleaved || frames <= 0) return;
    musmixer(stereo_interleaved, frames);
    st3_engine_record_output(stereo_interleaved, frames);
}

static void wav_write_header(FILE *f, uint32_t frq) {
    uint16_t w; uint32_t l;
    const uint32_t RIFF=0x46464952, WAVE=0x45564157, fmt=0x20746D66, DATA=0x61746164;
    fwrite(&RIFF,4,1,f); l=0; fwrite(&l,4,1,f); fwrite(&WAVE,4,1,f);
    fwrite(&fmt,4,1,f); l=16; fwrite(&l,4,1,f); w=1; fwrite(&w,2,1,f); w=2; fwrite(&w,2,1,f);
    l=frq; fwrite(&l,4,1,f); l=frq*4; fwrite(&l,4,1,f); w=4; fwrite(&w,2,1,f); w=16; fwrite(&w,2,1,f);
    fwrite(&DATA,4,1,f); l=0; fwrite(&l,4,1,f);
}
static void wav_write_end(FILE *f, uint32_t data_bytes) {
    uint32_t l = data_bytes + 36;
    fseek(f,4,SEEK_SET); fwrite(&l,4,1,f);
    fseek(f,40,SEEK_SET); fwrite(&data_bytes,4,1,f);
}

int st3_engine_render_wav(const char *out_path, int rate, int max_seconds) {
    if (!g_initialized || !g_module_loaded) { set_error("engine not ready"); return -1; }
    if (!out_path) { set_error("null out path"); return -1; }
    int out_rate = (int)audio.outputFreq;
    if (out_rate <= 0) out_rate = rate > 0 ? rate : 44100;
    if (max_seconds <= 0) max_seconds = 30;
    FILE *f = fopen(out_path, "wb");
    if (!f) { set_error("cannot open wav out"); return -1; }
    wav_write_header(f, (uint32_t)out_rate);

    int frames_per_buf = (g_mix_buffer_frames > 0 && g_mix_buffer_frames < 1024) ? g_mix_buffer_frames : 1024;
    int16_t *buf = (int16_t *)malloc((size_t)frames_per_buf * 2 * sizeof(int16_t));
    if (!buf) { fclose(f); set_error("oom"); return -1; }

    lockMixer();
    end_audition_locked();
    restore_order_if_looping_locked();
    bool prev_render_flag = renderToWavFlag;
    renderToWavFlag = true;
    WAVRender_Flag = true;
    if (!zplaysong(0)) {
        renderToWavFlag = prev_render_flag;
        WAVRender_Flag = false;
        audio.playing = false;
        g_paused = false;
        unlockMixer();
        free(buf);
        fclose(f);
        remove(out_path);
        set_error("zplaysong failed");
        return -1;
    }

    uint64_t total_frames = 0;
    uint64_t max_frames = (uint64_t)out_rate * (uint64_t)max_seconds;
    int last_ord = song.np_ord;
    bool looped = false;
    while (total_frames < max_frames && WAVRender_Flag) {
        int n = frames_per_buf;
        uint64_t remain = max_frames - total_frames;
        if ((uint64_t)n > remain) n = (int)remain;
        musmixer(buf, n);
        fwrite(buf, sizeof(int16_t), (size_t)n * 2, f);
        total_frames += (uint64_t)n;
        /* detect loop/restart: order wrapped to 0 after advancing */
        int ord = song.np_ord;
        if (ord < last_ord && total_frames > (uint64_t)out_rate) { looped = true; break; }
        last_ord = ord;
        if (!audio.playing) break;
    }

    renderToWavFlag = prev_render_flag;
    WAVRender_Flag = false;
    audio.playing = false;
    g_paused = false;
    unlockMixer();

    uint32_t data_bytes = (uint32_t)(total_frames * 4u);
    wav_write_end(f, data_bytes);
    fclose(f);
    free(buf);
    if (looped) set_error("ok(loop-detected)");
    else set_error("ok");
    return 0;
}

static int current_tempo(void) {
    /* Reverse lookup from audio samples-per-tick table; fallback to last/header. */
    uint32_t spt = audio.samplesPerTickInt;
    for (int bpm = 32; bpm < 256; bpm++) {
        if (audio.bpm2SamplesPerTickInt[bpm] == spt) return bpm;
    }
    if (g_last_tempo > 0) return g_last_tempo;
    return song.header.inittempo ? song.header.inittempo : 125;
}

void st3_engine_get_state(st3_engine_state_t *out) {
    if (!out) return;
    memset(out, 0, sizeof(*out));
    out->initialized = g_initialized;
    out->module_loaded = g_module_loaded;
    if (!g_initialized) return;
    st3_engine_lock();
    out->mix_rate = (int)audio.outputFreq;
    out->mix_buffer_frames = st3_audio_frames();
    out->soundcard = (int)audio.soundcardtype;
    out->soundcard_pref = g_soundcard;
    out->playing = audio.playing && !g_auditioning;
    out->paused = g_paused;
    out->pattern_loop = g_pattern_loop;
    out->auditioning = g_auditioning;
    out->mute_mask = g_mute_mask;
    out->order = song.breakpat ? song.np_ord : ((song.np_ord > 0) ? (song.np_ord - 1) : 0);
    out->pattern = g_auditioning ? g_audition_saved_pat : song.np_pat;
    out->row = song.np_row;
    out->speed = song.musicmax ? song.musicmax : song.header.initspeed;
    out->tempo = current_tempo();
    out->global_volume = song.globalvol;
    out->master_vol = (int)(song.header.mastermul & 0x7Fu);
    out->stereo = song.stereomode;
    out->flags = song.masterflags;
    out->ultraclick = (int)song.header.ultraclick;
    out->pcm_voices = activePCMVoices();
    out->opl_voices = activeAdLibVoices();
    snprintf(out->module_name, sizeof(out->module_name), "%s", song.header.name);
    st3_engine_unlock();
}

void st3_engine_get_telemetry(st3_engine_telemetry_t *out) {
    if (!out) return;
    memset(out, 0, sizeof(*out));
    if (!g_initialized || !g_module_loaded) return;

    st3_engine_lock();
    bool is_playing = audio.playing && !g_auditioning;
    bool is_active_audio = audio.playing || g_auditioning;
    out->playing = is_playing;
    out->paused = g_paused;
    out->auditioning = g_auditioning;

    int active_orders = 0;
    for (int i = 0; i < MAX_ORDERS && i < (int)song.header.ordnum; i++) {
        if (song.order[i] == 255u) break;
        active_orders++;
    }
    int cur_ord = song.breakpat ? song.np_ord : ((song.np_ord > 0) ? (song.np_ord - 1) : 0);
    if (cur_ord < 0) cur_ord = 0;
    if (cur_ord > 255) cur_ord = 255;
    int cur_row = song.np_row;
    if (cur_row < 0) cur_row = 0;
    if (cur_row > 63) cur_row = 63;

    if (is_playing) {
        if (g_prev_ord >= 0 && cur_ord < g_prev_ord) {
            g_loop_count++;
        }
        g_prev_ord = cur_ord;
    } else if (!g_paused) {
        g_prev_ord = -1;
    }

    out->loop_count = g_loop_count;
    out->order = cur_ord;
    out->active_orders = active_orders;
    out->pattern = g_auditioning ? g_audition_saved_pat : song.np_pat;
    out->row = cur_row;
    if (active_orders > 0) {
        int pct = ((cur_ord * 64 + cur_row) * 100) / (active_orders * 64);
        if (pct < 0) pct = 0;
        if (pct > 100) pct = 100;
        out->played_pct = pct;
    }

    if (is_active_audio) {
        uint32_t start = (g_out_ring_pos >= ST3_SCOPE_SAMPLES)
                         ? (g_out_ring_pos - ST3_SCOPE_SAMPLES) : 0u;
        for (int i = 0; i < ST3_SCOPE_SAMPLES; i++) {
            uint32_t idx = (start + (uint32_t)i) % ST3_OUT_RING_CAP;
            out->out_l[i] = g_out_ring_l[idx];
            out->out_r[i] = g_out_ring_r[idx];
        }
    }

    for (int i = 0; i < 96; i++) {
        if (g_note_spec[i] > 4u) g_note_spec[i] = (uint8_t)(g_note_spec[i] - 4u);
        else g_note_spec[i] = 0u;
    }

    out->active_ch_count = 0;
    for (int c = 0; c < 32; c++) {
        st3_engine_ch_info_t *ci = &out->ch[c];
        uint8_t base = g_saved_channels[c];
        ci->ch_type = base;
        ci->muted = (g_mute_mask & (1u << c)) != 0;
        if (base >= 128u) {
            g_ch_vu[c] = 0;
            continue;
        }
        out->active_ch_map[out->active_ch_count++] = c;
        uint8_t hw = base & 0x7Fu;
        ci->hw = hw;
        ci->is_adlib = (hw >= 16u);
        if (hw >= ACHANNELS) {
            g_ch_vu[c] = 0;
            continue;
        }

        const zchn_t *z = &song._zchn[hw];
        if (ci->is_adlib) {
            ci->ins = (z->lastadlins > 0u && z->lastadlins <= MAX_INSTRUMENTS && z->lastadlins != 101u)
                      ? z->lastadlins : z->lastins;
        } else {
            ci->ins = z->lastins;
        }
        ci->note = z->lastnote;
        int av = (z->avol > 0) ? (int)z->avol : 0;
        if (av > 64) av = 64;
        ci->vol = (uint8_t)av;
        ci->m_vol = (z->m_vol <= 64u) ? z->m_vol : 64u;

        if (z->apanpos & 0xF0u) {
            ci->pan = z->apanpos & 0x0Fu;
        } else if (song.header.defaultpan252 == 252u && (song.defaultpan[c] & 0x20u)) {
            ci->pan = song.defaultpan[c] & 0x0Fu;
        } else if (!song.stereomode) {
            ci->pan = 7u;
        } else if (hw < 8u) {
            ci->pan = 3u;
        } else if (hw < 16u) {
            ci->pan = 12u;
        } else {
            ci->pan = 7u;
        }

        ci->period = (uint16_t)z->aspd;
        ci->org_period = (uint16_t)z->aorgspd;
        ci->hz = (z->aspd > 0) ? (uint32_t)(14317456u / (uint32_t)z->aspd) : 0u;
        ci->speed = z->m_speed;
        ci->pos = z->m_pos;
        ci->pos_low = z->m_poslow;
        ci->end = z->m_end;
        ci->loop = z->m_loop;
        ci->oldpos = z->m_oldpos;
        ci->cmd = z->cmd;
        ci->info = z->info;
        ci->speed_chg = z->alastnfo;

        uint8_t target_vu = 0;
        if (!ci->is_adlib) {
            bool pcm_on = is_active_audio && !ci->muted && z->m_base != NULL &&
                          z->m_speed > 0u && z->m_pos != 0xFFFFFFFFu &&
                          z->m_pos < z->m_end && ci->m_vol > 0u;
            if (pcm_on) {
                ci->active = true;
                uint32_t hard_len = z->m_end;
                uint32_t loop_start = z->m_loop;
                bool has_loop = ((uint16_t)loop_start != 65535u) && (loop_start < z->m_end);
                if (ci->ins >= 1u && ci->ins <= song.header.insnum) {
                    const ds_smp *si = &song.ins[ci->ins - 1u];
                    if (si->type == 1u && si->baseptr == z->m_base && si->length > 0u) {
                        if (hard_len > si->length) hard_len = si->length;
                        if (has_loop && si->lend > loop_start && si->lend <= hard_len) {
                            /* keep loop_start */
                        } else if (has_loop && loop_start >= hard_len) {
                            has_loop = false;
                        }
                    }
                }
                uint32_t step_fp = (z->m_speed > 0u) ? (z->m_speed >> 1) : 32768u;
                if (step_fp < 4096u) step_fp = 4096u;
                if (step_fp > 262144u) step_fp = 262144u;
                uint32_t cur_p = z->m_pos;
                uint32_t cur_f = z->m_poslow & 0xFFFFu;
                int peak = 0;
                for (int i = 0; i < ST3_SCOPE_SAMPLES; i++) {
                    if (cur_p >= hard_len) {
                        if (has_loop && hard_len > loop_start) {
                            uint32_t span = hard_len - loop_start;
                            cur_p = loop_start + ((cur_p - loop_start) % span);
                        } else {
                            ci->wave[i] = 0;
                            continue;
                        }
                    }
                    int s = (int)z->m_base[cur_p];
                    int scaled = (s * (int)ci->m_vol) / 64;
                    if (scaled < -127) scaled = -127;
                    if (scaled > 127) scaled = 127;
                    ci->wave[i] = (int8_t)scaled;
                    int a = scaled < 0 ? -scaled : scaled;
                    if (a > peak) peak = a;
                    cur_f += step_fp;
                    cur_p += cur_f >> 16;
                    cur_f &= 0xFFFFu;
                }
                int vu_est = peak / 2;
                int vol_floor = ((int)ci->m_vol * 3) / 4;
                if (peak > 0 && vu_est < vol_floor) vu_est = vol_floor;
                if (vu_est > 64) vu_est = 64;
                target_vu = (uint8_t)vu_est;
            }
        } else if (hw <= 24u) {
            bool adl_on = is_active_audio && !ci->muted &&
                          z->lastadlins > 0u && z->lastadlins <= song.header.insnum &&
                          ci->vol > 0u && z->lastnote < 0xFEu && z->addherzretrig != 254u;
            if (adl_on) {
                ci->active = true;
                int ai = (int)(hw - 16u);
                uint32_t adl_hz = (((uint32_t)(z->addherzhi & 0x7FFFu)) << 16) | (uint32_t)z->addherzlo;
                if (adl_hz == 0u) adl_hz = ci->hz ? ci->hz : 440u;
                float freq_norm = (float)adl_hz / 4096.0f;
                if (freq_norm < 0.05f) freq_norm = 0.05f;
                if (freq_norm > 0.9f) freq_norm = 0.9f;
                float amp = (float)(ci->m_vol ? ci->m_vol : ci->vol) / 64.0f;
                float ph = g_adl_phase[ai];
                for (int i = 0; i < ST3_SCOPE_SAMPLES; i++) {
                    float v = sinf(ph) * amp * 110.0f;
                    int iv = (int)v;
                    if (iv < -127) iv = -127;
                    if (iv > 127) iv = 127;
                    ci->wave[i] = (int8_t)iv;
                    ph += freq_norm * 0.65f;
                }
                while (ph > 6.2831853f) ph -= 6.2831853f;
                g_adl_phase[ai] = ph;
                target_vu = ci->m_vol ? ci->m_vol : ci->vol;
            }
        }

        if (target_vu > g_ch_vu[c]) {
            g_ch_vu[c] = target_vu;
        } else if (g_ch_vu[c] > 4u) {
            g_ch_vu[c] = (uint8_t)(g_ch_vu[c] - 4u);
        } else {
            g_ch_vu[c] = 0u;
        }
        ci->vu = g_ch_vu[c];

        if (ci->active && ci->vu > 0u && ci->note < 0xF0u) {
            int oct = (int)(ci->note >> 4);
            int semi = (int)(ci->note & 0x0Fu);
            if (semi < 12) {
                int idx = oct * 12 + semi;
                if (idx >= 0 && idx < 96 && ci->vu > g_note_spec[idx]) {
                    g_note_spec[idx] = ci->vu;
                }
            }
        }
    }

    memcpy(out->note_spec, g_note_spec, sizeof(out->note_spec));
    st3_engine_unlock();
}

void st3_engine_lock(void) { lockMixer(); }
void st3_engine_unlock(void) { unlockMixer(); }
