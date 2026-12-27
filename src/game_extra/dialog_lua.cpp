// Script functions, file name made up.

#include <stdio.h>
#include <string.h>

#include "lines2d.h"
#include "engine.h"
#include "font.h"
#include "luafunc.h"
#include "classes.h"

extern EVec2 g_origin;

void RecordFigmentTexture(lua_State *L, EScriptObject *so, int num, const char *path); // 0x005a6560

static inline EFont *GetDialogFontByBackIndex(int idx)
{
    ResourceListNode *n = g_game->m_fonts.FindIndex(idx);
    return (EFont *)n->m_data;
}

struct EPrintParams {
    bool m_enabled;                 // 0x00
    char pad1[3];
    int m_font;                     // 0x04
    float m_x;                      // 0x08
    float m_y;                      // 0x0c
    float m_scaleX;                 // 0x10
    float m_scaleY;                 // 0x14
    Color m_color;                  // 0x18
    Color m_shadowColor;            // 0x28
    char pad38[0x138 - 0x38];
    float m_fade;                   // 0x138
};

struct EDialogChoice {
    char pad0[0x0c];
    Color m_color;                  // 0x0c
    bool m_hasColor;                // 0x1c
    char pad1d[3];
};

struct EDialogBubble {
    void SetSelection(int index);
    void Exit(int choice);
    void ClearOatmealTextures();            // 0x005d9030
    void AddOatmealTexture(const char *t);  // 0x005d8d30

    char pad0[0x230];
    TArray<EDialogChoice> m_choices;// 0x230
    char pad23c[0x268 - 0x23c];
    int m_selection;                // 0x268, zero based
    char pad26c[0x2cc - 0x26c];
    int m_font;                     // 0x2cc
    EVec2 m_textScale;            // 0x2d0
    EVec2 m_choiceScale;          // 0x2d8
    Color m_textColor;              // 0x2e0
    Color m_choiceColor;            // 0x2f0
};

// the scripts count choices from 1
void EDialogBubble::SetSelection(int index) // 0x005d9340
{
    int count = m_choices.m_count;
    if (index > count)
        return;
    if (--index < 0)
        index = 0;
    m_selection = index;
}

inline void SetDialogFontScale(EVec2 text, EVec2 choices)
{
    EDialogBubble *bubble = g_game->m_dialogBubble;
    bubble->m_textScale = text;
    bubble->m_choiceScale = choices;
}

inline void SetDialogFontColors(Color text, Color choices)
{
    EDialogBubble *bubble = g_game->m_dialogBubble;
    bubble->m_textColor = text;
    bubble->m_choiceColor = choices;
}

struct EJournal {
    const char *AddGoal(const char *name, const char *desc, const char *icon, int flags); // 0x00636ff0
    void CompletedGoal(const char *name);
    void RemoveAllGoals();
};

struct EScrapbook {
    void RegisterEnvelope(const char *a, const char *b, const char *c);
    void AddScrapbookItem(const char *b, const char *a, const char *c);
    void AddEmoBagItem(const char *b, const char *a, const char *c);
    void AddMovie(const char *name, const char *level); // 0x006383c0
};

static inline EPlayerEntity *GetPlayerEntity()
{
    return g_game->m_playerControl;
}

struct EGameMenuList {
    void Add(const char *name, const char *command);
    void Remove();
};

struct EGameMenuItems {
    void Clear();                   // 0x0064ac30, provisional name
};

struct EQuickPage {
    EJournal *GetJournal() { return m_journal; }
    void Open(int flags);
    int AddTitle(const char *title);
    void AddLevels(int count, const char *a, const char *b);
    void AddItem(const char *name, const char *command);
    void ClearMenuItems();
    void DisableInitFade();                 // provisional name
    void InitQuickMenu();           // 0x00641670
    void SetTextColor(Color color) { m_textColor = color; }

    char pad0[0xe4];
    int m_selected;                 // 0xe4, provisional
    char pade8[0x130 - 0xe8];
    struct EGameMenuItems *m_items; // 0x130
    char *m_text;                   // 0x134, 100 bytes
    char pad138[0x144 - 0x138];
    Color m_textColor;              // 0x144
    int m_font;                     // 0x154
    int m_showAll;                  // 0x158
    char pad15c[0x184 - 0x15c];
    EJournal *m_journal;            // 0x184
    EScrapbook *m_scrapbook;        // 0x188
    EGameMenuList *m_gameMenu;      // 0x18c
};

struct EFigmentHUD {
    void AddFigment(EVec2 pos, void *tex, Color color, int count); // 0x0061a750
};

struct EJournalCollectibleHUD {
    void Add(const char *name, void *tex, EVec2 from, EVec2 to, float time); // 0x00622700
};

struct EHUDElementsExt : EHUDElements {
    void AddFigment(EVec2 pos, void *tex, Color color, int count)
    {
        ((EFigmentHUD *)m_rank)->AddFigment(pos, tex, color, count);
    }
    void AddJournalCollectible(const char *name, void *tex, EVec2 from, EVec2 to)
    {
        ((EJournalCollectibleHUD *)*(void **)&pad18[0])->Add(name, tex, from, to, 4300.0f);
    }
};

struct ETutorialBoxMgr {
    int AddTutorialBox(const char *text, void *tex, const char *a3, const char *a4, EScriptObject *obj); // 0x0066d940
};

struct EProfileControlHandler {
    virtual void Vf00();
    virtual void Vf04();
    virtual void Vf08();
    virtual void Vf0c();
    virtual void Vf10();
    virtual void Deactivate();      // 0x14
    bool IsCamWaypointDone();
    void SetReadyForInput(bool done);
    const char *GetBunkDisplayName(int index);

    char pad4[0x230 - 4];
    unsigned char m_showKeyboard;   // 0x230
    bool m_animDone;                // 0x231
    char pad232[0x61c - 0x232];
    int m_targetBunk;               // 0x61c, provisional
    char pad620[0x624 - 0x620];
    float m_animStartTime;          // 0x624, camera clock when the bunk animation starts
    char pad628[0x63c - 0x628];
    float m_animTime;               // 0x63c
    char pad640[0x644 - 0x640];
    int m_currentBunk;              // 0x644, provisional
    char pad648[0x649 - 0x648];
    unsigned char m_pauseControls;  // 0x649
    char pad64a[0x658 - 0x64a];
    float m_animProgress;           // 0x658
};

struct EMainMenu {
    virtual void Vf00();
    virtual void Vf04();
    virtual void Vf08();
    virtual void Vf0c();
    virtual void Vf10();
    virtual void Deactivate();      // 0x14
    void DrawText(int index);
    void HideText(int index);
    void ProcessSelection(int index);
    int AddCreditsTextToMesh(const char *a, const char *b, EVec2 scale, EVec2 pos, float h1, float h2, EMeshEntity *mesh, float maxW, int flags); // 0x0064f250
    int SetCreditsText(const char *a, const char *b, int idx, EVec2 pos, float h1, EVec2 scale, float h2, float maxW, int flags); // 0x0064ed50
    void PurgeCredits();

    char pad4[0x2d4 - 4];
    bool m_pauseControlHandler;     // 0x2d4
    char pad2d5[0x2e0 - 0x2d5];
    bool m_showText;                // 0x2e0
};

struct ESlideshow {
    void Start(const char *name, int count, const char *a);
};

struct ERankupCheering {
    bool IsDone() { return m_4 == 0 || m_0 == 0; }
    void SetCollectibleAlpha(float time, int show, float delay);
    void InitCheeringNoPower(EVec2 pos, const char *text);
    void InitCheeringNewPower(EVec2 pos, const char *text, void *tex);
    void RemoveCheering();
    void Start(EVec2 pos);        // provisional name, 0x00671c50

    int m_0;                        // 1 = no power, 2 = new power
    int m_4;
    char pad8[0x14 - 8];
    char m_text[0xff];              // 0x14
    char pad113[0x138 - 0x113];
    void *m_icon;                   // 0x138
    char pad13c[0x150 - 0x13c];
    unsigned char m_show;           // 0x150
    float m_time;                   // 0x154
    float m_elapsed;                // 0x158
    float m_delay;                  // 0x15c
    bool m_active;                  // 0x160
};

void ERankupCheering::RemoveCheering()
{
    m_0 = 0;
}

void ERankupCheering::InitCheeringNoPower(EVec2 pos, const char *text) // 0x00671e20
{
    m_0 = 1;
    m_icon = 0;
    if (text) {
        strncpy(m_text, g_game->GetLocalizedText(text), 0xff);
        m_text[sizeof(m_text) - 1] = 0;
    }
    Start(pos);
}

// the text argument is not used: a new power always shows the same line
void ERankupCheering::InitCheeringNewPower(EVec2 pos, const char *text, void *tex) // 0x00671e90
{
    m_0 = 2;
    m_icon = tex;
    strncpy(m_text, g_game->GetLocalizedText("/GLZF027TO/"), 0xff);
    m_text[sizeof(m_text) - 1] = 0;
    Start(pos);
}

static const float kCheerDefaultTime = 100.0f;

void ERankupCheering::SetCollectibleAlpha(float time, int show, float delay) // 0x006722e0
{
    if (!m_0)
        return;
    if (time <= 0.0)
        time = kCheerDefaultTime;
    m_show = show;
    m_time = time;
    m_delay = delay;
    m_elapsed = 0.0f;
    m_active = true;
}

struct EHUDCounterExtra;

struct EScavengerSheet {
    void Show(bool show);
    int GetCollectedFigmentCount();

    char pad0[0x175];
    unsigned char m_exitFromJournal;    // 0x175
};

struct EMainMenuPage {
    char pad0[0x130];
    bool m_startPressed;            // 0x130
};

struct ECredits {
    bool IsDone() { return m_done; }
    void Add(const char *a, const char *b);
    void Init(int flags);
    void Stop();

    char pad0[0x30];
    bool m_done;                    // 0x30
};

// Constants the original gets from shared headers. Every file that includes them
// has its own copy, set up by a dynamic initializer at startup.
static const EVec2 CONST_VEC2(32.0f, 325.0f);
static const float CONST_150 = 150.0f;
static const float CONST_50 = 50.0f;
static const float CONST_125 = CONST_150 - CONST_50 * 0.5f;
static const EQuat IDENTITY_QUAT(0.0f, 0.0f, 0.0f, 1.0f);

// a 3D text the scripts placed
struct EText3D {
    EText3D() // 0x0055b090
    {
        m_offset.Zero();
        m_scale.Zero();
    }

    unsigned int m_dataId;          // 0x00
    char pad4[0x104 - 4];
    EVec3 m_offset;               // 0x104
    EVec3 m_scale;                // 0x110
    char pad11c[0x120 - 0x11c];
    Color m_color;                  // 0x120
    char pad130[0x14c - 0x130];
    EMeshEntity *m_entity;         // 0x14c, the text follows a bone of it
    char pad150[0x151 - 0x150];
    char m_bone[0x80];              // 0x151
    char pad1d1[0x1d4 - 0x1d1];
};

// text shown on the HUD, partial view
struct EHUDText {
    EHUDText() {}

    unsigned int m_dataId;          // 0x00
    char pad4[0x114 - 4];
    float m_fade;                   // 0x114
    char pad118[0x148 - 0x118];
    int m_removed;                  // 0x148
    char pad14c[0x150 - 0x14c];
    unsigned int m_priority;        // 0x150
    char pad154[0x15c - 0x154];
    bool m_fadeOnHUD;               // 0x15c
    char pad15d[0x164 - 0x15d];
};

