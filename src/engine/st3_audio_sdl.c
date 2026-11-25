#include <SDL2/SDL.h>
#include <stdbool.h>
#include <stdint.h>

#include "dig.h"

bool renderToWavFlag = false;

static SDL_AudioDeviceID g_dev = 0;
static int g_rate = 44100;
static int g_frames = 1024;
static char g_dev_name[256] = "default";
void closeMixer(void);

static void SDLCALL st3_sdl_audio_cb(void *userdata, Uint8 *stream, int len) {
    (void)userdata;
    musmixer((int16_t *)stream, len / 4);
}

void lockMixer(void) {
    if (g_dev) SDL_LockAudioDevice(g_dev);
}

void unlockMixer(void) {
    if (g_dev) SDL_UnlockAudioDevice(g_dev);
}

static const char *want_dev_name(void) {
    const char *e = SDL_getenv("ST3_AUDIO_DEVICE");
    return (e && e[0]) ? e : NULL;
}

static const char *g_want_dev = NULL;
void st3_audio_set_device(const char *name) { g_want_dev = (name && name[0]) ? name : NULL; }

bool openMixer(int32_t mixingFrequency, int32_t mixingBufferSize) {
    if (g_dev) return true;
    if (renderToWavFlag) {
        g_rate = mixingFrequency;
        g_frames = mixingBufferSize;
        return true;
    }
    if ((SDL_WasInit(SDL_INIT_AUDIO) & SDL_INIT_AUDIO) == 0) {
        if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) return false;
    }
    SDL_AudioSpec want, have;
    SDL_zero(want);
    want.freq = mixingFrequency;
    want.format = AUDIO_S16SYS;
    want.channels = 2;
    want.samples = (Uint16)mixingBufferSize;
    want.callback = st3_sdl_audio_cb;
    const char *name = g_want_dev ? g_want_dev : want_dev_name();
    g_dev = SDL_OpenAudioDevice(name, 0, &want, &have, 0);
    if (g_dev == 0 && name) g_dev = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
    if (g_dev == 0) return false;
    g_rate = have.freq;
    g_frames = have.samples;
    snprintf(g_dev_name, sizeof(g_dev_name), "%s", name ? name : "default");
    SDL_PauseAudioDevice(g_dev, 0);
    return true;
}

void st3_audio_reopen(void) {
    if (renderToWavFlag) return;
    closeMixer();
    openMixer(g_rate, g_frames);
}

const char *st3_audio_device_name(void) { return g_dev_name; }
int st3_audio_num_devices(void) {
    if ((SDL_WasInit(SDL_INIT_AUDIO) & SDL_INIT_AUDIO) == 0) SDL_InitSubSystem(SDL_INIT_AUDIO);
    return SDL_GetNumAudioDevices(0);
}
const char *st3_audio_device_name_at(int i) { return SDL_GetAudioDeviceName(i, 0); }

void closeMixer(void) {
    if (g_dev) {
        SDL_PauseAudioDevice(g_dev, 1);
        SDL_CloseAudioDevice(g_dev);
        g_dev = 0;
    }
}

int st3_audio_rate(void) { return g_rate; }
int st3_audio_frames(void) { return g_frames; }
