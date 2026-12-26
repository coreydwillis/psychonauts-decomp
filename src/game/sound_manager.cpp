// The sound manager and the sounds it plays. Names are provisional, except the class name.
#include <string.h>
#include <math.h>
#include "sound_manager.h"

// Text for the log. The release build does not write it, but still picks the words.
#define SOUND_LOG(args) (void)args

static const float EPSILON = 1e-5f;

// Square of the distance at which sounds are no longer heard.
static const float SOUND_RANGE_SQ = 9e6f;

EDataArray<ERangeLimit> g_rangeLimits("looping sounds", 32, EDataArray<ERangeLimit>::CAN_GROW, 0);  // 0x006fb2d0, 0x006fbce0

inline float Distance(const Vector3 &a, const Vector3 &b) { return Sqrt(DistanceSq(a, b)); }

void EISACTSoundManager::Vf0c(void *handle) // 0x0068bba0
{
    if (!IsAvailable() || !handle)
        return;
    m_18->ElementDeleteByID((unsigned int)(size_t)handle);
}

// Also deletes the sounds that use the sample.
void EISACTSoundManager::ReleaseSample(void *sample) // 0x0068c560
{
    if (!IsAvailable() || !sample)
        return;
    int i = 0;
    ESound *sound = &m_sounds->m_data[i];
    for (; i <= m_sounds->m_lastIndex; i++, sound++) {
        if (!m_sounds->ElementIsUsed(sound))
            continue;
        if (sound->m_4 == (int)(size_t)sample)
            m_sounds->ElementDelete(sound);
    }
    m_samples->ElementDeleteByID((unsigned int)(size_t)sample);
    FindGroups();
}

const char *EISACTSoundManager::GetSoundName(void *sound) // 0x0068ce10
{
    return "Unknown";
}

void EISACTSoundManager::Stop(void *sound, void *instance, void *playingId) // 0x0068d0b0
{
    if (!IsAvailable() || !sound)
        return;
    EPlayingSound *playing = 0;
    if (instance) {
        StopInstance((unsigned int)(size_t)instance, false);
    } else if (playingId) {
        playing = m_playing->ElementTryToGet((unsigned int)(size_t)playingId);
        if (playing)
            playing->Stop(false);
    } else if (sound) {
        StopSound((unsigned int)(size_t)sound, false);
    }
}

bool EISACTSoundManager::IsAvailable() // 0x0068a9c0
{
    return m_available;
}

int EISACTSoundManager::Vf50() // 0x0068a9e0
{
    return 0;
}

bool EISACTSoundManager::IsDolbyDigital() // 0x0068a9f0
{
    return m_dolbyDigital;
}

float EISACTSoundManager::GetTargetVolume(int category) // 0x0068aa10
{
    return g_soundTargetVolumes[category];
}

float EISACTSoundManager::GetVolume(int category) // 0x0068aa30
{
    return g_soundVolumes[category];
}

float EISACTSoundManager::GetBaseLevel(int category) // 0x0068aa50
{
    return g_soundBaseLevels[category] + (m_ducking ? g_soundDuckLevels[category] : 0.0f);
}

int EISACTSoundManager::Vfbc(int category) // 0x0068aaa0
{
    return g_soundCategoryValues[category];
}

void EISACTSoundManager::Vffc() // 0x0068aac0
{
}

void EISACTSoundManager::DumpChannels() // 0x0068aad0
{
}

void EISACTSoundManager::Vf108() // 0x0068aae0
{
}

void EISACTSoundManager::Set2DAttenuation(int value) // 0x0068aaf0
{
}

int EISACTSoundManager::Vf110() // 0x0068ab00
{
    return 0;
}

bool EISACTSoundManager::Vf114(int) // 0x0068ab10
{
    return true;
}

void EISACTSoundManager::Update(float seconds) // 0x0068d2e0
{
    if (!IsAvailable())
        return;
    int i;
    for (i = 0; i < SOUND_CATEGORIES; i++) {
        if (g_soundFadeTimes[i] > 0) {
            float change = g_soundTargetVolumes[i] - g_soundVolumes[i];
            float part = seconds / g_soundFadeTimes[i];
            if (part > 1)
                part = 1.0f;
            g_soundVolumes[i] += change * part;
            g_soundFadeTimes[i] -= seconds;
            if (g_soundFadeTimes[i] < 0)
                g_soundFadeTimes[i] = 0.0f;
            ApplyCategoryVolume(i, g_soundVolumes[i]);
        }
    }
    for (i = 0; i < m_instances->m_capacity; i++) {
        ESoundInstance *instance = &m_instances->m_data[i];
        if (!m_instances->ElementIsUsed(instance))
            continue;
        instance->EndUpdate();
    }
    for (i = 0; i < m_playing->m_capacity; i++) {
        EPlayingSound *playing = &m_playing->m_data[i];
        if (!m_playing->ElementIsUsed(playing))
            continue;
        if (!playing->Update(m_listenerPosition))
            m_playing->ElementDelete(playing);
    }
    UpdateRangeLimits();
    g_soundDevice->Update();
    g_soundFrame++;
}