struct EScriptTextManager {
    EText3D *GetLine3(void *text);
    void AttachToEntityBone(void *text, EMeshEntity *ent, const char *bone);
    void RemoveLine3(void *text);
    void SetTextEnableFadeForHUD2(void *text, bool in);
    void SetDrawPriority(void *text, unsigned int priority);
    void RemoveLine2(void *text);
    int AddLine3(const char *text, const EVec3 *pos, const EVec3 *scale, const Color *color, const Color *shadow, int font, const EVec3 *rot, bool flag1, bool flag2); // 0x0055a070
    int AddLine2(const char *text, const EVec2 *pos, const EVec2 *scale, const Color *color, const Color *shadow, float duration, float fade, int font, bool f1, bool f2, bool f3, float maxW, int align); // 0x00559630
    void AdjustLine2(unsigned int handle, const EVec2 *pos, const EVec2 *scale, const Color *color, const Color *shadow, const char *text); // 0x00559de0

    EDataArray<EHUDText> *m_hudTexts;   // 0x00
    unsigned int *m_hudTextIds;         // 0x04, pool ids by handle
    char pad8[0xc - 8];
    EDataArray<EText3D> *m_texts;       // 0x0c
};

template EHUDText *EDataArray<EHUDText>::ElementGet(unsigned int id);    // 0x0055ab90
template EText3D *EDataArray<EText3D>::ElementGet(unsigned int id);      // 0x0055b060
template EDataArray<EHUDText>::EDataArray(const char *name, int capacity, int flags, int category); // 0x0055a700
template void EDataArray<EHUDText>::Dispose(); // 0x0055a7d0
template unsigned int EDataArray<EHUDText>::ElementNew(); // 0x0055a850
template void EDataArray<EHUDText>::ElementDelete(EHUDText *element); // 0x0055aa20
template void EDataArray<EHUDText>::ElementDeleteAll(); // 0x0055aab0
template EDataArray<EText3D>::EDataArray(const char *name, int capacity, int flags, int category); // 0x0055abc0
template void EDataArray<EText3D>::Dispose(); // 0x0055ac90
template unsigned int EDataArray<EText3D>::ElementNew(); // 0x0055ad10
template void EDataArray<EText3D>::ElementDelete(EText3D *element); // 0x0055aef0
template void EDataArray<EText3D>::ElementDeleteAll(); // 0x0055af80

void EScriptTextManager::RemoveLine2(void *text) // 0x00559fa0
{
    if ((int)(size_t)text == -1)
        return;
    EHUDText *t = m_hudTexts->ElementTryToGet(m_hudTextIds[(int)(size_t)text]);
    if (!t)
        return;
    t->m_removed = 1;
    t->m_fade = 0.0f;
}

void EScriptTextManager::AttachToEntityBone(void *text, EMeshEntity *ent, const char *bone) // 0x0055a000
{
    EText3D *t = m_texts->ElementTryToGet((unsigned int)(size_t)text);
    if (!t || !ent || !bone)
        return;
    t->m_entity = ent;
    strncpy(t->m_bone, bone, 0x80);
    t->m_bone[sizeof(t->m_bone) - 1] = 0;
}

void EScriptTextManager::RemoveLine3(void *text) // 0x0055a340
{
    EText3D *t = m_texts->ElementTryToGet((unsigned int)(size_t)text);
    if (!t)
        return;
    m_texts->ElementDelete(t);
}

EText3D *EScriptTextManager::GetLine3(void *text) // 0x0055a210
{
    EText3D *t = m_texts->ElementTryToGet((unsigned int)(size_t)text);
    return t;
}

void EScriptTextManager::SetDrawPriority(void *text, unsigned int priority) // 0x00559d60
{
    EHUDText *t = m_hudTexts->ElementTryToGet(m_hudTextIds[(int)(size_t)text]);
    if (!t)
        return;
    t->m_priority = priority;
}

void EScriptTextManager::SetTextEnableFadeForHUD2(void *text, bool in) // 0x00559da0
{
    EHUDText *t = m_hudTexts->ElementTryToGet(m_hudTextIds[(int)(size_t)text]);
    if (!t)
        return;
    t->m_fadeOnHUD = in;
}

struct EHUDCounter {
    void Add(int count, EMeshEntity *from, int flags);
    void Show(bool show);
    void Rankup(EVec2 pos, int rank);

    char pad0[0xc];
    int m_count;                    // 0x0c
    char pad10[0x1a - 0x10];
    bool m_animating;               // 0x1a
    char pad1b[0x1c - 0x1b];
    float m_animTime;               // 0x1c
    bool m_shown;                   // 0x20
    char pad21[0x74 - 0x21];
    float m_fadeTime;               // 0x74
    char pad78[0x1f8 - 0x78];
    float m_rankupTime;             // 0x1f8
    EVec2 m_rankupPos;            // 0x1fc
    bool m_rankupDone;              // 0x204
    char pad205[0x20c - 0x205];
    int m_rank;                     // 0x20c
};

static const float kRankupFadeTime = 3000.0f;

void EHUDCounter::Rankup(EVec2 pos, int rank) // 0x0061a870
{
    m_rankupTime = 0.0f;
    m_fadeTime = kRankupFadeTime;
    m_animating = false;
    m_rankupPos = pos;
    m_rankupDone = false;
    m_rank = rank;
}

void EHUDCounter::Show(bool show)
{
    m_shown = show;
    if (!show) {
        m_animating = false;
        m_animTime = 0.0f;
        m_fadeTime = 0.0f;
    }
}

template ELine2D *EDataArray<ELine2D>::ElementGet(unsigned int id);      // 0x00557870
template void EDataArray<ELine2D>::ElementDeleteByID(unsigned int id);   // 0x00557800
template EDataArray<ELine2D>::EDataArray(const char *name, int capacity, int flags, int category); // 0x00557480
template void EDataArray<ELine2D>::Dispose(); // 0x00557550
template unsigned int EDataArray<ELine2D>::ElementNew(); // 0x005575c0
template void EDataArray<ELine2D>::ElementDelete(ELine2D *element); // 0x005578a0
template bool EDataArray<ELine2D>::SetCapacity(int capacity, bool force); // 0x005080f0

void E2DLinesManager::RemoveLine(void *line) // 0x00555480
{
    ELine2D *l = m_lines->ElementTryToGet(m_lineIds[(int)(size_t)line].m_id);
    if (!l)
        return;
    l->m_life = 0.0f;
    l->m_removing = true;
}


// names of the options in the profile, 0x77f5e0
extern const char *g_profileOptionNames[];

LUA_FUNCTION_NOSTACK_TODO(SayLine)

LUA_FUNCTION(PreloadSaylineHead)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    const char *pszHead = GetStringArg(L, 1, false);
    char name[0x100];
    strncpy(name, pszHead, 0xff);
    char *pszDot = strchr(name, '.');
    if (pszDot)
        *pszDot = 0;
    char path[0x100];
    _snprintf(path, 0xff, "workresource\\Textures\\UI\\Sayline Heads\\%s.dds", name);
    path[0xfe] = 0;
    g_game->m_resources->AddTexture(path, 1, 0);
    return 0;
}

static inline void SetSaylinePos(EVec2 pos)
{
    g_game->GetSaylines()->m_position = pos;
}

LUA_FUNCTION(SetSaylinePosition)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 2, 2))
        return 0;
    EVec2 pos(32.0f, 325.0f);
    if (lua_type(L, 1) != LUA_TNIL)
        pos.x = lua_tonumber(L, 1);
    if (lua_type(L, 2) != LUA_TNIL)
        pos.y = lua_tonumber(L, 2);
    SetSaylinePos(pos);
    return 0;
}

LUA_FUNCTION(ResetSaylinePosition)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 0, 0))
        return 0;
    g_game->m_saylines->m_resetPosition = true;
    return 0;
}

LUA_FUNCTION(IsSaylineDone)
{
    if (lua_gettop(L) < 1 || lua_gettop(L) > 1)
        return 0;
    const void *arg = lua_topointer(L, 1);
    EScriptObject *pSpeaker = GetScriptObjectArg(L, (int)arg, false, false);
    if (pSpeaker) {
        bool done = g_game->m_saylines->IsDialogDone(pSpeaker);
        if (done)
            lua_pushint(L, 1);
        else
            lua_pushint(L, 0);
        return 1;
    }
    lua_pushint(L, 0);
    return 1;
}

LUA_FUNCTION(SetMeshSayLineParams)
{
    if (lua_gettop(L) < 11 || lua_gettop(L) > 11)
        return 0;
    EHUD *i = &g_game->m_hud;
    EPrintParams *v = (EPrintParams *)((char *)i + 0x144);
    if (!lua_isstring(L, 2)) {
        ScriptError("ScriptVM: PrintMessage ERROR: arg2 must be a string. Usage: SetPrintMessageParams(bBlock,\"Tahoma\",0 / 1);");
        return 0;
    }
    v->m_enabled = true;
    if (lua_tonumber(L, 1) == 0.0)
        v->m_enabled = false;
    const char *w = lua_tostring(L, 2);
    if (_stricmp(w, "Tahoma") == 0)
        v->m_font = (int)g_game->m_83b4;
    else if (_stricmp(w, "Arial") == 0)
        v->m_font = (int)g_game->m_83b0;
    else
        v->m_font = g_game->m_defaultFontIndex;
    v->m_color.r = (float)lua_tonumber(L, 3);
    v->m_color.g = (float)lua_tonumber(L, 4);
    v->m_color.b = (float)lua_tonumber(L, 5);
    v->m_color.a = 255.0f;
    v->m_color /= 255.0f;
    v->m_shadowColor.r = (float)lua_tonumber(L, 6);
    v->m_shadowColor.g = (float)lua_tonumber(L, 7);
    v->m_shadowColor.b = (float)lua_tonumber(L, 8);
    v->m_shadowColor.a = 255.0f;
    v->m_shadowColor /= 255.0f;
    v->m_scaleX = (float)lua_tonumber(L, 9);
    v->m_scaleY = (float)lua_tonumber(L, 10);
    v->m_fade = (float)lua_tonumber(L, 11);
    return 0;
}

LUA_FUNCTION(RemoveSayline)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 0, 1))
        return 0;
    bool all = n >= 1 ? GetNumberArg(L, 1, true) != 0 : true;
    g_game->m_saylines->DeleteAllDialog(all);
    return 0;
}

LUA_FUNCTION(IsLSOShowingDialog)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    EScriptObject *so = GetScriptObjectArg(L, 1, false, false);
    if (!so)
        return 0;
    if (so && so == g_game->m_saylines->GetCurrentSaylineScriptObject())
        lua_pushnumber(L, 1.0f);
    else
        lua_pushnumber(L, 0.0f);
    return 1;
}

LUA_FUNCTION(SetPrintMessageParams)
{
    if (lua_gettop(L) < 13 || lua_gettop(L) > 13)
        return 0;
    EHUD *i = &g_game->m_hud;
    EPrintParams *v = (EPrintParams *)((char *)i + 8);
    if (!lua_isstring(L, 2)) {
        ScriptError("ScriptVM: PrintMessage ERROR: arg2 must be a string. Usage: SetPrintMessageParams(self,\"Tahoma\",0 / 1);");
        return 0;
    }
    v->m_enabled = true;
    if (lua_tonumber(L, 1) == 0.0)
        v->m_enabled = false;
    const char *w = lua_tostring(L, 2);
    if (_stricmp(w, "Tahoma") == 0)
        v->m_font = (int)g_game->m_83b4;
    else if (_stricmp(w, "Arial") == 0)
        v->m_font = (int)g_game->m_83b0;
    else
        v->m_font = g_game->m_defaultFontIndex;
    v->m_x = 0.0f;
    v->m_y = 0.0f;
    v->m_color.r = (float)lua_tonumber(L, 3);
    v->m_color.g = (float)lua_tonumber(L, 4);
    v->m_color.b = (float)lua_tonumber(L, 5);
    v->m_color.a = 255.0f;
    v->m_color /= 255.0f;
    v->m_shadowColor.r = (float)lua_tonumber(L, 6);
    v->m_shadowColor.g = (float)lua_tonumber(L, 7);
    v->m_shadowColor.b = (float)lua_tonumber(L, 8);
    v->m_shadowColor.a = 255.0f;
    v->m_shadowColor /= 255.0f;
    v->m_scaleX = (float)lua_tonumber(L, 9);
    v->m_scaleY = (float)lua_tonumber(L, 10);
    v->m_fade = (float)lua_tonumber(L, 11);
    return 0;
}

