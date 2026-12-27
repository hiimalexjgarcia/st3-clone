#include "st3_engine.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "dig.h"
#include "digdata.h"
#include "st3_mixer_hooks.h"
#include <SDL2/SDL.h>

static char g_last_error[256] = "ok";
static bool g_initialized = false;
static bool g_module_loaded = false;
static bool g_paused = false;
static int g_mix_rate = 44100;
static int g_mix_buffer_frames = 1024;
static int g_soundcard = SOUNDCARD_GUS;
static int g_last_tempo = 125;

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
    audio.fMixingVol = 32767.0f;
    unlockMixer();
    g_module_loaded = false;
    g_paused = false;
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
    shutupsounds();
    free_song_allocs();
    unlockMixer();

    /* Call unlocked: audio.playing is false (musmixer outputs silence), and on failure
     * load_st3_from_ram() calls closeMusic()/SDL_CloseAudioDevice(). */
    bool ok = load_st3_from_ram(data, (uint32_t)len, g_soundcard);
    if (!ok) {
        g_module_loaded = false;
        g_paused = false;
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
    g_module_loaded = true;
    g_paused = false;
    g_last_tempo = song.header.inittempo ? song.header.inittempo : 125;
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
    if (zplaysong((int16_t)order)) {
        song.np_row = (int16_t)row;
        song.np_patoff = -1;
        audio.playing = true;
        g_paused = false;
    }
    unlockMixer();
}

void st3_engine_play(int order) {
    st3_engine_play_at(order, 0);
}

void st3_engine_stop(void) {
    if (!g_initialized) return;
    lockMixer();
    shutupsounds();
    audio.playing = false;
    g_paused = false;
    unlockMixer();
}

void st3_engine_toggle_pause(void) {
    if (!g_initialized || !g_module_loaded) return;
    lockMixer();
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

void st3_engine_render(int16_t *stereo_interleaved, int frames) {
    if (!stereo_interleaved || frames <= 0) return;
    musmixer(stereo_interleaved, frames);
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
    out->playing = audio.playing;
    out->paused = g_paused;
    out->order = song.breakpat ? song.np_ord : ((song.np_ord > 0) ? (song.np_ord - 1) : 0);
    out->pattern = song.np_pat;
    out->row = song.np_row;
    out->speed = song.musicmax ? song.musicmax : song.header.initspeed;
    out->tempo = current_tempo();
    out->global_volume = song.globalvol;
    out->pcm_voices = activePCMVoices();
    out->opl_voices = activeAdLibVoices();
    snprintf(out->module_name, sizeof(out->module_name), "%s", song.header.name);
    st3_engine_unlock();
}

void st3_engine_lock(void) { lockMixer(); }
void st3_engine_unlock(void) { unlockMixer(); }
