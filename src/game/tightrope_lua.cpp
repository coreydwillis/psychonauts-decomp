// Script functions, file name made up.

#include <malloc.h>
#include "engine.h"
#include "entity_types.h"
#include "luafunc.h"

static const float kDampingScale = 2.6f;
static const float kStiffnessScale = 80.0f;

// control handler 7
class ETightropeControlHandler : public EControlHandler {
public:
    bool IsFacingForward() { return m_facingForward; }

    char pad1c[0x230 - 0x1c];
    ETightropeEntity *m_rope;       // 0x230
    char pad234[0x240 - 0x234];
    bool m_facingForward;           // 0x240
};


// Constants the original gets from shared headers. Every file that includes them
// has its own copy, set up by a dynamic initializer at startup.
static const double PI = 3.14159265358979323846;
static const double DEG_TO_RAD = PI / 180.0;
static const float CONST_150 = 150.0f;
static const float CONST_50 = 50.0f;
static const float CONST_125 = CONST_150 - CONST_50 * 0.5f;

EClassInfo ETightropeEntity::s_class("ETightropeEntity", -2, &ETightropeEntity::Create, &EMeshEntity::s_class);

LUA_FUNCTION(TightropeSetBouncy)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 2, 2))
        return 0;
    ETightropeEntity *rope = (ETightropeEntity *)GetEntityArg(L, 1, false, &ETightropeEntity::s_class);
    bool bouncy = GetNumberArg(L, 2, false) != 0;
    rope->m_bouncy = bouncy;
    rope->m_spring.m_state.m_posX = 0.0f;
    rope->m_spring.m_state.m_posY = 0.0f;
    rope->m_spring.m_state.m_velX = 0.0f;
    rope->m_spring.m_state.m_velY = 0.0f;
    return 0;
}

LUA_FUNCTION(TightropeAddVel)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 2, 2))
        return 0;
    float f1 = GetNumberArg(L, 1, false);
    float f2 = GetNumberArg(L, 2, false);
    ETightropeControlHandler *pHandler = (ETightropeControlHandler *)g_game->GetControlHandler(7);
    ETightropeEntity *rope = pHandler->m_rope;
    if (!rope)
        return 0;
    if (!pHandler->IsFacingForward())
        f1 *= -1.0f;
    if (f1 == 0)
        rope->m_spring.m_state.m_velX = 0.0f;
    else
        rope->m_spring.m_state.m_velX += f1;
    if (f2 == 0)
        rope->m_spring.m_state.m_velY = 0.0f;
    else
        rope->m_spring.m_state.m_velY += f2;
    return 0;
}

LUA_FUNCTION(TightropeGetRope)
{
    ETightropeControlHandler *pHandler = (ETightropeControlHandler *)g_game->GetControlHandler(7);
    ETightropeEntity *rope = pHandler->m_rope;
    if (!rope)
        return 0;
    PushEntity(L, (EEntity *)rope, false);
    return 1;
}

LUA_FUNCTION(TightropeSetMass)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 2, 2))
        return 0;
    ETightropeEntity *rope = (ETightropeEntity *)GetEntityArg(L, 1, false, &ETightropeEntity::s_class);
    if (!rope)
        return 0;
    float m = GetNumberArg(L, 2, false);
    if (m != 0)
        rope->m_spring.m_mass = m;
    return 0;
}

LUA_FUNCTION(TightropeSetStiffness)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 3, 3))
        return 0;
    ETightropeEntity *rope = (ETightropeEntity *)GetEntityArg(L, 1, false, &ETightropeEntity::s_class);
    if (!rope)
        return 0;
    float k = GetNumberArg(L, 2, false);
    float damp = GetNumberArg(L, 3, false);
    rope->m_spring.m_stiffness = k * kStiffnessScale;
    rope->m_spring.m_damping = damp * Sqrt(k) * kDampingScale;
    return 0;
}
