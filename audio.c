#include "audio.h"

#include <SDL3/SDL.h>
#include <math.h>
#include <stdio.h>

#define SAMPLE_RATE 44100

static SDL_AudioStream *stream;

static float snd_paddle[SAMPLE_RATE / 10];
static float snd_wall[SAMPLE_RATE / 12];
static float snd_score[SAMPLE_RATE / 3];

static void make_tone(float *buf, int n, float freq)
{
    for (int i = 0; i < n; i++) {
        float t = (float) i / SAMPLE_RATE;
        float square = (fmodf(t * freq, 1.0f) < 0.5f) ? 1.0f : -1.0f;
        float fade = 1.0f - (float) i / n;
        buf[i] = square * fade * 0.2f;
    }
}

bool audio_init(void)
{
    SDL_AudioSpec spec = { SDL_AUDIO_F32, 1, SAMPLE_RATE };
    SDL_SetHint(SDL_HINT_AUDIO_DEVICE_SAMPLE_FRAMES, "512");
    stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, NULL, NULL);
    if (!stream) {
        fprintf(stderr, "Audio open failed: %s\n", SDL_GetError());
        return false;
    }
    SDL_ResumeAudioStreamDevice(stream);

    make_tone(snd_paddle, SAMPLE_RATE / 10, 660.0f);
    make_tone(snd_wall,   SAMPLE_RATE / 12, 330.0f);
    make_tone(snd_score,  SAMPLE_RATE /  3, 165.0f);
    return true;
}

void audio_play(Sound s)
{
    const float *buf;
    int n;

    switch (s) {
    case SND_PADDLE: buf = snd_paddle; n = SAMPLE_RATE / 10; break;
    case SND_WALL:   buf = snd_wall;   n = SAMPLE_RATE / 12; break;
    case SND_SCORE:  buf = snd_score;  n = SAMPLE_RATE / 3;  break;
    default: return;
    }

    SDL_ClearAudioStream(stream);
    SDL_PutAudioStreamData(stream, buf, n * (int) sizeof(float));
}

void audio_shutdown(void)
{
    SDL_DestroyAudioStream(stream);
    stream = NULL;
}