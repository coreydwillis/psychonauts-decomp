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
