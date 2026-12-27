// Keeps track of the entities that are invisible for a limited time. The class name
// comes from the game's type information; the other names are provisional.
#ifndef INVISIBILITY_H
#define INVISIBILITY_H

#include <string.h>
#include "engine.h"

struct EInvisible {
    EInvisible() { memset(this, 0, sizeof(*this)); }
    ~EInvisible() {}
    POOL_ELEMENT_DELETE

    unsigned int m_dataId;          // 0x00
    EEntity *m_entity;              // 0x04
    float m_endTime;                // 0x08
};

class EInvisibilityEntity : public EEntity {
public:
    EInvisibilityEntity(EDomain *domain, const char *name);
    virtual ~EInvisibilityEntity(); // 0x005e9950
    void *operator new(size_t size) { return _aligned_malloc(size, 16); }
    virtual void RequestRender();
    virtual void RunAffectors();
    void Init();                    // 0x005e99c0
    void HopThroughLasso();
    void AddEntity(void *entity, float secs);
    void CleanupReferences();           // 0x005ea390

    int m_6c;                       // 0x6c
    EDataArray<EInvisible> *m_list; // 0x70, owned
    float m_hopTime;                // 0x74
};

#endif
