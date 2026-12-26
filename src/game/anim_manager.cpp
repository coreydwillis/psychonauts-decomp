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

#include "stream.h"

struct EAnimKey16 {
    void *operator new[](size_t size) { return _aligned_malloc(size, 16); }
    void operator delete[](void *p) { _aligned_free(p); }
    float v[4];
};

class EAnimTrackRoot {
public:
    EAnimTrackRoot() : m_04(0), m_parent(0) {}
    virtual ~EAnimTrackRoot() {}
    void operator delete(void *p) { _aligned_free(p); }

    int m_04;                       // 0x04
    class EAnimTrack *m_parent;     // 0x08
};

class EAnimTrackBase : public EAnimTrackRoot {
public:
    EAnimTrackBase() {}
    virtual ~EAnimTrackBase() {}    // scalar deleting dtor: 0x00408ee0
};

class EAnimTrack : public EAnimTrackBase {
public:
    void *operator new(size_t size) { return _aligned_malloc(size, 16); }
    EAnimTrack();                   // 0x00408e20
    virtual ~EAnimTrack();          // 0x00408f60 (scalar deleting dtor: 0x00408f30)
    bool Load(EStream *s);          // 0x00408fc0
    EAnimTrack *Clone();            // 0x004092b0

    int m_0c;                       // 0x0c
    int m_10;                       // 0x10
    float m_14;                     // 0x14
    int m_18;                       // 0x18
    EAnimKey16 *m_keys;             // 0x1c
};

EAnimTrack::EAnimTrack() // 0x00408e20
{
    m_0c = 0;
    m_10 = 0;
    m_14 = 1.0f;
    m_18 = 0;
}

EAnimTrack::~EAnimTrack() // 0x00408f60
{
    if (!m_parent)
        delete[] m_keys;
    m_keys = 0;
}

bool EAnimTrack::Load(EStream *s) // 0x00408fc0
{
    s->Read(&m_0c, 4);
    s->Read(&m_10, 4);
    s->Read(&m_18, 4);
    m_keys = new EAnimKey16[m_18];
    s->Transfer((void *)m_keys, (unsigned int)sizeof(EAnimKey16), m_18);
    return true;
}

EAnimTrack *EAnimTrack::Clone() // 0x004092b0
{
    EAnimTrack *c = new EAnimTrack();
    c->m_parent = this;
    c->m_0c = m_0c;
    c->m_10 = m_10;
    c->m_18 = m_18;
    c->m_keys = m_keys;
    return c;
}

extern EAnimManager *g_animManager; // 0x00782f24

bool CreateAnimManager(unsigned int cacheSize) // 0x00409370
{
    if (!cacheSize)
        cacheSize = 0x480000;
    if (!g_animManager) {
        g_animManager = new EAnimManager(cacheSize);
        return true;
    }
    return false;
}

bool DestroyAnimManager() // 0x004093d0
{
    if (g_animManager) {
        delete g_animManager;
        g_animManager = 0;
        return true;
    } else {
        return false;
    }
}

