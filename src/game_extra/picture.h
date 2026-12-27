// A picture in memory. Names are provisional.
#ifndef PICTURE_H
#define PICTURE_H

#include "engine.h"

struct EPicturePoint {
    unsigned char m_b, m_g, m_r, m_a;
};

class EBitmap {
public:
    EBitmap();                     // 0x006ab700
    ~EBitmap();                    // 0x006ab780
    POOL_ELEMENT_DELETE
    void *operator new(size_t size) { return _aligned_malloc(size, 16); }

    void Reset();                    // 0x006ab7a0
    bool Init(int width, int height, int format, void *points, bool copy);    // 0x006ab830
    int Depth();                  // 0x006ab920
    EBitmap *Resize(int width, int height);    // 0x006ab990

    int GetFormat() { return m_format; }

    void *m_points;                 // 0x00
    int m_width;                    // 0x04
    int m_height;                   // 0x08
    int m_format;                   // 0x0c, as for a texture, or -1
    int m_fileFormat;               // 0x10, the same as m_format
    bool m_hasAlpha;                // 0x14
    bool m_borrowed;                // 0x15, the points belong to something else
    bool m_16;                      // 0x16
    int m_18;                       // 0x18
    int m_1c;                       // 0x1c
    void *m_20;                     // 0x20, owned
};

// Reads TGA files.
class ETGAFile {
public:
    ETGAFile() { Initialize(); }
    virtual bool ReadImage(class DiagnosticFile *file, EBitmap *picture);   // 0x006abbd0
    virtual void Vf04();
    virtual void Vf08();
    void Initialize();                   // 0x006abb80

    char pad4[0x1fc - 4];
    EBitmap *m_picture;            // 0x1fc
    char pad200[0x20e - 0x200];
    short m_width;                  // 0x20e
    short m_height;                 // 0x210
    unsigned char m_bits;           // 0x212
    unsigned char m_flags;          // 0x213
    char pad214[0x230 - 0x214];
    bool m_flipX;                   // 0x230
    bool m_flipY;                   // 0x231
    bool m_232;                     // 0x232
    float m_234;                    // 0x234
    float m_238;                    // 0x238
};

#endif
