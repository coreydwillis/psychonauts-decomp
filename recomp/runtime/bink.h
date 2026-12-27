/* Decodes the game's videos: Bink version i, with stereo DCT sound. Knows nothing about the game. */
#ifndef PSY_RECOMP_BINK_H
#define PSY_RECOMP_BINK_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum { BINK_TRACKS = 16 };

typedef struct Bink Bink;
typedef struct {
    uint32_t width, height, frames;
    uint32_t rate, divisor;             /* frames per second: rate / divisor */
    uint32_t tracks, track_id[BINK_TRACKS], track_rate[BINK_TRACKS];
} BinkInfo;

/* Both return NULL if it isn't a video this can play. The memory has to stay until bink_close. */
Bink *bink_open_file(const char *path);
Bink *bink_open_memory(const void *data, size_t size);
void bink_close(Bink *b);
const BinkInfo *bink_info(const Bink *b);

/* Decode the next frame. Its sound goes to `sound`, as stereo frames, for one track (an index, -1 for none).
 * False if the frame was damaged: the picture is then only partly new. */
typedef void BinkSound(void *to, const float *stereo, int frames);
bool bink_next(Bink *b, int track, BinkSound *sound, void *to);
/* The current picture as blue, green, red, 255. */
void bink_picture(const Bink *b, uint8_t *to, size_t pitch, uint32_t rows);

#endif
