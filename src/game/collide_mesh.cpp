// The triangles of a model for collision. Names are provisional.
#include "engine.h"
#include "classes.h"
#include "geometry.h"
#include "mem_stack.h"
#include "collide_mesh.h"

struct ESphereQuery {
    ESphereQuery(EMemStack *stack) : m_stack(stack) {}

    EMemStack *m_stack;             // 0x00
    ECollideTree *m_tree;           // 0x04
    unsigned int m_flags;           // 0x08
    unsigned int m_groups;          // 0x0c
    int *m_treeTriangles;           // 0x10
    ECollideMesh *m_mesh;           // 0x14
    ESphere m_sphere;               // 0x18
    int m_number;                   // 0x28
    int m_count;                    // 0x2c
};

ETriangle ECollideMesh::GetTriangle(int index) // 0x00414770
{
    ECollideTriangle *triangle = &m_triangles[index];
    const Vector3 &myC = m_vertices[triangle->m_vertices[2]];
    const Vector3 &b = m_vertices[triangle->m_vertices[1]];
    return ETriangle(m_vertices[triangle->m_vertices[0]], b, myC);
}

// Puts the numbers of the triangles that touch the sphere on the stack.
void ECollideMesh::FindTriangles(const ESphere &sphere, EMemStack *stack, unsigned int flags, int **triangles, int *count) // 0x004182a0
{
    if (!m_tree) {
        *triangles = 0;
        *count = 0;
        return;
    }
    m_numQueries++;
    ELevel *level = g_game->m_levels->GetLevel();
    ESphereQuery query(stack);
    query.m_tree = m_tree;
    query.m_mesh = this;
    query.m_flags = flags;
    query.m_groups = level->m_collideGroups;
    query.m_treeTriangles = m_tree->m_triangles;
    query.m_sphere = sphere;
    query.m_number = m_numQueries;
    query.m_count = 0;
    ESphereBox box(sphere);
    *triangles = (int *)stack->Alloc(0, sizeof(int));
    m_tree->Visit(0, AddTrianglesInSphere, &query, &box);
    *count = query.m_count;
}

inline void AddIndex(EMemStack *stack, int index)
{
    int *added = (int *)stack->Alloc(sizeof(int), 0);
    *added = index;
}

bool AddTrianglesInSphere(int, void *context, unsigned int first, unsigned int count) // 0x004183d0
{
    ESphereQuery *query = (ESphereQuery *)context;
    int *indices = query->m_treeTriangles + first;
    for (unsigned int i = 0; i < count; i++) {
        int nIndex = indices[i];
        ETriangle theTriangle = query->m_mesh->GetTriangle(nIndex);
        ECollideTriangle *data = &query->m_mesh->m_triangles[nIndex];
        if (data->m_lastQuery == (unsigned short)query->m_number)
            continue;
        data->m_lastQuery = query->m_number;
        if (!(data->m_flags & query->m_flags))
            continue;
        if (!((1 << ((data->m_flags >> 22) & 3)) & query->m_groups))
            continue;
        if (TriangleTouchesSphere(theTriangle, query->m_sphere)) {
            AddIndex(query->m_stack, nIndex);
            query->m_count++;
        }
    }
    return true;
}