void EISACTSoundManager::StopAll() // 0x0068d4e0
{
    if (!IsAvailable())
        return;
    for (int i = 0; i < m_playing->m_capacity; i++) {
        EPlayingSound *playing = &m_playing->m_data[i];
        if (m_playing->ElementIsUsed(playing)) {
            playing->Stop(true);
            m_playing->ElementDelete(playing);
        }
    }
    RemoveAllRangeLimits();
}

void EISACTSoundManager::StopCategory(int category) // 0x0068d570
{
    if (!IsAvailable())
        return;
    void *group = GetGroup(category);
    if (group)
        g_soundDevice->StopGroup(group);
}

void EISACTSoundManager::Vf60(int category) // 0x0068d5d0
{
    IsAvailable();
}

void EISACTSoundManager::MuteCategory(int category, float seconds) // 0x0068d5f0
{
    if (!IsAvailable())
        return;
    if (category == SOUND_ALL) {
        for (int i = 0; i < SOUND_ALL; i++)
            SetCategoryVolume(i, 0.0f, seconds);
    } else {
        SetCategoryVolume(category, 0.0f, seconds);
    }
}

void EISACTSoundManager::Vf68() // 0x0068d680
{
    IsAvailable();
}

void EISACTSoundManager::UnmuteCategory(int category) // 0x0068d6a0
{
    if (!IsAvailable())
        return;
    float time = 0.15f;
    if (category == SOUND_ALL) {
        for (int i = 0; i < SOUND_ALL; i++)
            SetCategoryVolume(i, g_soundUserVolumes[i], time);
    } else {
        SetCategoryVolume(category, g_soundUserVolumes[category], time);
    }
}

void EISACTSoundManager::Vf70() // 0x0068d750
{
    IsAvailable();
}

void EISACTSoundManager::PauseAll() // 0x0068d770
{
    if (!IsAvailable())
        return;
    g_soundDevice->PauseGroup(0);
}

void EISACTSoundManager::PauseCategory(int category) // 0x0068d7b0
{
    if (!IsAvailable())
        return;
    void *group = GetGroup(category);
    if (group)
        g_soundDevice->PauseGroup(group);
}

void EISACTSoundManager::ResumeAll() // 0x0068d810
{
    if (!IsAvailable())
        return;
    g_soundDevice->ResumeGroup(0);
    PauseOutOfRange();
}

void EISACTSoundManager::ResumeCategory(int category) // 0x0068d850
{
    if (!IsAvailable())
        return;
    void *group = GetGroup(category);
    if (group) {
        g_soundDevice->ResumeGroup(group);
        PauseOutOfRange();
    }
}

void EISACTSoundManager::PauseNonMenu() // 0x0068d8b0
{
    if (!IsAvailable())
        return;
    PauseCategory(SOUND_MUSIC);
    PauseCategory(SOUND_OATMEAL);
    PauseCategory(SOUND_VOICE);
    PauseCategory(SOUND_FX);
    PauseCategory(SOUND_AMBFX);
    PauseCategory(SOUND_FOOTSTEPS);
    PauseCategory(SOUND_CUTSCENE);
    PauseCategory(SOUND_BUBBLE);
    PauseCategory(SOUND_EMOBAG);
}

void EISACTSoundManager::ResumeNonMenu() // 0x0068d960
{
    if (!IsAvailable())
        return;
    ResumeCategory(SOUND_MUSIC);
    ResumeCategory(SOUND_OATMEAL);
    ResumeCategory(SOUND_VOICE);
    ResumeCategory(SOUND_FX);
    ResumeCategory(SOUND_AMBFX);
    ResumeCategory(SOUND_FOOTSTEPS);
    ResumeCategory(SOUND_CUTSCENE);
    ResumeCategory(SOUND_BUBBLE);
    ResumeCategory(SOUND_EMOBAG);
}

// Like PauseNonMenu, but thought bubbles and emotional baggage go on.
void EISACTSoundManager::PauseWorld() // 0x0068da30
{
    if (!IsAvailable())
        return;
    PauseCategory(SOUND_MUSIC);
    PauseCategory(SOUND_OATMEAL);
    PauseCategory(SOUND_VOICE);
    PauseCategory(SOUND_FX);
    PauseCategory(SOUND_AMBFX);
    PauseCategory(SOUND_FOOTSTEPS);
    PauseCategory(SOUND_CUTSCENE);
}

void EISACTSoundManager::ResumeWorld() // 0x0068dac0
{
    if (!IsAvailable())
        return;
    ResumeCategory(SOUND_MUSIC);
    ResumeCategory(SOUND_OATMEAL);
    ResumeCategory(SOUND_VOICE);
    ResumeCategory(SOUND_FX);
    ResumeCategory(SOUND_AMBFX);
    ResumeCategory(SOUND_FOOTSTEPS);
    ResumeCategory(SOUND_CUTSCENE);
}

