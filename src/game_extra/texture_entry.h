// One texture of the renderer. Names are
// provisional.
#ifndef TEXTURE_ENTRY_H
#define TEXTURE_ENTRY_H

// What LockTexture gets from Direct3D.
struct ELockedRect {
    void *operator new(size_t size) { return _aligned_malloc(size, 16); }
    void operator delete(void *block) { _aligned_free(block); }

    int m_pitch;                    // 0x00
    void *m_bits;                   // 0x04
};

struct ELockedBox {
    int m_rowPitch;                 // 0x00
    int m_slicePitch;               // 0x04
    void *m_bits;                   // 0x08
};

// Sixteen points of a DXT1 texture.
struct EColorBlock {
    unsigned short m_color0, m_color1;
    unsigned short m_points0, m_points1;
};

struct ETexture {
    enum EType { FLAT, CUBE, VOLUME, DEPTH };
    enum EFlags {
        IN_SYSTEM_MEMORY = 4,
        TARGET = 8,                 // can be drawn on
        OWN_DATA = 0x10,            // the data was not made by Direct3D
        POINTS_CHECKED = 0x20,
        TRANSPARENT_POINTS = 0x40,  // valid if the points were checked
        DYNAMIC = 0x80,
        CATEGORY = 0xff0000         // for the memory statistics
    };

    ETexture() { memset(this, 0, sizeof(*this)); }
    ~ETexture() {}
    POOL_ELEMENT_DELETE

    void *CreateSurfaceAlias(int type, unsigned int width, unsigned int height);    // 0x00686c60
    void GetDepthBufferAlias();            // 0x00686ca0
    void PreReset();           // 0x00686cf0
    void *GetDepthTexture();        // 0x00686c80

    unsigned int m_dataId;          // 0x00
    int m_format;                   // 0x04
    int m_type;                     // 0x08
    unsigned int m_flags;           // 0x0c
    unsigned int m_width;           // 0x10
    unsigned int m_height;          // 0x14
    unsigned int m_levels;          // 0x18
    void *m_texture;                // 0x1c
    ELockedRect *m_locked;          // 0x20
    void *m_24;                     // 0x24
    int m_lockCount;                // 0x28
};

// These stand for what is on the screen instead of a texture.
#define SCREEN_TEXTURE ((void *)-1)
#define SCREEN_TEXTURE_2 ((void *)-2)
#define SCREEN_TEXTURE_3 ((void *)-3)

#endif
