// Script functions that src/game/debugmenu_lua.cpp doesn't have. File name made up.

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

extern ECrashHandler g_crashHandler;
extern int g_fragDebugCount;
extern int g_fragDebugMin;
extern int g_fragDebugEntity;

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

// OB-047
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

// src/game has this function too. It stays here because its call identifies a
// function of game_extra for objmatch.py.
LUA_FUNCTION(DebugDumpBlendShapes)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 0, 0))
        return 0;
    g_game->m_blendShapes->DumpInfo();
    g_game->m_blendShapes->GetMemUsage();
    return 0;
}

// src/game has this function too. It stays here because its call identifies a
// function of game_extra for objmatch.py.
LUA_FUNCTION(TestSegFault)
{
    g_crashHandler.Enable(0);
    int *p = 0;
    *p = 5;
    return 0;
}

// src/game has this function too. The next one calls it.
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
