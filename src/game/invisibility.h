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
    virtual void Vf48();
    virtual void Vf4c();
    void Stop();                    // 0x005e99c0, provisional name
    void HopThroughLasso();
    void SetTime(void *entity, float secs);
    void RemoveDeleted();           // 0x005ea390, provisional name

    int m_6c;                       // 0x6c
    EDataArray<EInvisible> *m_list; // 0x70, owned
    float m_hopTime;                // 0x74
};

#endif
