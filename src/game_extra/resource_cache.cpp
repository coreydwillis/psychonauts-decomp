// Resource-cache lookup view; names and complete ownership remain provisional.
#include "resource_cache.h"

// Observed prime table at 0x00781d60; the last entry is the fallback size.
extern const unsigned int g_resourceCachePrimes[12];
extern const double g_resourceCacheLoadFactor; // 0x0071d818, 1.25

// Not yet an exact match: two inline temporaries (the allocation category and
// size) land in swapped stack slots, 3 bytes in total. Logic is complete.
unsigned int ResourceCache::Rehash(unsigned int bucketCount)
{
    ResourceCacheHandle *buckets = m_buckets;
    unsigned int count = m_bucketCount;
    if (bucketCount == 0) {
        unsigned int live = GetLive();
        for (unsigned int i = 0; i < 12; ++i) {
            if (g_resourceCachePrimes[i] > live) {
                bucketCount = g_resourceCachePrimes[i];
                break;
            }
        }
        if (bucketCount == 0)
            bucketCount = g_resourceCachePrimes[11];
    }
    if (bucketCount == count)
        return m_bucketCount;
    m_bucketCount = bucketCount;
    m_buckets = new (m_category) ResourceCacheHandle[m_bucketCount];
    memset(m_buckets, 0xff, m_bucketCount * sizeof(ResourceCacheHandle));
    for (unsigned int bucket = 0; bucket < count; ++bucket) {
        unsigned int handle = buckets[bucket].m_raw;
        while (handle != 0xffffffff) {
            ResourceCacheEntry *entry = &m_entries[handle & 0x7fffffff];
            unsigned int nextHandle = entry->m_next;
            unsigned int hashIndex = ResourceCacheHash((const unsigned char *)entry->m_name) % m_bucketCount;
            entry->m_next = m_buckets[hashIndex].m_raw;
            m_buckets[hashIndex].m_raw = handle;
            handle = nextHandle;
        }
    }
    delete[] buckets;
    return m_bucketCount;
}

// 0x006a63a0: returns the previous value when the name exists, else 0.
// Local names follow the compiler's stack-slot order, not recovered names.
void *ResourceCache::Insert(const char *name, void *value)
{
    unsigned int bucket;
    ResourceCacheHandle *link = Find(name, &bucket);
    if (!link) {
        unsigned int nLive;
        unsigned int capacity;
        ResourceCacheEntry *newEntry;
        unsigned int id;
        newEntry = new (this, &id) ResourceCacheEntry(name);
        newEntry->m_value = value;
        newEntry->m_next = m_buckets[bucket].m_raw;
        m_buckets[bucket].m_raw = id;
        capacity = m_bucketCount;
        nLive = GetLive();
        if (nLive > (unsigned int)(capacity * g_resourceCacheLoadFactor))
            Rehash(0);
        return 0;
    } else {
        void *result;
        ResourceCacheEntry *existing;
        existing = &m_entries[link->m_index];
        result = existing->m_value;
        m_entries[link->m_index].m_value = value;
        return result;
    }
}

void *ResourceCache::Lookup(const char *name, void *fallback)
{
    ResourceCacheHandle *handle = Find(name, 0);
    if (!handle) {
        return fallback;
    } else {
        return m_entries[handle->m_index].m_value;
    }
}

unsigned int ResourceCacheHash(const unsigned char *name)
{
    unsigned int hash = 0;
    for (const unsigned char *cursor = name; *cursor; ++cursor)
        hash = (hash << 5) - hash + *cursor;
    return hash;
}

ResourceCacheHandle *ResourceCache::Find(const char *name, unsigned int *bucketOutput)
{
    unsigned int hashIndex;
    ResourceCacheHandle *entryLink;
    hashIndex = ResourceCacheHash((const unsigned char *)name) % m_bucketCount;
    if (bucketOutput)
        *bucketOutput = hashIndex;
    entryLink = &m_buckets[hashIndex];
    while (entryLink->m_raw != 0xffffffff) {
        ResourceCacheEntry *entry = &m_entries[entryLink->m_index];
        if (strcmp(entry->m_name, name) == 0)
            return entryLink;
        entryLink = (ResourceCacheHandle *)&entry->m_next;
    }
    return 0;
}

bool ResourceCache::TryGet(const char *name, void **output)
{
    ResourceCacheHandle *handle = Find(name, 0);
    if (!handle) {
        return false;
    } else {
        if (output)
            *output = m_entries[handle->m_index].m_value;
        return true;
    }
}

void *ResourceCache::Remove(const char *name, void *fallback)
{
    ResourceCacheHandle *handle = Find(name, 0);
    if (!handle) {
        return fallback;
    } else {
        void *result;
        ResourceCacheEntry *data;
        unsigned int index = handle->m_raw;
        data = &m_entries[index & 0x7fffffff];
        handle->m_raw = data->m_next;
        result = data->m_value;
        Release(index);
        return result;
    }
}

void ResourceCache::Unlink(unsigned int handle, unsigned int bucket)
{
    ResourceCacheHandle *link = &m_buckets[bucket];
    while (link->m_raw != handle)
        link = (ResourceCacheHandle *)&m_entries[link->m_index].m_next;
    link->m_raw = m_entries[handle & 0x7fffffff].m_next;
    Release(handle);
}

ResourceCacheStorage::ResourceCacheStorage(int category) // 0x006a67d0
{
    InitStorage(category, false);
    m_live = 0;
    m_freeHead = 0x7fffffff;
    m_generation = 0;
}

ResourceCache::ResourceCache(int category) // 0x006a6100
    : ResourceCacheStorage(category)
{
    m_buckets = 0;
    m_bucketCount = 0;
    Rehash(0);
}

ResourceCache::~ResourceCache() // 0x006a6140
{
    Clear();
    delete[] m_buckets;
}

void ResourceCache::RemoveAll() // 0x006a6360
{
    Clear();
    memset(m_buckets, 0xff, m_bucketCount * sizeof(ResourceCacheHandle));
}

unsigned int ResourceCache::GetMemoryUsage() // 0x006a6180
{
    unsigned int bytes = 0;
    bytes += m_bucketCount * sizeof(ResourceCacheHandle);
    bytes += m_capacity * sizeof(ResourceCacheEntry);
    return bytes;
}
