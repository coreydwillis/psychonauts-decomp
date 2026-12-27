// The sound manager, which plays sounds through the ISACT library.
// Class names in the vtable are from RTTI. Other names are provisional.
#ifndef SOUND_MANAGER_H
#define SOUND_MANAGER_H

#include "engine.h"
#include "pool_elements.h"

typedef ESoundBank ESample;
typedef ESoundCue ESound;
typedef ESoundSource ESoundInstance;
typedef EChannel EPlayingSound;
typedef ELoopingSound ERangeLimit;

struct EVoiceStatus {
    int m_isPlaying;                // 0x00
    char pad4[0x20 - 4];
};

// The interface of the library. Its functions return 0 when they succeed. Only the
// slots that the reconstructed code calls have names, which describe how it uses them.
class ESoundDevice {
public:
    virtual void Vf00(); virtual void Vf04(); virtual void Vf08();
    virtual int LoadBank(int index, const char *name, int flags);      // 0x0c
    virtual void Vf10();
    virtual int LoadBankFromMemory(int index, const char *name, void *data, int flag); // 0x14
    virtual void Vf18(); virtual void Vf1c(); virtual void Vf20(); virtual void Vf24();
    virtual int ReleaseBank(int index);                                // 0x28
    virtual void Vf2c(); virtual void Vf30(); virtual void Vf34(); virtual void Vf38();
    virtual void Vf3c(); virtual void Vf40(); virtual void Vf44(); virtual void Vf48();
    virtual void Vf4c();
    virtual int Update();                                              // 0x50
    virtual void Vf54(); virtual void Vf58(); virtual void Vf5c(); virtual void Vf60();
    virtual void Vf64();
    virtual int ReleaseSample(void *sample);                           // 0x68
    virtual void Vf6c(); virtual void Vf70(); virtual void Vf74();
    virtual int FindCue(void **cue, const char *name, void *sample);   // 0x78
    virtual void Vf7c(); virtual void Vf80(); virtual void Vf84(); virtual void Vf88();
    virtual void Vf8c();
    virtual int GetPriority(int sound, int *priority);                 // 0x90
    virtual void Vf94(); virtual void Vf98(); virtual void Vf9c(); virtual void Vfa0();
    virtual void Vfa4();
    virtual int GetFreeVoices(int *count);                             // 0xa8
    virtual int StopGroup(void *group);                                // 0xac
    virtual int PauseGroup(void *group);                               // 0xb0
    virtual int ResumeGroup(void *group);                              // 0xb4
    virtual int SetDistanceFactor(float factor);                       // 0xb8
    virtual void Vfbc(); virtual void Vfc0(); virtual void Vfc4();
    virtual int SetMasterVolume(float volume);                         // 0xc8
    virtual int SetListenerPosition(const EVec3 *position);          // 0xcc
    virtual void Vfd0();
    virtual int SetListenerOrientation(const EVec3 *dir, const EVec3 *up); // 0xd4
    virtual void Vfd8(); virtual void Vfdc(); virtual void Vfe0(); virtual void Vfe4();
    virtual void Vfe8();
    virtual int CreateVoice(void **voice);                             // 0xec
    virtual int DestroyVoice(void *voice);                             // 0xf0
    virtual void Vff4(); virtual void Vff8(); virtual void Vffc();
    virtual int SetVoiceSample(void *voice, void *data, void *sample, float offset); // 0x100
    virtual void Vf104();
    virtual int ClearVoice(void *voice);                               // 0x108
    virtual int SetVoiceSound(void *voice, int sound);                 // 0x10c
    virtual void Vf110();
    virtual int ResetVoice(void *voice);                               // 0x114
    virtual void Vf118();
    virtual int StartVoice(void *voice, int, int);                     // 0x11c
    virtual void Vf120(); virtual void Vf124(); virtual void Vf128();
    virtual int PauseVoice(void *voice);                               // 0x12c
    virtual int ResumeVoice(void *voice);                              // 0x130
    virtual int StopVoice(void *voice);                                // 0x134
    virtual int GetVoiceStatus(void *voice, EVoiceStatus *status);     // 0x138
    virtual void Vf13c(); virtual void Vf140();
    virtual int SetVoiceParameter(void *voice, float value);           // 0x144
    virtual int SetVoiceMode(void *voice, int relative);               // 0x148
    virtual int SetVoicePosition(void *voice, const EVec3 *position); // 0x14c
    virtual void Vf150(); virtual void Vf154(); virtual void Vf158(); virtual void Vf15c();
    virtual void Vf160(); virtual void Vf164(); virtual void Vf168(); virtual void Vf16c();
    virtual void Vf170(); virtual void Vf174(); virtual void Vf178(); virtual void Vf17c();
    virtual void Vf180(); virtual void Vf184(); virtual void Vf188(); virtual void Vf18c();
    virtual void Vf190(); virtual void Vf194(); virtual void Vf198(); virtual void Vf19c();
    virtual void Vf1a0(); virtual void Vf1a4(); virtual void Vf1a8(); virtual void Vf1ac();
    virtual void Vf1b0(); virtual void Vf1b4(); virtual void Vf1b8(); virtual void Vf1bc();
    virtual void Vf1c0(); virtual void Vf1c4(); virtual void Vf1c8(); virtual void Vf1cc();
    virtual void Vf1d0(); virtual void Vf1d4(); virtual void Vf1d8(); virtual void Vf1dc();
    virtual void Vf1e0(); virtual void Vf1e4(); virtual void Vf1e8(); virtual void Vf1ec();
    virtual void Vf1f0(); virtual void Vf1f4(); virtual void Vf1f8(); virtual void Vf1fc();
    virtual void Vf200(); virtual void Vf204(); virtual void Vf208(); virtual void Vf20c();
    virtual void Vf210(); virtual void Vf214(); virtual void Vf218(); virtual void Vf21c();
    virtual void Vf220(); virtual void Vf224(); virtual void Vf228(); virtual void Vf22c();
    virtual void Vf230(); virtual void Vf234(); virtual void Vf238(); virtual void Vf23c();
    virtual void Vf240(); virtual void Vf244();
    virtual int FindGroup(void **group, const char *name);             // 0x248
    virtual void Vf24c(); virtual void Vf250();
    virtual int SetGroupVolume(void *group, float volume);             // 0x254
};