void EISACTSoundManager::SetCategoryVolume(int category, float volume, float time) // 0x0068db60
{
    if (!IsAvailable())
        return;
    float linear = volume;
    float decibels;
    if (volume > EPSILON) {
        decibels = log10f(volume) * 20.0;
        decibels = g_soundBaseLevels[category] + (m_ducking ? g_soundDuckLevels[category] : 0.0f) + decibels;
        volume = powf(10.0f, decibels * 0.05);
    } else {
        decibels = -5000.0f;
    }
    g_soundTargetVolumes[category] = volume;
    g_soundFadeTimes[category] = time;
    if (time > 0)
        return;
    ApplyCategoryVolume(category, volume);
}

void EISACTSoundManager::ApplyCategoryVolume(int category, float volume) // 0x0068dc60
{
    if (!IsAvailable())
        return;
    if (volume > 1)
        volume = 1.0f;
    int decibels;
    if (volume < 0)
        decibels = (int)volume;
    else if (volume > EPSILON)
        decibels = (int)(log10f(volume) * 20.0 * 100.0);
    else
        decibels = -5000;
    void *group = GetGroup(category);
    if (group)
        g_soundDevice->SetGroupVolume(group, ToGroupVolume(volume));
}

void EISACTSoundManager::SetMusicVolume(float volume, float time) // 0x0068dd40
{
    if (!IsAvailable())
        return;
    m_musicVolume = volume;
    g_soundUserVolumes[SOUND_MUSIC] = volume;
    g_soundUserVolumes[SOUND_CUTSCENE] = volume;
    SetCategoryVolume(SOUND_MUSIC, volume, time);
    SetCategoryVolume(SOUND_CUTSCENE, volume, time);
}

void EISACTSoundManager::SetFXVolume(float volume, float time) // 0x0068ddc0
{
    if (!IsAvailable())
        return;
    m_fxVolume = volume;
    g_soundUserVolumes[SOUND_MENU] = volume;
    g_soundUserVolumes[SOUND_OATMEAL] = volume;
    g_soundUserVolumes[SOUND_FX] = volume;
    g_soundUserVolumes[SOUND_AMBFX] = volume;
    g_soundUserVolumes[SOUND_FOOTSTEPS] = volume;
    g_soundUserVolumes[SOUND_GIOFX] = volume;
    g_soundUserVolumes[SOUND_BUBBLE] = volume;
    g_soundUserVolumes[SOUND_EMOBAG] = volume;
    SetCategoryVolume(SOUND_MENU, volume, time);
    SetCategoryVolume(SOUND_OATMEAL, volume, time);
    SetCategoryVolume(SOUND_FX, volume, time);
    SetCategoryVolume(SOUND_AMBFX, volume, time);
    SetCategoryVolume(SOUND_FOOTSTEPS, volume, time);
    SetCategoryVolume(SOUND_GIOFX, volume, time);
    SetCategoryVolume(SOUND_BUBBLE, volume, time);
    SetCategoryVolume(SOUND_EMOBAG, volume, time);
}

void EISACTSoundManager::SetVoiceVolume(float volume, float time) // 0x0068df40
{
    if (!IsAvailable())
        return;
    m_voiceVolume = volume;
    g_soundUserVolumes[SOUND_VOICE] = volume;
    SetCategoryVolume(SOUND_VOICE, volume, time);
}

// The time is not used.
void EISACTSoundManager::SetMasterVolume(float volume, float time) // 0x0068dfa0
{
    if (!IsAvailable())
        return;
    m_masterVolume = volume;
    volume = Clamp(volume, 0.0f, 1.0f);
    g_soundDevice->SetMasterVolume(volume);
}

// Lowers everything except voices, menus and emotional baggage.
void EISACTSoundManager::SetDucking(bool enable) // 0x0068e020
{
    if (!IsAvailable())
        return;
    if (enable == m_ducking)
        return;
    float time = 0.15f;
    m_ducking = enable;
    SetCategoryVolume(SOUND_MUSIC, m_musicVolume, time);
    SetCategoryVolume(SOUND_EMOBAG, m_fxVolume, time);
    SetCategoryVolume(SOUND_MENU, m_fxVolume, time);
    SetCategoryVolume(SOUND_OATMEAL, m_fxVolume, time);
    SetCategoryVolume(SOUND_FX, m_fxVolume, time);
    SetCategoryVolume(SOUND_AMBFX, m_fxVolume, time);
    SetCategoryVolume(SOUND_FOOTSTEPS, m_fxVolume, time);
    SetCategoryVolume(SOUND_VOICE, m_voiceVolume, time);
}

// Applies to the music that is playing.
void EISACTSoundManager::SetTriggerVariable(unsigned int variable, float value, unsigned int unknown) // 0x0068e190
{
    if (!IsAvailable())
        return;
    m_musicParameter = value;
    if (value > 0.3)
        value = 0.25f;
    for (int i = 0; i < m_playing->m_capacity; i++) {
        EPlayingSound *playing = &m_playing->m_data[i];
        if (m_playing->ElementIsUsed(playing)) {
            if (playing->GetSound()->m_18 == SOUND_MUSIC)
                g_soundDevice->SetVoiceParameter(playing->m_voice, value * 10.0);
        }
    }
}

