// Shapes and text for debugging, and the decal manager's constructor. Names are provisional.
#include "engine.h"
#include "classes.h"
#include "geometry.h"
#include "debug_draw.h"

void EDebugDraw::DrawLine(const Vector3 &from, const Vector3 &to, const Color &color, int unknown) // 0x00418c80
{
}

void EDebugDraw::DrawEdge(const Vector3 &from, const Vector3 &to, const Color &color, int unknown) // 0x00418c90
{
}

void EDebugDraw::DrawBox(const EBox &box, const void *unknown1, const void *unknown2, int unknown3) // 0x00418ca0
{
}

void EDebugDraw::DrawSphere(const ESphere &sphere, const Color &color) // 0x00418cb0
{
}

void EDebugDraw::DrawPoint(const Vector3 &point, float size, const Color &color) // 0x00418cc0
{
}

template <class T> void *operator new(size_t size, TArray<T> &array, int *index) // 0x00418ea0
{
    int added = array.AddRaw(sizeof(T), 1, false);
    if (index)
        *index = added;
    return &array[added];
}

void ESphereList::Add(const ESphere &sphere) // 0x00418cd0
{
    for (TArrayIterator<ESphere> it(m_spheres); it.IsValid(); it.Next()) {
        if (it.Get().center == sphere.center && it.Get().radius == sphere.radius)
            return;
    }
    new (m_spheres, 0) ESphere(sphere);
}

void EDebugDraw::DrawCircle(const EMatrix &matrix, float radius, const Color &color, int unknown) // 0x00418df0
{
}

void EDebugDraw::DrawCylinder(const EMatrix &matrix, float radius, float top, float bottom, const Color &color, int unknown) // 0x00418e00
{
}

void EDebugDraw::DrawFrustum(const EFrustum &frustum, int unknown1, int unknown2) // 0x00418e10
{
}

void EDebugDraw::EndFrame() // 0x00418e20
{
}

void EDebugDraw::Close() // 0x00418e30
{
}

EDebugText::EDebugText() // 0x00418e40
    : m_0(0)
{
}

EDebugText::~EDebugText() // 0x00418e60
{
}

void EDebugText::Draw(const void *unknown1, const void *unknown2, int unknown3) // 0x00418e70
{
}

void EDebugText::EndFrame() // 0x00418e80
{
}

void EDebugText::Close() // 0x00418e90
{
}

EDecalManager::EDecalManager() // 0x00418ee0
    : m_4(0), m_8(0), m_c(0)
{
    m_decals = new EDataArray<EDecal>("Decals", 4, 1, 0x17);
}
