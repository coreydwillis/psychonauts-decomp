// Starts DirectSound for the movies. Names are provisional.
#include "win32.h"
#include "engine.h"
#include "sound_manager.h"

#define SOUND_VF(n) virtual void __stdcall Slot##n();

// IDirectSound
struct EDirectSound {
    SOUND_VF(0) SOUND_VF(1) SOUND_VF(2) SOUND_VF(3) SOUND_VF(4) SOUND_VF(5)
    virtual long __stdcall SetCooperativeLevel(HANDLE window, unsigned long level); // 0x18
};

extern "C" {
WINBASEAPI HANDLE WINAPI FindWindowA(const char *className, const char *title);
long WINAPI DirectSoundCreate(const void *device, EDirectSound **sound, void *outer);
__declspec(dllimport) void *__stdcall BinkOpenDirectSound(unsigned long sound);
__declspec(dllimport) int __stdcall BinkSetSoundSystem(void *(__stdcall *open)(unsigned long), unsigned long sound);
}

static EDirectSound *g_directSound;         // 0x00793300

void StartDirectSound() // 0x0068a680
{
    if (g_directSound)
        return;
    if (DirectSoundCreate(0, &g_directSound, 0) >= 0) {
        HANDLE window = FindWindowA("Psychonauts", "Psychonauts");
        g_directSound->SetCooperativeLevel(window, 1);      // DSSCL_NORMAL
        BinkSetSoundSystem(BinkOpenDirectSound, (unsigned long)g_directSound);
    }
}

void AddSoundMemory(int bytes) // 0x0068a6f0
{
    if (g_isactSoundManager)
        g_isactSoundManager->m_bytes += bytes;
}

void RemoveSoundMemory(int bytes) // 0x0068a720
{
    if (g_isactSoundManager)
        g_isactSoundManager->m_bytes -= bytes;
}
