// Entity class registration reconstructed from the supported Steam PE32.
#include "engine.h"
#include "classes.h"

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

extern EClassInfo g_baseEntityClass;        // "EntityType_Base", 0x00783208
extern EClassInfo g_lineParticleEntityClass;    // "ELineParticleEntity", 0x00786c60
extern EClassInfo g_tableEmitterClass;      // "EntityType_TableEmitter", 0x00787908

// 0x00420850. The common types are switched on; the rest are looked up in the
// class list.
EClassInfo *GetClassByType(int type)
{
    switch (type) {
    case -1:
        return 0;
    case 0:
        return &g_baseEntityClass;
    case 1:
        return &EMeshEntity::s_class;
    case 2:
        return &EParticleEmitter::s_class;
    case 3:
        return &EParticleAffectorEntity::s_class;
    case 7:
        return &g_lineParticleEntityClass;
    case 11:
        return &EMeshEmitter::s_class;
    case 13:
        return &g_tableEmitterClass;
    }
    for (EClassInfo *cls = g_classList; cls; cls = cls->m_next) {
        if (type == cls->m_type)
            return cls;
    }
    return 0;
}
