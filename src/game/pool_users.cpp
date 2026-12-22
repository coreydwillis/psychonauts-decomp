// Lookups in the pools of the sound manager, the menu lists and a list that is not identified yet.
// Names are provisional.
#include <string.h>
#include "engine.h"
#include "pool_elements.h"

typedef EPoolElement0x10_68f530 ESample;
typedef EPoolElement0x28_68f600 ESound;
typedef EPoolElement0x24_68fcd0 ESoundInstance;
typedef EPoolElement0x1c EPlayingSound;

// The class name is from RTTI. The handles of the interface are ids in its pools.
class EISACTSoundManager : public ESoundManager {
public:
    virtual void DeleteSound(void *sound);
    virtual bool IsPlaying(void *sound);
    virtual void StopOnInstance(void *instance);
    virtual int GetPlayCount(void *sound);
    virtual int GetCueLength(void *sound);
    virtual bool HasFlag(void *sound, int flag);
    virtual bool IsCategoryPlaying(void *instance, int category);

    void StopInstance(unsigned int id, bool flag);
    void StopInstance(ESoundInstance *instance, bool flag);
    ESample *FindSample(unsigned int id);

    char pad4[0x1c - 4];
    EDataArray<ESample> *m_samples;         // 0x1c
    EDataArray<ESound> *m_sounds;           // 0x20
    EDataArray<ESoundInstance> *m_instances;    // 0x24
    char pad28[0x60 - 0x28];
    EDataArray<EPlayingSound> *m_playing;   // 0x60
};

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

EMenuList *EMenuListSet::GetList(const char *name) // 0x00627fd0
{
    for (int i = 0; i < m_count; i++) {
        EMenuList *list = m_pool->ElementGet(m_ids[i]);
        if (!strcmp(list->GetName(), name))
            return list;
    }
    return 0;
}

EMenuList *EMenuListSet::Add(const char *name) // 0x00628090
{
    unsigned int id = m_pool->ElementNew();
    if (!id)
        return 0;
    EMenuList *entry = m_pool->ElementGet(id);
    entry->Init(name, m_count);
    m_ids[m_count] = id;
    m_count++;
    return entry;
}

void EMenuListSet::UpdateItem(int index, int item) // 0x00628b90
{
    for (int i = 0; i < m_count; i++) {
        EMenuList *list = m_pool->ElementGet(m_ids[i]);
        if (list->GetIndex() == index)
            list->UpdateItem(index, item);
    }
}

int EMenuListSet::GetItemCount(int index) // 0x00628c00
{
    for (int i = 0; i < m_count; i++) {
        EMenuList *list = m_pool->ElementGet(m_ids[i]);
        if (list->GetIndex() == index)
            return list->m_items.GetCount();
    }
    return 0;
}

struct EObject4b4700 {
    bool HasFlag() { return (m_flags & 0x400000) != 0; }
    char pad0[0x120];
    unsigned int m_flags;           // 0x120
};

struct EPoolElement0x14_454830 {
    unsigned int m_dataId;          // 0x00
    EObject4b4700 *m_object;        // 0x04
    char pad8[0x14 - 8];
};

class EPoolList4b4700 {
public:
    int FindFlagged();
    EDataArray<EPoolElement0x14_454830> *m_pool;    // 0x00
    unsigned int *m_ids;            // 0x04
    int m_count;                    // 0x08
};

int EPoolList4b4700::FindFlagged() // 0x004b4700
{
    for (int i = 0; i < m_count; i++) {
        EPoolElement0x14_454830 *entry = m_pool->ElementGet(m_ids[i]);
        if (entry->m_object->HasFlag())
            return i;
    }
    return -1;
}
template void EDataArray<EPoolElement0x14_454830>::SortIds(unsigned int *ids, int count,
    bool (*inOrder)(EPoolElement0x14_454830 *, EPoolElement0x14_454830 *)); // 0x004b5110
