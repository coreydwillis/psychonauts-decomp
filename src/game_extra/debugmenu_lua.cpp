// Script functions, file name made up.

#include "engine.h"
#include "debug_draw.h"
#include "font.h"
#include "tri_cache.h"
#include "blend_shapes.h"
#include "luafunc.h"
#include "anim_manager.h"
#include "mesh_manager.h"

#include "win32.h"
#include <stdlib.h>
#include <string.h>

extern Color g_white;
extern EVec2 g_origin;
extern EMat4 RotationXMatrix(float angle);
extern EMat4 RotationYMatrix(float angle);
extern EMat4 RotationZMatrix(float angle);

struct EDisplayOptions {
    EDisplayOptions();
    int m_width;
    int m_height;
    int m_refreshRate;
    bool m_fullscreen;
    char pad_d[3];
    float m_gamma;
};

static inline void RotateMatrixX(EMat4 &m, float a)
{
    if (a != 0.0f)
        m = m * RotationXMatrix(a);
}

static inline void RotateMatrixY(EMat4 &m, float a)
{
    if (a != 0.0f)
        m = m * RotationYMatrix(a);
}

static inline void RotateMatrixZ(EMat4 &m, float a)
{
    if (a != 0.0f)
        m = m * RotationZMatrix(a);
}

// Constants the original gets from shared headers. Every file that includes them
// has its own copy, set up by a dynamic initializer at startup.
static const EQuat IDENTITY_QUAT(0.0f, 0.0f, 0.0f, 1.0f);

// Shared ESoundManager layout is declared in engine.h.

void EBlendAnimManager::GetMemUsage()
{
}

class ECrashHandler {
public:
    void Enable(int flags);
};

void ECrashHandler::Enable(int flags)
{
}

class EParticleManager {
public:
    void DumpInfo(bool all, bool details);
};

extern ECrashHandler g_crashHandler;
extern float g_globalTimerMs;
extern FILETIME g_globalTimerStart;
extern int g_fragDebugCount;
extern int g_fragDebugMin;
extern int g_fragDebugEntity;

// debug trace channels, one entry per channel
struct ETraceChannel {
    const char *m_name;
    bool m_enabled;
};
extern ETraceChannel g_traceChannels[];


LUA_FUNCTION(DbgMenuReset)
{
    EInGameDebugPage *page = (EInGameDebugPage *)g_game->m_menus->FindMenu("DebugPage");
    if (page)
        page->Reset();
    return 0;
}

LUA_FUNCTION(DbgMenuAppend)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 2, 3))
        return 0;
    const char *name = GetStringArg(L, 1, false);
    const char *pszCommand1 = GetStringArg(L, 2, false);
    const char *szArg2 = n >= 3 ? GetStringArg(L, 3, true) : 0;
    EInGameDebugPage *page = (EInGameDebugPage *)g_game->m_menus->FindMenu("DebugPage");
    if (page)
        page->Append(name, szArg2, pszCommand1);
    return 0;
}

LUA_FUNCTION(DBGMenuSetCheck)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 2, 2))
        return 0;
    const char *name = GetStringArg(L, 1, false);
    bool bCheck2 = GetNumberArg(L, 2, false) != 0;
    EInGameDebugPage *page = (EInGameDebugPage *)g_game->m_menus->FindMenu("DebugPage");
    if (page)
        page->SetCustomTabChecked(name, bCheck2);
    return 0;
}

LUA_FUNCTION(DBGMenuSelect)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    const char *name = GetStringArg(L, 1, false);
    EInGameDebugPage *page = (EInGameDebugPage *)g_game->m_menus->FindMenu("DebugPage");
    if (page)
        page->SelectItem(name);
    return 0;
}

LUA_FUNCTION(DrawLine)
{
    int w = lua_gettop(L);
    if (!CheckArgs(L, 6, 11))
        return 0;
    EVec3 v((float)GetNumberArg(L, 1, false), (float)GetNumberArg(L, 2, false), (float)GetNumberArg(L, 3, false));
    EVec3 f((float)GetNumberArg(L, 4, false), (float)GetNumberArg(L, 5, false), (float)GetNumberArg(L, 6, false));
    Color u = w >= 7 ? GetColorArg(L, 7, true) : Color(1.0f, 1.0f, 1.0f, 1.0f);
    float i = w >= 11 ? (float)GetNumberArg(L, 11, true) : 0.0f;
    g_game->m_debugDraw->DrawLine(v, f, u, 0);
    return 0;
}

