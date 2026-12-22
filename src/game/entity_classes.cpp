// The records of entity classes whose own files are not finished: the name, the number and the
// parent of each class, and the function that makes an entity of it. The names in quotes are the
// original ones.
#include "classes.h"
#include "entity_types.h"
#include "invisibility.h"

extern EInvisibilityEntity *NewInvisibilityEntity(EDomain *domain, const char *name);

// Entities that are only known by their size here. classes.h has the parts that scripts use.
#define ENTITY_OF_SIZE(name, size) \
    class name : public EEntity { \
    public: \
        name(EDomain *domain, const char *entityName); \
        virtual void Vf48(); \
        virtual void Vf4c(); \
        char m_data[size - sizeof(EEntity)]; \
    };
ENTITY_OF_SIZE(ELineParticleEntity, 0x1e0)
ENTITY_OF_SIZE(ESoftLineParticleEntity, 0x250)
ENTITY_OF_SIZE(EMeshEmitterEntity, 0x3a8)
ENTITY_OF_SIZE(EParticleEmitterEntity, 0x1a0)
ENTITY_OF_SIZE(ETableEmitterEntity, 0x78)

EEntity *CreateLineParticleEntity(EDomain *domain, const char *name) // 0x004a31e0
{
    return new ELineParticleEntity(domain, name);
}

EEntity *CreateSoftLineParticleEntity(EDomain *domain, const char *name) // 0x004a3230
{
    return new ESoftLineParticleEntity(domain, name);
}

EEntity *CreateMeshEmitterMeshEntity(EDomain *domain, const char *name) // 0x004a48b0
{
    return new EMeshEmitterMeshEntity(domain, name);
}

EEntity *CreateMeshEmitterEntity(EDomain *domain, const char *name) // 0x004a4900
{
    return new EMeshEmitterEntity(domain, name);
}

EEntity *CreateParticleEmitterEntity(EDomain *domain, const char *name) // 0x004b52f0
{
    return new EParticleEmitterEntity(domain, name);
}

EEntity *CreateTableEmitterEntity(EDomain *domain, const char *name) // 0x004b5e20
{
    return new ETableEmitterEntity(domain, name);
}

EEntity *CreateBallTrailEntity(EDomain *domain, const char *name) // 0x005e95f0
{
    return new EBallTrailEntity(domain, name);
}

EEntity *CreateFirestartingEntity(EDomain *domain, const char *name) // 0x005e9830
{
    return new EFirestartingEntity(domain, name);
}

EEntity *CreateKnapsackEntity(EDomain *domain, const char *name) // 0x005eb9e0
{
    return new EKnapsackEntity(domain, name);
}

EEntity *CreateMMGravityEntity(EDomain *domain, const char *name) // 0x005ec380
{
    return new EMMGravityEntity(domain, name);
}

EEntity *CreatePsiBlastEntity(EDomain *domain, const char *name) // 0x005f54b0
{
    return new EPsiBlastEntity(domain, name);
}

EEntity *CreateTelekinesisEntity(EDomain *domain, const char *name) // 0x00608dc0
{
    return new ETelekinesisEntity(domain, name);
}

EClassInfo g_baseEntityClass("EntityType_Base", 0, 0, 0);
EClassInfo ELineParticleEmitter::s_class("ELineParticleEntity", -2, &CreateLineParticleEntity, &EParticleEmitter::s_class);
EClassInfo ESoftLineParticleEmitter::s_class("ESoftLineParticleEntity", -2, &CreateSoftLineParticleEntity, &ELineParticleEmitter::s_class);
// This one has the name and the number of the class of all meshes.
EClassInfo g_meshEmitterMeshClass("EntityType_Mesh", 1, &CreateMeshEmitterMeshEntity, &EMeshEntity::s_class);
EClassInfo EMeshEmitter::s_class("EntityType_MeshEmitter", 11, &CreateMeshEmitterEntity, &EParticleEmitter::s_class);
EClassInfo EParticleAffectorEntity::s_class("EntityType_ParticleAffector", 3, &EParticleAffectorEntity::Create, &g_baseEntityClass);
EClassInfo EParticleEmitter::s_class("EntityType_ParticleEmitter", 2, &CreateParticleEmitterEntity, &g_baseEntityClass);
EClassInfo EEmitterGroup::s_class("EntityType_TableEmitter", 13, &CreateTableEmitterEntity, &g_baseEntityClass);
EClassInfo EBallTrailEntity::s_class("EBallTrailEntity", -2, &CreateBallTrailEntity, &EMeshEntity::s_class);
EClassInfo g_firestartingClass("EntityType_Firestarting", 9, &CreateFirestartingEntity, &g_baseEntityClass);
EClassInfo g_invisibilityClass("EntityType_Invisibility", 10, (EEntity *(*)(EDomain *, const char *))&NewInvisibilityEntity, &g_baseEntityClass);
EClassInfo g_knapsackClass("EntityType_Knapsack", 12, &CreateKnapsackEntity, &g_baseEntityClass);
EClassInfo EMMGravityEntity::s_class("EMMGravityEntity", -2, &CreateMMGravityEntity, &EMeshEntity::s_class);
EClassInfo g_psiBlastClass("EntityType_PsiBlast", 4, &CreatePsiBlastEntity, &EMeshEntity::s_class);
EClassInfo g_telekinesisClass("EntityType_Telekinesis", 8, &CreateTelekinesisEntity, &EMeshEntity::s_class);
