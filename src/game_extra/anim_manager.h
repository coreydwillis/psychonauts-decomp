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
    ESkelAnimShared_495b20 *PreloadAnim(const char *name, float priority, int flags);
    ESkelAnimShared_495b20 *Get(const char *name, float priority, int flags);   // 0x00409a40
    void Release(ESkelAnimShared_495b20 *anim);  // provisional name
    void SetCacheSize(unsigned int size);
    void SafePurgeCache(bool all);
    void SqueezeCache(bool all);
    void onEndLevel();                     // provisional name
    void PurgeOneAnim(const char *name);      // provisional name
    void AdjustMemoryUsage(int bytes);           // provisional name
    bool RemoveBestItem();                       // provisional name

    TArray<struct EAnimStream *> m_streams; // 0x00
    TResourceCache<ESkelAnimShared_495b20> m_anims;  // 0x0c
    unsigned int m_usedBytes;               // 0x2c
    unsigned int m_cacheSize;               // 0x30, bytes
};
extern EAnimManager *g_animManager;

#endif