LUA_FUNCTION(DrawSphere)
{
    int v = lua_gettop(L);
    if (!CheckArgs(L, 4, 8))
        return 0;
    EVec3 i((float)GetNumberArg(L, 1, false), (float)GetNumberArg(L, 2, false), (float)GetNumberArg(L, 3, false));
    float w = (float)GetNumberArg(L, 4, false);
    Color u = v >= 5 ? GetColorArg(L, 5, true) : Color(1.0f, 1.0f, 1.0f, 1.0f);
    g_game->m_debugDraw->DrawSphere(i, w, u);
    return 0;
}

static inline EFont *GetFontByBackIndex(int idx)
{
    ResourceListNode *n = g_game->m_fonts.FindIndex(idx);
    return (EFont *)n->m_data;
}

LUA_FUNCTION(DrawText)
{
    int w = lua_gettop(L);
    if (!CheckArgs(L, 4, 5))
        return 0;
    EVec3 v((float)GetNumberArg(L, 1, false), (float)GetNumberArg(L, 2, false), (float)GetNumberArg(L, 3, false));
    const char *f = GetStringArg(L, 4, false);
    float u = w >= 5 ? (float)GetNumberArg(L, 5, true) : 1.0f;
    EFont *i = GetFontByBackIndex(2);
    i->Display3dText(v, f, u, 6000.0f, g_white, g_origin, 1);
    return 0;
}

LUA_FUNCTION(DrawCircle)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 12, 12))
        return 0;
    EVec3 pos((float)GetNumberArg(L, 1, false), (float)GetNumberArg(L, 2, false), (float)GetNumberArg(L, 3, false));
    EVec3 rot((float)GetNumberArg(L, 4, false), (float)GetNumberArg(L, 5, false), (float)GetNumberArg(L, 6, false));
    float radius = (float)GetNumberArg(L, 7, false);
    Color color = GetColorArg(L, 8, false);
    float dur = (float)GetNumberArg(L, 12, false);
    EMat4 mat = g_identityMatrix;
    RotateMatrixX(mat, rot.x);
    RotateMatrixY(mat, rot.y);
    RotateMatrixZ(mat, rot.z);
    mat.Translate(pos.x, pos.y, pos.z);
    g_game->m_debugDraw->DrawCircle(mat, radius, color, 0);
    return 0;
}

LUA_FUNCTION(DrawCylinder)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 14, 14))
        return 0;
    EVec3 pos((float)GetNumberArg(L, 1, false), (float)GetNumberArg(L, 2, false), (float)GetNumberArg(L, 3, false));
    EVec3 rot((float)GetNumberArg(L, 4, false), (float)GetNumberArg(L, 5, false), (float)GetNumberArg(L, 6, false));
    float radius = (float)GetNumberArg(L, 7, false);
    float top = (float)GetNumberArg(L, 8, false);
    float bottom = (float)GetNumberArg(L, 9, false);
    Color color = GetColorArg(L, 10, false);
    float dur = (float)GetNumberArg(L, 14, false);
    EMat4 mat = g_identityMatrix;
    RotateMatrixX(mat, rot.x);
    RotateMatrixY(mat, rot.y);
    RotateMatrixZ(mat, rot.z);
    mat.Translate(pos.x, pos.y, pos.z);
    g_game->m_debugDraw->DrawCylinder(mat, radius, top, bottom, color, 0);
    return 0;
}

LUA_FUNCTION(DebugDumpCollisionMem)
{
    for (EMeshCache::Iterator it(GetMeshManager()); it.IsValid(); it.Next()) {
        MeshOwnerLifetimeView *model = it.GetValue()->GetModel();
        if (model && model->m_unknown80) {
            const char *name = strrchr(model->GetName(), '\\');
            if (name)
                name++;
            else
                name = model->m_name;
            model->m_unknown80->DumpMemory(name);
        }
    }
    return 0;
}

LUA_FUNCTION(ShowTimingInfo)
{
    int nModeInfo;
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    nModeInfo = (unsigned int)GetNumberArg(L, 1, false);
    if (lua_type(L, 1) == LUA_TNIL) {
        LuaCallSite(L);
        return 0;
    }
    if (nModeInfo < 0)
        g_game->m_timingInfoAll = nModeInfo == -1;
    else
        g_game->m_timingInfo = nModeInfo;
    return 0;
}

