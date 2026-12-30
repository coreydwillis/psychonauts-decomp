// Script functions that src/game/script_lua.cpp doesn't have. File name made up.

#include <math.h>
#include <stdio.h>
#include "win32.h"
#include "engine.h"
#include "luafunc.h"
#include "classes.h"
#include "player_actions.h"
#include "anim_manager.h"
#include "mesh_manager.h"
#include "script_stack.h"
#include "entity_types.h"
#include "split_text.h"
#include "diagnostic.h"

EAxisAngle RotationAboutAxis(const EVec3 &from, const EVec3 &to, const EVec3 &axis); // 0x0069bf40
extern EMat4 RotationYMatrix(float angle);
extern int g_scriptObjectTag;       // 0x0078cbc4

struct EWorldMeshMgr {
    void SetActiveMesh(void *mesh); // 0x0041f920

    char pad0[0x1c];
    EListBase m_meshes;          // 0x1c
};

static inline void RotateMatrixY(EMat4 &m, float a)
{
    if (a != 0.0f)
        m = m * RotationYMatrix(a);
}

struct EEntityTableEntry {
    EEntity *m_entity;              // 0x00
    EDomain *m_domain;              // 0x04
};

class EEntityIter {
public:
    EEntityIter(EDomain *domain, bool recurse, bool all);
    ~EEntityIter();
    void Next()
    {
        m_index++;
        unsigned int count = m_table->GetCount();
        for (; m_index < count; m_index++) {
            EEntityTableEntry *entry = &((EEntityTableEntry *)m_table->m_data)[m_index];
            if ((int)entry->m_entity < 0)
                continue;
            if (m_all)
                break;
            if (!m_domain || *((bool *)entry->m_domain + 0x43))
                break;
        }
    }
    bool IsValid() { return m_table->IsValid(m_index); }
    EEntity *Get() { return ((EEntityTableEntry *)m_table->m_data)[m_index].m_entity; }

    EDomain *m_domain;              // 0x00
    TArray<EEntityTableEntry> *m_table; // 0x04
    unsigned int m_index;           // 0x08
    bool m_recurse;                 // 0x0c
    bool m_all;                     // 0x0d
};

static inline EScriptVM *GetScriptMgr()
{
    return &g_game->m_scripts;
}

static inline const char *GetCurrentScriptType(EScriptVM *m)
{
    return (const char *)m + 0xc;
}

static inline bool HasPhysFlag(EPhysics *p, unsigned int flag)
{
    return (flag & p->m_physFlags) != 0;
}

static inline int SetAnimFrame(ESkelAnim_4954c0 *a, float f)
{
    a->Changed();
    a->m_frame = f;
    *(float *)((char *)a + 0x10) = f;
    return 0;
}

static inline int SetAnimFrac(ESkelAnim_4954c0 *a, float f)
{
    a->Changed();
    a->m_frame = (float)a->m_numFrames * f;
    return 0;
}

extern bool g_useGLSO;
struct EDiagChannel8 {
    bool m_enabled;
    char pad[7];
};
extern EDiagChannel8 g_diagChannels[];
static inline bool IsDiagChannelOn(int ch) { return g_diagChannels[ch].m_enabled; }

// pushes the three components, PushVector in luafunc.cpp does the same out of line
inline void PushVector3(lua_State *L, const EVec3 &v)
{
    lua_pushnumber(L, v.x);
    lua_pushnumber(L, v.y);
    lua_pushnumber(L, v.z);
}

static inline ESkelAnim_4954c0 *PlayAnimDefault(EMeshEntity *e, const char *name, float blend, bool looping)
{
    EAnimPlayParams p;
    return e->LoadAnim(name, blend, looping, &p);
}

// OB-049
LUA_FUNCTION(AttachKnapsackToPlayer)
{
    int w = lua_gettop(L);
    if (!CheckArgs(L, 0, 1))
        return 0;
    EMeshEntity *u = w >= 1 ? (EMeshEntity *)GetTriggerArg(L, 1, true) : (EMeshEntity *)g_game->GetPlayerControl();
    EJoint *q = u->m_mesh->FindSkeleton("hatRoot_1");
    EBone *f = u->GetMesh()->FindJoint("headJEnd_1");
    q->AttachToBone(f);
    PlayAnimDefault(u, "anims/dartNew/Helmet/DartHelmetDefPose.jan", 0.0f, false);
    EJoint *i = u ? u->m_mesh->FindSkeleton("PackRootJ_1") : 0;
    EBone *v = (u && u->GetMesh()) ? u->GetMesh()->FindJoint("spineJC_1") : 0;
    if (!i || !v)
        return 0;
    i->AttachToBone(v);
    return 0;
}

