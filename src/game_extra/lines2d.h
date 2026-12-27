// Lines on the screen, drawn as a row of small images. Names are provisional.
#ifndef PSY_LINES2D_H
#define PSY_LINES2D_H

#include "engine.h"

struct EPositionCurveSegment;

struct ELine2D {
    ELine2D() : m_width(1.0f), m_color(0.0f, 0.0f, 0.0f, 1.0f) // 0x00557790
    {
        m_fadeTime = 0.0f;
        m_life = 0.0f;
        m_removing = false;
        m_layer = 20;
    }

    unsigned int m_dataId;          // 0x00
    EVec2 m_from;                 // 0x04
    EVec2 m_to;                   // 0x0c
    float m_width;                  // 0x14
    Color m_color;                  // 0x18
    float m_fadeTime;               // 0x28, milliseconds
    float m_life;                   // 0x2c
    bool m_removing;                // 0x30
    int m_layer;                    // 0x34
};

struct ELine2DId {
    void *operator new[](size_t size) { return _aligned_malloc(size, 16); }
    void operator delete[](void *block) { _aligned_free(block); }

    unsigned int m_id;
};

struct E2DLinesManager {
    enum { MAX_LINES = 100 };

    void Purge();                   // 0x00555380
    void Shutdown();                 // 0x005553e0
    void RemoveLine(void *line);        // 0x00555480
    int AddLine(const ELine2D &line);   // 0x005554d0, gives the handle for Remove
    // A smooth curve through points. "corners" says at which ones it has a corner, and "widths" holds
    // a width for each; both are optional.
    void DrawCurve(const EVec3 *points, int count, int steps, float width, const Color &color, int layer,
        const int *corners, const float *widths);   // 0x005555d0
    void DrawCurveSeg(const EPositionCurveSegment &curve, int steps, float width, const Color &color, int layer);     // 0x005559d0
    void DrawCurveSeg(const EPositionCurveSegment &curve, int steps, const Color &color, float startWidth, float endWidth, int layer);    // 0x00555cf0
    void drawWeightedLine(const EVec3 &from, const EVec3 &to, float startWidth, float endWidth, const Color &color, int layer);     // 0x00555e00
    void DrawLine(EVec2 from, EVec2 to, float width, const Color &color, int layer);    // 0x00555fa0
    void RequestRender();                 // 0x00556200

    int m_next;                     // 0x00, the next handle
    EDataArray<ELine2D> *m_lines;   // 0x04
    void *m_texture;                // 0x08
    unsigned int m_textureWidth;    // 0x0c
    unsigned int m_textureHeight;   // 0x10
    ELine2DId *m_lineIds;           // 0x14, by handle
    float m_width;                  // 0x18
    char pad1c[0x31 - 0x1c];
    bool m_fromCorner;              // 0x31, place the images by their corner
};

#endif
