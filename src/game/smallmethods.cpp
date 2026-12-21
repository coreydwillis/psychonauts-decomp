// Small forwarding methods reconstructed from the supported Steam PE32.
// Callee names marked provisional in the headers are not confirmed.
#include "engine.h"
#include "classes.h"
#include <ctype.h>
#include <stdarg.h>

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

void EAnimManager::SetCacheSize(unsigned int size) // 0x00409a20
{
    m_cacheSize = size;
    TrimCache(0);
}

void EScriptEntity::Detach() // 0x00421e00
{
    m_physics->DetachFromParent();
    m_parent = 0;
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
    if (m_parentEmitter) {
        m_parentEmitter->RemoveChild(this);
        m_parentEmitter = 0;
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

bool EScriptObject::GetIntField(const char *path, int *out) // 0x005cb440
{
    return g_game->GetScriptManager()->GetValue(this, path, out);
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
