// The cache of the animation manager. Method names are provisional, except SetCacheSize,
// PurgeCache and SqueezeCache, which are named after their script commands.
#include "classes.h"
#include "anim_manager.h"

typedef TResourceCache<AnimationStub>::Iterator AnimIterator;

EAnimManager::EAnimManager(unsigned int cacheSize) // 0x00409440
    : m_streams(0, false), m_anims(9)
{
    m_usedBytes = 0;
    m_cacheSize = cacheSize;
}

EAnimManager::~EAnimManager() // 0x00409490
{
    for (AnimIterator it(&m_anims); it.IsValid(); it.Next())
        delete it.GetValue();
}

// Deletes the animations that nothing uses.
void EAnimManager::PurgeUnused() // 0x00409930
{
    AnimIterator it(&m_anims);
    while (it.IsValid()) {
        AnimationStub *anim = it.GetValue();
        if (!anim->GetUsers() && !anim->IsPermanent()) {
            AddUsedBytes(-(int)anim->GetBytes());
            delete it.Remove();
        } else {
            it.Next();
        }
    }
}

void EAnimManager::ReleaseAnim(AnimationStub *anim) // 0x0040a150
{
    AnimationStub *stub = anim;
    stub->m_references--;
    stub->m_lastUsed = (unsigned int)g_game->GetTime();
}

// Takes the animation out of the cache. If something still uses it, it is not deleted.
void EAnimManager::RemoveAnim(const char *name) // 0x0040a1b0
{
    AnimationStub *anim = (AnimationStub *)m_anims.Remove(name, 0);
    if (!anim)
        return;
    AddUsedBytes(-(int)anim->GetBytes());
    if (!anim->GetUsers())
        delete anim;
}

// With all, animations that are used also leave the cache, but are not deleted.
void EAnimManager::PurgeCache(bool all) // 0x0040a240
{
    AnimIterator it(&m_anims);
    while (it.IsValid()) {
        AnimationStub *anim = it.GetValue();
        if (!anim->GetUsers() || all) {
            it.Remove();
            AddUsedBytes(-(int)anim->GetBytes());
            if (!anim->GetUsers())
                delete anim;
        } else {
            it.Next();
        }
    }
    if (all)
        m_anims.RemoveAll();
}

// Reduces the animations that nothing refers to, or all of them.
void EAnimManager::SqueezeCache(bool all) // 0x0040a350
{
    int change = 0;
    for (AnimIterator it(&m_anims); it.IsValid(); it.Next()) {
        AnimationStub *anim = it.GetValue();
        if (!anim->IsReduced() && (!anim->GetReferences() || all)) {
            if (!anim->IsReduced()) {
                change -= it.GetValue()->GetBytes();
                it.GetValue()->Reduce();
                change += it.GetValue()->GetBytes();
            }
        }
    }
    AddUsedBytes(change);
}

// Reduces animations until the cache is within its size.
void EAnimManager::AddUsedBytes(int bytes) // 0x0040a490
{
    m_usedBytes += bytes;
    if (bytes >= 0) {
        while (m_usedBytes > m_cacheSize) {
            if (!ReduceOne())
                break;
        }
    }
}

// Reduces the animation that is the least useful: old, large and of low priority.
bool EAnimManager::ReduceOne() // 0x0040a4e0
{
    unsigned int currentTime = (unsigned int)g_game->GetTime();
    AnimationStub *candidate = 0;
    float worstScore = 0.0f;
    for (AnimIterator it(&m_anims); it.IsValid(); it.Next()) {
        AnimationStub *anim = it.GetValue();
        if (anim->IsReduced())
            continue;
        if (anim->GetReferences() > 0)
            continue;
        float score = (currentTime - anim->m_lastUsed + (anim->GetBytes() >> 10)) / anim->m_priority;
        if (score > worstScore) {
            worstScore = score;
            candidate = anim;
        }
    }
    if (candidate) {
        m_usedBytes -= candidate->GetBytes();
        candidate->Reduce();
        m_usedBytes += candidate->GetBytes();
        return true;
    } else {
        return false;
    }
}

template void ResourceCacheIterator<AnimationStub>::Next(); // 0x0040aa50
template AnimationStub *ResourceCacheIterator<AnimationStub>::Remove(); // 0x0040ab40

AnimationStub::AnimationStub() // 0x00495b20
    : m_name(0), m_sourceName(0), m_bytes(0), m_priority(1.0f), m_lastUsed(0), m_references(0),
      m_sets(9, true), m_tracks(9, false), m_payload(9, true)
{
    m_events = 0;
    m_blend = 0;
    m_field60 = 0xffffffff;
    m_field64 = 0xffffffff;
    m_isPermanent = false;
    m_isReduced = false;
    m_isStreamed = false;
}

AnimationStub::~AnimationStub() // 0x00496050
{
    FreeFileName(m_name, 9, 1);
    FreeFileName(m_sourceName, 9, 1);
    delete m_events;
    delete m_blend;
    m_name = (char *)0xdeadbeef;
    m_sourceName = (char *)0xdeadbeef;
    m_events = (EOwner_5e5340 *)0xdeadbeef;
    m_blend = (EOwner_48bc10 *)0xdeadbeef;
}
