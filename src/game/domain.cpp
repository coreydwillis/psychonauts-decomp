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
