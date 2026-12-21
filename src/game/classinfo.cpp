// Entity class registration reconstructed from the supported Steam PE32.
#include "engine.h"

EClassInfo::EClassInfo(const char *name, int type, EEntity *(*create)(class EDomain *domain, const char *name), EClassInfo *parent) // 0x00420760
{
    m_name = name;
    m_type = type;
    m_parent = parent;
    m_next = 0;
    m_create = create;
    m_next = g_classList;
    g_classList = this;
}
