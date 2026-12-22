// The entity that holds a particle affector, and the drawing of debug shapes. The class name of
// the entity comes from its type information; other names are provisional.
#include "engine.h"
#include "classes.h"
#include "entity_types.h"
#include "geometry.h"
#include "debug_draw.h"

EParticleAffectorEntity::EParticleAffectorEntity(EDomain *domain, const char *name) // 0x004a4950
    : EEntity(domain, name)
{
    m_70.Zero();
    m_direction.Zero();
    m_turbulence.Zero();
    m_direction.Set(0.0f, 1.0f, 0.0f);
    m_70.Set(0.0f, 0.0f, 0.0f);
    m_turbulence.Set(0.0f, 0.0f, 0.0f);
    m_active = true;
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
        if ((m_type & SPHERE) || (m_type & SPHERE_2)) {
            Vector3 pos = GetPhysics()->GetPosition();
            g_game->m_debugDraw->DrawSphere(pos, m_width, g_debugColor);
        } else if ((m_type & CYLINDER) || (m_type & CYLINDER_2)) {
            EMatrix matrix = GetPhysics()->GetMatrix();
            g_game->m_debugDraw->DrawCylinder(matrix, m_width, m_height, m_height, g_debugColor, 0);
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
