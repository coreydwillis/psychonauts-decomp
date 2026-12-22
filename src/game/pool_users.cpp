// Lookups in the pools of the menu lists and of a list that is not identified yet.
// Names are provisional.
#include <string.h>
#include "engine.h"
#include "pool_elements.h"

EMenuList *EMenuListSet::GetList(const char *name) // 0x00627fd0
{
    for (int i = 0; i < m_count; i++) {
        EMenuList *list = m_pool->ElementGet(m_ids[i]);
        if (!strcmp(list->GetName(), name))
            return list;
    }
    return 0;
}

EMenuList *EMenuListSet::Add(const char *name) // 0x00628090
{
    unsigned int id = m_pool->ElementNew();
    if (!id)
        return 0;
    EMenuList *entry = m_pool->ElementGet(id);
    entry->Init(name, m_count);
    m_ids[m_count] = id;
    m_count++;
    return entry;
}

void EMenuListSet::UpdateItem(int index, int item) // 0x00628b90
{
    for (int i = 0; i < m_count; i++) {
        EMenuList *list = m_pool->ElementGet(m_ids[i]);
        if (list->GetIndex() == index)
            list->UpdateItem(index, item);
    }
}

int EMenuListSet::GetItemCount(int index) // 0x00628c00
{
    for (int i = 0; i < m_count; i++) {
        EMenuList *list = m_pool->ElementGet(m_ids[i]);
        if (list->GetIndex() == index)
            return list->m_items.GetCount();
    }
    return 0;
}

struct EObject4b4700 {
    bool HasFlag() { return (m_flags & 0x400000) != 0; }
    char pad0[0x120];
    unsigned int m_flags;           // 0x120
};

struct EPoolElement0x14_454830 {
    unsigned int m_dataId;          // 0x00
    EObject4b4700 *m_object;        // 0x04
    char pad8[0x14 - 8];
};

class EPoolList4b4700 {
public:
    int FindFlagged();
    EDataArray<EPoolElement0x14_454830> *m_pool;    // 0x00
    unsigned int *m_ids;            // 0x04
    int m_count;                    // 0x08
};

int EPoolList4b4700::FindFlagged() // 0x004b4700
{
    for (int i = 0; i < m_count; i++) {
        EPoolElement0x14_454830 *entry = m_pool->ElementGet(m_ids[i]);
        if (entry->m_object->HasFlag())
            return i;
    }
    return -1;
}
template void EDataArray<EPoolElement0x14_454830>::SortIds(unsigned int *ids, int count,
    bool (*inOrder)(EPoolElement0x14_454830 *, EPoolElement0x14_454830 *)); // 0x004b5110
