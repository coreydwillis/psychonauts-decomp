// Mesh entity helpers reconstructed from the supported Steam PE32.
#include "engine.h"
#include "classes.h"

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