LUA_FUNCTION(DebugSetGameSpeed)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    float speed = GetNumberArg(L, 1, false);
    g_game->m_gameSpeed = speed;
    return 0;
}

LUA_FUNCTION(DebugCycleCollisionDisplay)
{
    g_game->m_debug.CycleCollisionDisplay();
    return 0;
}

LUA_FUNCTION(ShowDebugInfo)
{
    int nModeInfo;
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    nModeInfo = (unsigned int)GetNumberArg(L, 1, false);
    if (lua_type(L, 1) == LUA_TNIL) {
        LuaCallSite(L);
        return 0;
    }
    if (nModeInfo == -1)
        g_game->m_debug.CycleDebugInfo();
    else if (g_game->m_debug.m_mode == nModeInfo)
        g_game->m_debug.m_mode = 0;
    else
        g_game->m_debug.m_mode = nModeInfo;
    return 0;
}

LUA_FUNCTION(SetAnimDisplayEntity)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    EMeshEntity *ent = GetTriggerArg(L, 1, true);
    g_game->m_animDisplayEntity = ent;
    return 0;
}

LUA_FUNCTION(TraceSetEnabled)
{
    int iN = lua_gettop(L);
    if (!CheckArgs(L, 2, 2))
        return 0;
    unsigned int channel = (unsigned int)GetNumberArg(L, 1, false);
    if (lua_type(L, 1) == LUA_TNIL) {
        LuaCallSite(L);
        return 0;
    }
    bool on = GetNumberArg(L, 2, false) != 0;
    g_traceChannels[channel].m_enabled = on;
    return 0;
}

LUA_FUNCTION(DebugIs3dFlyCamera)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 0, 0))
        return 0;
    ECamera *cam = g_game->GetCamera();
    bool bFly = cam->GetType() == 0 && cam->m_flyCam ? 1 : 0;
    lua_pushnumber(L, bFly);
    return 1;
}

LUA_FUNCTION(DebugToggleInGameMenu)
{
    g_game->m_menus->ToggleInGameMenu();
    return 0;
}

LUA_FUNCTION(DebugTogglePrimaryTarget)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 0, 1))
        return 0;
    int on = n >= 1 ? (int)GetNumberArg(L, 1, true) : -1;
    ECamera *cam = g_game->GetCamera();
    if (on >= 0 && (cam->GetPrimaryTarget() == 0) == (on == 1))
        return 0;
    if (cam->GetPrimaryTarget())
        cam->SetPrimaryTarget(0, false);
    else
        cam->SetPrimaryTarget(g_game->GetPlayerControl(), false);
    return 0;
}

LUA_FUNCTION(DebugCycleHighlightedSurface)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 0, 1))
        return 0;
    int step = n >= 1 ? (int)GetNumberArg(L, 1, true) : 1;
    g_game->m_debug.CycleHighlightedSurface(step);
    return 0;
}

LUA_FUNCTION(DebugCycleHighlightedSurface2)
{
    g_game->m_debug.CycleHighlightedSurface2();
    return 0;
}

LUA_FUNCTION(DebugResetRaz)
{
    int v = lua_gettop(L);
    if (!CheckArgs(L, 0, 0))
        return 0;
    EPlayerEntity *u = g_game->m_playerControl;
    ECamera *i = g_game->GetCamera();
    EVec3 w = i->GetView() * 280.0f - u->GetPhysics()->m_up * 80.0f;
    u->GetPhysics()->SafeSetAbsPosition(i->GetPosition() + w, 3, false);
    return 0;
}

LUA_FUNCTION(DumpTextureInfo)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 0, 1))
        return 0;
    bool all = n >= 1 ? GetNumberArg(L, 1, true) != 0 : false;
    g_game->m_resources->DumpInfo(all);
    return 0;
}

LUA_FUNCTION(DumpLightInfo)
{
    g_game->m_lights->DumpInfo();
    return 0;
}

LUA_FUNCTION(DumpMeshManagerInfo)
{
    if (!g_meshManager)
        CreateMeshManager();
    g_meshManager->DumpDebugInfo();
    return 0;
}

static int g_jointCount;

