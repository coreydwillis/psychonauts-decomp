// Menu manager helpers: the map screen and page lookup. File name made up.
#include <string.h>

#include "engine.h"
#include "classes.h"
#include "mesh_manager.h"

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

void EInGameDebugPage::SetCheck(const char *name, bool check) // 0x00627e30
{
    int count = m_list->m_items.m_count;
    for (int i = 0; i < count; i++) {
        EMenuItem *item = m_list->GetItem(i);
        if (!item)
            continue;
        const char *itemName = item->m_name;
        if (!_stricmp(name, itemName)) {
            item->m_checked = check;
            break;
        }
    }
}

// look through the five lists for the item and select it
bool EInGameDebugPage::Select(const char *name) // 0x00627ec0
{
    for (int i = 0; i < 5; i++) {
        EMenuList *list = m_lists->GetList(g_menuListNames[i]);
        int count = list->m_items.m_count;
        for (int j = 0; j < count; j++) {
            EMenuItem *item = list->GetItem(j);
            if (!item)
                continue;
            const char *itemName = item->m_name;
            if (!_stricmp(name, itemName)) {
                item->Select();
                return true;
            }
        }
    }
    return false;
}
