// Script functions that src/game/particles_lua.cpp doesn't have. File name made up.

#include <stdio.h>

#include "engine.h"
#include "luafunc.h"
#include "mesh_manager.h"

#include "classes.h"
#include "diagnostic.h"

LUA_FUNCTION(LPEDrawWaveyCircle)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 12, 12))
        return 0;
    ELineParticleEmitter *lpe = (ELineParticleEmitter *)GetEntityArg(L, 1, false, &ELineParticleEmitter::s_class);
    if (!lpe)
        return 0;
    float x = GetNumberArg(L, 2, false);
    float y = GetNumberArg(L, 3, false);
    float z = GetNumberArg(L, 4, false);
    EVec3 pos(x, y, z);
    float ox = GetNumberArg(L, 5, false);
    float oy = GetNumberArg(L, 6, false);
    float oz = GetNumberArg(L, 7, false);
    EVec3 rot(ox, oy, oz);
    float radius = GetNumberArg(L, 8, false);
    Color color = GetColorArg(L, 9, false);
    EMat4 mat = TranslationMatrix(pos) * EulerToMatrix(EEulerAngles(rot));
    lpe->DrawCircle(&mat, radius, color);
    return 0;
}

LUA_FUNCTION(LPEDrawWaveyEllipse)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 13, 13))
        return 0;
    ELineParticleEmitter *lpe = (ELineParticleEmitter *)GetEntityArg(L, 1, false, &ELineParticleEmitter::s_class);
    if (!lpe)
        return 0;
    float x = GetNumberArg(L, 2, false);
    float y = GetNumberArg(L, 3, false);
    float z = GetNumberArg(L, 4, false);
    EVec3 pos(x, y, z);
    float ox = GetNumberArg(L, 5, false);
    float oy = GetNumberArg(L, 6, false);
    float oz = GetNumberArg(L, 7, false);
    EVec3 rot(ox, oy, oz);
    float a = GetNumberArg(L, 8, false);
    float b = GetNumberArg(L, 9, false);
    Color color = GetColorArg(L, 10, false);
    EMat4 mat = TranslationMatrix(pos) * EulerToMatrix(EEulerAngles(rot));
    lpe->DrawEllipse(&mat, a, b, color);
    return 0;
}

LUA_FUNCTION(LPEDrawWaveySkeleton)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 2, 8))
        return 0;
    ELineParticleEmitter *lpe = (ELineParticleEmitter *)GetEntityArg(L, 1, false, &ELineParticleEmitter::s_class);
    if (!lpe)
        return 0;
    EMesh *mesh = (EMesh *)GetTriggerA8Arg(L, 2, false);
    if (!mesh)
        return 0;
    Color color = n >= 3 ? GetColorArg(L, 3, true) : Color(1.0f, 1.0f, 1.0f, 1.0f);
    float width = n >= 7 ? GetNumberArg(L, 7, true) : 0.0f;
    const char *boneName = n >= 8 ? GetStringArg(L, 8, true) : 0;
    EMat4 mat = g_identityMatrix;
    EBone *bone = 0;
    if (!mesh->HasJoints())
        return 0;
    if (boneName)
        bone = mesh->FindJoint(boneName);
    lpe->DrawSkeleton(&mesh->GetInclusiveTrans(), mesh->m_joints[0], color, width, bone);
    return 0;
}

LUA_FUNCTION(PESetGlare)
{
    int i = lua_gettop(L);
    if (!CheckArgs(L, 2, 3))
        return 0;
    EParticleEmitter *v = (EParticleEmitter *)GetEntityArg(L, 1, false, &EParticleEmitter::s_class);
    if (!v)
        return 0;
    bool w = GetNumberArg(L, 2, false) != 0;
    bool u = i >= 3 ? GetNumberArg(L, 3, true) != 0 : false;
    v->SetFlag(0x80000, w);
    if (w && u)
        v->SetFlag(0x100000);
    else
        v->ClearFlag(0x100000);
    return 0;
}