LUA_FUNCTION(DeletePrintMessages)
{
    if (lua_gettop(L) < 0 || lua_gettop(L) > 0)
        return 0;
    g_game->m_hud.DeletePrintMessages();
    return 0;
}

LUA_FUNCTION(IsPrintMessageDone)
{
    if (lua_gettop(L) < 0 || lua_gettop(L) > 0)
        return 0;
    bool done = g_game->GetHUD()->IsPrintMessageDone();
    if (done)
        lua_pushint(L, 1);
    else
        lua_pushint(L, 0);
    return 1;
}

LUA_FUNCTION_NOSTACK_TODO(PrintMessage)

LUA_FUNCTION(PrintNote)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    const char *str = lua_tostring(L, 1);
    g_game->m_hud.PrintNote(str);
    return 0;
}

LUA_FUNCTION(SetProximityHint)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 0, 2))
        return 0;
    const char *str = n >= 1 ? GetStringArg(L, 1, true) : 0;
    bool flag = n >= 2 ? GetNumberArg(L, 2, true) != 0 : false;
    g_game->m_hud.SetProximityHint(str, flag);
    return 0;
}

LUA_FUNCTION(SetCollectedItemFlyTime)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    float time = GetNumberArg(L, 1, false);
    g_game->m_hudElements.m_cheering->SetCollectibleAlpha(time, 1, 0.0f);
    return 0;
}

LUA_FUNCTION(SetCollectedItemText)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 2))
        return 0;
    const char *s = GetStringArg(L, 1, false);
    bool flag = n >= 2 ? GetNumberArg(L, 2, true) != 0 : false;
    g_game->m_hud.SetCollectedItemText(s, flag);
    return 0;
}

LUA_FUNCTION(ClearCollectedItemText)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 0, 0))
        return 0;
    g_game->GetHUD()->ClearCollectedItemText();
    g_game->m_hudElements.m_cheering->SetCollectibleAlpha(2000.0f, 0, 1000.0f);
    {
        char unused[0x24];
    }
    return 0;
}

LUA_FUNCTION(HideFordCheering)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    float time = GetNumberArg(L, 1, false);
    g_game->m_hudElements.m_cheering->SetCollectibleAlpha(time, 1, 0.0f);
    return 0;
}

LUA_FUNCTION(RestoreFordCheering)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 0, 0))
        return 0;
    g_game->m_hudElements.m_cheering->SetCollectibleAlpha(2000.0f, 0, 1000.0f);
    return 0;
}

LUA_FUNCTION(Text3DAttachToBone)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 3, 3))
        return 0;
    void *szText = lua_toid(L, 1);
    EMeshEntity *e = GetTriggerArg(L, 2, false);
    if (!e)
        return 0;
    const char *szBone = GetStringArg(L, 3, false);
    g_game->m_text3d->AttachToEntityBone(szText, e, szBone);
    return 0;
}

LUA_FUNCTION(DisplayText3)
{
    int sy = lua_gettop(L);
    if (!CheckArgs(L, 4, 18))
        return 0;
    int n;
    float rx;
    float scale;
    bool sg;
    float rot;
    EVec3 ry;
    float pos;
    const char *sr = GetStringArg(L, 1, false);
    float py = (float)GetNumberArg(L, 2, false);
    float px = (float)GetNumberArg(L, 3, false);
    float rz = (float)GetNumberArg(L, 4, false);
    float f1 = sy >= 5 ? (float)GetNumberArg(L, 5, true) : 0.0f;
    scale = sy >= 6 ? (float)GetNumberArg(L, 6, true) : 0.0f;
    rot = sy >= 7 ? (float)GetNumberArg(L, 7, true) : 0.0f;
    rx = sy >= 8 ? (float)GetNumberArg(L, 8, true) : 1.0f;
    float scol = sy >= 9 ? (float)GetNumberArg(L, 9, true) : 1.0f;
    int font = sy >= 10 ? (int)GetNumberArg(L, 10, true) : 1;
    float g = sy >= 11 ? (float)GetNumberArg(L, 11, true) : 255.0f;
    float sx = sy >= 12 ? (float)GetNumberArg(L, 12, true) : 255.0f;
    pos = sy >= 13 ? (float)GetNumberArg(L, 13, true) : 255.0f;
    float col = sy >= 14 ? (float)GetNumberArg(L, 14, true) : 0.0f;
    float pz = sy >= 15 ? (float)GetNumberArg(L, 15, true) : 0.0f;
    float r = sy >= 16 ? (float)GetNumberArg(L, 16, true) : 0.0f;
    bool text = sy >= 17 ? (GetNumberArg(L, 17, true) != 0) : 1;
    sg = sy >= 18 ? (GetNumberArg(L, 18, true) != 0) : 0;
    Color b(g, sx, pos, 255.0f);
    Color f2(col, pz, r, 255.0f);
    ry.x = rx; ry.y = scol; ry.z = 1.0f;
    EVec3 handle(py, px, rz);
    EVec3 sb(f1, scale, rot);
    b /= 255.0f;
    f2 /= 255.0f;
    if (!sr) {
        lua_pushid(L, 0);
        return 1;
    }
    n = 0;
    n = g_game->m_text3d->AddLine3(sr, &handle, &ry, &b, &f2, font, &sb, text, sg);
    lua_pushid(L, n);
    return 1;
}

LUA_FUNCTION(AdjustColor3)
{
    int v = lua_gettop(L);
    if (!CheckArgs(L, 5, 5))
        return 0;
    void *w = lua_toid(L, 1);
    float k = (float)GetNumberArg(L, 2, false);
    float q = (float)GetNumberArg(L, 3, false);
    float f = (float)GetNumberArg(L, 4, false);
    float i = (float)GetNumberArg(L, 5, false);
    EText3D *u = g_game->m_text3d->GetLine3(w);
    if (!u)
        return 0;
    Color g(k, q, f, i);
    g /= 255.0f;
    u->m_color = g;
    return 0;
}

LUA_FUNCTION(AdjustPos3)
{
    int aN = lua_gettop(L);
    if (!CheckArgs(L, 4, 4))
        return 0;
    void *id = lua_toid(L, 1);
    float x = GetNumberArg(L, 2, false);
    float y = GetNumberArg(L, 3, false);
    float z = GetNumberArg(L, 4, false);
    EText3D *pText = g_game->m_text3d->GetLine3(id);
    if (!pText)
        return 0;
    EVec3 myPos(x, y, z);
    pText->m_offset = myPos;
    return 0;
}

LUA_FUNCTION(AdjustScale3)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 4, 4))
        return 0;
    void *theId = lua_toid(L, 1);
    float fXVal = GetNumberArg(L, 2, false);
    float y = GetNumberArg(L, 3, false);
    float z = GetNumberArg(L, 4, false);
    EText3D *pText = g_game->m_text3d->GetLine3(theId);
    if (!pText)
        return 0;
    EVec3 pos(fXVal, y, z);
    pText->m_scale = pos;
    return 0;
}

LUA_FUNCTION(RemoveText3)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    void *text = lua_toid(L, 1);
    g_game->m_text3d->RemoveLine3(text);
    return 0;
}

LUA_FUNCTION(GetLocalizedText)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    const char *nId = GetStringArg(L, 1, false);
    lua_pushstring(L, g_game->GetLocalizedText(nId));
    return 1;
}

LUA_FUNCTION(DrawStringWorldSpace)
{
    int v = lua_gettop(L);
    if (!CheckArgs(L, 4, 7))
        return 0;
    EVec3 i((float)GetNumberArg(L, 1, false), (float)GetNumberArg(L, 2, false), (float)GetNumberArg(L, 3, false));
    const char *q = GetStringArg(L, 4, false);
    float g = v >= 5 ? (float)GetNumberArg(L, 5, true) : 2000.0f;
    float f = v >= 6 ? (float)GetNumberArg(L, 6, true) : 0.0f;
    bool w = v >= 7 ? GetNumberArg(L, 7, true) != 0 : false;
    EFont *u = GetDialogFontByBackIndex(2);
    if (w)
        q = g_game->LookupLocalizedString(q);
    u->Display3dText(i, q, f, g, g_white, g_origin, 1);
    return 0;
}

LUA_FUNCTION(DisplayText)
{
    int col = lua_gettop(L);
    if (!CheckArgs(L, 3, 19))
        return 0;
    bool text;
    int alignFlag = lua_gettop(L);
    int n;
    bool scale;
    int x;
    float y;
    float idx;
    const char *b2 = GetStringArg(L, 1, false);
    float b3 = (float)GetNumberArg(L, 2, false);
    idx = (float)GetNumberArg(L, 3, false);
    int fade;
    int font = 4;
    Color dur(255.0f, 255.0f, 255.0f, 255.0f);
    Color align(0.0f, 0.0f, 0.0f, 255.0f);
    EVec2 pos(1.0f, 1.0f);
    bool b1;
    EVec2 handle(b3, idx);
    float maxW = 0.0f;
    y = 0.0f;
    text = false;
    scale = true;
    b1 = false;
    float scol = 400.0f;
    fade = 0;
    int top = 1;
    if (alignFlag >= font && lua_type(L, font++) != LUA_TNIL) {
        float val = col >= 4 ? (float)GetNumberArg(L, 4, true) : 1.0f;
        pos.x = val;
    }
    if (alignFlag >= font && lua_type(L, font++) != LUA_TNIL) {
        float val = col >= 5 ? (float)GetNumberArg(L, 5, true) : 1.0f;
        pos.y = val;
    }
    if (alignFlag >= font && lua_type(L, font++) != LUA_TNIL) {
        int val = col >= 6 ? (int)GetNumberArg(L, 6, true) : 1;
        top = val;
    }
    if (alignFlag >= font && lua_type(L, font++) != LUA_TNIL) {
        float val = col >= 7 ? (float)GetNumberArg(L, 7, true) : 0.0f;
        maxW = val;
    }
    if (alignFlag >= font && lua_type(L, font++) != LUA_TNIL) {
        float val = col >= 8 ? (float)GetNumberArg(L, 8, true) : 0.0f;
        y = val;
    }
    if (alignFlag >= font && lua_type(L, font++) != LUA_TNIL) {
        float val = col >= 9 ? (float)GetNumberArg(L, 9, true) : 255.0f;
        dur.r = val;
    }
    if (alignFlag >= font && lua_type(L, font++) != LUA_TNIL) {
        float val = col >= 10 ? (float)GetNumberArg(L, 10, true) : 255.0f;
        dur.g = val;
    }
    if (alignFlag >= font && lua_type(L, font++) != LUA_TNIL) {
        float val = col >= 11 ? (float)GetNumberArg(L, 11, true) : 255.0f;
        dur.b = val;
    }
    if (alignFlag >= font && lua_type(L, font++) != LUA_TNIL) {
        float val = col >= 12 ? (float)GetNumberArg(L, 12, true) : 0.0f;
        align.r = val;
    }
    if (alignFlag >= font && lua_type(L, font++) != LUA_TNIL) {
        float val = col >= 13 ? (float)GetNumberArg(L, 13, true) : 0.0f;
        align.g = val;
    }
    if (alignFlag >= font && lua_type(L, font++) != LUA_TNIL) {
        float val = col >= 14 ? (float)GetNumberArg(L, 14, true) : 0.0f;
        align.b = val;
    }
    if (alignFlag >= font && lua_type(L, font++) != LUA_TNIL) {
        bool val = col >= 15 ? (GetNumberArg(L, 15, true) != 0) : 0;
        text = val;
    }
    if (alignFlag >= font && lua_type(L, font++) != LUA_TNIL) {
        bool val = col >= 16 ? (GetNumberArg(L, 16, true) != 0) : 1;
        scale = val;
    }
    if (alignFlag >= font && lua_type(L, font++) != LUA_TNIL) {
        bool val = col >= 17 ? (GetNumberArg(L, 17, true) != 0) : 0;
        b1 = val;
    }
    if (alignFlag >= font && lua_type(L, font++) != LUA_TNIL) {
        float val = col >= 18 ? (float)GetNumberArg(L, 18, true) : 400.0f;
        scol = val;
    }
    if (alignFlag >= font && lua_type(L, font++) != LUA_TNIL) {
        int val = col >= 19 ? (int)GetNumberArg(L, 19, true) : 0;
        fade = val;
    }
    dur /= 255.0f;
    align /= 255.0f;
    maxW = (float)(maxW * 1000.0);
    y = (float)(y * 1000.0);
    n = (fade == 1) ? 8 : 0;
    x = 0;
    x = g_game->m_text3d->AddLine2(b2, &handle, &pos, &dur, &align, maxW, y, top, scale, text, b1, scol, n);
    lua_pushid(L, x);
    return 1;
}

