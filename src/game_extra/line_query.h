// A question to the level: what does this line, or this shape moved along it, hit? Names are
// provisional.
#ifndef PSY_LINE_QUERY_H
#define PSY_LINE_QUERY_H

#include "engine.h"
#include "geometry.h"

struct EQuerySphere : public ECollideSphere {
    EQuerySphere() { m_center.Zero(); }
    void Set(const ECollideSphere &sphere) { *(ECollideSphere *)this = sphere; }
};

class ELineQuery {
public:
    enum EFlags {
        LEVEL = 0x7,                // any of these: the triangles of the level and of its large objects
        NO_CHARACTERS = 0x8,        // skips the entities that are made of spheres
        NO_CLASS_6 = 0x10,
        TOUCHED_CACHED = 0x20,
        NO_ENTITIES = 0x40,
        NO_ENTITY_FLAG_2 = 0x80,
        EVEN_WITHOUT_LENGTH = 0x200
    };
    enum EResult { NOT_TESTED = 0, MISSED = 1, HIT = 2 };
    enum EShape { SPHERE = 1, SPHERES = 2, ROTATED_SPHERES = 3 };

    ELineQuery(EEntity *entity);                                        // 0x004156d0
    ELineQuery *SetEntity(EEntity *entity, const EMatrix *matrix);      // 0x004119a0
    EBox GetBox();                                                      // 0x00412440
    bool ShouldSkip(EEntity *entity);                                   // 0x00411ea0
    void UseSphere(int i);                                              // 0x0040e4b0
    void DropSphere(int i);                                             // 0x0040e580
    ELineQuery *SetLine(const Vector3 &from, const Vector3 &to);               // 0x0040da60
    ETriggerA8 *GetMesh();                                              // 0x00412210
    ETriangle GetTriangle();                                            // 0x00412270
    void Transform(const EMatrix &matrix, bool withHit);                // 0x00411d10
    void SetNumSpheres(int count) { m_numSpheres = count; }

    EEntity *m_entity;              // 0x00, whose shape is moved
    EEntity *m_ignore;              // 0x04
    Vector3 m_from;                 // 0x08
    Vector3 m_to;                   // 0x14
    Vector3 m_direction;            // 0x20
    float m_length;                 // 0x2c
    int m_30;                       // 0x30
    float m_fraction;               // 0x34
    unsigned int m_flags;           // 0x38
    struct ETriCache *m_triCache;   // 0x3c, the triangles near the entity
    int m_shape;                    // 0x40
    float m_radius;                 // 0x44
    EQuerySphere m_spheres[3];      // 0x48
    int m_numSpheres;               // 0x78
    int m_7c;                       // 0x7c
    int m_sphereHit;                // 0x80
    int m_triangle;                 // 0x84, the number of the triangle that was hit
    int m_88;                       // 0x88
    class ETriggerA8 *m_mesh;       // 0x8c, the mesh that was hit
    Vector3 m_90;                   // 0x90
    EZeroVector3 m_9c;              // 0x9c
    struct EScriptHolder *m_hit;    // 0xa8, what the line hit
    int m_ac;                       // 0xac
    EZeroVector3 m_normal;          // 0xb0, of the plane that was hit
    float m_planeDistance;          // 0xbc
};

// One of the things that a line hits, 0x28 bytes.
struct ELineHit {
    void Set(ELineQuery *query, float length);      // 0x004118c0
    void Transform(const EMatrix &matrix);          // 0x00411960

    int m_0;                        // 0x00, copied from m_7c of the query
    char pad4[0x8 - 0x4];
    float m_distance;               // 0x08
    float m_c;                      // 0x0c
    short m_sphere;                 // 0x10
    short m_triangle;               // 0x12
    struct EScriptHolder *m_hit;    // 0x14
    EZeroVector3 m_18;              // 0x18
    ELineHit *m_next;               // 0x24
};

// Makes the line that of one of the spheres.
inline void ELineQuery::UseSphere(int i) // 0x0040e4b0
{
    const ECollideSphere &sphere = m_spheres[i];
    m_from += sphere.m_center;
    m_to += sphere.m_center;
    m_radius = sphere.m_radius;
    m_shape = SPHERE;
    if (m_from == m_to)
        m_length = 0.0f;
}

// Undoes UseSphere, except for the length.
inline void ELineQuery::DropSphere(int i) // 0x0040e580
{
    const ECollideSphere &sphere = m_spheres[i];
    m_from -= sphere.m_center;
    m_to -= sphere.m_center;
    m_shape = SPHERES;
}

inline ELineQuery *ELineQuery::SetLine(const Vector3 &from, const Vector3 &to) // 0x0040da60
{
    m_from = from;
    m_to = to;
    m_direction = m_to - m_from;
    m_flags &= ~EVEN_WITHOUT_LENGTH;
    if (m_direction != Vector3(0.0f, 0.0f, 0.0f))
        m_length = m_direction.Normalize();
    else
        m_length = 0.0f;
    return this;
}

inline void ELineHit::Set(ELineQuery *query, float length) // 0x004118c0
{
    m_0 = query->m_7c;
    m_distance = length == 0.0 ? 0.0 : (double)query->m_length / length;
    m_c = 0.0f;
    m_sphere = query->m_sphereHit;
    m_triangle = query->m_triangle;
    m_hit = query->m_hit;
    (Vector3 &)m_18 = query->m_90;
}

inline Vector3 TransformVector(const EMatrix &matrix, const Vector3 &vector) { return matrix.TransformVector(vector); }

#endif
