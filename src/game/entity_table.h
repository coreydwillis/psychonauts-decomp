// The table of all entities.
#ifndef ENTITY_TABLE_H
#define ENTITY_TABLE_H

#include "engine.h"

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

extern EEntityTable g_entityTable;                  // 0x007831f8

#endif
