// Script functions, file name made up.

#include <malloc.h>
#include "engine.h"
#include "entity_types.h"
#include "luafunc.h"

// Constants the original gets from shared headers. Every file that includes them
// has its own copy, set up by a dynamic initializer at startup.
static const double PI = 3.14159265358979323846;
static const double RAD_TO_DEG = 180.0 / PI;
static const float RAD_TO_DEG_F = (float)RAD_TO_DEG;
static const float CONST_150 = 150.0f;
static const float CONST_50 = 50.0f;
static const float CONST_125 = CONST_150 - CONST_50 * 0.5f;

EClassInfo EThoughtBubbleEntity::s_class("EntityType_ThoughtBubble", 5, &EThoughtBubbleEntity::Create, &EMeshEntity::s_class);

void EThoughtBubbleEntity::SetTrail(EBallTrailEntity *trail) // 0x006095f0
{
    m_trail = trail;
    if (m_trail)
        m_trail->SetOwner(this);
}

LUA_FUNCTION(BubbleSetSquish)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    float amount = GetNumberArg(L, 1, false);
    g_game->GetPlayerControl()->GetBubble()->m_squish = amount;
    return 0;
}

LUA_FUNCTION(BubbleGetAverageSpeed_ForSpikyBall)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    EThoughtBubbleEntity *bubble = (EThoughtBubbleEntity *)GetEntityArg(L, 1, false, &EThoughtBubbleEntity::s_class);
    lua_pushnumber(L, bubble->GetAverageSpeed());
    return 1;
}

LUA_FUNCTION(BubbleSetTrailEntity)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 2, 2))
        return 0;
    EThoughtBubbleEntity *bubble = (EThoughtBubbleEntity *)GetEntityArg(L, 1, false, &EThoughtBubbleEntity::s_class);
    EBallTrailEntity *pTrail = 0;
    if (lua_type(L, 2) != LUA_TNIL)
        pTrail = EBallTrailEntity::Cast(GetEntityArg(L, 2, false, &EBallTrailEntity::s_class));
    bubble->SetTrail(pTrail);
    return 0;
}

LUA_FUNCTION(BubbleSetTrailTexture)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 2, 2))
        return 0;
    EBallTrailEntity *pTrail = (EBallTrailEntity *)GetEntityArg(L, 1, false, &EBallTrailEntity::s_class);
    void **tex = (void **)GetResourceArg(L, 2);
    if (!pTrail || !tex)
        return 0;
    pTrail->SetTexture(*tex);
    return 0;
}