LUA_FUNCTION(TextFadeOnHUD)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 2, 2))
        return 0;
    void *s = lua_toid(L, 1);
    bool in = GetNumberArg(L, 2, false) != 0;
    g_game->m_text3d->SetTextEnableFadeForHUD2(s, in);
    return 0;
}

LUA_FUNCTION(SetTextPriority)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 2, 2))
        return 0;
    void *str = lua_toid(L, 1);
    unsigned int nPriority = GetNumberArg(L, 2, false);
    g_game->m_text3d->SetDrawPriority(str, nPriority);
    return 0;
}

LUA_FUNCTION(RemoveText)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    unsigned int text = (unsigned int)lua_toid(L, 1);
    if (text < 0)
        ;
    else
        g_game->m_text3d->RemoveLine2((void *)text);
    return 0;
}

LUA_FUNCTION(AdjustTextLine)
{
    int x, y;
    unsigned int sx;
    y = lua_gettop(L);
    if (!CheckArgs(L, 1, 12))
        return 0;
    sx = (unsigned int)lua_toid(L, 1);
    x = lua_gettop(L);
    int top = 2;
    float n, scale;
    float g, b;
    scale = -1.0f;
    b = -1.0f;
    float sy = -1.0f;
    n = -1.0f;
    float col = -1.0f;
    float sb = -1.0f;
    float sg = -1.0f;
    float text = -1.0f;
    float scol = -1.0f;
    g = -1.0f;
    const char *handle = 0;
    if (x >= top && lua_type(L, top++) != LUA_TNIL) {
        float val = y >= 2 ? (float)GetNumberArg(L, 2, true) : -1.0f;
        scale = val;
    }
    if (x >= top && lua_type(L, top++) != LUA_TNIL) {
        float val = y >= 2 ? (float)GetNumberArg(L, 2, true) : -1.0f;
        b = val;
    }
    if (x >= top && lua_type(L, top++) != LUA_TNIL) {
        float val = y >= 2 ? (float)GetNumberArg(L, 2, true) : -1.0f;
        sy = val;
    }
    if (x >= top && lua_type(L, top++) != LUA_TNIL) {
        float val = y >= 5 ? (float)GetNumberArg(L, 5, true) : -1.0f;
        n = val;
    }
    if (x >= top && lua_type(L, top++) != LUA_TNIL) {
        float val = y >= 6 ? (float)GetNumberArg(L, 6, true) : -1.0f;
        col = val;
    }
    if (x >= top && lua_type(L, top++) != LUA_TNIL) {
        float val = y >= 6 ? (float)GetNumberArg(L, 6, true) : -1.0f;
        sb = val;
    }
    if (x >= top && lua_type(L, top++) != LUA_TNIL) {
        float val = y >= 8 ? (float)GetNumberArg(L, 8, true) : -1.0f;
        sg = val;
    }
    if (x >= top && lua_type(L, top++) != LUA_TNIL) {
        float val = y >= 8 ? (float)GetNumberArg(L, 8, true) : -1.0f;
        text = val;
    }
    if (x >= top && lua_type(L, top++) != LUA_TNIL) {
        float val = y >= 10 ? (float)GetNumberArg(L, 10, true) : -1.0f;
        scol = val;
    }
    if (x >= top && lua_type(L, top++) != LUA_TNIL) {
        float val = y >= 11 ? (float)GetNumberArg(L, 11, true) : -1.0f;
        g = val;
    }
    if (x >= top && lua_type(L, top++) != LUA_TNIL) {
        const char *val = y >= 12 ? GetStringArg(L, 12, true) : 0;
        handle = val;
    }
    if (sx < 0)
        return 0;
    EVec2 r(scale, b);
    EVec2 pos(sy, n);
    Color idx(col, sb, sg, 255.0f);
    Color sr(text, scol, g, 255.0f);
    idx /= 255.0f;
    sr /= 255.0f;
    g_game->m_text3d->AdjustLine2(sx, &r, &pos, &idx, &sr, handle);
    return 0;
}

LUA_FUNCTION(ShowHealth)
{
    g_game->m_hudElements.Show(1, 1);
    return 0;
}

LUA_FUNCTION(HideHUD)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 2))
        return 0;
    bool bHide = GetNumberArg(L, 1, false) != 0;
    bool overlay = n >= 2 ? GetNumberArg(L, 2, true) != 0 : false;
    g_game->m_hudHidden = bHide;
    if (g_game->m_hudHidden)
        g_game->m_hudOverlayHidden = overlay;
    else
        g_game->m_hudOverlayHidden = false;
    return 0;
}

LUA_FUNCTION(CollectiblePickedUp)
{
    int w = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    EScriptObject *i = GetScriptObjectArg(L, 1, false, 0);
    if (!i)
        return 0;
    EScriptVM *f = &g_game->m_scripts;
    EScriptObject *q = GetPlayerEntity()->GetScriptObject();
    char u[300];
    strncpy(u, "saved.", 300);
    strncat(u, g_game->m_levelName, 50);
    u[299] = 0;
    int v;
    if (f->GetScriptTableValueFromFloat(i, "GIOColNum", &v)) {
        if (v == -1) {
            char buf[1024];
            _snprintf(buf, 1024, "GIO Collectible '%s' has not had it's collectible number set", i->GetName());
            buf[1023] = 0;
            return 0;
        }
        RecordFigmentTexture(L, i, v, u);
        strncat(u, ".GIOCollectibles", 50);
        u[299] = 0;
    } else if (f->GetScriptTableValueFromFloat(i, "RegCollectibleNumber", &v)) {
        strncat(u, ".Collectibles", 50);
        u[299] = 0;
    } else {
        DebugName(i->GetName());
        return 0;
    }
    if (!f->SetScriptTableBitfield(q, u, v, true)) {
        f->CheckOrCreateTable(q, u);
        f->SetScriptTableBitfield(q, u, v, true);
    }
    return 0;
}

LUA_FUNCTION(UI_SetNumCollectibles)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 2, 2))
        return 0;
    const char *type = GetStringArg(L, 1, false);
    int cnt = (int)GetNumberArg(L, 2, false);
    if (!_stricmp(type, "arrowhead"))
        g_game->GetArrowheadCounter()->m_count = cnt;
    if (!_stricmp(type, "PSICards"))
        g_game->GetPsiCardCounter()->m_count = cnt;
    return 0;
}

LUA_FUNCTION(UI_AdjustCollectible)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 3, 3))
        return 0;
    const char *type = GetStringArg(L, 1, false);
    int iCount = (int)GetNumberArg(L, 2, false);
    EMeshEntity *curFromVal = GetTriggerArg(L, 3, false);
    if (!curFromVal)
        return 0;
    if (iCount && !_stricmp(type, "arrowhead"))
        g_game->m_hudElements.m_arrowheads->Add(iCount, curFromVal, 0);
    else if (iCount && !_stricmp(type, "PSICards"))
        g_game->m_hudElements.m_psiCards->Add(iCount, curFromVal, 0);
    return 0;
}

LUA_FUNCTION(UI_AddFigment)
{
    int w = lua_gettop(L);
    if (!CheckArgs(L, 7, 7))
        return 0;
    EGameTexture *u = (EGameTexture *)GetResourceArg(L, 1);
    float n = GetNumberArg(L, 2, false);
    float g = GetNumberArg(L, 3, false);
    float f = GetNumberArg(L, 4, false);
    float q = GetNumberArg(L, 5, false);
    float i = GetNumberArg(L, 6, false);
    int v = (int)GetNumberArg(L, 7, false);
    if (u) {
        Color b(f / 255.0, q / 255.0, i / 255.0, 1.0f);
        EVec2 z(n, g);
        ((EHUDElementsExt *)&g_game->m_hudElements)->AddFigment(z, *u->m_data, b, v);
    }
    return 0;
}

LUA_FUNCTION(ShowRecPlayInfo)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    bool show = GetNumberArg(L, 1, false) != 0;
    g_game->GetRecorder()->m_showInfo = show;
    return 0;
}

LUA_FUNCTION(RecordControllerInput)
{
    int w = lua_gettop(L);
    if (!CheckArgs(L, 0, 2))
        return 0;
    const char *v = w >= 1 ? GetStringArg(L, 1, true) : 0;
    if (w == 1) {
        g_game->m_recorder->InitRecord(v, 0);
    } else if (w == 2) {
        const char *u = w >= 2 ? GetStringArg(L, 2, true) : 0;
        char i[256];
        strncpy(i, "workresource\\Levels\\", 255);
        strncat(i, u, 100);
        if (!strchr(i, '.'))
            strncat(i, ".plb", 50);
        i[254] = 0;
        g_game->m_recorder->InitRecord(v, i);
    } else {
        g_game->m_recorder->InitRecord("demo", 0);
    }
    return 0;
}

LUA_FUNCTION(AttractModeRecordInput)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    const char *szLevel = GetStringArg(L, 1, false);
    char path[0x100];
    strncpy(path, "workresource\\Levels\\", 0xff);
    strncat(path, szLevel, 0x32);
    if (!strchr(path, '.'))
        strncat(path, ".plb", 0x32);
    path[0xfe] = 0;
    g_game->m_recorder->Record(path);
    return 0;
}

LUA_FUNCTION(AttractModeRecordInputUseSaveGame)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    const char *name = GetStringArg(L, 1, false);
    g_game->m_recorder->RecordUseSaveGame(name);
    return 0;
}

LUA_FUNCTION(AttractModePlaybackInputUseSaveGame)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    const char *name = GetStringArg(L, 1, false);
    g_game->m_recorder->AttractModePlaybackUseSavedGame(name);
    return 0;
}

LUA_FUNCTION(AttractModePlaybackInput)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    const char *name = GetStringArg(L, 1, false);
    g_game->m_recorder->PlaybackFile(name);
    return 0;
}

LUA_FUNCTION(StopRecordingInput)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 0, 0))
        return 0;
    bool recording = g_game->m_recorder->m_recording;
    if (recording)
        g_game->m_recorder->StopRecording();
    return 0;
}

LUA_FUNCTION(StopPlaybackInput)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 0, 0))
        return 0;
    bool bPlaying = g_game->m_recorder->m_playing;
    if (bPlaying)
        g_game->m_recorder->StopPlayback();
    return 0;
}

