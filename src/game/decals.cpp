// Decal removal reconstructed from the supported Steam PE32.
#include "engine.h"
#include "classes.h"

void EDecalManager::RemoveDecalNow(void *id) // 0x00419790
{
    if (id) {
        EDecal *decal = m_decals->ElementTryToGet((unsigned int)(size_t)id);
        if (decal)
            m_decals->ElementDeleteByID((unsigned int)(size_t)id);
    }
}

void EDecalManager::RemoveDecal(void *id) // 0x004197d0
{
    if (id) {
        EDecal *decal = m_decals->ElementTryToGet((unsigned int)(size_t)id);
        if (decal)
            decal->m_removeTime = g_game->GetTime() + 1.0;
    }
}

template EDecal *EDataArray<EDecal>::ElementGet(unsigned int id);  // 0x0041bdd0

// 0x0041b0c0. A null mesh or texture matches any; returns whether any
// decal went.
bool EDecalManager::RemoveAll(ETriggerA8 *mesh, void *texture)
{
    bool removed = false;
    int i;
    EDecal *decal;
    for (i = 0, decal = &m_decals->m_data[i]; i <= m_decals->m_lastIndex; i++, decal++) {
        if (m_decals->ElementIsUsed(decal)) {
            if ((!mesh || decal->m_mesh == mesh) && (!texture || decal->m_texture == texture)) {
                m_decals->ElementDelete(decal);
                removed = true;
            }
        }
    }
    return removed;
}
