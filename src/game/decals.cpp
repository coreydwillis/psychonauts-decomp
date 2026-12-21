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
