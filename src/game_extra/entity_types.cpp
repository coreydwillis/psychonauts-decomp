// Constructors, destructors and short virtual functions of the entity classes.
#include "entity_types.h"

EPhysics *NewPlayerPhysics(EEntity *entity);

// tuning values of the tightrope's spring
static const float s_tightropeMass = 0.3f;          // 0x00714100
static const float s_tightropeDamping = 2.6f;       // 0x00714104
static const float s_tightropeStiffness = 80.0f;    // 0x00714108

extern float g_trampolineDamping;                   // 0x00780e64, share of the critical damping
extern float g_trampolineMass;                      // 0x00780e6c

EMeshEmitterMeshEntity::EMeshEmitterMeshEntity(EDomain *domain, const char *name) : EMeshEntity(domain, name) // 0x004a3d20
{
}

EAABB EMeshEmitterMeshEntity::GetLookBox() // 0x004a3d60
{
    return *(EAABB *)&m_box;
}

EMoverEntity::EMoverEntity(EDomain *domain, const char *name) : EMeshEntity(domain, name) // 0x005ec680
{
    m_physicsCreated = false;
}

void EMoverEntity::ResetPhysics() // 0x005ec6f0
{
    if (!m_physicsCreated)
        SetPhysics(new EMoverPhysics(this));
    m_physicsCreated = true;
}

void EMoverEntity::onSupporting(EEntity *other) // 0x005ec760
{
    EPhysics *rider = other->GetPhysics();
    GetPhysics()->AddRider(rider);
    EEntity::onSupporting(other);
}

EPlayerEntity::EPlayerEntity(EDomain *domain, const char *name) : EMeshEntity(domain, name), // 0x005eea70
    m_110(0), m_114(0), m_bubble(0), m_lookTargetSearchDist(1000.0f), m_movementScale(1.0f), m_noFallOffBall(false), m_wallMaterial(0),
    m_backpack(0), m_12c(-1), m_130(0), m_134(0.0f), m_138(0, false)
{
    m_144 = false;
    m_145 = false;
    m_146 = false;
    m_148 = 0;
    m_14c = 0;
    m_154.Set(0.0f, 0.0f, 0.0f);
    m_160.Set(0.0f, 0.0f, 0.0f);
    m_16c.Set(0.0f, 0.0f, 0.0f);
    m_178 = 3.0f;
    m_17c = 3.0f;
    m_averageSpeed = 0.0f;
    m_zLocked = false;
    m_confused = false;
    m_jumpingEnabled = true;
    m_187_0 = false;
    m_187_1 = false;
    m_187_2 = false;
    m_lookBoxWidth = 250.0f;
    m_lookBoxHeight = 700.0f;
}

void EPlayerEntity::onSoundCallback(int unknown) // 0x005f1ff0
{
    m_187_2 = true;
}

EPsiBlastEntity::EPsiBlastEntity(EDomain *domain, const char *name) : EMeshEntity(domain, name), // 0x005f3e50
    m_110(0), m_114(0.0f), m_118(0.0f), m_11c(false), m_14c(0)
{
}

EPsiBlastEntity::~EPsiBlastEntity() // 0x005f3f90
{
}

void EPsiBlastEntity::Update() // 0x005f5460
{
    EMeshEntity::Update();
    if (m_14c && m_14c->IsDeleted())
        m_14c = 0;
}

ERopeEntity::ERopeEntity(EDomain *domain, const char *name) : EMeshEntity(domain, name), // 0x005f70a0
    m_110(0), m_134(0.0f), m_138(40.0f), m_k(50.0f), m_m(0.3f), m_damp(2.0f)
{
    SetEndpoints(g_zeroVector, g_zeroVector);
}

ETelekinesisEntity::ETelekinesisEntity(EDomain *domain, const char *name) : EMeshEntity(domain, name), // 0x005f87c0
    m_114(0), m_11c(0), m_12c(0), m_130(0), m_13c(1300.0f), m_140(300.0f), m_148(0.0f),
    m_14c(0.0f, 0.0f, 0.0f), m_159(false), m_15a(false), m_15e(true), m_15f(true),
    m_168(100.0f), m_16c(1000.0f), m_210(EMat4::IDENTITY), m_2a0(true), m_310(0.0f)
{
    // the other owned entities are set in Init, 0x005f8b40
}

ETelekinesisEntity::~ETelekinesisEntity() // 0x005f9980
{
}

EThoughtBubbleEntity::EThoughtBubbleEntity(EDomain *domain, const char *name) : EMeshEntity(domain, name), // 0x00608e10
    m_trail(0), m_190(EMat4::IDENTITY)
{
    // the owned entities are set in Init, 0x00609000
}

void EThoughtBubbleEntity::RequestRender() // 0x0060bc50
{
    EMeshEntity::RequestRender();
}

