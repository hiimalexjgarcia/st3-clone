#include <SDL2/SDL.h>
#include <stdbool.h>
#include <stdint.h>

#include "dig.h"

bool renderToWavFlag = false;

static SDL_AudioDeviceID g_dev = 0;
static int g_rate = 44100;
static int g_frames = 1024;

static void SDLCALL st3_sdl_audio_cb(void *userdata, Uint8 *stream, int len) {
    (void)userdata;
    /* st3play musmixer fills stereo interleaved int16, len is bytes */
    musmixer((int16_t *)stream, len / 4);
}

void lockMixer(void) {
    if (g_dev) SDL_LockAudioDevice(g_dev);
}

void unlockMixer(void) {
    if (g_dev) SDL_UnlockAudioDevice(g_dev);
}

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
    g_dev = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
    if (g_dev == 0) return false;
    g_rate = have.freq;
    g_frames = have.samples;
    SDL_PauseAudioDevice(g_dev, 0);
    return true;
}

void closeMixer(void) {
    if (g_dev) {
        SDL_PauseAudioDevice(g_dev, 1);
        SDL_CloseAudioDevice(g_dev);
        g_dev = 0;
    }
}

int st3_audio_rate(void) { return g_rate; }
int st3_audio_frames(void) { return g_frames; }
