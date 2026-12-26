// Table of named objects, used as a cache. Names and complete ownership remain provisional.
#ifndef RESOURCE_CACHE_H
#define RESOURCE_CACHE_H

#include "engine.h"

#ifndef _MSC_VER
#define __forceinline inline
#endif

struct ResourceCacheHandle {
#ifdef _MSC_VER
    void *operator new[](size_t size, int category) { return _aligned_malloc(size, 16); }
    void operator delete[](void *block) { _aligned_free(block); }
#else
    void *operator new[](size_t size, int category) { return MemAlloc((int)size, category); }
    void operator delete[](void *block) { MemFree(block); }
#endif
    union {
        unsigned int m_raw;
        struct {
            unsigned int m_index : 31;
            unsigned int m_flag : 1;
        };
    };
};

char *CopyFileName(const char *name, int category);
void FreeFileName(char *block, int category, int flags);

struct ResourceCacheEntry {
#ifdef _MSC_VER
    void operator delete(void *block) { _aligned_free(block); }
#else
    void operator delete(void *block) { free(block); }
#endif
    ResourceCacheEntry(const char *name)
    {
        m_name = 0;
        m_value = 0;
        m_next = 0xffffffff;
        if (name && *name)
            m_name = CopyFileName(name, 0x1a);
    }
    // 0x006a69a0 forwards to the sparse-entry allocator 0x006a69c0 (not reconstructed).
    void *operator new(size_t size, class ResourceCache *cache, unsigned int *handle);
    ~ResourceCacheEntry() { FreeFileName(m_name, 0x1a, 0); m_name = 0; }
    char *m_name;
    void *m_value;
    unsigned int m_next;
};

unsigned int ResourceCacheHash(const unsigned char *name);

// Sparse array of entries. A free entry holds the index of the next free one.
class ResourceCacheStorage {
public:
    ResourceCacheStorage(int category);
    ~ResourceCacheStorage() { ((EArrayBase *)this)->Reserve(0, 0); }
    __forceinline void InitStorage(int category, bool flag)
    {
        m_category = category;
        m_count = 0;
        m_storageFlag = flag;
        m_capacity = 0;
        m_entries = 0;
    }
    void Clear()                    // 0x006a68e0
    {
        for (unsigned int i = 0; i < m_count; i++) {
            if (!(*(unsigned int *)&m_entries[i] & 1)) {
                ResourceCacheEntry *entry = &m_entries[i];
                entry->~ResourceCacheEntry();
            }
        }
        if (KEEPS_STORAGE)
            m_count = 0;
        else
            ((EArrayBase *)this)->Reserve(sizeof(ResourceCacheEntry), 0);
        m_freeHead = 0x7fffffff;
        m_live = 0;
    }
    unsigned int GetLive() const;
    void Release(unsigned int handle)
    {
        ResourceCacheEntry *pEntry;
        unsigned int index = handle & 0x7fffffff;
        pEntry = &m_entries[index];
        pEntry->~ResourceCacheEntry();
        *(unsigned int *)pEntry = ((m_freeHead & 0x7fffffff) << 1) | 1;
        m_freeHead = index;
        --m_live;
    }

    enum { KEEPS_STORAGE = 0 };
    // the layout of EArrayBase
    unsigned int m_category : 5;    // 0x00
    unsigned int m_count : 27;
    unsigned int m_storageFlag : 1; // 0x04
    unsigned int m_capacity : 31;
    ResourceCacheEntry *m_entries;  // 0x08
    unsigned int m_live;            // 0x0c
    unsigned int m_freeHead;        // 0x10
    unsigned short m_generation;    // 0x14
};

inline unsigned int ResourceCacheStorage::GetLive() const
{
    unsigned int live = m_live;
    return live;
}

// The entries, found by the hash of their name.
class ResourceCache : public ResourceCacheStorage {
public:
    ResourceCache(int category);
    ~ResourceCache();
    ResourceCacheHandle *Find(const char *name, unsigned int *bucket);
    void *Lookup(const char *name, void *fallback);
    void *Insert(const char *name, void *value);
    unsigned int Rehash(unsigned int bucketCount);
    bool TryGet(const char *name, void **output);
    void *Remove(const char *name, void *fallback);
    void Unlink(unsigned int handle, unsigned int bucket);
    void RemoveAll();
    unsigned int GetMemoryUsage();                  // 0x006a6180

    ResourceCacheHandle *m_buckets; // 0x18
    unsigned int m_bucketCount;     // 0x1c
};

// Goes through all entries, bucket by bucket.
template <class T> class ResourceCacheIterator {
public:
    ResourceCacheIterator(ResourceCache *cache) : m_cache(cache), m_bucket(0), m_handle(0xffffffff), m_state(START) { Next(); }
    bool IsValid() const { return m_state != END; }
    const char *GetName() const { return m_cache->m_entries[m_handle & 0x7fffffff].m_name; }
    T *GetValue() const { return (T *)m_cache->m_entries[m_handle & 0x7fffffff].m_value; }
    // Written as a coroutine: a call goes on after the return of the last one.
    void Next()
    {
        switch (m_state) {
        case START:
            for (m_bucket = 0; m_bucket < m_cache->m_bucketCount; m_bucket++) {
                m_handle = m_cache->m_buckets[m_bucket].m_raw;
                while (m_handle != 0xffffffff) {
                    m_state = RUNNING;
                    return;
        case RUNNING:
                    m_handle = m_cache->m_entries[m_handle & 0x7fffffff].m_next;
                }
            }
            m_state = END;
        }
    }
    // Removes the current entry, goes to the next one and returns the removed value.
    T *Remove()
    {
        unsigned int bucket = m_bucket;
        T *value = GetValue();
        unsigned int handle = m_handle;
        Next();
        m_cache->Unlink(handle, bucket);
        return value;
    }

    enum { START, RUNNING, END };
    ResourceCache *m_cache;         // 0x00
    unsigned int m_bucket;          // 0x04
    unsigned int m_handle;          // 0x08
    int m_state;                    // 0x0c
};

template <class T> class TResourceCache : public ResourceCache {
public:
    typedef ResourceCacheIterator<T> Iterator;
    TResourceCache(int category) : ResourceCache(category) {}
};

#endif
