// Lookups in the id pools (EDataArray) of the resource, light and camera path managers,
// reconstructed from the supported Steam PE32.
#include "engine.h"
#include "classes.h"

EResource *EResourceManager::Get(void *handle) // 0x00481b40
{
    return m_resources->ElementGet((unsigned int)(size_t)handle);
}

EResource *EResourceManager::GetById(int id) // 0x00482490
{
    int i = 0;
    EResource *resource;
    for (resource = &m_resources->m_data[i]; i <= m_resources->m_lastIndex; i++, resource++) {
        if (!m_resources->ElementIsUsed(resource))
            continue;
        if (*(int *)resource->m_data == id)
            return resource;
    }
    return 0;
}

ELight *ELightManager::Get(unsigned int handle) // 0x0042cb10
{
    if (!handle)
        return 0;
    return m_lights->ElementGet(handle);
}

void *ECameraPathManager::Find(unsigned int ref) // 0x004d4ab0
{
    ECameraPath *path = ElementTryToGet(ref);
    return path;
}

// Pools whose owners are not identified yet. Each element type is named by its
// size; only the id at offset 0 is known. The address of each ElementTryToGet
// instance is given, the ElementGet and ElementDeleteByID wrappers sit next to it.
#define ID_POOL_ELEMENT(size) \
    struct EPoolElement##size { unsigned int m_dataId; char pad[size - 4]; }

ID_POOL_ELEMENT(0x44);  // 0x00429c50
ID_POOL_ELEMENT(0x54);  // 0x00430080
struct EPoolElement0x74 { char pad0[0xc]; unsigned int m_dataId; char pad10[0x74 - 0x10]; };  // 0x00454860, id at 0x0c
ID_POOL_ELEMENT(0xac);  // 0x0045aa50
ID_POOL_ELEMENT(0x90);  // 0x00478dc0
ID_POOL_ELEMENT(0xb0);  // 0x0047ac80
ID_POOL_ELEMENT(0x48);  // 0x0047df60
ID_POOL_ELEMENT(0x50);  // 0x0048fe60
ID_POOL_ELEMENT(0x194); // 0x0064a870, used by EJournal
ID_POOL_ELEMENT(0x204); // 0x0064acc0
ID_POOL_ELEMENT(0x520); // 0x00671a20
ID_POOL_ELEMENT(0x154); // 0x00671aa0
ID_POOL_ELEMENT(0x2c);  // 0x0067db60
ID_POOL_ELEMENT(0x1c);  // 0x00691a90
struct EPoolElement0xc { char pad0[8]; unsigned int m_dataId; };  // 0x005d4e60, id at 0x08

template EPoolElement0x44 *EDataArray<EPoolElement0x44>::ElementGet(unsigned int id);
template void EDataArray<EPoolElement0x44>::ElementDeleteByID(unsigned int id);
template EPoolElement0x54 *EDataArray<EPoolElement0x54>::ElementGet(unsigned int id);
template EPoolElement0x74 *EDataArray<EPoolElement0x74>::ElementGet(unsigned int id);
template EPoolElement0xac *EDataArray<EPoolElement0xac>::ElementGet(unsigned int id);
template EPoolElement0x90 *EDataArray<EPoolElement0x90>::ElementGet(unsigned int id);
template EPoolElement0xb0 *EDataArray<EPoolElement0xb0>::ElementGet(unsigned int id);
template EPoolElement0x48 *EDataArray<EPoolElement0x48>::ElementGet(unsigned int id);
template EPoolElement0x50 *EDataArray<EPoolElement0x50>::ElementGet(unsigned int id);
template EPoolElement0x194 *EDataArray<EPoolElement0x194>::ElementTryToGet(unsigned int id);
template EPoolElement0x204 *EDataArray<EPoolElement0x204>::ElementGet(unsigned int id);
template EPoolElement0x520 *EDataArray<EPoolElement0x520>::ElementGet(unsigned int id);
template EPoolElement0x154 *EDataArray<EPoolElement0x154>::ElementGet(unsigned int id);
template EPoolElement0x2c *EDataArray<EPoolElement0x2c>::ElementGet(unsigned int id);
template EPoolElement0x1c *EDataArray<EPoolElement0x1c>::ElementGet(unsigned int id);
template EPoolElement0xc *EDataArray<EPoolElement0xc>::ElementGet(unsigned int id);
template void EDataArray<EPoolElement0xc>::ElementDeleteByID(unsigned int id);
template void EDataArray<ECameraPath>::ElementDeleteByID(unsigned int id);   // 0x005470c0

void EResourceManager::SetTrapTextureString(const char *str) // 0x004829b0
{
    StrFree(m_trapTextureString);
    m_trapTextureString = 0;
    m_trapTextureString = StrDup(str, 0x1a);
}
