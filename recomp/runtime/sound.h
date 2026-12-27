/* The mixer in sound.c. sound_sdl.c plays what it makes. */
#ifndef PSY_RECOMP_SOUND_H
#define PSY_RECOMP_SOUND_H

#include <stdbool.h>

enum { SOUND_RATE = 48000 };

bool sound_open(void);      /* start playing; false if there is no way to */
void sound_close(void);
/* The next stereo frames, from the thread that plays them. */
void sound_mix(float *out, int frames);

#endif
