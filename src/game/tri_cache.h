// The triangles of the level that are near one entity, kept so that not every question has to
// look through the whole level. Names other than "TriCache" are provisional.
#ifndef PSY_TRI_CACHE_H
#define PSY_TRI_CACHE_H

#include "engine.h"
#include "classes.h"
#include "geometry.h"
#include "mean_history.h"

// Where the triangle with the same number in m_triangles comes from.
struct ETriCacheSource {
    ETriggerA8 *m_mesh;             // 0x00
    char pad4[0x8 - 0x4];
    int m_triangle;                 // 0x08
};

struct ETriCache {
    ETriCache(float maxRadius, unsigned int triangleFlags, const char *name, EScene *scene);  // 0x0040ef80
    ~ETriCache();                                       // 0x0040f060
    void *operator new(size_t size) { return _aligned_malloc(size, 16); }
    void operator delete(void *block) { _aligned_free(block); }

    void OnDomainChange(EDomain *from, EDomain *to);    // 0x0040f0d0
    void AddMesh(ETriggerA8 *mesh);                     // 0x0040fb00
    void SetSphere(const ESphere &sphere);              // 0x0040ffc0
    void Unused40f550();                                // 0x0040f550
    bool HasMesh(ETriggerA8 *mesh);                     // 0x0040ed30

    const char *m_name;             // 0x00
    unsigned int m_triangleFlags;   // 0x04, triangles without any of these are left out
    bool m_allEntities;             // 0x08
    float m_maxRadius;              // 0x0c
    ESphere m_sphere;               // 0x10, the triangles inside it are kept
    EMeanHistory3 m_history;        // 0x20
    EScene *m_scene;                // 0xb0
    TArray<ESphere> m_triangles;    // 0xb4, the sphere around each triangle
    TArray<ETriCacheSource> m_sources;        // 0xc0
    ETriCache *m_next;              // 0xcc

    static ETriCache *s_first;      // 0x00782f7c
};

void EmptyTriCaches(ETriggerA8 *mesh);                  // 0x0040eea0
void EmptyTriCaches();                                  // 0x0040ef20
void EmptyTriCaches(EMeshEntity *entity);               // 0x0040edd0
void AddToTriCaches(EMeshEntity *entity, EAABB *box);   // 0x0040edf0
bool SphereTouchesBox(const ESphere &sphere, const EAABB &box);     // 0x00695fe0

#endif
