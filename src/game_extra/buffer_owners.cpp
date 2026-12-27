// Destructors of classes that own plain buffers and arrays of small records. The
// owners are not identified yet: each class is named by the address of one of its
// functions, and only the members these functions touch are known.
#include "classes.h"
#include "buffer_owners.h"
#include "blend_shapes.h"

#define ARRAY_DELETE void operator delete[](void *block) { _aligned_free(block); }

struct EItem_48d360 {
    ~EItem_48d360();
    POOL_ELEMENT_DELETE
    ARRAY_DELETE
    void *m_0;                      // 0x00, owned
    unsigned int m_4;               // 0x04
    void *m_8;                      // 0x08, owned
};

EItem_48d360::~EItem_48d360() // 0x0048d360
{
    if (m_8)
        delete[] (EMemStorage *)m_8;
    if (m_0)
        delete[] (EMemStorage *)m_0;
}

EBlendAnimShared_48bc10::~EBlendAnimShared_48bc10() // 0x0048bc10
{
    g_game->m_blendShapes->AbortAsyncRequest(this);
    if (m_buffer && m_items) {
        for (unsigned int i = 0; i < m_count; i++) {
            m_items[i].m_8 = 0;
            m_items[i].m_0 = 0;
        }
        delete[] (EMemStorage *)m_buffer;
        m_buffer = (void *)0xdeadbeef;
    }
    if (m_items) {
        delete[] m_items;
        m_items = (EItem_48d360 *)0xdeadbeef;
    }
}

struct EItem_490460 {
    ~EItem_490460();
    POOL_ELEMENT_DELETE
    ARRAY_DELETE
    unsigned int m_0;               // 0x00
    void *m_4;                      // 0x04, owned
};

EItem_490460::~EItem_490460() // 0x00490460
{
    if (m_4)
        delete[] (EMemStorage *)m_4;
}

struct EItem_4906d0 {
    ~EItem_4906d0()
    {
        if (m_24)
            delete[] (EMemStorage *)m_24;
    }
    POOL_ELEMENT_DELETE
    ARRAY_DELETE
    char pad0[0x24];
    void *m_24;                     // 0x24, owned
};

class EBase_409340 {
public:
    virtual ~EBase_409340() {}
    POOL_ELEMENT_DELETE
};

class EBlendShape_4905d0 : public EBase_409340 {
public:
    ~EBlendShape_4905d0();
    char pad4[4];
    int m_8;                        // 0x08, nothing is owned unless 0
    char padc[0x18 - 0xc];
    EItem_4906d0 *m_18;             // 0x18, owned
    EItem_4906d0 *m_1c;             // 0x1c, owned array
    EItem_490460 *m_20;             // 0x20, owned array
};

EBlendShape_4905d0::~EBlendShape_4905d0() // 0x004905d0
{
    if (!m_8) {
        if (m_18)
            delete m_18;
        if (m_1c)
            delete[] m_1c;
        if (m_20)
            delete[] m_20;
    }
}

struct EEventAnimTable {
    ~EEventAnimTable();
    POOL_ELEMENT_DELETE
    ARRAY_DELETE
    void *m_0;                      // 0x00, owned
    char pad4[0xc - 0x4];
};

EEventAnimTable::~EEventAnimTable() // 0x005e6590
{
    if (m_0)
        delete[] (EMemStorage *)m_0;
}

struct EItem_5e54b0 {
    ~EItem_5e54b0() {}
    POOL_ELEMENT_DELETE
    ARRAY_DELETE
    char m_bytes[0xc];
};

struct EItem_5e53c0 {
    ~EItem_5e53c0()
    {
        if (m_10)
            delete[] m_10;
    }
    POOL_ELEMENT_DELETE
    ARRAY_DELETE
    char pad0[0x10];
    EItem_5e54b0 *m_10;             // 0x10, owned array
};

EEventAnim::~EEventAnim() // 0x005e5340
{
    if (m_c)
        delete[] m_c;
    if (m_10)
        delete[] m_10;
}
