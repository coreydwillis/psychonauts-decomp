// Script functions, file name made up.

#include "engine.h"
#include "luafunc.h"

#include "classes.h"

static const Color s_lineColor(0.7f, 0.7f, 0.3f, 1.0f);

static const double PI = 3.14159265358979323846;
const double DEG_TO_RAD = PI / 180.0;
const double RAD_TO_DEG = 180.0 / PI;
const float RAD_TO_DEG_F = (float)RAD_TO_DEG;

static const Color s_normalColor(0.4f, 0.4f, 0.6f, 1.0f);

// the points the scripts collect between StartLineCollision and EndLineCollision
TArray<Vector3> g_linePoints(0, false);
TArray<Vector3> g_lineNormals(0, false);


LUA_FUNCTION(StartLineCollision)
{
    g_linePoints.Clear();
    g_lineNormals.Clear();
    return 0;
}

LUA_FUNCTION(AddLineCollision)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 6, 6))
        return 0;
    Vector3 pt(GetNumberArg(L, 1, false), GetNumberArg(L, 2, false), GetNumberArg(L, 3, false));
    Vector3 norm(GetNumberArg(L, 4, false), GetNumberArg(L, 5, false), GetNumberArg(L, 6, false));
    g_linePoints.Add(pt);
    g_lineNormals.Add(norm);
    return 0;
}

LUA_FUNCTION(EndLineCollision)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 2, 2))
        return 0;
    EEntity *ent = GetEntityArg(L, 1, false, 0);
    if (!ent)
        return 0;
    float fRadius = GetNumberArg(L, 2, false);
    ent->m_splineCollision = new ESplineCollision(ent);
    ent->m_splineCollision->m_radius = fRadius;
    ent->m_splineCollision->createFromPoints(&g_linePoints, &g_lineNormals, 3, 0, 0);
    (ent)->UpdateCollision();
    return 0;
}

LUA_FUNCTION_TODO(CreateTightropeCollision)

LUA_FUNCTION(Spline_AddSkip)
{
    int w = lua_gettop(L);
    if (!CheckArgs(L, 2, 3))
        return 0;
    EEntity *v = GetEntityArg(L, 1, false, 0);
    if (!v)
        return 0;
    float g = GetNumberArg(L, 2, false);
    float n = w >= 3 ? GetNumberArg(L, 3, true) : g;
    ESplineCollision *i = v->m_splineCollision;
    if (!i)
        return 0;
    float u;
    unsigned int q = i->FindSegment(g < n ? g : n, &u, 0);
    unsigned int f = i->FindSegment(g > n ? g : n, &u, 0);
    for (unsigned int b = q; b <= f; b++)
        i->AddSkip(b);
    return 0;
}

LUA_FUNCTION(Spline_ClearSkips)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    EEntity *ent = GetEntityArg(L, 1, false, 0);
    if (!ent)
        return 0;
    ESplineCollision *spline = ent->m_splineCollision;
    if (!spline)
        return 0;
    spline->clearSkips();
    return 0;
}

LUA_FUNCTION(Spline_ParametricToPoint)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 2, 2))
        return 0;
    EEntity *ent = GetEntityArg(L, 1, false, 0);
    if (!ent)
        return 0;
    float t = GetNumberArg(L, 2, false);
    ESplineCollision *spline = ent->m_splineCollision;
    if (!spline)
        return 0;
    Vector3 point = spline->parametricToPoint(t, 0);
    PushVector(L, point);
    return 3;
}

LUA_FUNCTION(Spline_GetRight)
{
    int v = lua_gettop(L);
    if (!CheckArgs(L, 2, 2))
        return 0;
    EEntity *n = GetEntityArg(L, 1, false, 0);
    if (!n)
        return 0;
    float b = GetNumberArg(L, 2, false);
    ESplineCollision *u = n->m_splineCollision;
    if (!u)
        return 0;
    Vector3 g, i, q;
    g.z = 0.0f; g.y = 0.0f; g.x = 0.0f;
    i.z = 0.0f; i.y = 0.0f; i.x = 0.0f;
    q.z = 0.0f; q.y = 0.0f; q.x = 0.0f;
    u->Eval(b, &g, &i, &q, 0);
    Vector3 w = u->GetUp(b, 0);
    Vector3 k = i.Cross(w);
    Vector3 f = k.Normalized();
    PushVector(L, f);
    return 3;
}

float FindNearestToPoint(const Vector3 &pos, ESplineCollision *spline, int *seg, float *t, int flags); // 0x00433620

LUA_FUNCTION(Spline_FindClosestTo)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 4, 4))
        return 0;
    EEntity *ent = GetEntityArg(L, 1, false, 0);
    if (!ent)
        return 0;
    Vector3 pos((float)GetNumberArg(L, 2, false), (float)GetNumberArg(L, 3, false), (float)GetNumberArg(L, 4, false));
    ESplineCollision *col = *(ESplineCollision **)((char *)ent + 0x68);
    if (!col)
        return 0;
    EMatrix inv = ent->GetPhysics()->m_matrix.RigidInverse();
    Vector3 tmp = inv.TransformPoint(pos);
    pos = tmp;
    int seg;
    float t;
    float dist = FindNearestToPoint(pos, col, &seg, &t, 1);
    lua_pushnumber(L, col->GetLengthAt(seg, t));
    return 1;
}

LUA_FUNCTION_TODO(Spline_FindClosest)