float EISACTSoundManager::GetTriggerVariable(unsigned int variable) // 0x0068e270
{
    return 0.0f;
}

void EISACTSoundManager::SetParameterControl(const char *name, float value, void *playingId, void *sound) // 0x0068e280
{
    if (playingId) {
        EPlayingSound *playing = m_playing->ElementTryToGet((unsigned int)(size_t)playingId);
        if (playing)
            g_soundDevice->SetVoiceParameter(playing->m_voice, value);
    }
}

// When all are taken, a new instance replaces the farthest one, unless it is farther itself.
// OB-010: crashes if there is none to replace. See docs/original-bugs.md.
void *EISACTSoundManager::NewInstance(void *owner, const Vector3 &position, void **replaced) // 0x0068e2e0
{
    if (!IsAvailable())
        return 0;
    unsigned int handle = m_instances->ElementNew();
    *replaced = 0;
    if (!handle) {
        ESoundInstance *farthest = FindFarthestInstance();
        float newDistanceSq = (position - m_listenerPosition).LengthSq();
        if (farthest->m_distanceSq < newDistanceSq)
            return 0;
        StopInstance(farthest, true);
        *replaced = farthest->m_owner;
        m_instances->ElementDelete(farthest);
        handle = m_instances->ElementNew();
    }
    ESoundInstance *instance = m_instances->ElementGet(handle);
    instance->SetOwner(owner);
    instance->SetPosition(position, m_listenerPosition, true);
    return (void *)(size_t)handle;
}

void EISACTSoundManager::DeleteInstance(void *handle, void *owner) // 0x0068e3e0
{
    if (!IsAvailable() || !handle)
        return;
    ESoundInstance *instance = m_instances->ElementTryToGet((unsigned int)(size_t)handle);
    if (instance) {
        if (!owner || owner == instance->m_owner) {
            StopInstance((unsigned int)(size_t)handle, false);
            m_instances->ElementDelete(instance);
        }
    }
}

// Deletes the instance if nothing plays on it any more.
bool EISACTSoundManager::UpdateInstance(void *handle, const Vector3 &position) // 0x0068e460
{
    if (!IsAvailable() || !handle)
        return false;
    ESoundInstance *instance = m_instances->ElementTryToGet((unsigned int)(size_t)handle);
    if (!instance)
        return false;
    if (!instance->m_playing) {
        StopInstance(instance, true);
        m_instances->ElementDelete(instance);
        return false;
    }
    instance->SetPosition(position, m_listenerPosition, false);
    instance->m_distanceSq = (position - m_listenerPosition).LengthSq();
    return true;
}

void EISACTSoundManager::SetDistanceFactor(float factor) // 0x0068e510
{
    if (!IsAvailable())
        return;
    g_soundDevice->SetDistanceFactor(factor);
}

void EISACTSoundManager::SetRolloffFactor(float factor) // 0x0068e550
{
    IsAvailable();
}

void EISACTSoundManager::SetEcho(void *instance, bool enable) // 0x0068e570
{
    IsAvailable();
}

bool EISACTSoundManager::IsEntityPlayingCategory(EEntity *entity, int category) // 0x0068e650
{
    if (!IsAvailable())
        return false;
    for (int i = 0; i < m_playing->m_capacity; i++) {
        EPlayingSound *playing = &m_playing->m_data[i];
        if (m_playing->ElementIsUsed(playing)) {
            if (playing->GetSound()->m_18 == category && playing->GetEntity() == entity)
                return true;
        }
    }
    return false;
}

void EISACTSoundManager::AttachInstance(EEntity *entity, void *playingId) // 0x0068e6f0
{
    if (!IsAvailable())
        return;
    EPlayingSound *playing = m_playing->ElementTryToGet((unsigned int)(size_t)playingId);
    if (playing)
        playing->m_entity = entity;
}

void EISACTSoundManager::MuteInstance(void *owner, bool mute) // 0x0068e740
{
    if (!IsAvailable())
        return;
    for (int i = 0; i <= m_instances->m_lastIndex; i++) {
        ESoundInstance *instance = &m_instances->m_data[i];
        if (m_instances->ElementIsUsed(instance)) {
            if (instance->GetOwner() == owner) {
                instance->m_muted = mute;
                return;
            }
        }
    }
}

// The library has z the other way around.
void EISACTSoundManager::SetListenerPosition(const Vector3 &position) // 0x0068e7d0
{
    if (!IsAvailable())
        return;
    if (Distance(position, m_listenerPosition) < EPSILON)
        return;
    Vector3 pos = position;
    pos.z = -pos.z;
    g_soundDevice->SetListenerPosition(&pos);
    m_listenerPosition = position;
}

