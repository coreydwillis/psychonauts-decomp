// The base class of the entities that scripts make. Its name is not known: it is named
// by the address of its constructor.
#ifndef SCRIPT_ENTITY_H
#define SCRIPT_ENTITY_H

#include "engine.h"

class EOwner_420960 {
public:
    EOwner_420960(int a, int b);
    virtual ~EOwner_420960();       // 0x00420b60
    POOL_ELEMENT_DELETE
    void Update();                  // 0x00420dc0, provisional name
    char pad4[0x58 - 4];
    int m_58;                       // 0x58
    char pad5c[0x6c - 0x5c];
};

#endif