static inline EMat4 MulMat(const EMat4 &a, const EMat4 &b);

LUA_FUNCTION(GetBoneWorldPosition)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 2, 3))
        return 0;
    EMesh *mesh = (EMesh *)GetTriggerA8Arg(L, 1, false);
    if (!mesh)
        return 0;
    const char *name = GetStringArg(L, 2, false);
    unsigned int idx = n >= 3 ? (unsigned int)GetNumberArg(L, 3, true) : 0;
    EBone *bone = idx ? mesh->GetJointFromID((unsigned short)idx) : mesh->FindJoint(name);
    if (!bone)
        return 0;
    EMat4 m = MulMat(mesh->GetInclusiveTrans(), bone->GetMatrix());
    PushVector3(L, m.GetTranslation());
    EVec3 e;
    e.Set(m.ToEuler());
    lua_pushnumber(L, e.x);
    lua_pushnumber(L, e.y);
    lua_pushnumber(L, e.z);
    return 6;
}

LUA_FUNCTION(GetEntityOrientationVector)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 4, 4))
        return 0;
    EMeshEntity *ent = (EMeshEntity *)GetTriggerArg(L, 1, false);
    if (!ent)
        return 0;
    EVec3 dir(GetNumberArg(L, 2, false), GetNumberArg(L, 3, false), GetNumberArg(L, 4, false));
    EVec3 newEuler;
    newEuler.Set(ent->GetMesh()->m_animMatrix.ToEuler());
    EVec3 result = dir.Rotate(newEuler);
    result.Normalize();
    lua_pushnumber(L, result.x);
    lua_pushnumber(L, result.y);
    lua_pushnumber(L, result.z);
    return 3;
}

LUA_FUNCTION(VectorToEuler)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 3, 6))
        return 0;
    EVec3 v((float)GetNumberArg(L, 1, false), (float)GetNumberArg(L, 2, false), (float)GetNumberArg(L, 3, false));
    EVec3 up = n >= 4 ? EVec3((float)GetNumberArg(L, 4, true), (float)GetNumberArg(L, 5, true), (float)GetNumberArg(L, 6, true)) : EVec3(0.0f, 1.0f, 0.0f);
    if (v.x != 0.0 || v.y != 0.0 || v.z != 0.0) {
        EMat4 m = g_identityMatrix;
        m.SetOrientation(v, up);
        EVec3 e;
        e.Set(m.ToEuler());
        lua_pushnumber(L, e.x);
        lua_pushnumber(L, e.y);
        lua_pushnumber(L, e.z);
    } else {
        lua_pushnumber(L, v.x);
        lua_pushnumber(L, v.y);
        lua_pushnumber(L, v.z);
    }
    return 3;
}

LUA_FUNCTION(GetAngleBetween)
{
    int v = lua_gettop(L);
    if (!CheckArgs(L, 6, 9))
        return 0;
    EVec3 i(GetNumberArg(L, 1, false), GetNumberArg(L, 2, false), GetNumberArg(L, 3, false));
    EVec3 u(GetNumberArg(L, 4, false), GetNumberArg(L, 5, false), GetNumberArg(L, 6, false));
    EVec3 w = v >= 7 ? EVec3(GetNumberArg(L, 7, true), GetNumberArg(L, 8, true), GetNumberArg(L, 9, true)) : EVec3(0.0f, 1.0f, 0.0f);
    i.Normalize();
    u.Normalize();
    w.Normalize();
    EAxisAngle f = RotationAboutAxis(i, u, w);
    lua_pushnumber(L, f.angle);
    return 1;
}