static void PrintJointInfo(ESkelBone *bone)
{
    for (ESkelBone *w = bone->GetFirstChild(); w; w = w->GetNext()) {
        ESkelBone *v = w->GetParent();
        if (v) {
            DebugName(GetBoneName(w));
            DebugName(GetBoneName(v));
        } else {
            DebugName(GetBoneName(w));
        }
        g_jointCount++;
        PrintJointInfo(w);
    }
}

LUA_FUNCTION(DumpSkeletonInfo)
{
    int w = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    EMesh *v = (EMesh *)GetTriggerA8Arg(L, 1, false);
    if (!v)
        return 0;
    g_jointCount = 0;
    for (unsigned int i = 0; i < v->m_joints.m_count; i++) {
        EJoint *f = v->m_joints[i];
        ESkelBone *u = f->m_bone;
        DebugName(GetBoneName(u));
        PrintJointInfo(u);
    }
    return 0;
}

LUA_FUNCTION(DumpEntityInfo)
{
    g_game->DumpEntityInfo();
    return 0;
}

LUA_FUNCTION_TODO(DebugHookVars)

LUA_FUNCTION(DebugSetAnimCacheSize)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    int size = (int)GetNumberArg(L, 1, false);
    if (size > 0)
        g_animManager->SetCacheSize(size);
    return 0;
}

LUA_FUNCTION(TestBitfields)
{
    int w = lua_gettop(L);
    if (!CheckArgs(L, 0, 0))
        return 0;
    EPlayerEntity *u = g_game->m_playerControl;
    EScriptObject *i = u->GetScriptObject();
    EScriptVM *v = &g_game->m_scripts;
    v->CheckOrCreateTable(i, "saved.bitfieldtest");
    v->SetScriptTableBitfield(i, "saved.bitfieldtest", 0, true);
    if (!v->GetScriptTableBitfield(i, "saved.bitfieldtest", 0))
        ScriptError("Test 1 Failed!");
    else
        ScriptError("Test 1 Passed!");
    v->SetScriptTableBitfield(i, "saved.bitfieldtest", 27, true);
    if (!v->GetScriptTableBitfield(i, "saved.bitfieldtest", 27))
        ScriptError("Test 2 Failed!");
    else
        ScriptError("Test 2 Passed!");
    v->SetScriptTableBitfield(i, "saved.bitfieldtest", 107, true);
    if (!v->GetScriptTableBitfield(i, "saved.bitfieldtest", 107))
        ScriptError("Test 3 Failed!");
    else
        ScriptError("Test 3 Passed!");
    v->SetScriptTableBitfield(i, "saved.bitfieldtest", 107, false);
    if (v->GetScriptTableBitfield(i, "saved.bitfieldtest", 107))
        ScriptError("Test 4 Failed!");
    else
        ScriptError("Test 4 Passed!");
    if (v->GetScriptTableBitfield(i, "saved.bitfieldtest", 87))
        ScriptError("Test 5 Failed!");
    else
        ScriptError("Test 5 Passed!");
    if (v->GetScriptTableBitfield(i, "saved.bitfieldtest", 908))
        ScriptError("Test 6 Failed!");
    else
        ScriptError("Test 6 Passed!");
    ScriptError("All Bitfield tests complete!");
    return 0;
}

LUA_FUNCTION(StackTrace)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 0, 2))
        return 0;
    int nFirst = n >= 1 ? (int)GetNumberArg(L, 1, true) : 0;
    int last = n >= 2 ? (int)GetNumberArg(L, 2, true) : 0;
    DumpLuaStack(L, nFirst, last);
    return 0;
}

LUA_FUNCTION(SetTriCache)
{
    int v = lua_gettop(L);
    if (!CheckArgs(L, 5, 5))
        return 0;
    EMeshEntity *f = GetTriggerArg(L, 1, false);
    if (!f)
        return 0;
    EVec3 i((float)GetNumberArg(L, 2, false), (float)GetNumberArg(L, 3, false), (float)GetNumberArg(L, 4, false));
    float w = (float)GetNumberArg(L, 5, false);
    ETriCache *u = f->GetPhysics()->GetTriCache(true);
    if (u)
        u->Fill(ESphere(i, w));
    return 0;
}

LUA_FUNCTION(ReportTriCache)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    EMeshEntity *trig = GetTriggerArg(L, 1, false);
    if (!trig)
        return 0;
    ETriCache *cache = trig->GetPhysics()->GetTriCache(0);
    if (!cache)
        return 0;
    EHistoryVec3 stats = cache->m_history;
    return 0;
}

