// One texture of the renderer. The same object as EPoolElement0x2c in idpool.cpp. Names are
// provisional.
#ifndef TEXTURE_ENTRY_H
#define TEXTURE_ENTRY_H

struct ETexture {
    ETexture() { memset(this, 0, sizeof(*this)); }
    void *GetDepthTexture();        // 0x00686c80

    unsigned int m_dataId;          // 0x00
    int m_format;                   // 0x04
    int m_type;                     // 0x08, 3: a depth buffer
    int m_flags;                    // 0x0c
    unsigned int m_width;           // 0x10
    unsigned int m_height;          // 0x14
    unsigned int m_levels;          // 0x18
    void *m_texture;                // 0x1c
    char pad20[4];
    void *m_24;                     // 0x24
    char pad28[4];
};

// These stand for what is on the screen instead of a texture.
#define SCREEN_TEXTURE ((void *)-1)
#define SCREEN_TEXTURE_2 ((void *)-2)
#define SCREEN_TEXTURE_3 ((void *)-3)

#endif
