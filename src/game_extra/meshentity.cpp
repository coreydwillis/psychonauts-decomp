// Mesh entity helpers reconstructed from the supported Steam PE32.
#include "engine.h"
#include "classes.h"
#include "mesh_anim_state.h"
#include "mesh_fragments.h"

void EMeshEntity::InvalidateCachedLights() // 0x0043e450
{
    if (m_collisionMesh && !g_game->m_92)
        m_collisionMesh->m_cachedFrame = -1;
    if (m_collisionMesh2)
        m_collisionMesh2->m_cachedFrame = -1;
}

void EMesh::unloadBlendAnim(const char *name) // 0x0043a0b0
{
    if (m_animState)
        m_animState->unloadBlendAnim(name);
}

void EMesh::stopBlendAnim(const char *name, float blend) // 0x0043a110
{
    if (m_animState)
        m_animState->stopBlendAnim(name, blend);
}

// its own copy of the constant, not the one EVec3::Normalize loads
static const float kScaleEpsilon = 1e-5f;

void EMesh::SetScale(const EVec3 &scale) // 0x00439d40
{
    if (!SphereLineCollision(m_scale, scale, kScaleEpsilon))
        InvalidateCachedData();
    m_scale = scale;
}

void EMesh::SetBaseTexture(void *texture, void *alt, bool flag) // 0x0043afd0
{
    for (unsigned int i = 0; i < m_parts.m_count; i++) {
        EMeshFrag *part = m_parts[i];
        part->SetBaseTexture(texture, alt, flag);
    }
}

EVec3 EMesh::GetBonePosition(const char *name) // 0x00438e00
{
    return GetBonePosition(FindJoint(name));
}
