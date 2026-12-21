// Menu manager helpers: the map screen and page lookup. File name made up.
#include <string.h>

#include "engine.h"
#include "classes.h"

void EMenuManager::ShowMap() // 0x006558e0
{
    if (!m_map)
        return;
    m_mapVisible = true;
    g_game->m_mapDisplay->Show(true);
}

void EMenuManager::InitMap(const char *name) // 0x00655920
{
    if (!m_map)
        m_map = GetMeshManager()->LoadMesh(name, 4);
}

EMenuPage *EMenuManager::GetPage(const char *name) // 0x00654030
{
    EListNode *node = GetPages();
    while (node) {
        EMenuPage *page = (EMenuPage *)ListNext(node);
        if (!_stricmp(page->GetName(), name))
            return page;
    }
    return 0;
}
