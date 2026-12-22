// Flat images on the screen: they are collected during the frame, sorted, and drawn together.
// Names are provisional.
#ifndef PSY_SPRITES_H
#define PSY_SPRITES_H

#include "engine.h"

struct ESprite {
    enum EFlags { OTHER_SHADER = 1, FIXED_PIVOT = 2, BLACK_IN_MODE_0 = 4 };

    ESprite() { memset(this, 0, sizeof(*this)); }   // 0x0047e1d0
    ~ESprite() {}
    POOL_ELEMENT_DELETE

    unsigned int m_dataId;          // 0x00
    void *m_texture;                // 0x04
    int m_8;                        // 0x08
    unsigned int m_layer;           // 0x0c, higher ones are drawn later
    int m_color;                    // 0x10
    ERect m_part;                   // 0x14, of the texture
    Vector2 m_corners[4];           // 0x24, bottom left, bottom right, top left, top right
    int m_flags;                    // 0x44
};

struct ESpriteId {
    void *operator new[](size_t size) { return _aligned_malloc(size, 16); }
    void operator delete[](void *block) { _aligned_free(block); }

    unsigned int m_id;
};

struct ESpriteVertex {
    float x, y, z;
    int color;
    float u, v;
};

struct ESpriteManager {
    enum { NUM_BUFFERS = 3, MAX_VERTICES = 0x4000, VERTICES_PER_SPRITE = 6 };

    ESpriteManager();               // 0x0047c640
    ~ESpriteManager();              // 0x0047c710
    // The pivot and the size are optional; so is "bounds", which is set to the space that the
    // image takes.
    void Draw(void *texture, float x, float y, int layer, const ERect &part, const Color *color, const Vector2 *pivot, const Vector2 *scale, float angle, const Vector2 *shown, int flags, int unknown, ERect *bounds);   // 0x0047c7c0
    void FillVertices();            // 0x0047d010
    void DrawAll(const Vector2 *offset, const Vector2 *scale);  // 0x0047d510
    void Clear();                   // 0x0047d930
    void ResetCapacity();           // 0x0047d960
    void DrawSpecial(ESprite *sprite);  // 0x0047d980

    EDataArray<ESprite> *m_sprites; // 0x00
    ESpriteId *m_order;             // 0x04, the ids in the order of drawing
    int m_orderCapacity;            // 0x08
    int m_count;                    // 0x0c
    int m_lastCount;                // 0x10
    unsigned int m_vertices[NUM_BUFFERS];   // 0x14
    unsigned int m_buffer;          // 0x20, the one in use
};

extern Vector2 g_origin;            // 0x007952b0
extern EMatrix g_screenMatrix;     // 0x00791508, provisional name

inline int ColorToInt(const Color &color) // 0x0041c510
{
    unsigned int r = RoundToInt(color.r * 255.0);
    unsigned int g = RoundToInt(color.g * 255.0);
    unsigned int b = RoundToInt(color.b * 255.0);
    unsigned int a = RoundToInt(color.a * 255.0);
    return (a << 24) | (r << 16) | (g << 8) | b;
}

#endif