LUA_FUNCTION(IsPlaybackDone)
{
    if (lua_gettop(L) < 0 || lua_gettop(L) > 0)
        return 0;
    bool playing = g_game->m_recorder->m_playing;
    int done = !playing;
    lua_pushint(L, done);
    return 0;
}

LUA_FUNCTION(IsPlaybackMode)
{
    if (lua_gettop(L) < 0 || lua_gettop(L) > 0)
        return 0;
    bool playing = g_game->m_recorder->m_playing;
    int mode = playing != 0;
    lua_pushint(L, mode);
    return 0;
}

LUA_FUNCTION(IsRecordMode)
{
    if (lua_gettop(L) < 0 || lua_gettop(L) > 0)
        return 0;
    bool recording = g_game->m_recorder->m_recording;
    int mode = recording != 0;
    lua_pushint(L, mode);
    return 0;
}

LUA_FUNCTION(PlaybackControllerInput)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 0, 1))
        return 0;
    const char *name = n >= 1 ? GetStringArg(L, 1, true) : 0;
    if (name)
        g_game->m_recorder->Playback(name, 0);
    else
        g_game->m_recorder->Playback("Demo", 0);
    return 0;
}

// x1, y1, x2, y2, red, green, blue, seconds to appear, optional width and layer. The colors go from
// 0 to 255. Returns the handle for Remove2DLine.
LUA_FUNCTION(Add2DLine)
{
    int nCount = lua_gettop(L);
    if (!CheckArgs(L, 8, 10))
        return 0;
    float x0 = GetNumberArg(L, 1, false);
    float dY = GetNumberArg(L, 2, false);
    float x1 = GetNumberArg(L, 3, false);
    float fY = GetNumberArg(L, 4, false);
    float r = GetNumberArg(L, 5, false);
    float rG = GetNumberArg(L, 6, false);
    float B = GetNumberArg(L, 7, false);
    float life = GetNumberArg(L, 8, false);
    float lineWidth = nCount >= 9 ? GetNumberArg(L, 9, true) : 1.0f;
    unsigned int cZ = nCount >= 10 ? (unsigned int)GetNumberArg(L, 10, true) : 20;
    ELine2D kL;
    kL.m_from.x = x0;
    kL.m_from.y = dY;
    kL.m_to.x = x1;
    kL.m_to.y = fY;
    kL.m_color.r = r / 255.0;
    kL.m_color.g = rG / 255.0;
    kL.m_color.b = B / 255.0;
    kL.m_color.a = 1.0f;
    kL.m_width = lineWidth;
    kL.m_fadeTime = life * 1000.0;
    kL.m_layer = cZ;
    int iId = g_game->m_lines2d->AddLine(kL);
    lua_pushint(L, iId);
    return 1;
}

LUA_FUNCTION(Remove2DLine)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    void *pLine = lua_toid(L, 1);
    g_game->m_lines2d->RemoveLine(pLine);
    return 0;
}

// x1, y1, x2, y2, red, green, blue, optional width and alpha. The line is drawn for one frame.
// OB-034: returns 1 but does not push a result.
LUA_FUNCTION(Draw2DLine)
{
    int nArgs = lua_gettop(L);
    if (!CheckArgs(L, 7, 9))
        return 0;
    float x1 = GetNumberArg(L, 1, false);
    float inY = GetNumberArg(L, 2, false);
    float fX = GetNumberArg(L, 3, false);
    float theY2 = GetNumberArg(L, 4, false);
    float R = GetNumberArg(L, 5, false);
    float rG = GetNumberArg(L, 6, false);
    float B = GetNumberArg(L, 7, false);
    float scale = nArgs >= 8 ? GetNumberArg(L, 8, true) : 1.0f;
    float a = nArgs >= 9 ? GetNumberArg(L, 9, true) : 255.0f;
    Color curC(R, rG, B, a);
    curC /= 255.0f;
    EVec2 cTo(fX, theY2);
    EVec2 src(x1, inY);
    g_game->m_lines2d->DrawLine(src, cTo, scale, curC, 20);
    return 1;
}

LUA_FUNCTION(AddSprite)
{
    int i = lua_gettop(L);
    if (!CheckArgs(L, 3, 7))
        return 0;
    void **u = (void **)GetResourceArg(L, 1);
    float l = (float)GetNumberArg(L, 2, false);
    float g = (float)GetNumberArg(L, 3, false);
    float q = i >= 4 ? (float)GetNumberArg(L, 4, true) : 0.5f;
    float w = i >= 5 ? (float)GetNumberArg(L, 5, true) : 1.0f;
    float f = i >= 6 ? (float)GetNumberArg(L, 6, true) : 1.0f;
    float k = i >= 7 ? (float)GetNumberArg(L, 7, true) : 0.0f;
    int v = g_game->m_overlay->Display(*u, EVec2(l, g), w, f, q, k, 1.0f, 1.0f, 0, 1, g_white);
    lua_pushid(L, v);
    return 1;
}

LUA_FUNCTION(AddSpriteHandle)
{
    int i = lua_gettop(L);
    if (!CheckArgs(L, 3, 14))
        return 0;
    float bb;
    void **q = (void **)GetResourceArg(L, 1);
    float j, m, o;
    m = (float)GetNumberArg(L, 2, false);
    float r = (float)GetNumberArg(L, 3, false);
    float g = i >= 4 ? (float)GetNumberArg(L, 4, true) : 1.0f;
    float aa = i >= 5 ? (float)GetNumberArg(L, 5, true) : 1.0f;
    float c = i >= 6 ? (float)GetNumberArg(L, 6, true) : 1.0f;
    o = i >= 7 ? (float)GetNumberArg(L, 7, true) : 0.0f;
    bool f = i >= 8 ? (GetNumberArg(L, 8, true) != 0) : 0;
    unsigned int w = i >= 9 ? (unsigned int)GetNumberArg(L, 9, true) : 1;
    float k = i >= 10 ? (float)GetNumberArg(L, 10, true) : 1.0f;
    float u = i >= 11 ? (float)GetNumberArg(L, 11, true) : 1.0f;
    j = i >= 12 ? (float)GetNumberArg(L, 12, true) : 255.0f;
    float l = i >= 13 ? (float)GetNumberArg(L, 13, true) : 255.0f;
    bb = i >= 14 ? (float)GetNumberArg(L, 14, true) : 255.0f;
    Color t(Clamp((float)(j / 255.0), 0.0f, 1.0f),
            Clamp((float)(l / 255.0), 0.0f, 1.0f),
            Clamp((float)(bb / 255.0), 0.0f, 1.0f),
            Clamp(g, 0.0f, 1.0f));
    int v = g_game->m_overlay->Display(*q, EVec2(m, r), aa, c, -1.0f, o, k, u, f, w, t);
    lua_pushid(L, v);
    return 1;
}

LUA_FUNCTION(SpriteAdjust)
{
    int w = lua_gettop(L);
    if (!CheckArgs(L, 1, 12))
        return 0;
    void *i = lua_toid(L, 1);
    int v = lua_gettop(L);
    EOverlaySprite *u = g_game->m_overlay->GetSprite(i);
    if (!u)
        return 0;
    int f = 2;
    if (v >= f && lua_type(L, f++) != LUA_TNIL) {
        float val = w >= 2 ? (float)GetNumberArg(L, 2, true) : u->m_x;
        u->m_x = val;
    }
    if (v >= f && lua_type(L, f++) != LUA_TNIL) {
        float val = w >= 3 ? (float)GetNumberArg(L, 3, true) : u->m_y;
        u->m_y = val;
    }
    if (v >= f && lua_type(L, f++) != LUA_TNIL) {
        float val = w >= 4 ? (float)GetNumberArg(L, 4, true) : u->m_color.a;
        if (val > 1.0)
            val = (float)(val / 255.0);
        u->m_color.a = val;
    }
    if (v >= f && lua_type(L, f++) != LUA_TNIL) {
        float val = w >= 5 ? (float)GetNumberArg(L, 5, true) : u->m_sx;
        u->m_sx = val;
    }
    if (v >= f && lua_type(L, f++) != LUA_TNIL) {
        float val = w >= 6 ? (float)GetNumberArg(L, 6, true) : u->m_sy;
        u->m_sy = val;
    }
    if (v >= f && lua_type(L, f++) != LUA_TNIL) {
        float val = w >= 7 ? (float)GetNumberArg(L, 7, true) : u->m_rot;
        u->m_rot = val;
    }
    if (v >= f && lua_type(L, f++) != LUA_TNIL) {
        float val = w >= 8 ? (float)GetNumberArg(L, 8, true) : u->m_u1;
        u->m_u1 = val;
    }
    if (v >= f && lua_type(L, f++) != LUA_TNIL) {
        float val = w >= 9 ? (float)GetNumberArg(L, 9, true) : u->m_v1;
        u->m_v1 = val;
    }
    if (v >= f && lua_type(L, f++) != LUA_TNIL) {
        float val = w >= 10 ? (float)GetNumberArg(L, 10, true) : (float)(u->m_color.r * 255.0);
        val = (float)(val / 255.0);
        u->m_color.r = Clamp(val, 0.0f, 1.0f);
    }
    if (v >= f && lua_type(L, f++) != LUA_TNIL) {
        float val = w >= 11 ? (float)GetNumberArg(L, 11, true) : (float)(u->m_color.g * 255.0);
        val = (float)(val / 255.0);
        u->m_color.g = Clamp(val, 0.0f, 1.0f);
    }
    if (v >= f && lua_type(L, f++) != LUA_TNIL) {
        float val = w >= 12 ? (float)GetNumberArg(L, 12, true) : (float)(u->m_color.b * 255.0);
        val = (float)(val / 255.0);
        u->m_color.b = Clamp(val, 0.0f, 1.0f);
    }
    return 0;
}

LUA_FUNCTION(SpriteColor)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 5, 5))
        return 0;
    void *sprite = lua_toid(L, 1);
    Color colorNum = GetColorArg(L, 2, false);
    g_game->m_overlay->ColorSprite(sprite, colorNum);
    return 0;
}

LUA_FUNCTION(SpriteFadeOnHUD)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 2, 3))
        return 0;
    void *pSprite = lua_toid(L, 1);
    bool in = GetNumberArg(L, 2, false) != 0;
    int nFrames1 = n >= 3 ? (int)GetNumberArg(L, 3, true) : 0;
    g_game->m_overlay->SetSpriteEnableFadeForHUD(pSprite, in, nFrames1);
    return 0;
}

LUA_FUNCTION(RemoveSprite)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    void *sprite = lua_toid(L, 1);
    g_game->m_overlay->RemoveSprite(sprite);
    return 0;
}

LUA_FUNCTION(CustomAutosave)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    const char *name = GetStringArg(L, 1, false);
    g_game->m_hudElements.CustomAutosave(name);
    return 0;
}

LUA_FUNCTION(Autosave)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 0, 0))
        return 0;
    g_game->m_hudElements.Autosave("Autosave");
    return 0;
}

LUA_FUNCTION(RegisterCollectible)
{
    int w = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    EScriptObject *i = GetScriptObjectArg(L, 1, false, 0);
    if (!i)
        return 0;
    EScriptVM *f = &g_game->m_scripts;
    EScriptObject *q = GetPlayerEntity()->GetScriptObject();
    char u[300];
    strncpy(u, "saved.", 300);
    strncat(u, g_game->m_levelName, 50);
    u[299] = 0;
    int v;
    if (f->GetScriptTableValueFromFloat(i, "GIOColNum", &v)) {
        if (v == -1) {
            char buf[1024];
            _snprintf(buf, 1024, "GIO Collectible '%s' has not had it's collectible number set", i->GetName());
            lua_pushint(L, 0);
            return 1;
        }
        strncat(u, ".GIOCollectibles", 50);
    } else {
        v = g_game->m_regCollectibleCount++;
        f->SetScriptTableValueAsFloat(i, "RegCollectibleNumber", v);
        strncat(u, ".Collectibles", 50);
    }
    if (!f->GetScriptTableBitfield(q, u, v))
        lua_pushint(L, 1);
    else
        lua_pushint(L, 0);
    return 1;
}