LUA_FUNCTION(GetAxisAngleBetween)
{
    int v = lua_gettop(L);
    if (!CheckArgs(L, 6, 9))
        return 0;
    EVec3 i(GetNumberArg(L, 1, false), GetNumberArg(L, 2, false), GetNumberArg(L, 3, false));
    EVec3 u(GetNumberArg(L, 4, false), GetNumberArg(L, 5, false), GetNumberArg(L, 6, false));
    EVec3 w = v >= 7 ? EVec3(GetNumberArg(L, 7, true), GetNumberArg(L, 8, true), GetNumberArg(L, 9, true)) : EVec3(0.0f, 1.0f, 0.0f);
    i.Normalize();
    u.Normalize();
    w.Normalize();
    EAxisAngle f = RotationAboutAxis(i, u, w);
    lua_pushnumber(L, f.axis.x);
    lua_pushnumber(L, f.axis.y);
    lua_pushnumber(L, f.axis.z);
    lua_pushnumber(L, f.angle);
    return 4;
}

LUA_FUNCTION(MathRotateY)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 3, 3))
        return 0;
    float angle = (float)GetNumberArg(L, 1, false);
    float x = (float)GetNumberArg(L, 2, false);
    float z = (float)GetNumberArg(L, 3, false);
    EVec3 v(x, 0.0f, z);
    EMat4 m = g_identityMatrix;
    RotateMatrixY(m, angle);
    v = m.TransformPoint(v);
    lua_pushnumber(L, v.x);
    lua_pushnumber(L, v.z);
    return 2;
}

LUA_FUNCTION(ApplyOrientation)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 6, 6))
        return 0;
    EVec3 v1((float)GetNumberArg(L, 1, false), (float)GetNumberArg(L, 2, false), (float)GetNumberArg(L, 3, false));
    EVec3 v2((float)GetNumberArg(L, 4, false), (float)GetNumberArg(L, 5, false), (float)GetNumberArg(L, 6, false));
    EMat4 m1 = EulerToMatrix(EEulerAngles(v1));
    EMat4 m2 = EulerToMatrix(EEulerAngles(v2));
    EMat4 m3 = m1 * m2;
    m1 = m3;
    EEulerAngles e(m1.ToEuler());
    lua_pushnumber(L, e.x);
    lua_pushnumber(L, e.y);
    lua_pushnumber(L, e.z);
    return 3;
}

LUA_FUNCTION(InvertOrientation)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 3, 3))
        return 0;
    EVec3 v(GetNumberArg(L, 1, false), GetNumberArg(L, 2, false), GetNumberArg(L, 3, false));
    EEulerAngles res(EulerToMatrix(EEulerAngles(v)).RigidInverse().ToEuler());
    lua_pushnumber(L, res.x);
    lua_pushnumber(L, res.y);
    lua_pushnumber(L, res.z);
    return 3;
}

LUA_FUNCTION(SetMeshLookAtParams)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 4, 4))
        return 0;
    EMeshEntity *ent = GetTriggerArg(L, 1, false);
    if (!ent)
        return 0;
    EVec3 theAxis(GetNumberArg(L, 2, false), GetNumberArg(L, 3, false), GetNumberArg(L, 4, false));
    float lenSqArg = theAxis.LengthSq();
    if (lenSqArg > 1.0) {
        theAxis /= sqrt(lenSqArg);
        lenSqArg = 1.0f;
    }
    EQuat rot(0, 0, 0, 1);
    *(EVec3 *)&rot = theAxis;
    rot.w = sqrt(1.0f - lenSqArg);
    EQuat *myDst = &ent->m_lookRot;
    *myDst = rot;
    return 0;
}

static inline EMat4 MulMat(const EMat4 &a, const EMat4 &b)
{
    return a * b;
}

LUA_FUNCTION(GetHeadForwardVector)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    EMeshEntity *ent = (EMeshEntity *)GetTriggerArg(L, 1, false);
    if (!ent)
        return 0;
    EMesh *mesh = ent->GetMesh();
    float z = (float)(ent->m_meshBackwards ? 1 : -1);
    EVec3 fwd(0.0f, 0.0f, z);
    EVec3 headRot = *(EVec3 *)((char *)ent + 0x88);
    EMat4 m = MulMat(mesh->GetInclusiveTrans(), EulerToMatrix(EEulerAngles(headRot)));
    EVec3 res = m.TransformVector(fwd);
    lua_pushnumber(L, res.x);
    lua_pushnumber(L, res.y);
    lua_pushnumber(L, res.z);
    return 3;
}

