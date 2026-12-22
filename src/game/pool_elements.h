// Pool elements that more than one file uses. Element types that are not identified
// are named by their size, and by their constructor where several share a size.
#ifndef POOL_ELEMENTS_H
#define POOL_ELEMENTS_H

#include "engine.h"
#include "direct3d.h"

// Vertices of one buffer that belong together. Vertex data is asked for by the id of its range.
struct EPoolElement0x18 {
    EPoolElement0x18() { memset(this, 0, sizeof(*this)); }
    ~EPoolElement0x18() {}
    POOL_ELEMENT_DELETE
    void *Lock(unsigned int count, unsigned int first, unsigned int flags);
    void Unlock();

    unsigned int m_dataId;          // 0x00
    int m_format;                   // 0x04
    unsigned int m_flags;           // 0x08
    unsigned int m_count;           // 0x0c
    unsigned int m_bufferId;        // 0x10
    unsigned int m_first;           // 0x14
};
typedef EPoolElement0x18 EVertexRange;

struct EPoolElement0x24 {
    EPoolElement0x24() { memset(this, 0, sizeof(*this)); }
    ~EPoolElement0x24() {}
    POOL_ELEMENT_DELETE
    void *Lock(unsigned int count, unsigned int first, unsigned int flags);
    void Unlock();
    void Free();
    void OnDeviceLost();
    void OnDeviceReset();
    int GetVertexSize() const;
    int GetVertexStride() const;

    unsigned int m_dataId;          // 0x00
    int m_format;                   // 0x04
    unsigned int m_flags;           // 0x08
    unsigned int m_capacity;        // 0x0c, vertices
    unsigned int m_used;            // 0x10
    int m_users;                    // 0x14, ranges
    int m_locks;                    // 0x18
    bool m_hasHoles;                // 0x1c, some of its ranges were released
    EDirect3DBuffer *m_buffer;      // 0x20
};
typedef EPoolElement0x24 EVertexBuffer;

struct EPoolElement0x14 {
    EPoolElement0x14() { memset(this, 0, sizeof(*this)); }
    ~EPoolElement0x14() {}
    POOL_ELEMENT_DELETE
    void *Lock(unsigned int count, unsigned int first, unsigned int flags);
    void Unlock();

    unsigned int m_dataId;          // 0x00
    unsigned int m_count;           // 0x04, 16-bit indices
    int m_8;                        // 0x08
    int m_locks;                    // 0x0c
    EDirect3DBuffer *m_buffer;      // 0x10
};
typedef EPoolElement0x14 EIndexBuffer;

// A vertex shader, and the layout of the vertices it takes.
struct EPoolElement0x18_67d140 {
    EPoolElement0x18_67d140();      // 0x0067d140
    ~EPoolElement0x18_67d140();     // 0x0067d170
    POOL_ELEMENT_DELETE

    unsigned int m_dataId;          // 0x00
    char pad4[0x10 - 4];
    void *m_declaration;            // 0x10
    char pad14[4];
};

// A shared block of memory.
struct EPoolElement0xc_0 {
    EPoolElement0xc_0() { memset(this, 0, sizeof(*this)); }
    ~EPoolElement0xc_0() {}
    POOL_ELEMENT_DELETE

    unsigned int m_dataId;          // 0x00
    int m_users;                    // 0x04
    void *m_data;                   // 0x08
};

struct EPoolElement0x34 {
    EPoolElement0x34();             // 0x00628d00
    void Init(int key, int index);  // 0x00628d60
    void SetItems(int key, int value);  // 0x00629270
    int GetKey() { return m_20; }
    const char *GetName() { return m_2c; }
    unsigned int m_dataId;          // 0x00
    char pad4[0xc - 4];
    Vector2 m_c;                    // 0x0c
    struct Item { char m_bytes[0x12c]; };
    TArray<Item> m_items;           // 0x14
    int m_20;                       // 0x20, key
    int m_24;                       // 0x24
    int m_28;                       // 0x28
    const char *m_2c;               // 0x2c, name
    int m_30;                       // 0x30
    POOL_ELEMENT_DELETE
};

struct EPoolElement0x10_68f530 {
    EPoolElement0x10_68f530();
    ~EPoolElement0x10_68f530();
    POOL_ELEMENT_DELETE

    unsigned int m_dataId;          // 0x00
    void *m_handle;                 // 0x04, released through g_poolDevice
    void *m_buffer;                 // 0x08, owned
    char padc;
    bool m_d;                       // 0x0d
    char pade[0x10 - 0xe];
};

struct EPoolElement0x28_68f600 {
    EPoolElement0x28_68f600();
    ~EPoolElement0x28_68f600();
    POOL_ELEMENT_DELETE
    int GetKey() { return m_18; }

    unsigned int m_dataId;          // 0x00
    int m_4;                        // 0x04
    int m_8;                        // 0x08
    int m_c;                        // 0x0c
    int m_10;                       // 0x10
    bool m_14;                      // 0x14
    int m_18;                       // 0x18
    int m_1c;                       // 0x1c
    void *m_buffer20;               // 0x20, owned
    void *m_buffer24;               // 0x24, owned
};

struct EPoolElement0x24_68fcd0 {
    EPoolElement0x24_68fcd0();      // 0x0068fcd0
    ~EPoolElement0x24_68fcd0();     // 0x0068fd30
    POOL_ELEMENT_DELETE

    unsigned int m_dataId;          // 0x00
    char pad4[0x24 - 4];
};

// A sound that is playing.
struct EPoolElement0x1c {
    EPoolElement0x1c();             // 0x0068f700
    ~EPoolElement0x1c();            // 0x0068f6d0
    POOL_ELEMENT_DELETE
    EPoolElement0x28_68f600 *GetSound() { return m_sound; }
    EPoolElement0x24_68fcd0 *GetGroup() { return m_group; }

    unsigned int m_dataId;          // 0x00
    char pad4[0x10 - 4];
    EPoolElement0x28_68f600 *m_sound;   // 0x10
    EPoolElement0x24_68fcd0 *m_group;   // 0x14
    char pad18[4];
};

#endif
