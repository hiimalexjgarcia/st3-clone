#ifndef ST3_ENGINE_H
#define ST3_ENGINE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct st3_engine_state {
    bool initialized;
    bool module_loaded;
    bool playing;
    bool paused;
    int order;
    int pattern;
    int row;
    int speed;
    int tempo;
    int global_volume;
    int pcm_voices;
    int opl_voices;
    int soundcard;
    int mix_rate;
    int mix_buffer_frames;
    char module_name[29];
} st3_engine_state_t;

int st3_engine_init(int mix_rate, int mix_buffer_frames, int soundcard);
void st3_engine_shutdown(void);
int st3_engine_load_s3m_file(const char *path);
int st3_engine_load_s3m_mem(const uint8_t *data, size_t len);
void st3_engine_play(int order);
void st3_engine_play_at(int order, int row);
void st3_engine_stop(void);
void st3_engine_toggle_pause(void);
void st3_engine_goto(int order, int row);
void st3_engine_render(int16_t *stereo_interleaved, int frames);
int st3_engine_render_wav(const char *out_path, int rate, int max_seconds);
void st3_engine_get_state(st3_engine_state_t *out);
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
