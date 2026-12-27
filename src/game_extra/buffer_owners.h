// Classes that own buffers and that more than one file uses. They are not identified
// yet and are named by the address of their destructor.
#ifndef BUFFER_OWNERS_H
#define BUFFER_OWNERS_H

#include "engine.h"

struct EItem_48d360;
struct EItem_5e53c0;
struct EEventAnimTable;

// registered with the blend shape manager
struct EBlendAnimShared_48bc10 {
    ~EBlendAnimShared_48bc10();
    POOL_ELEMENT_DELETE
    unsigned int m_count;           // 0x00
    EItem_48d360 *m_items;          // 0x04, owned
    int GetUsers() { return m_users; }
    char pad8[0x14 - 0x8];
    void *m_buffer;                 // 0x14, owned, the items point into it
    char pad18[0x20 - 0x18];
    int m_users;                    // 0x20
};

struct EEventAnim {
    ~EEventAnim();
    POOL_ELEMENT_DELETE
    char pad0[0xc];
    EItem_5e53c0 *m_c;              // 0x0c, owned array
    EEventAnimTable *m_10;             // 0x10, owned array
};

#endif
