// Script functions that src/game/render_lua.cpp doesn't have. File name made up.

#include "engine.h"
#include "luafunc.h"

#include "classes.h"

static const float kMs = 1000.0f;

LUA_FUNCTION(SetVolumeFogColor)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 4, 4))
        return 0;
    if (g_game->m_renderer->m_caps.m_fogSupported) {
        float r = Clamp(lua_tonumber(L, 1), 0.0f, 1.0f);
        float g = Clamp(lua_tonumber(L, 2), 0.0f, 1.0f);
        float b = Clamp(lua_tonumber(L, 3), 0.0f, 1.0f);
        float a = Clamp(lua_tonumber(L, 4), 0.0f, 1.0f);
        EScene *pLevel = g_game->GetLevel();
        pLevel->m_volumeFogColor.Set(r, g, b, a);
    }
    return 0;
}

LUA_FUNCTION(SetShadowColor)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 4, 4))
        return 0;
    float r = Clamp(lua_tonumber(L, 1), 0.0f, 1.0f);
    float g = Clamp(lua_tonumber(L, 2), 0.0f, 1.0f);
    float b = Clamp(lua_tonumber(L, 3), 0.0f, 1.0f);
    float fAlpha = Clamp(lua_tonumber(L, 4), 0.0f, 1.0f);
    EScene *pLevel = g_game->GetLevel();
    pLevel->m_shadowColor.Set(r, g, b, fAlpha);
    return 0;
}

LUA_FUNCTION(SetLightRigBoost)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 3, 3))
        return 0;
    float r = GetNumberArg(L, 1, false);
    float g = GetNumberArg(L, 2, false);
    float b = GetNumberArg(L, 3, false);
    r = Clamp(r, 0.0f, 0.75f);
    g = Clamp(g, 0.0f, 0.75f);
    b = Clamp(b, 0.0f, 0.75f);
    EScene *pLevel = g_game->GetLevel();
    pLevel->m_a0.Set(r, g, b);
    g_game->InvalidateCachedData();
    return 0;
}

LUA_FUNCTION(SetGlareColor)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 4, 4))
        return 0;
    float r = GetNumberArg(L, 1, false);
    float g = GetNumberArg(L, 2, false);
    float b = GetNumberArg(L, 3, false);
    float fAlpha = GetNumberArg(L, 4, false);
    r = Clamp(r, 0.0f, 1.0f);
    g = Clamp(g, 0.0f, 1.0f);
    b = Clamp(b, 0.0f, 1.0f);
    fAlpha = Clamp(fAlpha, 0.0f, 1.0f);
    EScene *pLevel = g_game->GetLevel();
    pLevel->m_glareColor.Set(r, g, b, fAlpha);
    return 0;
}

LUA_FUNCTION(SetMotionBlurInput)
{
    int w = lua_gettop(L);
    if (!CheckArgs(L, 1, 3))
        return 0;
    float n = GetNumberArg(L, 1, false);
    float v = w >= 2 ? GetNumberArg(L, 2, true) : 0.0f;
    float i = w >= 3 ? GetNumberArg(L, 3, true) : 0.0f;
    n = Clamp(n, 0.0f, 1.0f);
    v = Clamp(v, -1.0f, 1.0f);
    i = Clamp(i, -1.0f, 1.0f);
    EScene *u = g_game->GetLevel();
    u->m_motionBlurInput = n;
    u->m_motionBlurCenterX = v;
    u->m_motionBlurCenterY = i;
    return 0;
}

extern void VideoCallback_503950(); // 0x00503950

struct EScriptManagerVideoExt : EScriptVM {
    void OnPlayVideo(); // 0x005d0780
};

LUA_FUNCTION(PlayVideo)
{
    int w = lua_gettop(L);
    if (!CheckArgs(L, 1, 4))
        return 0;
    const char *f = GetStringArg(L, 1, false);
    bool v = w >= 2 ? GetNumberArg(L, 2, true) != 0.0 : false;
    unsigned int i = w >= 3 ? (unsigned int)GetNumberArg(L, 3, true) : 0;
    bool u = w >= 4 ? GetNumberArg(L, 4, true) != 0.0 : false;
    int q = g_game->m_gameState;
    if (q == 1) {
        g_game->m_scripts.Break("PlayVideo called before PostBeginLevel", 0);
        lua_pushnumber(L, 1.0f);
        return 1;
    }
    g_game->KillRumble();
    ((EScriptManagerVideoExt *)&g_game->m_scripts)->OnPlayVideo();
    g_game->m_9035_0 = false;
    g_game->m_9035_1 = true;
    float g = *(float *)((char *)g_game->m_sound + 0x470);
    g_game->PlayVideo(f, VideoCallback_503950, v, g, i, u);
    VideoCallback_503950();
    lua_pushnumber(L, (float)g_game->m_9035_0);
    return 1;
}