ETightropeEntity::ETightropeEntity(EDomain *domain, const char *name) : EMeshEntity(domain, name), // 0x006100c0
    m_bouncy(true), m_spring(s_tightropeMass, s_tightropeDamping, s_tightropeStiffness), m_130(false),
    m_134(-1.0f), m_138(1.0f, 0.0f, 0.0f)
{
}

void ETightropeEntity::ResetPhysics() // 0x00610260
{
    SetPhysics(new ETightropePhysics(this));
}

ETrampolineEntity::ETrampolineEntity(EDomain *domain, const char *name) : EMeshEntity(domain, name), // 0x006122e0
    m_bouncer(0), m_vertices(0), m_normal(0.0f, 1.0f, 0.0f), m_144(0.0f, 0.0f, 0.0f),
    m_150(0, false), m_spring(g_trampolineMass, 0.0f, 150.0f)
{
    m_spring.m_damping = g_trampolineDamping * 2.0f * SquareRoot(m_spring.m_stiffness * m_spring.m_mass);
}

ETrampolineEntity::~ETrampolineEntity() // 0x00612480
{
    delete m_vertices;
}

void ETrampolineEntity::ProcessFrame(float ms) // 0x006124d0
{
    float secs = ms * 0.001;
    EMeshEntity::ProcessFrame(ms);
    DoBounce();
    CalculateCenter();
}

ETrapezeEntity::ETrapezeEntity(EDomain *domain, const char *name) : EMeshEntity(domain, name) // 0x00614720
{
    m_110 = 0.0f;
    m_114 = 0.0f;
    m_swinging = false;
}

void ETrapezeEntity::ResetPhysics() // 0x00614800
{
    SetPhysics(new ETrapezePhysics(this));
}

EFirestartingEntity::EFirestartingEntity(EDomain *domain, const char *name) : EEntity(domain, name) // 0x005e9640
{
    m_6c = 0;
    m_70 = 0.0f;
}

EFirestartingEntity::~EFirestartingEntity() // 0x005e9700
{
}

void EFirestartingEntity::InitEntity(EDomain *domain) // 0x005e96c0
{
    EEntity::InitEntity(domain);
    SetFlag(1, false);
    m_interestLevel = 0;
    SetFlag(1, false);
}

void EFirestartingEntity::Init() // 0x005e9720
{
    SetFlag(1, false);
}

void EFirestartingEntity::ProcessFrame(float ms) // 0x005e9740
{
    EEntity::ProcessFrame(ms);
}

void EFirestartingEntity::RequestRender() // 0x005e9760
{
}

void EFirestartingEntity::RunAffectors() // 0x005e9680
{
}

void EFirestartingEntity::Reset() // 0x005e9800
{
    m_6c = 0;
    SetFlag(1, false);
}

EKnapsackEntity::EKnapsackEntity(EDomain *domain, const char *name) : EEntity(domain, name) // 0x005eaea0
{
    m_6c = false;
    m_bounceDisabled = false;
    m_70 = 0;
    m_74.Set(0.0f, 0.0f, 0.0f);
    m_80.Set(0.0f, 0.0f, 0.0f);
    m_8c = 0;
    m_94 = 0;
}

void EKnapsackEntity::RequestRender() // 0x005eb9d0
{
}

void EKnapsackEntity::RunAffectors() // 0x005eaf40
{
}

bool EKnapsackEntity::CheckForCollision(int unknown) // 0x005eaf50
{
    return false;
}

bool EKnapsackEntity::IsMeshEntity() // 0x005eaf60
{
    return false;
}

void EPsiBlastEntity::InitEntity(EDomain *domain) // 0x005f3f50
{
    EMeshEntity::InitEntity(domain);
    AttachScript("PsiBlast", GetName(), 0, false, true, true);
}

void ETrapezeEntity::InitEntity(EDomain *domain) // 0x006147a0
{
    EMeshEntity::InitEntity(domain);
    m_mesh->SetRotation(EVec3(0.0f, 0.0f, 0.0f));
    SetFlag(4, true);
}

void ETightropeEntity::ReadInitData(unsigned int *chunk) // 0x006108b0
{
    EEntity::ReadInitData(chunk);
    if (m_splineCollision) {
        m_splineCollision->m_radius = 90.0f;
        GetPhysics()->UpdateCollision();
    }
}

void EPlayerEntity::ResetPhysics() // 0x005eeec0
{
    SetPhysics(NewPlayerPhysics(this));
    GetPhysics()->GetTriCache(true);
}

void EThoughtBubbleEntity::SetupDefaultCollision() // 0x00608f50
{
    ECollideSphere sphere;
    sphere.m_center = EVec3(0.0f, 0.0f, 0.0f);
    sphere.m_radius = 50.0f;
    GetPhysics()->SetIgnoreEntity((EEntity *)g_game->GetPlayerControl(), 3.0f);
    GetPhysics()->SetMode(1, false);
    GetPhysics()->SetMode(2, false);
    GetPhysics()->SetCollision(&sphere, 1);
}