LUA_FUNCTION(DialogChoiceAddOatmealTextures)
{
    int v = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    if (lua_type(L, 1) != 4) {
        lua_pushnil(L);
        return 1;
    }
    g_game->m_dialogBubble->ClearOatmealTextures();
    int w = lua_gettop(L);
    int f = lua_getn(L, 1);
    int i = (int)lua_tonumber(L, 1);
    char u[256];
    for (int q = i; q <= f; q++) {
        _snprintf(u, 255, "[%i]", q);
        u[254] = 0;
        lua_pushstring(L, u);
        lua_rawgeti(L, 1, q);
        if (lua_type(L, -1) != 1) {
            const char *g = lua_tostring(L, -1);
            if (g)
                g_game->m_dialogBubble->AddOatmealTexture(g);
        }
        lua_settop(L, -3);
    }
    lua_settop(L, w);
    return 0;
}

LUA_FUNCTION_NOSTACK_TODO(DialogChoiceBubble)

LUA_FUNCTION(DialogChoiceSetLineColor)
{
    int w = lua_gettop(L);
    if (!CheckArgs(L, 4, 4))
        return 0;
    int n = (int)GetNumberArg(L, 1, false);
    float i = GetNumberArg(L, 2, false);
    float v = GetNumberArg(L, 3, false);
    float u = GetNumberArg(L, 4, false);
    if (n > 0)
        n--;
    if (n < 0)
        n = 0;
    i /= 255.0;
    v /= 255.0;
    u /= 255.0;
    if (n < (int)g_game->m_dialogBubble->m_choices.m_count) {
        g_game->m_dialogBubble->m_choices[n].m_hasColor = true;
        g_game->m_dialogBubble->m_choices[n].m_color.Set(i, v, u, 1.0f);
    }
    return 0;
}

LUA_FUNCTION(SetDialogBubbleCurSelection)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    int index = (int)GetNumberArg(L, 1, false);
    g_game->m_dialogBubble->SetSelection(index);
    return 0;
}

LUA_FUNCTION(ExitDialogChoiceBubble)
{
    g_game->m_dialogBubble->Exit(-1);
    return 0;
}

LUA_FUNCTION(SetDialogBubbleFont)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    int font = (int)GetNumberArg(L, 1, false);
    g_game->GetDialogBubble()->m_font = font;
    return 0;
}

LUA_FUNCTION(SetDialogBubbleFontColors)
{
    int v = lua_gettop(L);
    if (!CheckArgs(L, 3, 6))
        return 0;
    float l = (float)GetNumberArg(L, 1, false);
    float w = (float)GetNumberArg(L, 2, false);
    float i = (float)GetNumberArg(L, 3, false);
    float g = v >= 4 ? (float)GetNumberArg(L, 4, true) : 178.0f;
    float u = v >= 5 ? (float)GetNumberArg(L, 5, true) : 226.0f;
    float q = v >= 6 ? (float)GetNumberArg(L, 6, true) : 71.0f;
    Color k(l, w, i, 255.0f);
    k /= 255.0f;
    Color f(g, u, q, 255.0f);
    f /= 255.0f;
    SetDialogFontColors(k, f);
    return 0;
}

LUA_FUNCTION(SetDialogBubbleFontScale)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 2, 2))
        return 0;
    float theText = GetNumberArg(L, 1, false);
    float choices = GetNumberArg(L, 2, false);
    SetDialogFontScale(EVec2(theText, theText), EVec2(choices, choices));
    return 0;
}

LUA_FUNCTION(JournalAddGoal)
{
    int v = lua_gettop(L);
    if (!CheckArgs(L, 1, 5))
        return 0;
    const char *b = GetStringArg(L, 1, false);
    const char *n = v >= 2 ? GetStringArg(L, 2, true) : 0;
    const char *u = v >= 3 ? GetStringArg(L, 3, true) : "No Summary";
    int f = v >= 4 ? (int)GetNumberArg(L, 4, true) : 0;
    int w = v >= 5 ? (int)GetNumberArg(L, 5, true) : 1;
    if (!w)
        return 0;
    int q = (f == 1);
    q |= (w == 1) ? 2 : 0;
    EQuickPage *i = (EQuickPage *)g_game->m_menus->FindMenu("InGameMenu");
    if (i) {
        const char *g = i->GetJournal()->AddGoal(n, b, u, q);
        lua_pushstring(L, g);
        return 1;
    } else {
        return 0;
    }
}

LUA_FUNCTION(JournalCompletedGoal)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    const char *name = GetStringArg(L, 1, false);
    EQuickPage *page = (EQuickPage *)g_game->m_menus->FindMenu("InGameMenu");
    if (page)
        page->GetJournal()->CompletedGoal(name);
    return 0;
}

LUA_FUNCTION(JournalRemoveAllGoals)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 0, 0))
        return 0;
    EQuickPage *page = (EQuickPage *)g_game->m_menus->FindMenu("InGameMenu");
    if (page)
        page->GetJournal()->RemoveAllGoals();
    return 0;
}

LUA_FUNCTION(JournalAddScrapbookItem)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 2, 3))
        return 0;
    const char *szA = GetStringArg(L, 1, false);
    const char *b = GetStringArg(L, 2, false);
    const char *c = n >= 3 ? GetStringArg(L, 3, true) : 0;
    EQuickPage *thePage = (EQuickPage *)g_game->m_menus->FindMenu("InGameMenu");
    if (thePage) {
        EScrapbook *book = thePage->m_scrapbook;
        if (book)
            book->AddScrapbookItem(b, szA, c);
    }
    return 0;
}

LUA_FUNCTION(JournalAddEmoBagItem)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 2, 3))
        return 0;
    const char *szA = GetStringArg(L, 1, false);
    const char *b = GetStringArg(L, 2, false);
    const char *c = n >= 3 ? GetStringArg(L, 3, true) : 0;
    EQuickPage *thePage = (EQuickPage *)g_game->m_menus->FindMenu("InGameMenu");
    if (thePage) {
        EScrapbook *book = thePage->m_scrapbook;
        if (book)
            book->AddEmoBagItem(b, szA, c);
    }
    return 0;
}

LUA_FUNCTION(JournalAddMovie)
{
    int v = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    const char *i = GetStringArg(L, 1, false);
    EQuickPage *w = (EQuickPage *)g_game->m_menus->FindMenu("InGameMenu");
    if (w) {
        EScrapbook *f = w->m_scrapbook;
        char u[500];
        strncpy(u, i, 500);
        u[499] = 0;
        _strlwr(u);
        char q[20];
        if (strstr(u, "intro") || strstr(u, "slac")) {
            strncpy(q, "CA", 20);
        } else {
            char *g = strrchr(u, '/');
            if (!g)
                g = strrchr(u, '/');
            if (!g)
                g = u;
            if (g) {
                g++;
                q[0] = *g;
                g++;
                q[1] = *g;
                q[2] = 0;
            }
            _strupr(q);
        }
        if (f)
            f->AddMovie(i, q);
    }
    return 0;
}

LUA_FUNCTION(RegisterScrapbookEnvelope)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 3, 3))
        return 0;
    const char *fAngle = GetStringArg(L, 1, false);
    const char *b = GetStringArg(L, 2, false);
    const char *c = GetStringArg(L, 3, false);
    EQuickPage *pPageArg = (EQuickPage *)g_game->m_menus->FindMenu("InGameMenu");
    if (pPageArg) {
        EScrapbook *pBookCur = pPageArg->m_scrapbook;
        if (pBookCur)
            pBookCur->RegisterEnvelope(fAngle, b, c);
    }
    return 0;
}

LUA_FUNCTION(ShowQuickPickMenu)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 0, 1))
        return 0;
    bool show = n >= 1 ? GetNumberArg(L, 1, true) != 0 : true;
    if (show)
        g_game->m_menus->ShowQuickMenu(0);
    else
        g_game->GetMenus()->HideQuickPickMenu();
    return 0;
}

LUA_FUNCTION(ShowJournal)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    int page = (int)GetNumberArg(L, 1, false);
    if (g_game->m_journalEnabled && !GetScriptManager()->IsBusy()) {
        EQuickPage *menu = (EQuickPage *)g_game->m_menus->FindMenu("InGameMenu");
        if (menu) {
            menu->Open(1);
            g_game->m_menus->ToggleInGameMenu();
        }
    }
    return 0;
}

LUA_FUNCTION(ExitJournal)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 0, 0))
        return 0;
    g_game->m_menus->ExitJournal();
    return 0;
}

LUA_FUNCTION(JournalAddGameMenuItem)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 2, 2))
        return 0;
    const char *name = GetStringArg(L, 1, false);
    const char *szCommand1 = GetStringArg(L, 2, false);
    EQuickPage *pPage = (EQuickPage *)g_game->m_menus->FindMenu("InGameMenu");
    if (pPage) {
        EGameMenuList *pList2 = pPage->m_gameMenu;
        if (pList2)
            pList2->Add(name, szCommand1);
    }
    return 0;
}

LUA_FUNCTION(JournalRemoveGameMenuItem)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 0, 0))
        return 0;
    EQuickPage *page = (EQuickPage *)g_game->m_menus->FindMenu("InGameMenu");
    if (page) {
        EGameMenuList *list = page->m_gameMenu;
        if (list)
            list->Remove();
    }
    return 0;
}

void EQuickPage::ClearMenuItems() // 0x00641450
{
    m_items->Clear();
    memset(m_text, 0, 100);
    m_selected = 0;
}

void EQuickPage::DisableInitFade() // 0x00641650
{
    m_showAll = 1;
}

void EUIMenu_653c00::ShowQuickMenu(bool all) // 0x00653c00
{
    m_state = 2;
    g_game->KillRumble();
    g_game->m_sound->PauseNonMenu();
    m_quickPickAll = all;
    if (!all)
        m_quickPickPage->InitQuickMenu();
    else
        m_quickPickPage->DisableInitFade();
}

bool EProfileControlHandler::IsCamWaypointDone() // 0x005447c0
{
    bool animating = false;
    if (g_game->GetCamera()->GetTime() >= m_animStartTime)
        animating = true;
    return animating;
}

void EProfileControlHandler::SetReadyForInput(bool done) // 0x00544ff0
{
    if (done && m_animProgress >= 1.0)
        m_animTime = 0.0f;
    m_animDone = done;
    m_currentBunk = m_targetBunk;
}

LUA_FUNCTION(BunkhouseUIAnimComplete)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 0, 1))
        return 0;
    int val = n >= 1 ? (int)GetNumberArg(L, 1, true) : 1;
    unsigned char done = val == 1;
    if (done) {
        if (g_game->m_bunkhouse->IsCamWaypointDone())
            g_game->m_bunkhouse->SetReadyForInput(1);
    } else {
        g_game->m_bunkhouse->SetReadyForInput(0);
    }
    return 0;
}

LUA_FUNCTION(BunkhouseUIShowKeyboardUI)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 0, 1))
        return 0;
    int amount = n >= 1 ? (int)GetNumberArg(L, 1, true) : 1;
    unsigned char show = amount == 1;
    g_game->m_bunkhouse->m_showKeyboard = show;
    return 0;
}

