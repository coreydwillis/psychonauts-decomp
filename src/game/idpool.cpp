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
