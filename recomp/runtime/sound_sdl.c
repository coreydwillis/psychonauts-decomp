/* Plays the mixer's output through SDL3. */
#include "runtime.h"
#include "sound.h"

#include <SDL3/SDL.h>

static SDL_AudioStream *stream;

static void SDLCALL more(void *unused, SDL_AudioStream *to, int need, int total) {
    (void)unused, (void)total;
    float block[2 * 512];
    for (int frames = (need + 7) / 8; frames > 0;) {
        int n = frames < 512 ? frames : 512;
        sound_mix(block, n);
        SDL_PutAudioStreamData(to, block, n * 8);
        frames -= n;
    }
}

bool sound_open(void) {
    if (stream) return true;
    const SDL_AudioSpec spec = {SDL_AUDIO_F32, 2, SOUND_RATE};
    if (SDL_InitSubSystem(SDL_INIT_AUDIO))
        stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, more, NULL);
    if (!stream) { rc_log("no sound: %s", SDL_GetError()); return false; }
    SDL_ResumeAudioStreamDevice(stream);
    return true;
}

void sound_close(void) {
    SDL_DestroyAudioStream(stream);
    stream = NULL;
}