LUA_FUNCTION(DebugDumpSounds)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 0, 1))
        return 0;
    bool all = n >= 1 ? GetNumberArg(L, 1, true) != 0 : false;
    g_game->m_sound->DebugDumpSounds(all);
    return 0;
}

LUA_FUNCTION(dcs)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 0, 1))
        return 0;
    bool all = n >= 1 ? GetNumberArg(L, 1, true) != 0 : false;
    g_game->m_sound->DumpConcurrency();
    return 0;
}

LUA_FUNCTION(DebugDumpBlendShapes)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 0, 0))
        return 0;
    g_game->m_blendShapes->DumpInfo();
    g_game->m_blendShapes->GetMemUsage();
    return 0;
}

LUA_FUNCTION_TODO(DebugDumpMemory)

LUA_FUNCTION(DebugDumpParticles)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 0, 2))
        return 0;
    bool all = n >= 1 ? GetNumberArg(L, 1, true) != 0 : false;
    bool bDetails = n >= 2 ? GetNumberArg(L, 2, true) != 0 : false;
    g_game->m_particles->DumpInfo(all, bDetails);
    return 0;
}

LUA_FUNCTION(DebugDumpBlendshape)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    EMeshEntity *ent = GetTriggerArg(L, 1, false);
    if (!ent)
        return 0;
    void *model = ((void **)ent)[0xa8 / 4];
    return 0;
}

LUA_FUNCTION(DumpDoFileArray)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 0, 1))
        return 0;
    bool all = n >= 1 ? GetNumberArg(L, 1, true) != 0 : false;
    g_game->m_scripts.DumpDoFileArray(all);
    return 0;
}

LUA_FUNCTION(DebugDumpBaseClassHash)
{
    g_game->m_scripts.DebugDumpBaseClassHash();
    return 0;
}

LUA_FUNCTION(DebugGetSharedBase)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    const char *szName1 = GetStringArg(L, 1, false);
    int ref = GetScriptManager()->GetSharedBase(szName1, "<reload>", 1);
    if (ref) {
        lua_getref(L, ref);
        return 1;
    } else {
        return 0;
    }
}

LUA_FUNCTION_NOSTACK(DebugReloadClassConstructor)
{
    char buf[256];
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    const char *name = GetStringArg(L, 1, false);
    if (!GetScriptManager()->ReloadClass(name, buf, 256, "<reload>", 1)) {
        return 0;
    } else {
        lua_pushstring(L, buf);
        return 1;
    }
}

LUA_FUNCTION(StartGlobalTimer)
{
    g_globalTimerMs = g_game->m_time * 1000.0;
    GetSystemTimeAsFileTime(&g_globalTimerStart);
    return 0;
}

LUA_FUNCTION(EndGlobalTimer)
{
    SYSTEMTIME st3;
    FILETIME now;
    float ms;
    FILETIME start;
    FILETIME end2;
    FILETIME diff3;
    ms = g_game->m_time * 1000.0;
    GetSystemTimeAsFileTime(&now);
    start.dwLowDateTime = 0;
    start.dwHighDateTime = 0;
    start.dwHighDateTime = g_globalTimerStart.dwHighDateTime;
    start.dwLowDateTime = g_globalTimerStart.dwLowDateTime;
    end2.dwHighDateTime = now.dwHighDateTime;
    end2.dwLowDateTime = now.dwLowDateTime;
    *(unsigned __int64 *)&diff3 = *(unsigned __int64 *)&end2 - *(unsigned __int64 *)&start;
    now.dwHighDateTime = diff3.dwHighDateTime;
    now.dwLowDateTime = diff3.dwLowDateTime;
    FileTimeToSystemTime(&now, &st3);
    return 0;
}

LUA_FUNCTION(TestSegFault)
{
    g_crashHandler.Enable(0);
    int *p = 0;
    *p = 5;
    return 0;
}

LUA_FUNCTION(TestAssert)
{
    int x = -1;
    return 0;
}

LUA_FUNCTION(TestAssertf)
{
    int x = -1;
    return 0;
}

LUA_FUNCTION(TestAssertWarn)
{
    int x = -1;
    return 0;
}

LUA_FUNCTION(TestAssertfWarn)
{
    int x = -1;
    return 0;
}

LUA_FUNCTION(Halt)
{
    return 0;
}