LUA_FUNCTION(FindScriptObject)
{
    int w = lua_gettop(L);
    if (!CheckArgs(L, 1, 2))
        return 0;
    const char *i = GetStringArg(L, 1, false);
    bool v = w >= 2 ? GetNumberArg(L, 2, true) != 0 : false;
    if (!i || !i[0])
        return 0;
    if (g_useGLSO) {
        lua_getglobal(L, "gLSO");
        lua_pushstring(L, i);
        lua_rawget(L, -2);
        lua_remove(L, -2);
        if (!v && lua_type(L, -1) == LUA_TNIL) {
            LuaOwnerName(L);
            if (IsDiagChannelOn(10))
                Lua_DoCallStackDump(L, 0, 0);
        }
        return 1;
    } else {
        EScriptObject *u = g_game->GetScriptManager()->FindScriptByName(i);
        if (!u) {
            if (!v)
                LuaOwnerName(L);
            lua_pushnil(L);
        } else {
            lua_getref(L, u->m_ref);
        }
        return 1;
    }
}

LUA_FUNCTION(XSayLine)
{
    int w = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    const char *v = GetStringArg(L, 1, false);
    if (!v)
        return 0;
    char i[256];
    char u[] = "English";
    _snprintf(i, 255, "WorkResource\\SayLine\\%s\\%s.txt", u, v);
    _snprintf(i, 255, "WorkResource\\SayLine\\%s\\%s.jan", u, v);
    _snprintf(i, 255, "WorkResource\\SayLine\\%s\\%s.pba", u, v);
    _snprintf(i, 255, "WorkResource\\SayLine\\%s\\%s.wav", u, v);
    if (g_game->m_sound->IsActive()) {
        void *f = g_game->m_sound->FindSound(i);
        lua_pushid(L, (int)f);
    } else {
        lua_pushid(L, 0);
    }
    return 1;
}

static inline void DebugLogName(const char *) {}

LUA_FUNCTION(SetSkeletonScale)
{
    int w = lua_gettop(L);
    if (!CheckArgs(L, 4, 5))
        return 0;
    EMesh *i = (EMesh *)GetTriggerA8Arg(L, 1, false);
    if (!i)
        return 0;
    EVec3 f(GetNumberArg(L, 2, false), GetNumberArg(L, 3, false), GetNumberArg(L, 4, false));
    unsigned int v = w >= 5 ? (unsigned int)GetNumberArg(L, 5, true) : 0;
    if (v < 0 || v >= i->m_joints.m_count) {
        DebugLogName(i->GetModel()->GetName());
        Lua_DoCallStackDump(L, 0, 0);
        return 0;
    }
    EJoint *u = i->m_joints[v];
    if (f.x == u->m_scale.x || f.y == u->m_scale.y || f.z == u->m_scale.z)
        return 0;
    u->m_scale = f;
    u->m_scaleDirty = 1;
    u->UpdateScale();
    i->UpdateDynamicBoundingBox();
    return 0;
}

// src/game has this function too. It stays here because its call identifies a
// function of game_extra for objmatch.py.
LUA_FUNCTION(StopBlendAnim)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 2, 3))
        return 0;
    EEntity *entity = GetTriggerArg(L, 1, false);
    if (!entity)
        return 0;
    const char *aName = GetStringArg(L, 2, false);
    float blend = n >= 3 ? GetNumberArg(L, 3, true) : -1.0f;
    EMeshEntity *pMesh = (EMeshEntity *)entity;
    if (blend > kMinPeriod)
        pMesh->GetMesh()->stopBlendAnim(aName, blend);
    else if (blend < -kMinPeriod)
        pMesh->GetMesh()->stopBlendAnim(aName, blend);
    else
        pMesh->GetMesh()->unloadBlendAnim(aName);
    lua_pushnumber(L, 1);
    return 1;
}

