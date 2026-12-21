// Menu page item helpers reconstructed from the supported Steam PE32.
// Field names are provisional.
#include "engine.h"

// 0x00627e30. Case-insensitive; only the first item with the name changes.
void EMenuPage::SetCheck(const char *name, bool check)
{
    int count = m_itemList->m_items.m_count;
    for (int i = 0; i < count; i++) {
        EMenuItem *item = m_itemList->GetItem(i);
        if (!item)
            continue;
        const char *itemName = item->GetName();
        if (_stricmp(name, itemName) == 0) {
            item->m_checked = check;
            break;
        }
    }
}

extern const char *g_menuListNames[5];  // 0x00780fdc

// 0x00627ec0. Activates the first item with the name in any of the five
// named lists.
bool EMenuPage::Select(const char *name)
{
    for (int i = 0; i < 5; i++) {
        EMenuItemList *list = m_lists->Find(g_menuListNames[i]);
        int count = list->m_items.m_count;
        for (int j = 0; j < count; j++) {
            EMenuItem *item = list->GetItem(j);
            if (!item)
                continue;
            const char *itemName = item->GetName();
            if (_stricmp(name, itemName) == 0) {
                item->Activate();
                return true;
            }
        }
    }
    return false;
}
