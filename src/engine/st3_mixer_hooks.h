#ifndef ST3_MIXER_HOOKS_H
#define ST3_MIXER_HOOKS_H

#include <stdbool.h>
#include <stdint.h>

bool openMixer(int32_t mixingFrequency, int32_t mixingBufferSize);
void closeMixer(void);
void lockMixer(void);
void unlockMixer(void);

#endif