LUA_FUNCTION(GetOrientation)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    EEntity *ent = GetEntityArg(L, 1, false, 0);
    if (!ent)
        return 0;
    if (HasPhysFlag(ent->GetPhysics(), 0x400000) || !ent->IsMeshEntity()) {
        EMat4 mat = ent->GetPhysics()->m_matrix.WithoutTranslation();
        EVec3 e;
        e.Set(mat.ToEuler());
        lua_pushnumber(L, e.x);
        lua_pushnumber(L, e.y);
        lua_pushnumber(L, e.z);
    } else if (ent->IsMeshEntity()) {
        EMeshEntity *m = (EMeshEntity *)ent;
        EVec3 e;
        e.Set(m->GetMesh()->m_animMatrix.ToEuler());
        lua_pushnumber(L, e.x);
        lua_pushnumber(L, e.y);
        lua_pushnumber(L, e.z);
    }
    return 3;
}

static inline bool IsMeshInvalid(EMesh *mesh)
{
    return *(int *)((char *)mesh + 8) == -1;
}

LUA_FUNCTION(LoadMesh)
{
    int w = lua_gettop(L);
    if (!CheckArgs(L, 2, 3))
        return 0;
    EMeshEntity *f = (EMeshEntity *)GetTriggerArg(L, 1, false);
    if (!f)
        return 0;
    const char *i = GetStringArg(L, 2, false);
    bool q = w >= 3 ? GetNumberArg(L, 3, true) != 0 : false;
    int u = (!q && g_game->m_startupComplete) ? 3 : 1;
    EMeshEntity *v = f;
    if (IsMeshInvalid(v->GetMesh())) {
        lua_pushnil(L);
        return 1;
    }
    if (!v->LoadMesh(i, u) && i) {
        LuaCallSite(L);
        lua_pushnil(L);
        return 1;
    }
    if (v == (EMeshEntity *)g_game->GetPlayerControl()) {
        EKnapsackEntity *g = g_game->GetPlayerControl()->GetBackpack();
        g->InitAnims();
    }
    lua_pushnumber(L, 1.0f);
    return 1;
}

LUA_FUNCTION(SetWorldMeshActive)
{
    int v = lua_gettop(L);
    if (!CheckArgs(L, 2, 3))
        return 0;
    unsigned int q = (unsigned int)lua_toid(L, 1);
    bool i = GetNumberArg(L, 2, false) != 0;
    bool w = v >= 3 ? (GetNumberArg(L, 3, true) != 0) : 1;
    void *f;
    if (q < 100) {
        EListBase *list = &((EWorldMeshMgr *)g_game->m_mainDomain)->m_meshes;
        ResourceListNode *node = list->FindIndex(q);
        if (!node)
            node = list->FindIndex(0);
        if (!node)
            f = 0;
        else
            f = node->m_data;
    } else {
        f = (void *)q;
    }
    EMeshNode80 *u = g_game->GetLevelManager()->GetLevel()->GetNavigation();
    if (u && u->GetOwnerMesh() != f)
        u->ClearObstacles();
    ((EWorldMeshMgr *)g_game->m_mainDomain)->SetActiveMesh(f);
    EScene *g = g_game->GetLevelManager()->GetLevel();
    if (g && g->GetMeshAnims()) {
        for (EEntityIter it((EDomain *)g->GetMeshAnims(), true, false); it.IsValid(); it.Next()) {
            EPhysics *p = it.Get()->GetPhysics();
            if (p)
                p->ResetNavInfo(false);
        }
    }
    return 0;
}

static inline ELevelManager *GetLevelMgr()
{
    return g_game->m_levels;
}

LUA_FUNCTION(DebugDumpDomainEntities)
{
    int v = lua_gettop(L);
    if (!CheckArgs(L, 0, 2))
        return 0;
    const char *i = v >= 1 ? GetStringArg(L, 1, true) : 0;
    bool w = v >= 2 ? GetNumberArg(L, 2, true) != 0 : false;
    EDomain *u = i ? ((EDomain *)GetLevelMgr()->GetDomainManager())->FindDomain(i) : (EDomain *)GetLevelMgr()->GetDomainManager();
    if (!u)
        return 0;
    ScriptError("Starting entity dump of domains");
    for (EEntityIter f(u, w, false); f.IsValid(); f.Next()) {
        if (w)
            NativeDiagnostic("(%s) - %s", f.Get()->GetDomain()->GetName(), f.Get()->GetName());
        else
            NativeDiagnostic("- %s", f.Get()->GetName());
    }
    return 0;
}

