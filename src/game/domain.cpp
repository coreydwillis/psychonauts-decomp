// Entity domains (the tree that groups a level's entities) reconstructed from
// the supported Steam PE32.
#include "engine.h"
#include "classes.h"


// 0x0041f5a0. Depth first, this domain before its children.
EDomain *EDomain::FindDomain(const char *name)
{
    if (m_name && strcmp(m_name, name) == 0)
        return this;
    EDomain *found;
    EListNode *node = GetChildren();
    while (node) {
        found = ((EDomain *)ListAdvance(node)->m_data)->FindDomain(name);
        if (found)
            return found;
    }
    return 0;
}

// One slot of the global entity table. Bit 0 of the first word marks a free
// slot; entity pointers are aligned, so a used slot has it clear.
struct EEntityTableEntry {
    union {
        EEntity *m_entity;          // 0x00
        unsigned char m_free : 1;
    };
    EDomain *m_domain;              // 0x04
};

extern TArray<EEntityTableEntry> g_entityTable;    // 0x007831f8
extern int g_entityIterators;                       // 0x007831f0, iterators alive

// Walks the entities of the table. With a domain, only entities whose domain
// is marked are visited: the domain itself, or its whole subtree with recurse.
class EEntityIterator {
public:
    EEntityIterator(EDomain *domain, bool recurse, bool all);
    ~EEntityIterator();
    // 0x00420210. Skips free slots and, with a domain, unmarked domains.
    // Defined here: MSVC does not inline it, but callers keep its stack space.
    void Next()
    {
        m_index++;
        unsigned int count = m_table->GetCount();
        for (; m_index < count; m_index++) {
            EEntityTableEntry *entry = &((EEntityTableEntry *)m_table->m_data)[m_index];
            if (entry->m_free)
                continue;
            if (m_all)
                break;
            if (!m_domain || entry->m_domain->m_iterating)
                break;
        }
    }
    void SetIterating(EDomain *domain, bool on);    // 0x004206c0, recursive
    bool IsValid() { return m_table->IsValid(m_index); }
    EEntity *Get() { return ((EEntityTableEntry *)m_table->m_data)[m_index].m_entity; }

    EDomain *m_domain;                      // 0x00
    TArray<EEntityTableEntry> *m_table;     // 0x04
    unsigned int m_index;                   // 0x08
    bool m_recurse;                         // 0x0c
    bool m_all;                             // 0x0d
};

// 0x004205e0
EEntityIterator::EEntityIterator(EDomain *domain, bool recurse, bool all)
{
    m_domain = domain;
    m_table = &g_entityTable;
    m_index = (unsigned int)-1;
    m_recurse = recurse;
    m_all = all;
    if (m_domain) {
        g_entityIterators++;
        if (m_recurse)
            SetIterating(m_domain, true);
        else
            m_domain->m_iterating = true;
    }
    Next();
}

// 0x00420670
EEntityIterator::~EEntityIterator()
{
    if (m_domain) {
        g_entityIterators--;
        if (m_recurse)
            SetIterating(m_domain, false);
        else
            m_domain->m_iterating = false;
    }
}

// 0x0041fa10. Case-insensitive; this domain's entities first, then the
// children's, depth first.
EEntity *EDomain::FindEntity(const char *name)
{
    EEntity *unused = 0;
    EListNode *cursor;
    for (EEntityIterator it(this, false, false); it.IsValid(); it.Next()) {
        EEntity *ent = it.Get();
        if (_stricmp(name, ent->GetName()) == 0)
            return ent;
    }
    cursor = GetChildren();
    while (cursor) {
        EEntity *found = ((EDomain *)ListAdvance(cursor)->m_data)->FindEntity(name);
        if (found)
            return found;
    }
    return 0;
}

// 0x0041cb20. This manager's meshes first, then its children's.
ETriggerA8 *EMeshAnimManager::Find(const char *name)
{
    ETriggerA8 *found;
    EListNode *child;
    EListNode *node = GetMeshes();
    while (node) {
        ETriggerA8 *mesh = (ETriggerA8 *)ListNext(node);
        found = mesh->FindByName(name);
        if (found)
            return found;
    }
    child = GetChildren();
    while (child) {
        EMeshAnimManager *manager = (EMeshAnimManager *)ListNext(child);
        found = manager->Find(name);
        if (found)
            return found;
    }
    return 0;
}
