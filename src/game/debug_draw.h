// Shapes for debugging. Names are provisional.
#ifndef PSY_DEBUG_DRAW_H
#define PSY_DEBUG_DRAW_H

#include "engine.h"
#include "geometry.h"

class EDebugDraw {
public:
    void DrawLine(const Vector3 &from, const Vector3 &to, const Color &color, int unknown); // 0x00418c80
    void DrawSphere(const ESphere &sphere, const Color &color);                             // 0x00418cb0
    void DrawSphere(const Vector3 &center, float radius, const Color &color)
    {
        ESphere sphere;
        sphere.center = center;
        sphere.radius = radius;
        DrawSphere(sphere, color);
    }
    void DrawCylinder(const EMatrix &matrix, float radius, float top, float bottom, const Color &color, int unknown);   // 0x00418e00
};

extern Color g_debugColor;          // 0x00786cb8

#endif