LUA_FUNCTION(LoadAnim)
{
    int i = lua_gettop(L);
    if (!CheckArgs(L, 2, 6))
        return 0;
    EMeshEntity *u = GetTriggerArg(L, 1, false);
    if (!u)
        return 0;
    const char *k = GetStringArg(L, 2, false);
    float w = i >= 3 ? (float)GetNumberArg(L, 3, true) : 0.5f;
    bool q = i >= 4 ? GetNumberArg(L, 4, true) != 0 : true;
    bool f = i >= 5 ? GetNumberArg(L, 5, true) != 0 : false;
    bool g = i >= 6 ? GetNumberArg(L, 6, true) != 0 : false;
    if (!k) {
        LuaCallSite(L);
        return 0;
    }
    EAnimPlayParams v;
    if (f)
        v.m_position = 0;
    if (g)
        v.m_d = true;
    if (!u->LoadAnim(k, w, q, &v)) {
        LuaCallSite(L);
        return 0;
    }
    lua_pushnumber(L, 1.0f);
    return 1;
}

LUA_FUNCTION(LoadPriorityAnim)
{
    int i = lua_gettop(L);
    if (!CheckArgs(L, 3, 6))
        return 0;
    EMeshEntity *u = GetTriggerArg(L, 1, false);
    if (!u)
        return 0;
    const char *k = GetStringArg(L, 2, false);
    int q = (int)GetNumberArg(L, 3, false);
    float w = i >= 4 ? (float)GetNumberArg(L, 4, true) : 0.5f;
    bool f = i >= 5 ? GetNumberArg(L, 5, true) != 0 : true;
    bool g = i >= 6 ? GetNumberArg(L, 6, true) != 0 : false;
    if (!k) {
        LuaCallSite(L);
        return 0;
    }
    EAnimPlayParams v;
    v.m_channel = q;
    v.m_d = g;
    if (!u->LoadAnim(k, w, f, &v)) {
        LuaCallSite(L);
        return 0;
    }
    lua_pushnumber(L, 1.0f);
    return 1;
}

LUA_FUNCTION(IsPlayingAnim)
{
    int v = lua_gettop(L);
    if (!CheckArgs(L, 1, 2))
        return 0;
    EMeshEntity *u = GetTriggerArg(L, 1, false);
    if (!u)
        return 0;
    const char *w = v >= 2 ? GetStringArg(L, 2, true) : 0;
    if (!u->GetMesh() || u->GetMesh()->m_joints.m_count == 0) {
        lua_pushnumber(L, 0.0f);
        return 1;
    }
    TList<ESkelAnim_4954c0> *i = &u->GetMesh()->m_joints[0]->m_skelAnims;
    TList<ESkelAnim_4954c0> &q = *i;
    ResourceListNode *f;
    for (f = q.Begin(true); q.IsValid(f); q.StepForward(f)) {
        if (w && _stricmp(q.Get(f)->GetName(), w) != 0)
            continue;
        if (q.Get(f)->m_looping || q.Get(f)->IsDone())
            lua_pushnumber(L, 2.0f);
        else
            lua_pushnumber(L, 1.0f);
        return 1;
    }
    lua_pushnumber(L, 0.0f);
    return 1;
}

LUA_FUNCTION(SetAnimCompletion)
{
    int w = lua_gettop(L);
    if (!CheckArgs(L, 3, 4))
        return 0;
    EMeshEntity *f = GetTriggerArg(L, 1, false);
    if (!f)
        return 0;
    const char *i = GetStringArg(L, 2, false);
    float u = (float)GetNumberArg(L, 3, false);
    bool q = w >= 4 ? GetNumberArg(L, 4, true) != 0 : false;
    if (!f->GetMesh() || f->GetMesh()->m_joints.m_count == 0) {
        lua_pushnil(L);
        return 1;
    }
    TList<ESkelAnim_4954c0> *v = &f->GetMesh()->m_joints[0]->m_skelAnims;
    TList<ESkelAnim_4954c0> &k = *v;
    ResourceListNode *g;
    for (g = k.Begin(true); k.IsValid(g); k.StepForward(g)) {
        if (i && _stricmp(k.Get(g)->GetName(), i) != 0)
            continue;
        q ? SetAnimFrame(k.Get(g), u) : SetAnimFrac(k.Get(g), u);
        return 0;
    }
    return 0;
}

