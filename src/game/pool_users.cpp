// Lookups in the pools of the sound engine and of two lists that are not identified yet.
// Names are provisional.
#include <string.h>
#include "engine.h"
#include "pool_elements.h"

typedef EPoolElement0x10_68f530 ESample;
typedef EPoolElement0x28_68f600 ESound;
typedef EPoolElement0x24_68fcd0 ESoundGroup;
typedef EPoolElement0x1c EPlayingSound;

class ESoundEngine {
public:
    virtual void Unknown00(); virtual void Unknown04(); virtual void Unknown08(); virtual void Unknown0c();
    virtual void Unknown10(); virtual void Unknown14(); virtual void Unknown18(); virtual void Unknown1c();
    virtual void Unknown20(); virtual void Unknown24(); virtual void Unknown28(); virtual void Unknown2c();
    virtual void Unknown30(); virtual void Unknown34(); virtual void Unknown38(); virtual void Unknown3c();
    virtual void Unknown40(); virtual void Unknown44();
    virtual bool IsReady();         // 0x48

    bool IsSoundUsed(unsigned int id);
    int GetSoundUsers(unsigned int id);
    int GetSoundField10(unsigned int id);
    bool HasSoundKey(unsigned int id, int key);
    bool IsPlaying(unsigned int groupId, int key);
    void RemoveGroup(unsigned int id, bool flag);
    void RemoveGroup(ESoundGroup *group, bool flag);
    ESample *FindSample(unsigned int id);

    char pad4[0x1c - 4];
    EDataArray<ESample> *m_samples;     // 0x1c
    EDataArray<ESound> *m_sounds;       // 0x20
    EDataArray<ESoundGroup> *m_groups;  // 0x24
    char pad28[0x60 - 0x28];
    EDataArray<EPlayingSound> *m_playing;   // 0x60
};

bool ESoundEngine::IsSoundUsed(unsigned int id) // 0x0068d140
{
    if (!IsReady() || !id)
        return false;
    ESound *sound = m_sounds->ElementGet(id);
    if (!sound)
        return false;
    return sound->m_8 > 0;
}

int ESoundEngine::GetSoundUsers(unsigned int id) // 0x0068d1e0
{
    if (!IsReady() || !id)
        return -1;
    ESound *sound = m_sounds->ElementGet(id);
    if (!sound)
        return 0;
    return sound->m_8;
}

int ESoundEngine::GetSoundField10(unsigned int id) // 0x0068d230
{
    if (!IsReady() || !id)
        return 0;
    ESound *sound = m_sounds->ElementGet(id);
    if (!sound)
        return 0;
    return sound->m_10;
}

bool ESoundEngine::HasSoundKey(unsigned int id, int key) // 0x0068d280
{
    if (!IsReady())
        return false;
    ESound *sound = m_sounds->ElementTryToGet(id);
    if (sound)
        return sound->m_18 == key;
    return false;
}

// In any group if the group id is 0.
bool ESoundEngine::IsPlaying(unsigned int groupId, int key) // 0x0068e590
{
    if (!IsReady())
        return false;
    ESoundGroup *group = 0;
    if (groupId)
        group = m_groups->ElementTryToGet(groupId);
    for (int i = 0; i < m_playing->m_capacity; i++) {
        EPlayingSound *playing = &m_playing->m_data[i];
        if (m_playing->ElementIsUsed(playing)) {
            if (playing->GetSound()->m_18 == key) {
                if (!group || group == playing->GetGroup())
                    return true;
            }
        }
    }
    return false;
}

void ESoundEngine::RemoveGroup(unsigned int id, bool flag) // 0x0068ee10
{
    ESoundGroup *group = m_groups->ElementTryToGet(id);
    if (group)
        RemoveGroup(group, flag);
}

void ESoundEngine::RemoveGroup(ESoundGroup *group, bool flag) // 0x0068ee50
{
    for (int i = 0; i < m_playing->m_capacity; i++) {
        EPlayingSound *playing = &m_playing->m_data[i];
        if (m_playing->ElementIsUsed(playing)) {
            if (playing->GetGroup() == group)
                m_playing->ElementDelete(playing);
        }
    }
}

ESample *ESoundEngine::FindSample(unsigned int id) // 0x0068ef60
{
    ESample *sample = m_samples->ElementTryToGet(id);
    return sample;
}

class EPoolList627fd0 {
public:
    EPoolElement0x34 *FindByName(const char *name);
    EPoolElement0x34 *Add(int key);
    void SetItems(int key, int value);
    int GetItemCount(int key);

    int m_0;                                // 0x00
    EDataArray<EPoolElement0x34> *m_pool;   // 0x04
    int m_8;                                // 0x08
    int m_count;                            // 0x0c
    unsigned int *m_ids;                    // 0x10
};

EPoolElement0x34 *EPoolList627fd0::FindByName(const char *name) // 0x00627fd0
{
    for (int i = 0; i < m_count; i++) {
        EPoolElement0x34 *entry = m_pool->ElementGet(m_ids[i]);
        if (!strcmp(entry->GetName(), name))
            return entry;
    }
    return 0;
}

EPoolElement0x34 *EPoolList627fd0::Add(int key) // 0x00628090
{
    unsigned int id = m_pool->ElementNew();
    if (!id)
        return 0;
    EPoolElement0x34 *entry = m_pool->ElementGet(id);
    entry->Init(key, m_count);
    m_ids[m_count] = id;
    m_count++;
    return entry;
}

void EPoolList627fd0::SetItems(int key, int value) // 0x00628b90
{
    for (int i = 0; i < m_count; i++) {
        EPoolElement0x34 *entry = m_pool->ElementGet(m_ids[i]);
        if (entry->GetKey() == key)
            entry->SetItems(key, value);
    }
}

int EPoolList627fd0::GetItemCount(int key) // 0x00628c00
{
    for (int i = 0; i < m_count; i++) {
        EPoolElement0x34 *entry = m_pool->ElementGet(m_ids[i]);
        if (entry->GetKey() == key)
            return entry->m_items.GetCount();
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
