// The entity that holds a particle affector, and the drawing of debug shapes. The class name of
// the entity comes from its type information; other names are provisional.
#include "engine.h"
#include "classes.h"
#include "entity_types.h"
#include "geometry.h"
#include "debug_draw.h"

class EParticleAffectorEntity : public EEntity {
public:
    EParticleAffectorEntity(class EDomain *domain, const char *name);
    virtual ~EParticleAffectorEntity();
    virtual void Init(class EDomain *domain);
    virtual void Simulate(float ms);
    virtual void Vf48();
    virtual void Vf4c();
    virtual void Vf64(int unknown);
    ENTITY_CREATE(EParticleAffectorEntity)      // 0x004a4fe0

    enum { SPHERE = 1, CYLINDER = 2, SPHERE_2 = 8, CYLINDER_2 = 0x10 };

    unsigned int m_shape;           // 0x6c
    Vector3 m_70;                   // 0x70
    Vector3 m_direction;            // 0x7c
    char pad88[0x94 - 0x88];
    float m_radius;                 // 0x94
    float m_height;                 // 0x98
    char pad9c[0xac - 0x9c];
    Vector3 m_ac;                   // 0xac
    bool m_enabled;                 // 0xb8
};

EParticleAffectorEntity::EParticleAffectorEntity(EDomain *domain, const char *name) // 0x004a4950
    : EEntity(domain, name)
{
    m_70.Zero();
    m_direction.Zero();
    m_ac.Zero();
    m_direction.Set(0.0f, 1.0f, 0.0f);
    m_70.Set(0.0f, 0.0f, 0.0f);
    m_ac.Set(0.0f, 0.0f, 0.0f);
    m_enabled = true;
}

EParticleAffectorEntity::~EParticleAffectorEntity() // 0x004a4aa0
{
}

void EParticleAffectorEntity::Vf64(int unknown) // 0x004a4a50
{
}

void EParticleAffectorEntity::Vf4c() // 0x004a4a60
{
}

void EParticleAffectorEntity::Init(EDomain *domain) // 0x004a4ac0
{
    EEntity::Init(domain);
    m_physics->SetMode(4, true);
}

void EParticleAffectorEntity::Simulate(float ms) // 0x004a4af0
{
    EEntity::Simulate(ms);
    m_physics->MoveWithModes(ms);
    m_direction = m_physics->m_up;
}

// Shows the shape while debugging.
void EParticleAffectorEntity::Vf48() // 0x004a4b40
{
    if (g_game->m_drawAffectors) {
        if ((m_shape & SPHERE) || (m_shape & SPHERE_2)) {
            Vector3 pos = GetPhysics()->GetPosition();
            g_game->m_debugDraw->DrawSphere(pos, m_radius, g_debugColor);
        } else if ((m_shape & CYLINDER) || (m_shape & CYLINDER_2)) {
            EMatrix matrix = GetPhysics()->GetMatrix();
            g_game->m_debugDraw->DrawCylinder(matrix, m_radius, m_height, m_height, g_debugColor, 0);
            g_game->m_debugDraw->DrawLine(matrix.GetTranslation(), matrix.GetTranslation() + m_direction * 50.0f, g_debugColor, 0);
        }
    }
}

// The shapes are not drawn in this version of the game.
void EDebugDraw::DrawSphere(const ESphere &sphere, const Color &color) // 0x00418cb0
{
}

void EDebugDraw::DrawLine(const Vector3 &from, const Vector3 &to, const Color &color, int unknown) // 0x00418c80
{
}

void EDebugDraw::DrawCylinder(const EMatrix &matrix, float radius, float top, float bottom, const Color &color, int unknown) // 0x00418e00
{
}