EPhysics *NewPlayerPhysics(EEntity *entity) // 0x004660e0
{
    return new EPlayerPhysics(entity);
}

ETightropePhysics::ETightropePhysics(EEntity *entity) : EPhysics(entity) // 0x00611430
{
}

EMoverPhysics::EMoverPhysics(EEntity *entity) : EPhysics(entity), m_rb(GetEntity()), // 0x005ec7d0
    m_contactIndex(-1), m_230(false), m_240(EMat4::IDENTITY), m_280(EMat4::IDENTITY)
{
}

ETrapezePhysics::ETrapezePhysics(EEntity *entity) : EPhysics(entity) // 0x00614bc0
{
    memcpy(&m_180, &g_identityMatrix, sizeof(m_180));
    m_maxEnergyPct = 0.45f;
    m_1c8 = 0.0f;
    m_1cc = 0.0f;
    m_swingSpeed = 0.0f;
    m_1d4 = 45.0f;
    m_physFlags = 1;
    m_collideType = 4;
}

void EBallTrailEntity::InitEntity(EDomain *domain) // 0x005e8680
{
    EMeshEntity::InitEntity(domain);
    m_owner = 0;
    m_114 = false;
    m_13c = 0.3f;
    m_130 = 200.0f;
    m_134 = 0.7f;
    m_138 = 2.0f;
    LoadMesh("characters/ThoughtBubbleTail.plb", 0);
    SetNumMeshes(3);
    m_segments[0].m_0 = 65.0f;
    GetPhysics()->SetMode(4, true);
}

void EBallTrailEntity::SetupDefaultCollision() // 0x005e8740
{
    EPhysics *physics = GetPhysics();
    physics->SetMode(1, false);
    physics->SetMode(2, false);
}

EMMGravityEntity::EMMGravityEntity(EDomain *domain, const char *name) : EMeshEntity(domain, name), // 0x005eba40
    m_bodies(0, false)
{
}

void EMMGravityEntity::RemoveDeleted() // 0x005ebac0
{
    TArrayIterator<EPhysics *> it(m_bodies);
    while (it.IsValid()) {
        if (it.Get()->GetEntity()->IsDeleted())
            it.Remove();
        else
            it.Next();
    }
}

void EMMGravityEntity::Unregister(EEntity *ent) // 0x005ebc00
{
    EPhysics *body = ent->m_physics;
    for (TArrayIterator<EPhysics *> it(m_bodies); it.IsValid(); it.Next()) {
        if (body == it.Get()) {
            it.RemoveLast();
            break;
        }
    }
}

void EPlayerEntity::InternalDelayedDelete() // 0x005eee50
{
    EEntity::InternalDelayedDelete();
    g_game->DelayedDelete(m_110);
    g_game->DelayedDelete(m_114);
    g_game->DelayedDelete(m_bubble);
    g_game->DelayedDelete(m_backpack);
}

// Lets go of the entities that are being deleted.
void EPlayerEntity::Update() // 0x005eef00
{
    if (m_130 && m_130->IsDeleted())
        m_130 = 0;
    if (m_bubble && m_bubble->IsDeleted())
        m_bubble = 0;
    if (m_backpack && m_backpack->IsDeleted())
        m_backpack = 0;
    if (m_110 && m_110->IsDeleted())
        m_110 = 0;
    if (m_114 && m_114->IsDeleted())
        m_114 = 0;
    // OB-017: tests 0x118 again, which was cleared above; probably meant for m_lookAt
    if (m_bubble && m_bubble->IsDeleted()) {
        m_lookAt = 0;
        SetZLock(false);
    }
    EMeshEntity::Update();
}

void ETelekinesisEntity::InternalDelayedDelete() // 0x005f9560
{
    EEntity::InternalDelayedDelete();
    g_game->DelayedDelete(m_128);
    g_game->DelayedDelete(m_120);
    g_game->DelayedDelete(m_124);
    g_game->DelayedDelete(m_118);
}

void EThoughtBubbleEntity::InternalDelayedDelete() // 0x00609380
{
    EEntity::InternalDelayedDelete();
    g_game->DelayedDelete(m_110);
    g_game->DelayedDelete(m_114);
    for (unsigned int i = 0; i < 3; i++)
        g_game->DelayedDelete(m_118[i]);
    g_game->DelayedDelete(m_124);
}

void EThoughtBubbleEntity::Update() // 0x00609410
{
    EMeshEntity::Update();
    if (m_110 && m_110->IsDeleted())
        m_110 = 0;
    if (m_114 && m_114->IsDeleted())
        m_114 = 0;
    for (unsigned int i = 0; i < 3; i++) {
        if (m_118[i] && m_118[i]->IsDeleted())
            m_118[i] = 0;
    }
    if (m_124 && m_124->IsDeleted())
        m_124 = 0;
    if (m_trail && m_trail->IsDeleted())
        m_trail = 0;
}