LUA_FUNCTION(GetXboxMem)
{
    MEMORYSTATUS ms;
    GlobalMemoryStatus(&ms);
    lua_pushnumber(L, (ms.dwTotalPhys - ms.dwAvailPhys) / 1024.0);
    return 1;
}

LUA_FUNCTION(GetLuaMem)
{
    lua_pushnumber(L, GetScriptManager()->GetMemoryUsage() / 1024.0);
    return 1;
}

LUA_FUNCTION(WriteAllTexturesToPackFile)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 2, 2))
        return 0;
    bool all = GetNumberArg(L, 1, false) != 0;
    int flags = (int)GetNumberArg(L, 2, false);
    g_game->m_resources->WriteAllToPackFile(all, flags);
    return 0;
}

LUA_FUNCTION(DebugDumpLSODupes)
{
    g_game->m_scripts.DumpLSODupes();
    return 0;
}

LUA_FUNCTION(DebugClearGlobals)
{
    lua_newtable(L);
    lua_setglobals(L);
    return 0;
}

LUA_FUNCTION(DebugGetTableSize)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    int size = lua_gettablesize(L, 1);
    if (size < 0)
        lua_pushint(L, size);
    else
        lua_pushuint(L, size * 8);
    return 1;
}

LUA_FUNCTION(DebugDumpNonGarbage)
{
    return 0;
}

LUA_FUNCTION(Debug_GetEntityName)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    EEntity *ent = GetEntityArg(L, 1, false, 0);
    if (!ent)
        return 0;
    lua_pushstring(L, ent->GetName());
    return 1;
}

LUA_FUNCTION(Debug_GetEntityType)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    EEntity *ent = GetEntityArg(L, 1, false, 0);
    if (!ent)
        return 0;
    lua_pushstring(L, ent->GetClass()->m_name);
    return 1;
}

LUA_FUNCTION(FragDebug_Reset)
{
    g_fragDebugCount = 0;
    g_fragDebugMin = 0x7fffffff;
    g_fragDebugEntity = -1;
    return 0;
}

LUA_FUNCTION(FragDebug_CanSee)
{
    int v = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    bool w = GetNumberArg(L, 1, false) != 0;
    if (g_fragDebugCount < 0 || g_fragDebugMin < 0)
        return 0;
    if (w) {
        int i = g_fragDebugMin - g_fragDebugCount;
        if (i > 1) {
            g_fragDebugEntity = g_fragDebugMin;
            g_fragDebugMin = g_fragDebugCount + i / 2;
        } else {
            goto found;
        }
    } else {
        if (g_fragDebugEntity >= 0) {
            g_fragDebugMin = g_fragDebugEntity;
            g_fragDebugEntity = -1;
            int u = g_fragDebugMin - g_fragDebugCount;
            if (u > 1) {
                g_fragDebugEntity = g_fragDebugMin;
                g_fragDebugCount += u / 2;
            } else {
                goto found;
            }
        } else {
            FragDebug_Reset_impl(L);
        }
    }
    return 0;
found:
    return 0;
}

LUA_FUNCTION(TestExit)
{
    exit(-1);
}

LUA_FUNCTION(Debug_SetProductionLoading)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    bool on = GetNumberArg(L, 1, false) != 0;
    lua_pushnumber(L, g_game->m_productionLoading);
    g_game->m_productionLoading = on;
    return 1;
}

static inline int GetDisplayFlags(ERenderer *r)
{
    return r->m_59c;
}

LUA_FUNCTION(SetPCDisplayOptions)
{
    int v = lua_gettop(L);
    if (!CheckArgs(L, 2, 4))
        return 0;
    unsigned int f = (unsigned int)GetNumberArg(L, 1, false);
    unsigned int u = (unsigned int)GetNumberArg(L, 2, false);
    bool i = v >= 3 ? GetNumberArg(L, 3, true) != 0 : false;
    bool w = v >= 4 ? GetNumberArg(L, 4, true) != 0 : false;
    EDisplayOptions q;
    q.m_width = f;
    q.m_height = u;
    q.m_fullscreen = w;
    g_game->m_c6 = i;
    if (memcmp(&g_game->m_renderer->m_viewportWidth, &q, sizeof(q)) != 0) {
        *(EDisplayOptions *)&g_game->m_renderer->m_viewportWidth = q;
        g_game->m_renderer->Reset(GetDisplayFlags(g_game->m_renderer));
    }
    return 0;
}