struct ESoundBankName {
    const char *m_name;             // 0x00
    int m_index;                    // 0x04
};

// The order of g_soundGroupNames.
enum ESoundCategory {
    SOUND_MUSIC, SOUND_EMOBAG, SOUND_MENU, SOUND_OATMEAL, SOUND_VOICE, SOUND_FX,
    SOUND_AMBFX, SOUND_FOOTSTEPS, SOUND_GIOFX, SOUND_CUTSCENE, SOUND_BUBBLE, SOUND_ALL,
    SOUND_CATEGORIES
};

class EISACTSoundManager : public ESoundManager {
public:
    virtual void UnregisterWaveBank(void *handle);
    virtual void DeleteSoundBank(void *sample);
    virtual void DeleteSoundCue(void *sound);
    virtual const char *GetCueName(void *sound);
    virtual void *PlaySoundCue(void *sound, void *sound_instance, bool force);
    virtual void StopSoundCue(void *sound, void *entity_instance, void *sound_instance);
    virtual bool SoundCueIsPlaying(void *sound);
    virtual void StopSoundsOnSource(void *instance);
    virtual int SoundCueNumRefs(void *sound);
    virtual int SoundCueLength(void *sound);
    virtual bool IsSoundCueInCategory(void *sound, int flag);
    virtual bool IsActive();
    virtual void DoWork(float seconds);
    virtual int ProcessNotifications();
    virtual bool IsDolbyDigital();
    virtual void StopAll();
    virtual void StopCategory(int category);
    virtual void SetSoundMuted(int category);
    virtual void MuteCategory(int category, float seconds);
    virtual void MuteNonCutscene();
    virtual void UnmuteCategory(int category);
    virtual void UnmuteNonCutscene();
    virtual void PauseAll();
    virtual void PauseCategory(int category);
    virtual void ResumeAll();
    virtual void ResumeCategory(int category);
    virtual void PauseNonMenu();
    virtual void ResumeNonMenu();
    virtual void PauseNonBubble();
    virtual void ResumeNonBubble();
    virtual void SetDesiredCategoryVolume(int category, float volume, float time);
    virtual void SetCategoryVolume(int category, float volume);
    virtual void SetMusicVolume(float volume, float time);
    virtual void SetFXVolume(float volume, float time);
    virtual void SetVoiceVolume(float volume, float time);
    virtual void SetMasterVolume(float volume, float time);
    virtual void SetDucking(bool enable);
    virtual float GetDesiredCategoryVolume(int category);
    virtual float GetActualCategoryVolume(int category);
    virtual float GetCategoryAdjustment(int category);
    virtual int GetRealXACTVolume(int category);
    virtual void SetTriggerVariable(unsigned int variable, float value, unsigned int unknown);
    virtual float GetTriggerVariable(unsigned int variable);
    virtual void SetParameterControl(const char *name, float value, void *instance, void *sound);
    virtual void *RequestSoundSource(void *owner, const EVec3 &position, void **replaced);
    virtual void FreeSoundSource(void *instance, void *owner);
    virtual bool ProcessSoundSource(void *instance, const EVec3 &position);
    virtual void SetDistanceFactor(float factor);
    virtual void SetRolloffFactor(float factor);
    virtual void SetSoundSourceEcho(void *instance, bool enable);
    virtual bool IsSourcePlayingCategory(void *instance, int category);
    virtual bool IsEntityPlayingCategory(EEntity *entity, int category);
    virtual void AssociateEntityWithInstance(EEntity *entity, void *sound_instance);
    virtual void SetSoundSourceSleeping(void *owner, bool mute);
    virtual void SetListenerPosition(const EVec3 &position);
    virtual void SetListenerOrientation(const EVec3 &dir, const EVec3 &up);
    virtual void CommitListenerSettings();
    virtual void DebugDumpSounds(bool all);
    virtual void DumpConcurrency();
    virtual void ClearConcurrency();
    virtual void Set2DAttenuation(int value);
    virtual int GetMemUsage();
    virtual bool loadEffectsImage(int);
    float GetMusicParameter() { return m_musicParameter; }
    void stopAllBySource(unsigned int id, bool now);
    void stopAllBySource(ESoundInstance *instance, bool now);
    void stopAllByCue(unsigned int id, bool now);
    ESample *GetSoundBank(unsigned int id);
    ESoundInstance *getFurthestSoundSource();
    ESoundBankName *isactFindSampleBank(const char *path);
    int isactLoadSampleBank(const char *path, bool fromMemory, void *data, bool flag);
    void ReleaseBank(int index);
    void *GetGroup(int category);
    float isactVolume(float volume);
    void FindGroups();
    bool isactGetCategoryFromGroupHandle(void *group, int *category);
    bool isactVoiceCheck(ESound *sound);
    unsigned int GetNumOpenALDeviceStrings();          // 0x0068f3b0
    void *GetOpenALDeviceString(unsigned int index);    // 0x0068f3d0

