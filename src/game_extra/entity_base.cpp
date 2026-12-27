// The base class of all entities. The class name comes from the game's type
// information; most of the method names are provisional.
#include "engine.h"
#include "classes.h"
#include "resource_cache.h"
#include "entity_table.h"
#include "stream.h"
#include <stdio.h>
#include <string.h>

void SendScriptMessage(EScriptObject *to, const char *msg, EScriptObject *from, int delay, const char *fmt, ...);

// Calls a function of the script object. fmt has one letter for each argument.
bool CallScriptFunction(EScriptObject *so, const char *name, const char *fmt, ...); // 0x005ceb20, provisional name
EPhysics *NewPhysics(EEntity *entity);      // 0x004660a0, provisional name

EEntity::EEntity(EDomain *domain, const char *name) // 0x00420960
    : m_entityFlags(1), m_simFlags(1), m_scriptObject(0), m_physics(0), m_cullDistSq(0.0f),
      m_parent(0), m_class((EClassInfo *)0xcccccccc), m_name(0), m_tableIndex(0xffff), m_sceneIndex(0xffff),
      m_simFrame(0), m_echoSound(0), m_soundShape(0), m_domain(0), m_soundInstance(0), m_splineController(0),
      m_lookOffset(0.0f, 0.0f, 0.0f), m_4c(0.0f, 0.0f, 0.0f), m_interestLevel(0), m_5c(0.0f),
      m_maxViewDistance(600.0f)
{
    m_deleteState = 0;
    m_echo = 0;
    m_64_3 = 0;
    m_64_4 = 0;
    m_sleeping = 0;
    m_splineCollision = 0;
    m_name = CopyFileName(name, 6);
}

void EEntity::InitEntity(EDomain *domain) // 0x00420b20
{
    SetOwnerDomain(domain);
    g_entityTable.Register(this);
    ResetPhysics();
}

void EEntity::InternalDelayedDelete() // 0x00420d40
{
    if (m_scriptObject)
        g_game->GetScriptManager()->RemoveScript(m_scriptObject, false);
    GetPhysics()->OnDelete();
    g_entityTable.Unregister(this);
    m_deleteState = 1;
    SetOwnerDomain(0);
}

// Lets go of entities that are being deleted.
void EEntity::Update() // 0x00420dc0
{
    if (m_parent && m_parent->IsDeleted()) {
        Detach();
        m_parent = 0;
    }
    GetPhysics()->CleanupReferences();
    if (m_splineController)
        m_splineController->CleanupReferences();
}

void EEntity::SetOwnerDomain(EDomain *domain) // 0x00421070
{
    EPhysics *physics = m_physics;
    if (physics && domain && physics->TestPhysFlag(1) && !physics->TestPhysFlag(0x400) && physics->m_collideType == 4) {
        const char *name = domain->GetName();
        strncmp(name, "Inv", 3);
    }
    EDomain *old = m_domain;
    if (domain)
        m_sleeping = domain->IsSleeping();
    else
        m_sleeping = 1;
    m_domain = domain;
    UpdateEntityManager();
    if (old != domain)
        onDomainChange(old);
}

void EEntity::onDomainSleep() // 0x004211d0
{
    GetPhysics()->onDomainSleep(m_sleeping);
    g_game->m_sound->SetSoundSourceSleeping(this, m_sleeping);
}

void EEntity::onDomainChange(EDomain *from) // 0x00421240
{
    if (GetPhysics())
        GetPhysics()->OnDomainChange(from, m_domain);
    if (from && m_domain) {
        EScriptObject *self = m_scriptObject;
        if (self)
            CallScriptFunction(self, "onDomainChange", "ss", from->GetName(), m_domain->GetName());
    }
}

bool EEntity::IsMeshEntity() // 0x00422de0
{
    return false;
}

void EEntity::AttractModeReset() // 0x00422df0
{
}

void EEntity::onActionChanged() // 0x00422e00
{
}

void EEntity::onSoundCallback(int unknown) // 0x00422e10
{
}

void EEntity::DetachScript() // 0x004215c0
{
    if (m_scriptObject) {
        m_scriptObject->m_entity = 0;
        m_scriptObject = 0;
    }
}

void EEntity::ResetPhysics() // 0x00421f20
{
    SetPhysics(NewPhysics(this));
}

// Replaces the physics. The parent is the entity the new physics is attached to.
bool EEntity::SetPhysics(EPhysics *physics) // 0x00421f40
{
    EPhysics *old = m_physics;
    if (physics && m_physics)
        physics->InitFrom(m_physics);
    if (old) {
        old->OnDomainChange(m_domain, 0);
        delete old;
    }
    m_physics = physics;
    if (m_physics && m_physics->GetParent())
        m_parent = m_physics->GetParent()->GetEntity();
    else
        m_parent = 0;
    physics->OnDomainChange(0, m_domain);
    return true;
}

