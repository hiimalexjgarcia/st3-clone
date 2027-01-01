#ifndef ST3_ENGINE_H
#define ST3_ENGINE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define ST3_SCOPE_SAMPLES 128

typedef struct st3_engine_ch_info {
    bool active;
    bool muted;
    bool is_adlib;
    uint8_t ch_type;
    uint8_t hw;
    uint8_t ins;
    uint8_t note;
    uint8_t vol;
    uint8_t m_vol;
    uint8_t pan;
    uint8_t vu;
    uint8_t cmd;
    uint8_t info;
    uint8_t speed_chg;
    uint16_t period;
    uint16_t org_period;
    uint32_t speed;
    uint32_t hz;
    uint32_t pos;
    uint32_t pos_low;
    uint32_t end;
    uint32_t loop;
    uint32_t oldpos;
    int8_t wave[ST3_SCOPE_SAMPLES];
} st3_engine_ch_info_t;

typedef struct st3_engine_telemetry {
    bool playing;
    bool paused;
    bool auditioning;
    int loop_count;
    int order;
    int active_orders;
    int pattern;
    int row;
    int played_pct;
    int active_ch_count;
    int active_ch_map[32];
    st3_engine_ch_info_t ch[32];
    int16_t out_l[ST3_SCOPE_SAMPLES];
    int16_t out_r[ST3_SCOPE_SAMPLES];
    uint8_t note_spec[96];
} st3_engine_telemetry_t;

typedef struct st3_engine_state {
    bool initialized;
    bool module_loaded;
    bool playing;
    bool paused;
    bool pattern_loop;
    bool auditioning;
    uint32_t mute_mask;
    int order;
    int pattern;
    int row;
    int speed;
    int tempo;
    int global_volume;
    int master_vol;
    bool stereo;
    uint16_t flags;
    int ultraclick;
    int pcm_voices;
    int opl_voices;
    int soundcard;
    int soundcard_pref;
    int mix_rate;
    int mix_buffer_frames;
    char module_name[29];
} st3_engine_state_t;

int st3_engine_init(int mix_rate, int mix_buffer_frames, int soundcard);
int st3_engine_reinit(int mix_rate, int mix_buffer_frames, int soundcard);
void st3_engine_shutdown(void);
void st3_engine_set_soundcard(int soundcard);
int st3_engine_soundcard_pref(void);
int st3_engine_load_s3m_file(const char *path);
int st3_engine_load_s3m_mem(const uint8_t *data, size_t len);
int st3_engine_patch_pattern(int pat, const uint8_t *packed, size_t packed_len);
int st3_engine_patch_orders(const uint8_t *orders, uint16_t ord_num);
int st3_engine_patch_globals(uint8_t init_speed, uint8_t init_tempo, uint8_t global_vol, const char *name);
int st3_engine_patch_header_opts(uint8_t master_vol, uint16_t flags, uint8_t ultraclick);
int st3_engine_patch_channels(const uint8_t channels[32], bool has_default_pan, const uint8_t default_pan[32]);
int st3_engine_patch_instrument_pcm(int ins1, uint8_t vol, uint32_t c2spd,
                                    uint32_t lbeg, uint32_t lend, uint8_t flags, const char *name);
int st3_engine_patch_instrument_adlib(int ins1, uint8_t vol, uint32_t c2spd,
                                      const uint8_t d00_d0b[12], const char *name);
void st3_engine_play(int order);
void st3_engine_play_at(int order, int row);
void st3_engine_play_pattern(int pattern, int row);
void st3_engine_stop(void);
void st3_engine_toggle_pause(void);
void st3_engine_goto(int order, int row);
void st3_engine_toggle_mute(int ch);
void st3_engine_solo_channel(int ch);
void st3_engine_clear_mutes(void);
uint32_t st3_engine_mute_mask(void);
void st3_engine_audition_note(int ch, uint8_t note, uint8_t ins, uint8_t vol);
void st3_engine_audition_loop(int ch, uint8_t note, uint8_t ins, uint8_t vol);
void st3_engine_stop_audition(void);
void st3_engine_render(int16_t *stereo_interleaved, int frames);
void st3_engine_record_output(const int16_t *stereo_interleaved, int frames);
int st3_engine_render_wav(const char *out_path, int rate, int max_seconds);
void st3_engine_get_state(st3_engine_state_t *out);
void st3_engine_get_telemetry(st3_engine_telemetry_t *out);
void st3_engine_lock(void);
void st3_engine_unlock(void);
const char *st3_engine_last_error(void);
int st3_audio_rate(void);
int st3_audio_frames(void);
const char *st3_audio_device_name(void);
int st3_audio_num_devices(void);
const char *st3_audio_device_name_at(int i);
void st3_audio_set_device(const char *name);
void st3_audio_reopen(void);

#endif