void EISACTSoundManager::SetListenerOrientation(const Vector3 &dir, const Vector3 &up) // 0x0068e890
{
    if (!IsAvailable())
        return;
    if (Distance(dir, m_listenerDir) < EPSILON && Distance(up, m_listenerUp) < EPSILON)
        return;
    Vector3 forward = dir;
    Vector3 top = up;
    forward.z = -forward.z;
    top.z = -top.z;
    g_soundDevice->SetListenerOrientation(&forward, &top);
    m_listenerDir = dir;
    m_listenerUp = up;
}

void EISACTSoundManager::DeleteSound(void *sound) // 0x0068cdd0
{
    if (!IsAvailable() || !sound)
        return;
    m_sounds->ElementDeleteByID((unsigned int)(size_t)sound);
}

bool EISACTSoundManager::IsPlaying(void *handle) // 0x0068d140
{
    if (!IsAvailable() || !handle)
        return false;
    ESound *sound = m_sounds->ElementGet((unsigned int)(size_t)handle);
    if (!sound)
        return false;
    return sound->m_8 > 0;
}

void EISACTSoundManager::StopOnInstance(void *instance) // 0x0068d1a0
{
    if (!IsAvailable())
        return;
    StopInstance((unsigned int)(size_t)instance, false);
}

int EISACTSoundManager::GetPlayCount(void *handle) // 0x0068d1e0
{
    if (!IsAvailable() || !handle)
        return -1;
    ESound *sound = m_sounds->ElementGet((unsigned int)(size_t)handle);
    if (!sound)
        return 0;
    return sound->m_8;
}

// Without a handle to an instance, plays on the default one. Returns a handle or 0. A
// sound that loops is not started again on the same instance while its range is checked.
void *EISACTSoundManager::Play(void *handle, void *instanceHandle, bool force) // 0x0068ce30
{
    if (!IsAvailable() || !handle)
        return 0;
    ESound *sound = m_sounds->ElementTryToGet((unsigned int)(size_t)handle);
    if (!sound)
        return 0;
    if (!CanPlay(sound))
        return 0;
    ESoundInstance *emitter = 0;
    if (instanceHandle)
        emitter = m_instances->ElementTryToGet((unsigned int)(size_t)instanceHandle);
    else
        emitter = m_instances->ElementTryToGet((unsigned int)(size_t)m_defaultInstance);
    if (!emitter)
        return 0;
    if (emitter && emitter->IsPositional() && !force && !sound->m_14 && emitter->m_distanceSq > SOUND_RANGE_SQ)
        return 0;
    if (emitter && emitter->m_playing && sound->m_14) {
        for (int i = 0; i <= g_rangeLimits.m_lastIndex; i++) {
            ERangeLimit *limit = &g_rangeLimits.m_data[i];
            if (!g_rangeLimits.ElementIsUsed(limit))
                continue;
            if (limit->m_instance == emitter && limit->m_sound == sound)
                return 0;
        }
    }
    unsigned int newId = m_playing->ElementNew();
    if (!newId)
        return 0;
    EPlayingSound *channel = m_playing->ElementGet(newId);
    if (emitter->IsRelative())
        channel->MakeRelative();
    if (!channel->Start(sound)) {
        m_playing->ElementDelete(channel);
        return 0;
    }
    channel->SetInstance(emitter);
    emitter->m_playing++;
    if (!force && emitter && emitter->IsPositional() && sound->m_14) {
        unsigned int rangeLimitId = g_rangeLimits.ElementNew();
        ERangeLimit *rangeLimit = g_rangeLimits.ElementGet(rangeLimitId);
        rangeLimit->m_instance = emitter;
        rangeLimit->m_rangeSq = SOUND_RANGE_SQ;
        rangeLimit->m_playingId = channel->m_dataId;
        rangeLimit->m_sound = sound;
    }
    return (void *)(size_t)channel->m_dataId;
}

int EISACTSoundManager::GetCueLength(void *handle) // 0x0068d230
{
    if (!IsAvailable() || !handle)
        return 0;
    ESound *sound = m_sounds->ElementGet((unsigned int)(size_t)handle);
    if (!sound)
        return 0;
    return sound->m_10;
}

// The flag is a category.
bool EISACTSoundManager::HasFlag(void *handle, int flag) // 0x0068d280
{
    if (!IsAvailable())
        return false;
    ESound *sound = m_sounds->ElementTryToGet((unsigned int)(size_t)handle);
    if (sound)
        return sound->m_18 == flag;
    return false;
}

// On any instance if the handle is 0.
// OB-006: also on any instance if the instance is gone. See docs/original-bugs.md.
bool EISACTSoundManager::IsCategoryPlaying(void *handle, int category) // 0x0068e590
{
    if (!IsAvailable())
        return false;
    ESoundInstance *instance = 0;
    if (handle)
        instance = m_instances->ElementTryToGet((unsigned int)(size_t)handle);
    for (int i = 0; i < m_playing->m_capacity; i++) {
        EPlayingSound *playing = &m_playing->m_data[i];
        if (m_playing->ElementIsUsed(playing)) {
            if (playing->GetSound()->m_18 == category) {
                if (!instance || instance == playing->GetInstance())
                    return true;
            }
        }
    }
    return false;
}