LUA_FUNCTION(BunkhouseUIPauseControls)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 0, 1))
        return 0;
    int val = n >= 1 ? (int)GetNumberArg(L, 1, true) : 1;
    unsigned char pause = val == 1;
    g_game->GetBunkhouse()->m_pauseControls = pause;
    return 0;
}

LUA_FUNCTION(BunkhouseUIGetBunkDisplayName)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    int index = (int)GetNumberArg(L, 1, false);
    const char *szName = g_game->m_bunkhouse->GetBunkDisplayName(index - 1);
    lua_pushstring(L, szName);
    return 1;
}

LUA_FUNCTION(InitKeypad)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 3))
        return 0;
    const char *name = GetStringArg(L, 1, false);
    EScriptObject *listenerVal = n >= 2 ? GetScriptObjectArg(L, 2, false, false) : 0;
    bool flag = n >= 3 ? GetNumberArg(L, 3, true) != 0 : true;
    EHUDElements *pHudVal = &g_game->m_hudElements;
    pHudVal->m_keypad->Init(name, flag, listenerVal);
    return 0;
}

LUA_FUNCTION(ExitKeypad)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 0, 0))
        return 0;
    int code = 0;
    EHUDElements *hud = &g_game->m_hudElements;
    hud->m_keypad->Exit();
    return 0;
}

LUA_FUNCTION(KeypadAddNumber)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    int nNumber3 = (int)GetNumberArg(L, 1, false);
    EHUDElements *hud = &g_game->m_hudElements;
    hud->m_keypad->AddNumber(nNumber3);
    return 0;
}

LUA_FUNCTION(AddPolishedMenuTitle)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    const char *szTitle = GetStringArg(L, 1, false);
    EQuickPage *page = (EQuickPage *)g_game->m_menus->FindMenu("OfficialLevelMenu");
    if (!page)
        return 0;
    int nId = page->AddTitle(szTitle);
    lua_pushint(L, nId);
    return 1;
}

LUA_FUNCTION(AddLevelsToPolishedMenu)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 3, 3))
        return 0;
    int total = (int)GetNumberArg(L, 1, false);
    const char *szA = GetStringArg(L, 2, false);
    const char *enable = GetStringArg(L, 3, false);
    EQuickPage *page = (EQuickPage *)g_game->m_menus->FindMenu("OfficialLevelMenu");
    if (!page)
        return 0;
    page->AddLevels(total, szA, enable);
    return 0;
}

LUA_FUNCTION(AddQuickMenuItem)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 2, 2))
        return 0;
    const char *szName = GetStringArg(L, 1, false);
    const char *szCommand2 = GetStringArg(L, 2, false);
    EQuickPage *page = (EQuickPage *)g_game->m_menus->FindMenu("QuickMenu");
    if (!page)
        return 0;
    page->AddItem(szName, szCommand2);
    return 0;
}

LUA_FUNCTION(ClearAllQuickMenuItems)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    EQuickPage *page = (EQuickPage *)g_game->m_menus->FindMenu("QuickMenu");
    if (!page)
        return 0;
    page->ClearMenuItems();
    return 0;
}

LUA_FUNCTION(SetQuickMenuTextColor)
{
    int w = lua_gettop(L);
    if (!CheckArgs(L, 3, 3))
        return 0;
    EQuickPage *v = (EQuickPage *)g_game->m_menus->FindMenu("QuickMenu");
    if (!v)
        return 0;
    float u = GetNumberArg(L, 1, false);
    float n = GetNumberArg(L, 2, false);
    float i = GetNumberArg(L, 3, false);
    Color f(u / 255.0, n / 255.0, i / 255.0, 1.0f);
    v->SetTextColor(f);
    return 0;
}

LUA_FUNCTION(SetQuickMenuFont)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    EQuickPage *page = (EQuickPage *)g_game->m_menus->FindMenu("QuickMenu");
    if (!page)
        return 0;
    int font = (int)GetNumberArg(L, 1, false);
    if (font > 4 || font < 1)
        font = 1;
    page->m_font = font;
    return 0;
}

LUA_FUNCTION(AddTutorialBox)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 5))
        return 0;
    const char *b = GetStringArg(L, 1, false);
    EGameTexture *q = n >= 2 ? (EGameTexture *)GetResourceArg(L, 2) : 0;
    const char *i = n >= 3 ? GetStringArg(L, 3, true) : 0;
    const char *v = n >= 4 ? GetStringArg(L, 4, true) : 0;
    EScriptObject *g = n >= 5 ? GetScriptObjectArg(L, 5, false, false) : 0;
    if (g_game->m_recorder->IsPlaying() || g_game->m_recorder->IsRecording())
        return 0;
    if (!b) {
        lua_pushid(L, -1);
        return 1;
    }
    void *u = q ? *q->m_data : 0;
    int w = ((ETutorialBoxMgr *)g_game->m_88dc)->AddTutorialBox(b, u, i, v, g);
    lua_pushid(L, w);
    return 1;
}

LUA_FUNCTION(InitMap)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    const char *name = GetStringArg(L, 1, false);
    g_game->m_menus->InitMap(name);
    return 0;
}

LUA_FUNCTION(ShowMap)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 0, 0))
        return 0;
    g_game->m_menus->ShowMap();
    return 0;
}

LUA_FUNCTION(AddMapLabel)
{
    int w = lua_gettop(L);
    if (!CheckArgs(L, 1, 6))
        return 0;
    float q = w >= 2 ? (float)GetNumberArg(L, 2, true) : 231.0f;
    float k = w >= 3 ? (float)GetNumberArg(L, 3, true) : 203.0f;
    float i = w >= 4 ? (float)GetNumberArg(L, 4, true) : 0.0f;
    float u = w >= 5 ? (float)GetNumberArg(L, 5, true) : 255.0f;
    float f = w >= 6 ? (float)GetNumberArg(L, 6, true) : 30.0f;
    EVec3 v;
    v.z = 0.0f;
    v.y = 0.0f;
    v.x = 0.0f;
    const char *r = 0;
    const void *l = lua_topointer(L, 1);
    if (!l)
        return 0;
    EScriptObject *g = GetScriptObjectArg(L, (int)l, false, false);
    if (g) {
        v = g->m_entity->GetPosition();
        g->GetStringField("label", &r);
    } else {
        return 0;
    }
    v /= 100.0f;
    g_game->m_menus->AddMapLabel(v, r, Color((float)(q / 255.0), (float)(k / 255.0), (float)(i / 255.0), (float)(u / 255.0)), f);
    return 0;
}

LUA_FUNCTION(CollectibleToJournalDisplay)
{
    int w = lua_gettop(L);
    if (!CheckArgs(L, 6, 6))
        return 0;
    EGameTexture *v = (EGameTexture *)GetResourceArg(L, 1);
    const char *q = GetStringArg(L, 2, false);
    float f = GetNumberArg(L, 3, false);
    float b = GetNumberArg(L, 4, false);
    float i = GetNumberArg(L, 5, false);
    float u = GetNumberArg(L, 6, false);
    EVec2 k(i, u);
    EVec2 l(f, b);
    ((EHUDElementsExt *)&g_game->m_hudElements)->AddJournalCollectible(q, *v->m_data, l, k);
    g_game->m_hudElements.m_cheering->SetCollectibleAlpha(500.0f, 1, 0.0f);
    return 0;
}

LUA_FUNCTION(HUDRankup)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 3, 3))
        return 0;
    float val = GetNumberArg(L, 1, false);
    float fY = GetNumberArg(L, 2, false);
    int nRank = (int)GetNumberArg(L, 3, false);
    g_game->m_hudElements.m_rank->Rankup(EVec2(val, fY), nRank);
    return 0;
}

LUA_FUNCTION(ActivateBunkControlHandler)
{
    g_game->SetControlHandler(12, 0);
    return 0;
}

LUA_FUNCTION(DeactivateBunkControlHandler)
{
    g_game->m_bunkhouse->Deactivate();
    g_game->SetControlHandler(0, 0);
    return 0;
}

LUA_FUNCTION(ActivateMainMenuControlHandler)
{
    g_game->SetControlHandler(18, 0);
    return 0;
}

LUA_FUNCTION(DeactivateMainMenuControlHandler)
{
    g_game->m_mainMenu->Deactivate();
    g_game->SetControlHandler(0, 0);
    return 0;
}

LUA_FUNCTION(ActivateFigmentControlHandler)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 0, 0))
        return 0;
    g_game->SetUIControlHandler(19);
    return 0;
}

LUA_FUNCTION(ActivateSlideshowControlHandler)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 3, 3))
        return 0;
    const char *name = GetStringArg(L, 1, false);
    int c = (int)GetNumberArg(L, 2, false);
    const char *music = GetStringArg(L, 3, false);
    g_game->SetUIControlHandler(17);
    g_game->m_slideshow->Start(name, c, music);
    return 0;
}

LUA_FUNCTION(DeactivateSlideshowControlHandler)
{
    g_game->SetUIControlHandler(-1);
    return 0;
}

LUA_FUNCTION(InitPlayerMood)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 2))
        return 0;
    if (n == 2) {
        float mood = GetNumberArg(L, 1, false);
        float time = n >= 2 ? GetNumberArg(L, 2, true) : 0.0f;
    } else if (lua_gettop(L) == 1) {
        float mood = GetNumberArg(L, 1, false);
    }
    return 0;
}

LUA_FUNCTION(GetPlayerMaxMood)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 0, 0))
        return 0;
    lua_pushint(L, 0);
    return 1;
}

LUA_FUNCTION(SetPlayerMaxMood)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    float mood = GetNumberArg(L, 1, false);
    return 0;
}

LUA_FUNCTION(AdjustPlayerMood)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    float mood = GetNumberArg(L, 1, false);
    return 0;
}

LUA_FUNCTION(GetPlayerMood)
{
    lua_pushint(L, 0);
    return 1;
}

LUA_FUNCTION(SetCamInvertPitch)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 0, 1))
        return 0;
    bool invert = n >= 1 ? GetNumberArg(L, 1, true) != 0 : false;
    EProfile *pProfile = g_game->GetSave()->GetCurrentProfile();
    if (!pProfile)
        return 0;
    pProfile->SetOption(g_profileOptionNames[1], &invert, false);
    pProfile->Save();
    return 0;
}

LUA_FUNCTION(SetCamInvertYaw)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 0, 1))
        return 0;
    bool invert = n >= 1 ? GetNumberArg(L, 1, true) != 0 : false;
    EProfile *pProfile = g_game->GetSave()->GetCurrentProfile();
    if (!pProfile)
        return 0;
    pProfile->SetOption(g_profileOptionNames[0], &invert, false);
    pProfile->Save();
    return 0;
}

LUA_FUNCTION(SetCamFirstPersonInvertPitch)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 0, 1))
        return 0;
    bool invert = n >= 1 ? GetNumberArg(L, 1, true) != 0 : false;
    EProfile *pProfile = g_game->GetSave()->GetCurrentProfile();
    if (!pProfile)
        return 0;
    pProfile->SetOption(g_profileOptionNames[2], &invert, false);
    pProfile->Save();
    return 0;
}

LUA_FUNCTION(RankupCheerNoPower)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 3, 3))
        return 0;
    float val = GetNumberArg(L, 1, false);
    float fY = GetNumberArg(L, 2, false);
    const char *s = GetStringArg(L, 3, false);
    g_game->m_hudElements.m_rankupCheer->InitCheeringNoPower(EVec2(val, fY), s);
    return 0;
}

LUA_FUNCTION(IsRankupCheerDone)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 0, 0))
        return 0;
    bool done = g_game->m_hudElements.m_rankupCheer->IsDone();
    if (done)
        lua_pushnumber(L, 1.0f);
    else
        lua_pushnumber(L, 0.0f);
    return 1;
}

