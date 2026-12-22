// Small forwarding methods reconstructed from the supported Steam PE32.
// Callee names marked provisional in the headers are not confirmed.
#include "engine.h"
#include "classes.h"
#include "anim_manager.h"
#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>

void EProfile::Save() // 0x005536f0
{
    g_game->SaveProfiles();
}

void EScriptControlHandler::SetScript(EScriptObject *so) // 0x00558440
{
    m_script = so;
}

void EMenuManager2::RefreshLevels() // 0x00653dd0
{
    m_levelSelect->Refresh();
}

// load an animation into the cache without keeping a reference to it
AnimationStub *EAnimManager::PreloadAnim(const char *name, float priority, int flags) // 0x0040a110
{
    AnimationStub *anim = LoadAnim(name, priority, flags);
    if (anim)
        ReleaseAnim(anim);
    return anim;
}

void EAnimManager::SetCacheSize(unsigned int size) // 0x00409a20
{
    m_cacheSize = size;
    AddUsedBytes(0);
}

void EEntity::Detach() // 0x00421e00
{
    m_physics->DetachFromParent();
    m_parent = 0;
}

void EEntity::SetSimulationCullDistance(float dist) // 0x00420e80
{
    if (dist <= 0.0) {
        SetFlag(0x40000, false);
        m_cullDistSq = dist;
    } else {
        SetFlag(0x40000, true);
        m_cullDistSq = dist * dist;
    }
}

// flag 1 is set while the entity is simulated
bool EEntity::IsSimulationCulled() // 0x00420ee0
{
    return !TestSimFlag(1);
}

// Takes the contents of the arrays, the caller gets the old ones.
void ESplineCollision::createFromPoints(TArray<Vector3> *points, TArray<Vector3> *normals, int type, TArray<float> *lengths, bool looping) // 0x004302d0
{
    SwapArrays(points, &m_bc);
    SwapArrays(normals, &m_c8);
    setLengths(type, lengths);
    m_f0 = looping;
    rebuild(false);
}

void ESplineCollision::setRadius(float radius) // 0x00430840
{
    m_radius = radius;
    rebuild(true);
}

// the root entity of a level is its domain manager
EDomainManager *ELevelManager::GetDomainManager() // 0x0047c5c0
{
    if (m_level)
        return (EDomainManager *)m_level->GetRoot();
    return 0;
}

void __cdecl SendScriptMessage(EScriptObject *to, const char *msg, EScriptObject *from, int delay, const char *fmt, ...) // 0x005cfee0
{
    va_list args;
    va_start(args, fmt);
    g_game->m_scripts.SendMessageV(msg, to, from, delay, fmt, args);
    va_end(args);
}

void EScriptManager::SendMessage(const char *msg, const char *data, EScriptObject *to, EScriptObject *from, int delay) // 0x005cff50
{
    SendScriptMessage(to, msg, from, delay, "s", data);
}

void EPhysicsAnims::DisableAllDeltaTransAnims() // 0x00466d50
{
    m_deltaTrans.Set(0.0f, 0.0f, 0.0f);
}

void EPhysics::ResetSplineDelta() // 0x00466d80
{
    m_splineDelta.Set(0.0f, 0.0f, 0.0f);
}

void EPhysics::SetMode(int mode, bool on) // 0x0046b8a0
{
    if (on)
        SetModeOn(mode);
    else
        SetModeOff(mode);
}

bool EHUD::IsPrintMessageDone() // 0x005db8a0
{
    struct EPrintMessage *msg = GetPrintMessage();
    if (!msg)
        return true;
    return false;
}

void EInputRecorder::Record(const char *path) // 0x0054c260
{
    StartRecording(path);
    m_active = true;
    g_game->ResetLevel(path, 0);
}

void EInputRecorder::PlaybackFile(const char *path) // 0x0054cb80
{
    StartPlayback(path);
    m_active = true;
    g_game->ResetLevel(path, 0);
}

void EMeshEntity::UnloadPriorityAnim(int anim, float blend) // 0x0043ced0
{
    if (m_mesh)
        m_mesh->UnloadPriorityAnim(anim, blend);
}

void EParticleEmitter::DetachChild() // 0x004b3fe0
{
    if (m_parent) {
        m_parent->RemoveChild(this);
        m_parent = 0;
    }
}

void EConsole::Print(const char *msg) // 0x006a4620
{
    if (m_printHandler) {
        m_printHandler(msg);
    } else {
        DebugOutput(msg);
        DebugOutput("\n");
    }
}

void __cdecl EConsole::Printf(int level, const char *fmt, ...) // 0x006a4340
{
    va_list args;
    va_start(args, fmt);
    PrintfV(level, fmt, args);
    va_end(args);
}

bool EScriptObject::GetStringField(const char *key, const char **out) // 0x005cb470
{
    return g_game->GetScriptManager()->GetString(this, key, out);
}

// _vsnprintf that always ends the string; -1 when it was cut
int __cdecl SafeSnprintf(char *buf, int size, const char *fmt, ...) // 0x00505b00
{
    va_list args;
    va_start(args, fmt);
    int n = _vsnprintf(buf, size, fmt, args);
    if (n == size) {
        buf[size - 1] = 0;
        n = -1;
    }
    va_end(args);
    return n;
}