    int m_bytes;                            // 0x04, memory used by sounds
    bool m_available;                       // 0x08
    bool m_dolbyDigital;                    // 0x09
    char padc[0x18 - 0xa];
    EDataArray<EWaveBank> *m_18;  // 0x18
    EDataArray<ESample> *m_samples;         // 0x1c
    EDataArray<ESound> *m_sounds;           // 0x20
    EDataArray<ESoundInstance> *m_instances;    // 0x24
    float m_fxVolume;                       // 0x28
    float m_voiceVolume;                    // 0x2c
    float m_musicVolume;                    // 0x30
    bool m_ducking;                         // 0x34
    char pad35[0x3c - 0x35];
    EVec3 m_listenerPosition;             // 0x3c
    EVec3 m_listenerDir;                  // 0x48
    EVec3 m_listenerUp;                   // 0x54
    EDataArray<EPlayingSound> *m_playing;   // 0x60
    ESoundBankName *m_banks[0x100];         // 0x64, the loaded ones
    void *m_defaultInstance;                // 0x464, provisional name
    char pad468[0x470 - 0x468];
    float m_masterVolume;                   // 0x470
    float m_musicParameter;                 // 0x474
    char pad478[0x4a4 - 0x478];
    TArray<void *> m_streams;               // 0x4a4
};

extern ESoundDevice *g_soundDevice;         // 0x007932f8
extern EISACTSoundManager *g_isactSoundManager;     // 0x007932fc
extern int g_soundResult;                   // 0x007932c0
extern int g_soundFrame;                    // 0x00793304
extern EDataArray<ERangeLimit> g_rangeLimits;   // 0x00793308
extern EVec3 g_soundOrigin;               // 0x007952b8
extern EVec3 g_soundUp;                   // 0x007952e0
extern EVec3 g_soundForward;              // 0x007952ec

extern ESoundBankName g_soundBankNames[102];    // 0x00781880
extern const char *g_soundGroupNames[SOUND_CATEGORIES];     // 0x00781bb0
extern void *g_soundGroups[SOUND_CATEGORIES];       // 0x007932c4
extern float g_soundBaseLevels[SOUND_CATEGORIES];   // 0x00781c48, decibels
extern float g_soundDuckLevels[SOUND_CATEGORIES];   // 0x00781c78, added while ducking
extern float g_soundUserVolumes[SOUND_CATEGORIES];  // 0x00781ca8
extern float g_soundTargetVolumes[SOUND_CATEGORIES];    // 0x00781cd8
extern float g_soundVolumes[SOUND_CATEGORIES];      // 0x00781d08
extern float g_soundFadeTimes[SOUND_CATEGORIES];    // 0x00793354
extern int g_soundCategoryValues[SOUND_CATEGORIES]; // 0x00793384

void UpdateRangeLimits();
void RemoveRangeLimits(unsigned int playingId);
void RemoveAllRangeLimits();
void PauseOutOfRange();

#endif