void EISACTSoundManager::StopInstance(unsigned int id, bool flag) // 0x0068ee10
{
    ESoundInstance *instance = m_instances->ElementTryToGet(id);
    if (instance)
        StopInstance(instance, flag);
}

// The flag is not used.
void EISACTSoundManager::StopInstance(ESoundInstance *instance, bool flag) // 0x0068ee50
{
    for (int i = 0; i < m_playing->m_capacity; i++) {
        EPlayingSound *playing = &m_playing->m_data[i];
        if (m_playing->ElementIsUsed(playing)) {
            if (playing->GetInstance() == instance)
                m_playing->ElementDelete(playing);
        }
    }
}

ESample *EISACTSoundManager::FindSample(unsigned int id) // 0x0068ef60
{
    ESample *sample = m_samples->ElementTryToGet(id);
    return sample;
}

void EISACTSoundManager::StopSound(unsigned int id, bool now) // 0x0068eed0
{
    ESound *sound = m_sounds->ElementTryToGet(id);
    if (!sound)
        return;
    for (int i = 0; i < m_playing->m_capacity; i++) {
        EPlayingSound *playing = &m_playing->m_data[i];
        if (m_playing->ElementIsUsed(playing)) {
            if (playing->GetSound() == sound)
                playing->Stop(now);
        }
    }
}

// Leaves out instances that move with the listener.
ESoundInstance *EISACTSoundManager::FindFarthestInstance() // 0x0068ea50
{
    if (!IsAvailable())
        return 0;
    ESoundInstance *current = 0;
    ESoundInstance *farthest = 0;
    for (int idx = 0; idx < m_instances->m_capacity; idx++) {
        current = &m_instances->m_data[idx];
        if (current->IsRelative())
            continue;
        if (!farthest)
            farthest = current;
        else if (current->m_distanceSq > farthest->m_distanceSq)
            farthest = current;
    }
    return farthest;
}

// OB-009: reads past the end of the table if the name is not in it. See docs/original-bugs.md.
ESoundBankName *EISACTSoundManager::FindBank(const char *path) // 0x0068eb00
{
    const char *name = strrchr(path, '/');
    if (!name)
        name = strrchr(path, '\\');
    if (name)
        name++;
    else
        name = path;
    for (int i = 0; i < 0x100; i++) {
        if (!_stricmp(name, g_soundBankNames[i].m_name))
            return &g_soundBankNames[i];
    }
    return 0;
}

int EISACTSoundManager::LoadBank(const char *path, bool fromMemory, void *data, bool flag) // 0x0068eba0
{
    ESoundBankName *entry = FindBank(path);
    if (!entry)
        return -1;
    int index = entry->m_index;
    if (m_banks[index])
        return index;
    if (fromMemory)
        g_soundResult = g_soundDevice->LoadBankFromMemory(index, path, data, flag ? 1 : 0);
    else
        g_soundResult = g_soundDevice->LoadBank(index, path, 0);
    if (g_soundResult)
        return -1;
    m_banks[index] = entry;
    return index;
}

void EISACTSoundManager::ReleaseBank(int index) // 0x0068ec60
{
    if (index < 0 || index > 0xff)
        return;
    if (!m_banks[index])
        return;
    if (g_soundDevice->ReleaseBank(index))
        return;
    m_banks[index] = 0;
}

// OB-011: scripts can pass a category that is out of range. See docs/original-bugs.md.
void *EISACTSoundManager::GetGroup(int category) // 0x0068ecc0
{
    return g_soundGroups[category];
}

float EISACTSoundManager::ToGroupVolume(float volume) // 0x0068ece0
{
    return volume;
}

void EISACTSoundManager::FindGroups() // 0x0068ecf0
{
    for (int i = 0; i < SOUND_CATEGORIES; i++) {
        if (g_soundDevice->FindGroup(&g_soundGroups[i], g_soundGroupNames[i]))
            g_soundGroups[i] = 0;
    }
}

bool EISACTSoundManager::FindCategory(void *group, int *category) // 0x0068ed60
{
    for (unsigned int i = 0; i < SOUND_CATEGORIES; i++) {
        if (g_soundGroups[i] == group) {
            *category = i;
            return true;
        }
    }
    return false;
}

bool EISACTSoundManager::CanPlay(ESound *sound) // 0x0068edb0
{
    int freeVoices;
    int priority;
    g_soundDevice->GetFreeVoices(&freeVoices);
    g_soundDevice->GetPriority(sound->m_1c, &priority);
    return freeVoices >= priority;
}

