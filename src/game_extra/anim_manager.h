// The animation manager, which loads animations and keeps them in a cache.
#ifndef ANIM_MANAGER_H
#define ANIM_MANAGER_H

#include "resource_cache.h"
#include "animation_stub.h"

class EAnimManager {
public:
    void *operator new(size_t size) { return _aligned_malloc(size, 16); }
    void operator delete(void *p) { _aligned_free(p); }
    EAnimManager(unsigned int cacheSize);
    ~EAnimManager();
    AnimationStub *PreloadAnim(const char *name, float priority, int flags);
    AnimationStub *LoadAnim(const char *name, float priority, int flags);   // 0x00409a40, provisional name
    void ReleaseAnim(AnimationStub *anim);  // provisional name
    void SetCacheSize(unsigned int size);
    void PurgeCache(bool all);
    void SqueezeCache(bool all);
    void PurgeUnused();                     // provisional name
    void RemoveAnim(const char *name);      // provisional name
    void AddUsedBytes(int bytes);           // provisional name
    bool ReduceOne();                       // provisional name

    TArray<struct EAnimStream *> m_streams; // 0x00
    TResourceCache<AnimationStub> m_anims;  // 0x0c
    unsigned int m_usedBytes;               // 0x2c
    unsigned int m_cacheSize;               // 0x30, bytes
};
extern EAnimManager *g_animManager;

#endif
