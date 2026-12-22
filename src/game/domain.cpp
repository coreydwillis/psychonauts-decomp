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
        struct {
            unsigned char m_free : 1;
            unsigned short m_nextFree;      // 0x02, index of the next free slot
        };
    };
    EDomain *m_domain;              // 0x04
};

void Unknown5ec670();
void Unknown5eba30();

class EEntityTable : public TArray<EEntityTableEntry> {
public:
    EEntityTable();
    void Add(EEntity *entity);
    void Remove(EEntity *entity);
    unsigned short NewEntry();
    void DeleteEntry(unsigned short index);

    enum { NO_ENTRY = 0xffff };
    unsigned short m_firstFree;     // 0x0c
};

EEntityTable g_entityTable;                 // 0x007831f8; 0x006ee970, 0x006fbb90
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

EEntityTable::EEntityTable() : TArray<EEntityTableEntry>(6, false) // 0x00420370
{
    m_firstFree = NO_ENTRY;
    Unknown5ec670();
    Unknown5eba30();
}

void EEntityTable::Add(EEntity *entity) // 0x004203a0
{
    unsigned int index = NewEntry();
    EEntityTableEntry *entry = &(*this)[index];
    entry->m_free = false;
    entry->m_entity = entity;
    entity->m_tableIndex = index;
    entity->UpdateTableDomain();
}

void EEntityTable::Remove(EEntity *entity) // 0x00420400
{
    unsigned int index = entity->m_tableIndex;
    entity->m_tableIndex = NO_ENTRY;
    DeleteEntry(index);
}

unsigned short EEntityTable::NewEntry() // 0x00420440
{
    if (m_firstFree == NO_ENTRY) {
        return AddNew();
    } else {
        unsigned short index = m_firstFree;
        m_firstFree = (*this)[index].m_nextFree;
        return index;
    }
}

// Free slots at the end are cut off, so they also have to leave the list of free slots.
void EEntityTable::DeleteEntry(unsigned short index) // 0x004204d0
{
    (*this)[index].m_free = true;
    (*this)[index].m_nextFree = m_firstFree;
    m_firstFree = index;
    if (index == m_count - 1) {
        unsigned short count = index;
        while (count && (*this)[count - 1].m_free)
            count--;
        unsigned short *link = &m_firstFree;
        while (*link != NO_ENTRY) {
            if (*link < count)
                link = &(*this)[*link].m_nextFree;
            else
                *link = (*this)[*link].m_nextFree;
        }
        SetCount(count, true);
    }
}

// Keeps the copy of the domain in the table up to date.
void EEntity::UpdateTableDomain() // 0x00420e40
{
    if (m_tableIndex != EEntityTable::NO_ENTRY) {
        EEntityTableEntry *entry = &g_entityTable[m_tableIndex];
        entry->m_domain = m_domain;
    }
}