void EISACTSoundManager::DumpSounds(bool all) // 0x0068f410
{
    int count = 0;
    for (int i = 0; i < m_playing->m_capacity; i++) {
        EPlayingSound *playing = &m_playing->m_data[i];
        if (m_playing->ElementIsUsed(playing)) {
            SOUND_LOG((playing->IsRelative() ? "2d" : "3d", playing->IsPaused() ? "PAUSED" : "PLAYING"));
            count++;
        }
    }
    int freeVoices;
    g_soundDevice->GetFreeVoices(&freeVoices);
}

void *ESample::FindCue(const char *name) // 0x0068f5c0
{
    void *cue;
    if (g_soundDevice->FindCue(&cue, name, m_handle))
        return 0;
    return cue;
}

EPoolElement0x1c::~EPoolElement0x1c() // 0x0068f6d0
{
    if (IsActive())
        Stop(true);
}

// The voice is there before the first use: 0x0068b170 creates one for every element right
// after it makes the pool.
EPoolElement0x1c::EPoolElement0x1c() // 0x0068f700
{
    void *voice = m_voice;
    memset(this, 0, sizeof(*this));
    m_voice = voice;
    MakePositional();
}

void EPlayingSound::CreateVoice() // 0x0068f750
{
    g_soundDevice->CreateVoice(&m_voice);
}

void EPlayingSound::DestroyVoice() // 0x0068f780
{
    if (m_voice)
        g_soundDevice->DestroyVoice(m_voice);
    memset(this, 0, sizeof(*this));
}

unsigned int EISACTSoundManager::GetStreamCount() // 0x0068f3b0
{
    return m_streams.GetCount();
}

void *EISACTSoundManager::GetStream(unsigned int index) // 0x0068f3d0
{
    if (index < m_streams.GetCount())
        return m_streams[index];
    return 0;
}

class ESoundManagerInit {
public:
    ESoundManagerInit(int unused);          // 0x00691cc0
    virtual void Vf00() {}

    int m_bytes;                            // 0x04
    bool m_available;                       // 0x08
    char pad9[3];
    int m_0c;                               // 0x0c
    char pad10[0x34 - 0x10];
    bool m_ducking;                         // 0x34
    char pad35[3];
    int m_38;                               // 0x38
    Vector3 m_listenerPosition;             // 0x3c
    Vector3 m_listenerDir;                  // 0x48
    Vector3 m_listenerUp;                   // 0x54
};

ESoundManagerInit::ESoundManagerInit(int unused) // 0x00691cc0
{
    m_bytes = 0;
    m_available = false;
    m_0c = 0;
    m_ducking = false;
    m_38 = 0;
    m_listenerPosition = g_soundOrigin;
    m_listenerDir = g_soundForward;
    m_listenerUp = g_soundUp;
}

bool EPlayingSound::Start(ESound *sound) // 0x0068f7d0
{
    if (g_soundDevice->SetVoiceSound(m_voice, sound->m_1c))
        return false;
    if (sound->m_buffer20) {
        ESample *sample = g_isactSoundManager->FindSample(sound->m_4);
        if (sample)
            g_soundDevice->SetVoiceSample(m_voice, sound->m_buffer20, sample->m_handle, 0.0f);
    } else {
        g_soundDevice->ClearVoice(m_voice);
    }
    m_sound = sound;
    m_frame = g_soundFrame;
    m_flags |= ACTIVE | STARTING;
    m_sound->m_8++;
    return true;
}

void EPlayingSound::SetInstance(ESoundInstance *instance) // 0x0068f8c0
{
    m_instance = instance;
    if (m_instance->IsPositional())
        UpdatePosition();
}

void EPlayingSound::Stop(bool now) // 0x0068f900
{
    g_soundDevice->StopVoice(m_voice);
    SOUND_LOG((now ? "true" : "false"));
    if (now) {
        g_soundDevice->ResetVoice(m_voice);
        g_soundDevice->ClearVoice(m_voice);
        Finish();
    }
    if (m_flags & STARTING) {
        if (!now)
            Finish();
        m_flags &= ~STARTING;
    }
}

// False if it has ended. The listener is not used.
bool EPlayingSound::Update(const Vector3 &listener) // 0x0068f9c0
{
    if (!IsActive())
        return false;
    if (m_instance->IsPositional() && m_instance->HasMoved())
        UpdatePosition();
    if (m_flags & STARTING) {
        if (g_soundDevice->StartVoice(m_voice, 0, 0) == 0) {
            m_flags &= ~STARTING;
            if (m_sound->m_18 == SOUND_MUSIC)
                g_isactSoundManager->SetTriggerVariable(0, g_isactSoundManager->GetMusicParameter(), 0);
            return true;
        }
        Finish();
        return false;
    }
    EVoiceStatus status;
    g_soundResult = g_soundDevice->GetVoiceStatus(m_voice, &status);
    if (!status.m_isPlaying) {
        Finish();
        return false;
    }
    return true;
}

void EPlayingSound::Finish() // 0x0068faf0
{
    m_sound->m_8--;
    m_instance->RemoveSound();
    m_flags &= ~ACTIVE;
    RemoveRangeLimits(m_dataId);
}