LUA_FUNCTION(GetCurrentAnimName)
{
    int w = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    EMeshEntity *u = (EMeshEntity *)GetTriggerArg(L, 1, false);
    if (!u)
        return 0;
    float f = -1.0f;
    const char *i = 0;
    TList<ESkelAnim_4954c0> *v = &u->GetMesh()->m_joints[0]->m_skelAnims;
    TList<ESkelAnim_4954c0> &g = *v;
    ResourceListNode *q;
    for (q = g.Begin(true); g.IsValid(q); g.StepForward(q)) {
        float k = *(float *)((char *)g.Get(q) + 0x58);
        if (k > f) {
            f = k;
            i = g.Get(q)->GetName();
        }
    }
    if (i) {
        lua_pushstring(L, i);
        return 1;
    }
    lua_pushstring(L, "");
    return 1;
}

static inline int SplitCount(ESplitText &s)
{
    return s.m_count + 1;
}

LUA_FUNCTION(CreateObject)
{
    if (lua_gettop(L) >= 1)
        lua_gettop(L);
    lua_newtable(L);
    char w[260];
    strncpy(w, GetCurrentScriptType(GetScriptMgr()), 260);
    w[259] = 0;
    if (lua_type(L, 1) != 1) {
        const char *v = lua_tostring(L, 1);
        if (v) {
            ESplitText u(v, '.');
            const char *f = u.Get(SplitCount(u) - 1);
            int i = GetScriptMgr()->GetBaseClass(v, lua_tostring(L, -1), false);
            if (!i)
                return 0;
            lua_getref(L, i);
        }
        lua_pushstring(L, "Parent");
        lua_pushvalue(L, -2);
        lua_settable(L, -4);
        lua_settop(L, -2);
    }
    lua_pushstring(L, "Type");
    lua_pushstring(L, w);
    lua_settable(L, -3);
    lua_settag(L, g_scriptObjectTag);
    return 1;
}

// src/game has this function too. It stays here because its call identifies a
// function of game_extra for objmatch.py.
LUA_FUNCTION(SetPhysicsConstant)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 3, 3))
        return 0;
    int index = (int)GetNumberArg(L, 2, false);
    float val = GetNumberArg(L, 3, false);
    if (lua_type(L, 2) == LUA_TNIL) {
        LuaCallSite(L);
        return 0;
    }
    if (index < 0 || index >= 0x54) {
        LuaCallSite(L);
        return 0;
    }
    SetPhysicsConstant(index, val);
    return 0;
}

// src/game has this function too. It stays here because its call identifies a
// function of game_extra for objmatch.py.
LUA_FUNCTION(SetKnapsackConstant)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 2, 2))
        return 0;
    int index = (int)GetNumberArg(L, 1, false);
    float val = GetNumberArg(L, 2, false);
    if (index < 0 || index >= 6)
        return 0;
    SetKnapsackConstant(index, val);
    return 0;
}

// src/game has this function too. It stays here because its call identifies a
// function of game_extra for objmatch.py.
LUA_FUNCTION(GetKnapsackConstant)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    int index = (int)GetNumberArg(L, 1, false);
    if (index < 0 || index >= 6)
        return 0;
    float val = GetKnapsackConstant(index);
    lua_pushnumber(L, val);
    return 1;
}

LUA_FUNCTION(NativeMulQuatVec)
{
    int w = lua_gettop(L);
    if (!CheckArgs(L, 7, 7))
        return 0;
    EQuat q((float)GetNumberArg(L, 1, false), (float)GetNumberArg(L, 2, false), (float)GetNumberArg(L, 3, false), (float)GetNumberArg(L, 4, false));
    EVec3 v((float)GetNumberArg(L, 5, false), (float)GetNumberArg(L, 6, false), (float)GetNumberArg(L, 7, false));
    PushVector3(L, q * v);
    return 3;
}
