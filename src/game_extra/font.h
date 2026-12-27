// The fonts that text on the screen is drawn with. Most names are made up.
#ifndef GAME_FONT_H
#define GAME_FONT_H

#include "engine.h"
#include "estring.h"

// A rectangle in a texture, in pixels. Provisional name.
struct EPixelRect {
    int x0, y0, x1, y1;
    EPixelRect() {}
    ~EPixelRect() {}
    EPixelRect(int left, int top, int right, int bottom) { x0 = left; y0 = top; x1 = right; y1 = bottom; }
    int GetWidth() const { int size = x1 - x0; return size & 0x80000000 ? -size : size; }
    int GetHeight() const { int size = y1 - y0; return size & 0x80000000 ? -size : size; }
#ifdef _MSC_VER
    void *operator new[](size_t size, int category) { return _aligned_malloc(size, 16); }
    void operator delete[](void *block) { _aligned_free(block); }
#else
    void *operator new[](size_t size, int category) { return MemAlloc((int)size, category); }
    void operator delete[](void *block) { free(block); }
#endif
    void operator delete[](void *block, int) { operator delete[](block); }
};

// A picture that text shows for /name/, such as a button of the controller.
struct EUIIcon {
    void Load(const char *name, const char *file);       // 0x00423040
#ifdef _MSC_VER
    void *operator new[](size_t size, int category) { return _aligned_malloc(size, 16); }
    void operator delete[](void *block) { _aligned_free(block); }
#else
    void *operator new[](size_t size, int category) { return MemAlloc((int)size, category); }
    void operator delete[](void *block) { free(block); }
#endif
    void operator delete[](void *block, int) { operator delete[](block); }

    char m_name[0x100];             // 0x00
    unsigned int m_texture;         // 0x100
    int m_width;                    // 0x104
    int m_height;                   // 0x108
};

// How far a glyph goes above the line.
struct EFontAscent {
#ifdef _MSC_VER
    void *operator new[](size_t size, int category) { return _aligned_malloc(size, 16); }
    void operator delete[](void *block) { _aligned_free(block); }
#else
    void *operator new[](size_t size, int category) { return MemAlloc((int)size, category); }
    void operator delete[](void *block) { free(block); }
#endif
    void operator delete[](void *block, int) { operator delete[](block); }

    unsigned int m_value;
};

// The place of a text on the screen, for the mouse.
struct ETextArea {
    EVec2 m_topLeft;              // 0x00
    EVec2 m_bottomRight;          // 0x08
    int m_10;
    int m_14;
    bool m_always;                  // 0x18, also counts while a button is down
    int m_1c;
};

class EFont {
public:
    enum {
        SHADOW = 1,
        MONOSPACE = 2,
        CENTER = 8,
        TINT_ICONS = 0x10,
        HIDE_ICONS = 0x20,
    };
    enum { FORMAT_COLOR, FORMAT_COLOR_1, FORMAT_ALPHA = 3 };

    EFont();                        // 0x004230e0
    ~EFont();                       // 0x00423160
    void loadSpecialIcons();               // 0x00423320
    float GetStringHeight(const char *text, int *above, int *below);    // 0x004234f0
    bool Load(const char *name);    // 0x00423640
    EPixelRect *GetCharRects(unsigned char c);      // 0x00423d80
    unsigned int GetBaseline(unsigned char c);    // 0x00423db0
    bool FindIconInString(const char *text);  // 0x00423df0
    unsigned int TextLength(const char *text);    // 0x00423f00
    void Display3dText(const EVec3 &pos, const char *text, float size, float range, const Color &color, const EVec2 &offset, int layer);  // 0x004241c0
    void GetIconDimensions(float *width, float *height);  // 0x00424340
    int drawIcon(const char *text, float x, float y, int layer, const Color *color, int *width, const EVec2 *scale, bool realTime, bool tint);   // 0x00424410
    float DisplayText2(float x, float y, const char *text, int flags, const Color *color, const Color *shadowColor, const EVec2 *scale, int layer, float maxWidth, bool realTime, const EVec2 *pivot, float angle, ETextArea *area);  // 0x00424d20
    void SetUV(char c, float *u0, float *v0, float *u1, float *v1, int *ascent, int *width); // 0x00425ac0
    bool isStringInIconList(const char *name); // 0x00426280
    bool slashIsIcon(const char *text, unsigned int index);   // 0x00426380
    float WordWrap(const char *text, float maxWidth, TArray<EString> *lines, float scale);  // 0x00426580

    unsigned int m_glyphCount;      // 0x00
    unsigned char m_glyphOf[0x100]; // 0x04, the glyph of every character
    EPixelRect *m_glyphs;           // 0x104
    EFontAscent *m_ascents;         // 0x108
    unsigned int *m_pixels;         // 0x10c, gone after the texture is made
    unsigned short m_textureWidth;  // 0x110
    unsigned short m_textureHeight; // 0x112
    int m_version;                  // 0x114
    int m_format;                   // 0x118
    unsigned int m_texture;         // 0x11c
    EUIIcon *m_icons;             // 0x120
    unsigned int m_iconCount;       // 0x124
    int m_iconWidth;                // 0x128, of the icon drawn last
    int m_12c;
    char *m_name;                   // 0x130
};

#endif