void EPlayingSound::UpdatePosition() // 0x0068fb40
{
    Vector3 position = m_instance->GetPosition();
    position.z = -position.z;
    g_soundDevice->SetVoicePosition(m_voice, &position);
}

void EPlayingSound::MakeRelative() // 0x0068fb90
{
    g_soundDevice->SetVoiceMode(m_voice, 1);
    g_soundDevice->SetVoicePosition(m_voice, &g_soundOrigin);
    m_flags |= RELATIVE;
}

void EPlayingSound::MakePositional() // 0x0068fbf0
{
    g_soundDevice->SetVoiceMode(m_voice, 0);
    g_soundDevice->SetVoicePosition(m_voice, &g_soundOrigin);
    m_flags &= ~RELATIVE;
}

void EPlayingSound::Pause() // 0x0068fc50
{
    g_soundDevice->PauseVoice(m_voice);
    m_flags |= PAUSED;
}

void EPlayingSound::Resume() // 0x0068fc90
{
    g_soundDevice->ResumeVoice(m_voice);
    m_flags &= ~PAUSED;
}

EPoolElement0x24_68fcd0::EPoolElement0x24_68fcd0() // 0x0068fcd0
{
    memset(this, 0, sizeof(*this));
    m_flags &= ~RELATIVE;
}

EPoolElement0x24_68fcd0::~EPoolElement0x24_68fcd0() // 0x0068fd30
{
}

// Small moves are ignored, unless forced.
void ESoundInstance::SetPosition(const Vector3 &position, const Vector3 &listener, bool force) // 0x0068fd40
{
    float limit = 0.1f;
    float movedSq = (position - m_position).LengthSq();
    if (force || movedSq > limit) {
        (Vector3 &)m_position = position;
        m_distanceSq = (position - listener).LengthSq();
        m_flags |= MOVED;
    }
}

void *ESoundInstance::SetOwner(void *owner) // 0x0068fdf0
{
    void *old = m_owner;
    m_owner = owner;
    return old;
}

int ESoundInstance::RemoveSound() // 0x0068fe20
{
    m_playing--;
    return m_playing;
}

int ESoundInstance::EndUpdate() // 0x0068fe40
{
    m_flags &= ~MOVED;
    return m_playing;
}

EPoolElement0x14_68fe60::EPoolElement0x14_68fe60() // 0x0068fe60
{
    m_rangeSq = 9e6f;
    m_instance = 0;
    m_playingId = 0;
    m_sound = 0;
}

void ERangeLimit::Pause() // 0x0068fea0
{
    EPlayingSound *playing = g_isactSoundManager->m_playing->ElementTryToGet(m_playingId);
    if (playing) {
        playing->Pause();
        m_instance->m_outOfRange = true;
    } else {
        RemoveRangeLimits(m_playingId);
    }
}

void ERangeLimit::Resume() // 0x0068fef0
{
    EPlayingSound *playing = g_isactSoundManager->m_playing->ElementTryToGet(m_playingId);
    if (playing) {
        playing->Resume();
        m_instance->m_outOfRange = false;
    } else {
        RemoveRangeLimits(m_playingId);
    }
}

void ERangeLimit::Update() // 0x0068ff40
{
    EPlayingSound *playing = g_isactSoundManager->m_playing->ElementTryToGet(m_playingId);
    if (playing) {
        if (playing->IsPaused()) {
            if (!m_instance->m_muted && m_instance->m_distanceSq < m_rangeSq)
                Resume();
        } else {
            if (m_instance->m_muted || m_instance->m_distanceSq >= m_rangeSq)
                Pause();
        }
    }
}

void UpdateRangeLimits() // 0x0068ffe0
{
    for (int i = 0; i <= g_rangeLimits.m_lastIndex; i++) {
        ERangeLimit *limit = &g_rangeLimits.m_data[i];
        if (g_rangeLimits.ElementIsUsed(limit))
            limit->Update();
    }
}

void RemoveRangeLimits(unsigned int playingId) // 0x00690040
{
    for (int i = 0; i <= g_rangeLimits.m_lastIndex; i++) {
        ERangeLimit *limit = &g_rangeLimits.m_data[i];
        if (g_rangeLimits.ElementIsUsed(limit)) {
            if (limit->m_playingId == playingId) {
                g_rangeLimits.ElementDelete(limit);
                return;
            }
        }
    }
}

void RemoveAllRangeLimits() // 0x006900b0
{
    g_rangeLimits.ElementDeleteAll();
}

// After everything was resumed, pauses the sounds that are out of range again.
void PauseOutOfRange() // 0x006900c0
{
    for (int i = 0; i <= g_rangeLimits.m_lastIndex; i++) {
        ERangeLimit *limit = &g_rangeLimits.m_data[i];
        if (g_rangeLimits.ElementIsUsed(limit)) {
            EPlayingSound *playing = g_isactSoundManager->m_playing->ElementTryToGet(limit->m_playingId);
            if (playing && playing->IsPaused())
                playing->Pause();
        }
    }
}
