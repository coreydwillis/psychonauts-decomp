// Script functions, file name made up.
// Only the wrappers are decompiled so far, the bodies are still missing.

#include "engine.h"
#include "luafunc.h"

static inline EMatrix MulMat(const EMatrix &a, const EMatrix &b)
{
    return a * b;
}

LUA_FUNCTION(RotateBraintank)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 3, 3))
        return 0;
    EMeshEntity *ent = (EMeshEntity *)GetTriggerArg(L, 1, false);
    if (!ent)
        return 0;
    float angle = GetNumberArg(L, 2, false);
    float radius = GetNumberArg(L, 3, false);
    Vector3 pos(radius, 0.0f, 0.0f);
    Vector3 neg(-radius, 0.0f, 0.0f);
    EPhysics *phys = ent->GetPhysics();
    EMatrix m1 = MulMat(phys->m_matrix, TranslationMatrix(neg));
    EMatrix m2 = MulMat(m1, RotationZMatrix(angle));
    EMatrix m3 = MulMat(m2, TranslationMatrix(pos));
    ent->GetPhysics()->SetMatrix(m3, 0xb);
    return 0;
}