void EEntity::SetupDefaultCollision() // 0x00422070
{
    m_physics->SetupDefaultCollision();
}

void EEntity::CheckPhysics() // 0x004223f0
{
    if (GetPhysics() && GetPhysics()->GetEntity() != this) {
        EEntity *self = this;
    }
}

// Tells the script about a collision, in the direction seen from this entity.
void EEntity::onCollide(EEntity *other, const EVec3 &direction, int unknown1, int unknown2, bool flip) // 0x00422430
{
    EScriptObject *self = m_scriptObject;
    if (!self)
        return;
    if (!other)
        return;
    EVec3 dir = direction * (flip ? -1.0f : 1.0f);
    EScriptObject *otherSo = other->m_scriptObject;
    if (!otherSo)
        otherSo = g_game->GetGameScript()->GetScriptObject();
    SendScriptMessage(self, "Collide", otherSo, 1, "fff", dir.x, dir.y, dir.z);
}

void EEntity::onSupporting(EEntity *other) // 0x004224f0
{
    EScriptObject *self = m_scriptObject;
    EScriptObject *otherSo = other->m_scriptObject;
    if (self && otherSo)
        SendScriptMessage(self, "Supporting", otherSo, 0, 0);
}

void EEntity::onSupportingExit(EEntity *other) // 0x00422540
{
    EScriptObject *self = m_scriptObject;
    EScriptObject *otherSo = other->m_scriptObject;
    if (self && otherSo)
        SendScriptMessage(self, "SupportingExit", otherSo, 0, 0);
}

void EEntity::onGroundChange(EEntity *from, EEntity *to, bool quiet) // 0x00422590
{
    EScriptObject *mine = m_scriptObject;
    EScriptObject *oldGround = from ? from->GetScriptObject() : 0;
    EScriptObject *newGround = to ? to->GetScriptObject() : 0;
    if (!quiet) {
        if (mine && newGround)
            SendScriptMessage(mine, "NewGroundCollide", newGround, 0, 0);
        if (mine)
            SendScriptMessage(mine, "GroundChange", 0, 0, "LL", oldGround, newGround);
    }
}

EEntity::~EEntity() // 0x00420b60
{
    if (!m_deleteState)
        EEntity::InternalDelayedDelete();
    m_deleteState = 2;
    m_scriptObject = (EScriptObject *)0xdeadbeef;
    m_domain = (EDomain *)0xdeadbeef;
    delete m_splineCollision;
    m_splineCollision = (ELineCollision *)0xdeadbeef;
    delete m_physics;
    m_physics = (EPhysics *)0xdeadbeef;
    delete m_splineController;
    m_splineController = (ESplineController *)0xdeadbeef;
    if (m_soundInstance) {
        g_game->m_sound->FreeSoundSource(m_soundInstance, this);
        m_soundInstance = 0;
    }
    FreeFileName((char *)m_name, 6, 1);
    m_name = "Deleted entity";
}

// Moves the sounds of the entity along with it.
void EEntity::ProcessSoundSource() // 0x00421ba0
{
    if (m_soundInstance) {
        if (!g_game->m_sound->ProcessSoundSource(m_soundInstance, GetPosition()))
            m_soundInstance = 0;
    }
}

void EEntity::ApplyAnimTranslation(const EVec3 &delta, int unknown) // 0x00422e20
{
}

bool EEntity::CheckForCollision(class ELineQuery *query) // 0x00422e30
{
    return false;
}

EVec3 EEntity::GetLookOffsetPos() // 0x00421e50
{
    return m_lookOffset;
}

EVec3 EEntity::GetLookTargetOffset_Local() // 0x00421e80
{
    return m_lookOffset;
}

bool EEntity::AttachScript(const char *type, const char *name, int a, bool b, bool c, bool d) // 0x00421560
{
    m_scriptObject = GetScriptManager()->CreateScriptObject(type, name, this, (const char *)a, b, c, 0, d);
    if (!m_scriptObject)
        return false;
    return true;
}