// src/game has this function too. It stays here because its call identifies a
// function of game_extra for objmatch.py.
LUA_FUNCTION(PalettizeLightmaps)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 0, 0))
        return 0;
    g_game->m_lightmaps->Palettize();
    return 0;
}

LUA_FUNCTION(SetEntityColor)
{
    int w = lua_gettop(L);
    if (!CheckArgs(L, 4, 5))
        return 0;
    EMeshEntity *v = GetTriggerArg(L, 1, false);
    if (!v)
        return 0;
    float g = GetNumberArg(L, 2, false);
    float u = GetNumberArg(L, 3, false);
    float n = GetNumberArg(L, 4, false);
    float q = w >= 5 ? GetNumberArg(L, 5, true) : 0.0f;
    EVec3 f(Clamp(g, 0.0f, 1.0f), Clamp(u, 0.0f, 1.0f), Clamp(n, 0.0f, 1.0f));
    float i = Max(q * kMs, 0.0f);
    v->SetColor(f, i);
    return 0;
}

LUA_FUNCTION(SetEntityAura)
{
    int w = lua_gettop(L);
    if (!CheckArgs(L, 5, 10))
        return 0;
    EMeshEntity *n = GetTriggerArg(L, 1, false);
    if (!n)
        return 0;
    Color f = GetColorArg(L, 2, false);
    float s = w >= 6 ? GetNumberArg(L, 6, true) : 0.0f;
    float q = w >= 7 ? GetNumberArg(L, 7, true) : 0.0f;
    float i = w >= 8 ? GetNumberArg(L, 8, true) : 0.0f;
    float u = w >= 9 ? GetNumberArg(L, 9, true) : 0.0f;
    float v = w >= 10 ? GetNumberArg(L, 10, true) : 0.0f;
    s = Max(s, 0.0f);
    if (f.a != 0.0) {
        n->SetAuraColor(f);
        n->FadeInAura(s);
    } else {
        n->FadeOutAura(s);
    }
    return 0;
}

LUA_FUNCTION(SetEntitySolidColor)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 5, 5))
        return 0;
    EMeshEntity *ent = GetTriggerArg(L, 1, false);
    if (!ent)
        return 0;
    float fRed = GetNumberArg(L, 2, false);
    float g = GetNumberArg(L, 3, false);
    float b = GetNumberArg(L, 4, false);
    float fAlpha = GetNumberArg(L, 5, false);
    Color pColorArg(Clamp(fRed, 0.0f, 1.0f), Clamp(g, 0.0f, 1.0f), Clamp(b, 0.0f, 1.0f), Clamp(fAlpha, 0.0f, 1.0f));
    ent->SetSolidColor(pColorArg);
    return 0;
}

LUA_FUNCTION(SetLightColor)
{
    int w = lua_gettop(L);
    if (!CheckArgs(L, 4, 5))
        return 0;
    if (lua_type(L, 1) == LUA_TNIL)
        return 0;
    unsigned int h = (unsigned int)lua_toid(L, 1);
    float i = GetNumberArg(L, 2, false);
    float a = GetNumberArg(L, 3, false);
    float x = GetNumberArg(L, 4, false);
    float y = w >= 5 ? GetNumberArg(L, 5, true) : 0.0f;
    i = Clamp(i, 0.0f, 1.0f);
    a = Clamp(a, 0.0f, 1.0f);
    x = Clamp(x, 0.0f, 1.0f);
    y = Max(y, 0.0f);
    ELight *v = g_game->m_lights->GetLight(h);
    if (!v)
        return 0;
    if (y == 0.0) {
        v->m_color.Set(i, a, x);
    } else {
        v->m_targetColor.Set(i, a, x);
        v->m_colorFadeTime = y;
    }
    if (!(v->m_flags & 1))
        g_game->InvalidateCachedData();
    return 0;
}
