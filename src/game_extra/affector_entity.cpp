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

void EParticleAffectorEntity::Update(int unknown) // 0x004a4a50
{
}

void EParticleAffectorEntity::RunAffectors() // 0x004a4a60
{
}

void EParticleAffectorEntity::InitEntity(EDomain *domain) // 0x004a4ac0
{
    EEntity::InitEntity(domain);
    m_physics->SetMode(4, true);
}

void EParticleAffectorEntity::ProcessFrame(float ms) // 0x004a4af0
{
    EEntity::ProcessFrame(ms);
    m_physics->ProcessFrame(ms);
    m_direction = m_physics->m_up;
}

// Shows the shape while debugging.
void EParticleAffectorEntity::RequestRender() // 0x004a4b40
{
    if (g_game->m_drawAffectors) {
        if ((m_type & SPHERE) || (m_type & SPHERE_2)) {
            EVec3 pos = GetPhysics()->GetPosition();
            g_game->m_debugDraw->DrawSphere(pos, m_width, g_debugColor);
        } else if ((m_type & CYLINDER) || (m_type & CYLINDER_2)) {
            EMat4 matrix = GetPhysics()->GetMatrix();
            g_game->m_debugDraw->DrawCylinder(matrix, m_width, m_height, m_height, g_debugColor, 0);
            g_game->m_debugDraw->DrawLine(matrix.GetTranslation(), matrix.GetTranslation() + m_direction * 50.0f, g_debugColor, 0);
        }
    }
}