LUA_FUNCTION(RankupCheerNewPower)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 4, 4))
        return 0;
    float val = GetNumberArg(L, 1, false);
    float fY = GetNumberArg(L, 2, false);
    const char *s = GetStringArg(L, 3, false);
    EGameTexture *pTex2 = (EGameTexture *)GetResourceArg(L, 4);
    g_game->m_hudElements.m_cheering->InitCheeringNewPower(EVec2(val, fY), s, *pTex2->m_data);
    return 0;
}

LUA_FUNCTION(RemoveRankupCheer)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 0, 0))
        return 0;
    g_game->m_hudElements.m_cheering->RemoveCheering();
    return 0;
}

LUA_FUNCTION(DrawMainMenuText)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    int index = (int)GetNumberArg(L, 1, false);
    index--;
    g_game->m_mainMenu->DrawText(index);
    return 0;
}

LUA_FUNCTION(HideMainMenuText)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    int index = (int)GetNumberArg(L, 1, false);
    index--;
    g_game->m_mainMenu->HideText(index);
    return 0;
}

LUA_FUNCTION(ShowHUDCollectible)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 2, 2))
        return 0;
    int nType2 = (int)GetNumberArg(L, 1, false);
    bool show = GetNumberArg(L, 2, false) != 0;
    if (nType2 == 1)
        g_game->m_hudElements.m_rank->Show(show);
    else if (nType2 == 2)
        g_game->m_hudElements.m_arrowheads->Show(show);
    return 0;
}

LUA_FUNCTION(IsSubtitlesEnabled)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 0, 0))
        return 0;
    int on = g_game->m_subtitles != 0;
    lua_pushint(L, on);
    return 1;
}

LUA_FUNCTION(MainMenuProcessSelection)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    int index = (int)GetNumberArg(L, 1, false);
    g_game->m_mainMenu->ProcessSelection(index - 1);
    return 0;
}

LUA_FUNCTION(PauseMenuControlHandler)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    bool pause = GetNumberArg(L, 1, false) != 0;
    g_game->m_mainMenu->m_pauseControlHandler = pause;
    return 0;
}

LUA_FUNCTION(ShowMainMenuText)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    bool show = GetNumberArg(L, 1, false) != 0;
    g_game->GetMainMenu()->m_showText = show;
    return 0;
}

LUA_FUNCTION(ShowScavengerHuntSheet)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    bool show = GetNumberArg(L, 1, false) != 0;
    if (!g_game->m_e5)
        g_game->m_menus->GetScavengerSheet()->Show(show);
    return 0;
}

LUA_FUNCTION(ClearRazTable)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 0, 0))
        return 0;
    g_game->GetSave()->ClearRazTable();
    g_game->m_hudElements.m_rankupCheer->RemoveCheering();
    g_game->m_hudElements.m_cheering->RemoveCheering();
    return 0;
}

LUA_FUNCTION(AddCompletedGoalDisplay)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 2))
        return 0;
    const char *name = GetStringArg(L, 1, false);
    const char *pGoal = n >= 2 ? GetStringArg(L, 2, true) : 0;
    if (!g_game->m_goalDisplay)
        return 0;
    g_game->m_hudElements.AddCompletedGoal(name);
    if (pGoal) {
        EQuickPage *page = (EQuickPage *)g_game->m_menus->FindMenu("InGameMenu");
        if (page)
            page->GetJournal()->CompletedGoal(pGoal);
    }
    return 0;
}

LUA_FUNCTION(AddNewGoalDisplay)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    const char *name = GetStringArg(L, 1, false);
    if (g_game->m_goalDisplay)
        g_game->m_hudElements.AddNewGoal(name);
    return 0;
}

LUA_FUNCTION(IsNewGoalDisplayDone)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 0, 0))
        return 0;
    if (!g_game->m_goalDisplay)
        lua_pushnumber(L, 1.0f);
    else if (g_game->m_hudElements.IsNewGoalDone())
        lua_pushnumber(L, 1.0f);
    else
        lua_pushnumber(L, 0.0f);
    return 1;
}

LUA_FUNCTION(IsCompletedGoalDisplayDone)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 0, 0))
        return 0;
    if (!g_game->m_goalDisplay)
        lua_pushnumber(L, 1.0f);
    else if (g_game->m_hudElements.IsCompletedGoalDone())
        lua_pushint(L, 1);
    else
        lua_pushint(L, 0);
    return 1;
}

LUA_FUNCTION(DoesContinueExist)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 0, 0))
        return 0;
    bool exists = g_game->m_save->m_continueExists;
    if (exists)
        lua_pushint(L, 1);
    else
        lua_pushint(L, 0);
    return 1;
}

LUA_FUNCTION(DoesAnyGameProfileExist)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 0, 0))
        return 0;
    bool exists = g_game->m_save->m_anyProfile;
    if (exists)
        lua_pushint(L, 1);
    else
        lua_pushint(L, 0);
    return 1;
}

LUA_FUNCTION(AddCreditsTextToMesh)
{
    int u = lua_gettop(L);
    if (!CheckArgs(L, 2, 11))
        return 0;
    const char *l = GetStringArg(L, 1, false);
    const char *f = GetStringArg(L, 2, false);
    EMeshEntity *q = u >= 3 ? GetTriggerArg(L, 3, true) : 0;
    float t = u >= 4 ? (float)GetNumberArg(L, 4, true) : 1.0f;
    float i = u >= 5 ? (float)GetNumberArg(L, 5, true) : 1.0f;
    float g = u >= 6 ? (float)GetNumberArg(L, 6, true) : 1.0f;
    float c = u >= 7 ? (float)GetNumberArg(L, 7, true) : 1.0f;
    float k = u >= 8 ? (float)GetNumberArg(L, 8, true) : 40.0f;
    float v = u >= 9 ? (float)GetNumberArg(L, 9, true) : 40.0f;
    float w = u >= 10 ? (float)GetNumberArg(L, 10, true) : 500.0f;
    int o = u >= 11 ? (int)GetNumberArg(L, 11, true) : -1;
    if (!q)
        return 0;
    int r = g_game->m_mainMenu->AddCreditsTextToMesh(l, f, EVec2(g, c), EVec2(t, t), v, k, q, w, o);
    lua_pushnumber(L, (float)r);
    return 1;
}

LUA_FUNCTION(SetCreditsText)
{
    int u = lua_gettop(L);
    if (!CheckArgs(L, 3, 11))
        return 0;
    const char *k = GetStringArg(L, 1, false);
    const char *f = GetStringArg(L, 2, false);
    int l = (int)GetNumberArg(L, 3, false);
    float t = u >= 4 ? (float)GetNumberArg(L, 4, true) : 1.0f;
    float i = u >= 5 ? (float)GetNumberArg(L, 5, true) : 1.0f;
    float q = u >= 6 ? (float)GetNumberArg(L, 6, true) : 1.0f;
    float c = u >= 7 ? (float)GetNumberArg(L, 7, true) : 1.0f;
    float g = u >= 8 ? (float)GetNumberArg(L, 8, true) : 40.0f;
    float v = u >= 9 ? (float)GetNumberArg(L, 9, true) : 40.0f;
    float w = u >= 10 ? (float)GetNumberArg(L, 10, true) : 500.0f;
    int o = u >= 11 ? (int)GetNumberArg(L, 11, true) : -1;
    int r = g_game->m_mainMenu->SetCreditsText(k, f, l, EVec2(t, i), g, EVec2(q, c), v, w, o);
    lua_pushnumber(L, (float)r);
    return 1;
}

LUA_FUNCTION(PurgeCreditsText)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 0, 0))
        return 0;
    g_game->m_mainMenu->PurgeCredits();
    return 0;
}

LUA_FUNCTION(IsMainMenuStartPressed)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 0, 0))
        return 0;
    EMainMenuPage *page = g_game->m_menus->m_mainPage;
    if (page->m_startPressed)
        lua_pushint(L, 1);
    else
        lua_pushint(L, 0);
    return 1;
}

LUA_FUNCTION_TODO(GetStringDims)

LUA_FUNCTION(AddEndingCredits)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 2, 2))
        return 0;
    const char *fAngle = GetStringArg(L, 1, false);
    const char *b = GetStringArg(L, 2, false);
    g_game->GetCredits()->Add(fAngle, b);
    return 0;
}

LUA_FUNCTION(InitEndingCredits)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 0, 0))
        return 0;
    g_game->GetCredits()->Init(1);
    return 0;
}

LUA_FUNCTION(IsEndCreditsDone)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 0, 0))
        return 0;
    int done = g_game->GetCredits()->IsDone() != 0;
    lua_pushint(L, done);
    return 1;
}

LUA_FUNCTION(IsPCBuild)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 0, 0))
        return 0;
    lua_pushint(L, 1);
    return 1;
}

LUA_FUNCTION(StopEndingCredits)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 0, 0))
        return 0;
    g_game->GetCredits()->Stop();
    return 0;
}

LUA_FUNCTION(ShowDemoEndScreen)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    bool show = GetNumberArg(L, 1, false) != 0;
    g_game->m_hudElements.ShowDemoEnd(show, 0);
    return 0;
}

LUA_FUNCTION(AddFontTexturedMesh)
{
    int v = lua_gettop(L);
    if (!CheckArgs(L, 2, 9))
        return 0;
    EMeshEntity *u = GetTriggerArg(L, 1, false);
    if (!u)
        return 0;
    const char *l = GetStringArg(L, 2, false);
    float f = v >= 3 ? (float)GetNumberArg(L, 3, true) : 255.0f;
    float k = v >= 4 ? (float)GetNumberArg(L, 4, true) : 255.0f;
    float i = v >= 5 ? (float)GetNumberArg(L, 5, true) : 255.0f;
    float w = v >= 6 ? (float)GetNumberArg(L, 6, true) : 0.95f;
    float c = v >= 7 ? (float)GetNumberArg(L, 7, true) : 0.95f;
    float t = v >= 8 ? (float)GetNumberArg(L, 8, true) : 600.0f;
    float g = v >= 9 ? (float)GetNumberArg(L, 9, true) : 240.0f;
    Color q(f, k, i, 255.0f);
    q /= 255.0f;
    g_game->AddProceduralTextOnMeshEntity(u, l, q, EVec2(w, c), t, g);
    return 0;
}

LUA_FUNCTION(RemoveAllFontTexturedMeshes)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 0, 0))
        return 0;
    g_game->RemoveAllFontTexturedMeshes();
    return 0;
}

LUA_FUNCTION(GetCurrentProfileName)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 0, 0))
        return 0;
    const char *name = g_game->GetSave()->GetCurrentProfileName();
    lua_pushstring(L, name);
    return 1;
}

LUA_FUNCTION(GetGameTimePlayedSecs)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 0, 0))
        return 0;
    float secs = g_game->GetPlayedTimeSecs();
    lua_pushnumber(L, secs);
    return 1;
}

LUA_FUNCTION(GetCollectedFigmentCount)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 0, 0))
        return 0;
    int num = g_game->m_menus->GetScavengerSheet()->GetCollectedFigmentCount();
    lua_pushnumber(L, num);
    return 1;
}

LUA_FUNCTION(IsExitFromJournal)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 0, 0))
        return 0;
    int exitFromJournal = g_game->m_menus->GetScavengerSheet()->m_exitFromJournal != 0;
    lua_pushnumber(L, exitFromJournal);
    return 1;
}

LUA_FUNCTION(GetLanguage)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 0, 0))
        return 0;
    switch (g_game->GetLanguage()) {
    case 1:
        lua_pushnumber(L, 2.0f);
        break;
    case 2:
        lua_pushnumber(L, 3.0f);
        break;
    default:
        lua_pushnumber(L, 1.0f);
        break;
    }
    return 1;
}
