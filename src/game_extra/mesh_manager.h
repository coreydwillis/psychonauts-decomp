// The mesh manager, which loads meshes and keeps them in a cache.
#ifndef MESH_MANAGER_H
#define MESH_MANAGER_H

#include "resource_cache.h"

class ETriggerA8;
class EMeshEntity;

// Partial lifetime-only views, derived from the six observed native predicates.
// These offsets do not establish full layouts or reference-count semantics.
// Collision geometry owned by a model; only the packed count is observed.
struct EModelCollision {
    void DumpMemory(const char *name);  // 0x004141a0, provisional name

    char pad0[4];
    unsigned int m_category : 5;
    unsigned int m_count : 27;      // 0x04
};

struct MeshOwnerLifetimeView {
    const char *GetName() const { return m_name; }

    const char *m_name;             // 0x00
    int m_keep;                     // 0x04, provisional name: 0 keeps it while something refers to it, 1 always
    char pad8[0x80 - 8];
    struct EModelCollision *m_unknown80;
    char pad84[0xa0 - 0x84];
    unsigned int m_unknowna0;
};
class MeshLifetimeView {
public:
    virtual ~MeshLifetimeView();
    virtual void Vf04();
    virtual void Vf08();
    bool IsNullLink() { return m_link == 0; }
    bool IsSentinel() { return m_link == (MeshLifetimeView *)-1; }
    bool IsUnknown60Zero() { return m_unknown60 == 0; }
    MeshOwnerLifetimeView *GetModel() const { return m_owner; }
    int GetReferences() const { return m_references; }
    void SetPending() { m_link = (MeshLifetimeView *)-1; }
    int m_references;               // 0x04, provisional name
    MeshLifetimeView *m_link;
    char padc[0x18 - 0x0c];
    MeshOwnerLifetimeView *m_owner;
    char pad1c[0x3c - 0x1c];
    unsigned int m_low3c : 5;
    unsigned int m_high3c : 27;
    char pad40[8];
    unsigned int m_low48 : 5;
    unsigned int m_high48 : 27;
    char pad4c[0x60 - 0x4c];
    unsigned int m_unknown60;
};

typedef TResourceCache<MeshLifetimeView> EMeshCache;

class EMeshManager : public EMeshCache {
public:
    EMeshManager();
    ~EMeshManager();
    void *operator new(size_t size) { return _aligned_malloc(size, 16); }
    POOL_ELEMENT_DELETE
    ETriggerA8 *LoadMesh(const char *name, int mode);   // 0x00454bc0, provisional name
    bool PreloadMesh(const char *name, int mode);
    ETriggerA8 *Create(EMeshEntity *entity);
    void AddPending(MeshLifetimeView *mesh);    // provisional name
    void Destroy(ETriggerA8 *mesh);
    void PurgeCache(bool all);                  // provisional name
    void DumpInfo();
    void CountMemory(unsigned int *a, unsigned int *b);     // provisional name
    void AddMemory(MeshLifetimeView *mesh, unsigned int *a, unsigned int *b);   // provisional name

    TArray<MeshLifetimeView *> m_pending;       // 0x20, provisional name
};

extern EMeshManager *g_meshManager;             // 0x00783a30
bool CreateMeshManager();
void DestroyMeshManager();
void NormalizeMeshName(char *path, unsigned int size, const char *name);    // provisional name
inline EMeshManager *GetMeshManager()
{
    if (!g_meshManager)
        CreateMeshManager();
    return g_meshManager;
}

#endif
