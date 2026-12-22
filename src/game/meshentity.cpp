// Mesh entity helpers reconstructed from the supported Steam PE32.
#include "engine.h"
#include "classes.h"
#include "mesh_anim_state.h"
#include "mesh_fragments.h"

void EMeshEntity::UpdateCollisionMesh() // 0x0043e450
{
    if (m_collisionMesh && !g_game->m_92)
        m_collisionMesh->m_cachedFrame = -1;
    if (m_collisionMesh2)
        m_collisionMesh2->m_cachedFrame = -1;
}

void ETriggerA8::StopBlendAnimNow(const char *name) // 0x0043a0b0
{
    if (m_animState)
        m_animState->StopBlendAnimNow(name);
}

void ETriggerA8::StopBlendAnim(const char *name, float blend) // 0x0043a110
{
    if (m_animState)
        m_animState->StopBlendAnim(name, blend);
}

// its own copy of the constant, not the one Vector3::Normalize loads
static const float kScaleEpsilon = 1e-5f;

void ETriggerA8::SetScale(const Vector3 &scale) // 0x00439d40
{
    if (!IsNear(m_scale, scale, kScaleEpsilon))
        OnMatrixChange();
    m_scale = scale;
}

void ETriggerA8::SetBaseTexture(void *texture, void *alt, bool flag) // 0x0043afd0
{
    for (unsigned int i = 0; i < m_parts.m_count; i++) {
        EMeshFragment *part = m_parts[i];
        part->SetBaseTexture(texture, alt, flag);
    }
}

Vector3 ETriggerA8::GetBonePosition(const char *name) // 0x00438e00
{
    return GetBonePosition(FindBone(name));
}
