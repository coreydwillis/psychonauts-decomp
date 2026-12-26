// The search tree over the triangles of a collision mesh. Names are provisional.
#ifndef COLLIDE_MESH_H
#define COLLIDE_MESH_H

#include "engine.h"
#include "geometry.h"

typedef bool (*ECollideTreeVisitor)(int, void *context, unsigned int first, unsigned int count);

struct ECollideTree {
    void Visit(int, ECollideTreeVisitor visitor, void *context, const EAABB *box);   // 0x0069d5a0

    char pad0[0x28];
    int *m_triangles;               // 0x28, the numbers of the triangles, ordered by leaf
};

bool AddTrianglesInSphere(int, void *context, unsigned int first, unsigned int count);  // 0x004183d0
bool TriangleTouchesSphere(const ETriangle &triangle, const ESphere &sphere);           // 0x00695000

#endif
