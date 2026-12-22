// Shapes and text for debugging. The functions are empty in this version of the game. Names are
// provisional.
#ifndef PSY_DEBUG_DRAW_H
#define PSY_DEBUG_DRAW_H

#include "engine.h"
#include "geometry.h"

class EDebugDraw {
public:
    void DrawLine(const Vector3 &from, const Vector3 &to, const Color &color, int unknown); // 0x00418c80
    void DrawEdge(const Vector3 &from, const Vector3 &to, const Color &color, int unknown); // 0x00418c90
    void DrawBox(const EBox &box, const void *unknown1, const void *unknown2, int unknown3);  // 0x00418ca0
    void DrawSphere(const ESphere &sphere, const Color &color);                             // 0x00418cb0
    void DrawSphere(const Vector3 &center, float radius, const Color &color)
    {
        ESphere sphere;
        sphere.center = center;
        sphere.radius = radius;
        DrawSphere(sphere, color);
    }
    void DrawPoint(const Vector3 &point, float size, const Color &color);                   // 0x00418cc0
    void DrawCircle(const EMatrix &matrix, float radius, const Color &color, int unknown);  // 0x00418df0
    void DrawCylinder(const EMatrix &matrix, float radius, float top, float bottom, const Color &color, int unknown);   // 0x00418e00
    void DrawFrustum(const EFrustum &frustum, int unknown1, int unknown2);                  // 0x00418e10
    void EndFrame();                                                                        // 0x00418e20
    void Close();                                                                           // 0x00418e30
};

class EDebugText {
public:
    EDebugText();                                                       // 0x00418e40
    ~EDebugText();                                                      // 0x00418e60
    void Draw(const void *unknown1, const void *unknown2, int unknown3);  // 0x00418e70
    void EndFrame();                                                    // 0x00418e80
    void Close();                                                       // 0x00418e90

    int m_0;                        // 0x00
    char pad4[0x10 - 0x4];
};

// Spheres, each only once.
class ESphereList {
public:
    void Add(const ESphere &sphere);                                    // 0x00418cd0

    int m_0;                        // 0x00
    TArray<ESphere> m_spheres;      // 0x04
};

extern Color g_debugColor;          // 0x00786cb8

#endif