// Updates what this entity stands on and its parent first, once in each frame.
void EEntity::ProcessFrame(float ms) // 0x00421930
{
    unsigned int frameCount = g_game->m_frameCount;
    float seconds = ms * 0.001;
    m_simFrame = g_game->m_frameCount;
    EEntity *ent = GetPhysics() ? GetPhysics()->GetGroundEntity() : 0;
    if (ent && ent->m_simFrame != frameCount) {
        float frameMs = g_game->GetFrameMs();
        float realMs = g_game->GetRealFrameMs();
        ent->ProcessFrame(ent->HasFlag(0x1000) ? realMs : frameMs);
    }
    if (m_parent && m_parent->m_simFrame != frameCount) {
        float frameMs = g_game->GetFrameMs();
        float realMs = g_game->GetRealFrameMs();
        m_parent->ProcessFrame(m_parent->HasFlag(0x1000) ? realMs : frameMs);
    }
    g_game->m_simulatedEntity = this;
    if (m_splineController && m_splineController->IsActive())
        m_splineController->followSpline(this, seconds);
    ProcessSoundSource();
    if (m_64_3 && !g_game->m_sound->SoundCueIsPlaying(m_echoSound)) {
        m_64_3 = 0;
        if (IsMeshEntity()) {
            EMeshEntity *self = (EMeshEntity *)this;
            EMesh *body = self->GetMesh();
            if (body && m_soundShape) {
                body->unloadBlendAnimRef(m_soundShape);
                m_soundShape = 0;
            }
        }
    }
}

// Plays a sound, or sends a script message: its name comes first and its data after a blank.
bool EEntity::EventHandler(const EAnimEvent *event) // 0x00421c20
{
    const char *text = event->m_text;
    unsigned int what = event->m_type;
    int flags = event->m_flags;
    float time = event->m_time;
    if (what < 8) {
        switch (what) {
        case 0:
            if (g_game->m_sound) {
                void *sound = g_game->m_sound->FindSound(text);
                PlaySoundCue(sound, true, false);
            }
            break;
        case 1:
            if (g_game->m_sound) {
                void *sound = g_game->m_sound->FindSound(text);
                PlaySoundCue(sound, false, false);
            }
            break;
        }
    } else if (m_scriptObject) {
        char name[256];
        // OB-020 (docs/original-bugs.md): the length of the name is not limited
        sscanf(text, "%s", name);
        const char *p = strchr(text, ' ');
        while (p && *p && *p == ' ')
            p++;
        if (!m_scriptObject->CanHandleMessage(name)) {
            // a debug message in the original, compiled out
        } else
            g_game->GetScriptManager()->SendMessage(name, p, m_scriptObject, 0, 0);
    }
    return false;
}

void *EEntity::PlaySoundCue(void *sound, bool a, bool b) // 0x004212e0
{
    if (a) {
        m_64_4 = 0;
        return g_game->m_sound->PlaySoundCue(sound, 0, b);
    }
    if (!m_soundInstance) {
        EVec3 pos = GetPhysics()->GetPosition();
        EEntity *replaced;
        m_soundInstance = g_game->m_sound->RequestSoundSource(this, pos, (void **)&replaced);
        if (!m_soundInstance)
            return 0;
        else {
            if (replaced)
                replaced->ClearSoundInstance();
            g_game->m_sound->SetSoundSourceEcho(m_soundInstance, m_echo);
            if (m_sleeping)
                g_game->m_sound->SetSoundSourceSleeping(this, m_sleeping);
        }
    }
    if (m_64_4) {
        m_64_4 = 0;
        return g_game->m_sound->PlaySoundCue(sound, 0, b);
    } else
        return g_game->m_sound->PlaySoundCue(sound, m_soundInstance, b);
}

void *EEntity::PlaySoundCueWithBabble(void *sound, bool a) // 0x004214c0
{
    m_64_3 = 1;
    m_64_4 = a;
    m_echoSound = sound;
    return PlaySoundCue(sound, a, true);
}

// Creates the collision shape of a spline from the points in the chunk.
// Not matched yet: it only reserves more stack space than the original.
void EEntity::ReadInitData(unsigned int *chunk) // 0x004215f0
{
    if (chunk[0] == 'SPLN') {
        m_splineCollision = new ELineCollision(this);
        m_splineCollision->m_radius = 70.0f;
        EMemReader reader((TArray<char> *)(chunk + 1));
        int version;
        reader.ReadBytes(&version, 4);
        TArray<EVec3> pts(0, false);
        Transfer(reader, pts);
        reader.ReadBytes(&version, 4);
        TArray<EVec3> dirs(0, false);
        Transfer(reader, dirs);
        for (TArrayIterator<EVec3> it(dirs); it.IsValid(); it.Next())
            it.Get() *= -1.0f;
        if (GetScriptObject()->IsA("global.props.Railslide")) {
            int looping = 0;
            GetScriptInt("bLooping", &looping);
            m_splineCollision->Init(&pts, &dirs, 3, 0, looping != 0);
        } else
            m_splineCollision->Init(&pts, &dirs, 2, 0, false);
        SetupDefaultCollision();
    }
}

// A message with one string.
void EScriptObject::SendMessage(const char *msg, EScriptObject *from, const char *data, int delay) // 0x005cff20
{
    SendScriptMessage(this, msg, from, delay, "s", data);
}
