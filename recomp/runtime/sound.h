/* The mixer in sound.c. sound_sdl.c plays what it makes. */
#ifndef PSY_RECOMP_SOUND_H
#define PSY_RECOMP_SOUND_H

#include <stdbool.h>

enum { SOUND_RATE = 48000 };

bool sound_open(void);      /* start playing; false if there is no way to */
void sound_close(void);
/* The next stereo frames, from the thread that plays them. */
void sound_mix(float *out, int frames);
/* In video.c: add the sound of a playing video. */
void video_mix(float *out, int frames);

/* The value at t, from 0 to 1, between b and c: a curve through four values in a row. */
static inline float sound_between(float a, float b, float c, float d, float t) {
    return b + 0.5f * t * (c - a + t * (2 * a - 5 * b + 4 * c - d + t * (3 * (b - c) + d - a)));
}

#endif
