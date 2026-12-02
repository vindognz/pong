#ifndef AUDIO_H
#define AUDIO_H

#include <stdbool.h>

typedef enum {
    SND_PADDLE,
    SND_WALL,
    SND_SCORE,
} Sound;

bool audio_init(void);
void audio_play(Sound s);
void audio_shutdown(void);

#endif