// true when the script table has a function with this name
bool EScriptObject::HasFunction(const char *name) // 0x005cb380
{
    lua_State *L = g_game->GetScriptManager()->GetState();
    lua_getref(L, m_ref);
    lua_pushstring(L, name);
    lua_gettable(L, -2);
    if (lua_type(L, -1) != LUA_TFUNCTION) {
        lua_pop(L, 2);
        return false;
    }
    lua_pop(L, 2);
    return true;
}

// messages are handled by script functions named on<Message>
bool EScriptObject::CanHandleMessage(const char *msg) // 0x005cb330
{
    char name[300];
    SafeSnprintf(name, 300, "on%s", msg);
    return HasFunction(name);
}

EScriptObject *EScriptManager::FindById(int id) // 0x005d0570
{
    EListNode *node = GetObjects();
    while (node) {
        EScriptObject *so = (EScriptObject *)ListNext(node);
        if (id == so->GetId())
            return so;
    }
    return 0;
}

void StrToLower(char *s) // 0x006a6f20
{
    int len = strlen(s);
    for (int i = 0; i < len; i++)
        s[i] = tolower(s[i]);
}

bool EEntity::GetScriptNumber(const char *path, float *out) // 0x004217f0
{
    if (!m_scriptObject)
        return false;
    return g_game->GetScriptManager()->GetNumber(m_scriptObject, path, out);
}

bool EEntity::GetScriptString(const char *path, const char **out) // 0x00421840
{
    if (!m_scriptObject)
        return false;
    return g_game->GetScriptManager()->GetString(m_scriptObject, path, out);
}

bool EEntity::GetScriptObjectField(const char *path, EScriptObject **out) // 0x00421890
{
    if (!m_scriptObject)
        return false;
    return g_game->GetScriptManager()->GetObject(m_scriptObject, path, out);
}

bool EEntity::GetScriptInt(const char *path, int *out) // 0x004218e0
{
    if (!m_scriptObject)
        return false;
    return g_game->GetScriptManager()->GetValue(m_scriptObject, path, out);
}

// The field, or the given value if it is missing.
float GetScriptNumberOr(EEntity *entity, const char *path, float value) // 0x006142f0
{
    float result = value;
    entity->GetScriptNumber(path, &result);
    return result;
}

const char *GetScriptStringOr(EEntity *entity, const char *path, const char *value) // 0x006142c0
{
    const char *result = value;
    entity->GetScriptString(path, &result);
    return result;
}

bool EScriptObject::GetIntField(const char *path, int *out) // 0x005cb440
{
    return g_game->GetScriptManager()->GetValue(this, path, out);
}

bool EScriptObject::GetFloatField(const char *path, float *out) // 0x005cb410
{
    return g_game->GetScriptManager()->GetNumber(this, path, out);
}

bool EScriptObject::GetObjectField(const char *path, EScriptObject **out) // 0x005cb4a0
{
    return g_game->GetScriptManager()->GetObject(this, path, out);
}

bool EScriptObject::SetFloatField(const char *path, float value) // 0x005cb4d0
{
    return g_game->GetScriptManager()->SetValue(this, path, value);
}

bool EScriptObject::SetIntField(const char *path, int value) // 0x005cb510
{
    return g_game->GetScriptManager()->SetValue(this, path, value);
}

bool EScriptObject::SetStringField(const char *path, const char *value) // 0x005cb540
{
    return g_game->GetScriptManager()->SetValue(this, path, value);
}

bool EScriptObject::SetObjectField(const char *path, EScriptObject *value) // 0x005cb570
{
    return g_game->GetScriptManager()->SetValue(this, path, value);
}

EScriptObject *EScriptManager::GetGameScriptObject() // 0x005d4330
{
    return g_game->GetGameScript()->GetScriptObject();
}

bool EScriptManager::IsBusy() // 0x005d4360
{
    EScriptObject *game = g_game->GetScriptManager()->GetGameScriptObject();
    int playing = 0;
    bool ok = game->GetIntField("cutsceneScript.cutscenePlaying", &playing);
    if (!m_cutscenes.IsEmpty() || (playing && ok))
        return true;
    return false;
}

void EPsiBlastManager::AdjustAmmo(int amount) // 0x005f3de0
{
    int maxAmmo;
    m_ammo += amount;
    g_game->GetPlayerControl()->GetScriptObject()->GetIntField("stats.psiBlastMaxAmmo", &maxAmmo);
    if (m_ammo < 0)
        m_ammo = 0;
    else if (m_ammo > maxAmmo)
        m_ammo = maxAmmo;
}

// Turning flag 0x2000 off makes an entity with a mesh fully visible again.
void EEntity::SetFlag(int flag, bool on) // 0x00421eb0
{
    if (on)
        m_entityFlags |= flag;
    else
        m_entityFlags &= ~flag;
    if ((flag & 0x2000) && !on && (this)->HasMesh())
        ((EMeshEntity *)this)->SetVisibility(1.0f);
}
