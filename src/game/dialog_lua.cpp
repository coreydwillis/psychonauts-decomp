// Script functions, file name made up.

#include <stdio.h>
#include <string.h>

#include "lines2d.h"
#include "engine.h"
#include "luafunc.h"
#include "classes.h"

struct EDialogChoice {
    char pad0[0x0c];
    Color m_color;                  // 0x0c
    bool m_hasColor;                // 0x1c
    char pad1d[3];
};

struct EDialogBubble {
    void SetSelection(int index);
    void Exit(int choice);

    char pad0[0x230];
    TArray<EDialogChoice> m_choices;// 0x230
    char pad23c[0x268 - 0x23c];
    int m_selection;                // 0x268, zero based
    char pad26c[0x2cc - 0x26c];
    int m_font;                     // 0x2cc
    Vector2 m_textScale;            // 0x2d0
    Vector2 m_choiceScale;          // 0x2d8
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

inline void SetDialogFontScale(Vector2 text, Vector2 choices)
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
};

struct EGameMenuList {
    void Add(const char *name, const char *command);
    void Remove();
};

struct EGameMenuItems {
    void Clear();                   // 0x0064ac30, provisional name
};

struct EGameMenuPage {
    EJournal *GetJournal() { return m_journal; }
    void Open(int flags);
    int AddTitle(const char *title);
    void AddLevels(int count, const char *a, const char *b);
    void AddItem(const char *name, const char *command);
    void Clear();
    void ShowAll();                 // provisional name
    void ShowAvailable();           // 0x00641670, provisional name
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
    void AddFigment(Vector2 pos, void *tex, Color color, int count); // 0x0061a750
};

struct EJournalCollectibleHUD {
    void Add(const char *name, void *tex, Vector2 from, Vector2 to, float time); // 0x00622700
};

struct EHUDElementsExt : EHUDElements {
    void AddFigment(Vector2 pos, void *tex, Color color, int count)
    {
        ((EFigmentHUD *)m_rank)->AddFigment(pos, tex, color, count);
    }
    void AddJournalCollectible(const char *name, void *tex, Vector2 from, Vector2 to)
    {
        ((EJournalCollectibleHUD *)*(void **)&pad18[0])->Add(name, tex, from, to, 4300.0f);
    }
};

struct ETutorialBoxMgr {
    int AddTutorialBox(const char *text, void *tex, const char *a3, const char *a4, EScriptObject *obj); // 0x0066d940
};

struct EBunkhouseUI {
    virtual void Vf00();
    virtual void Vf04();
    virtual void Vf08();
    virtual void Vf0c();
    virtual void Vf10();
    virtual void Deactivate();      // 0x14
    bool IsAnimating();
    void AnimComplete(bool done);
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
    void PurgeCredits();

    char pad4[0x2d4 - 4];
    bool m_pauseControlHandler;     // 0x2d4
    char pad2d5[0x2e0 - 0x2d5];
    bool m_showText;                // 0x2e0
};

struct ESlideshow {
    void Start(const char *name, int count, const char *a);
};

struct ECheer {
    bool IsDone() { return m_4 == 0 || m_0 == 0; }
    void Set(float time, int show, float delay);
    void NoPower(Vector2 pos, const char *text);
    void NewPower(Vector2 pos, const char *text, void *tex);
    void Remove();
    void Start(Vector2 pos);        // provisional name, 0x00671c50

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

void ECheer::Remove()
{
    m_0 = 0;
}

void ECheer::NoPower(Vector2 pos, const char *text) // 0x00671e20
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
void ECheer::NewPower(Vector2 pos, const char *text, void *tex) // 0x00671e90
{
    m_0 = 2;
    m_icon = tex;
    strncpy(m_text, g_game->GetLocalizedText("/GLZF027TO/"), 0xff);
    m_text[sizeof(m_text) - 1] = 0;
    Start(pos);
}

static const float kCheerDefaultTime = 100.0f;

void ECheer::Set(float time, int show, float delay) // 0x006722e0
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
static const Vector2 CONST_VEC2(32.0f, 325.0f);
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
    Vector3 m_offset;               // 0x104
    Vector3 m_scale;                // 0x110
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

struct EText3DManager {
    EText3D *Find(void *text);
    void AttachToBone(void *text, EMeshEntity *ent, const char *bone);
    void Remove3(void *text);
    void FadeOnHUD(void *text, bool in);
    void SetPriority(void *text, unsigned int priority);
    void Remove(void *text);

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

void EText3DManager::Remove(void *text) // 0x00559fa0
{
    if ((int)(size_t)text == -1)
        return;
    EHUDText *t = m_hudTexts->ElementTryToGet(m_hudTextIds[(int)(size_t)text]);
    if (!t)
        return;
    t->m_removed = 1;
    t->m_fade = 0.0f;
}

void EText3DManager::AttachToBone(void *text, EMeshEntity *ent, const char *bone) // 0x0055a000
{
    EText3D *t = m_texts->ElementTryToGet((unsigned int)(size_t)text);
    if (!t || !ent || !bone)
        return;
    t->m_entity = ent;
    strncpy(t->m_bone, bone, 0x80);
    t->m_bone[sizeof(t->m_bone) - 1] = 0;
}

void EText3DManager::Remove3(void *text) // 0x0055a340
{
    EText3D *t = m_texts->ElementTryToGet((unsigned int)(size_t)text);
    if (!t)
        return;
    m_texts->ElementDelete(t);
}

EText3D *EText3DManager::Find(void *text) // 0x0055a210
{
    EText3D *t = m_texts->ElementTryToGet((unsigned int)(size_t)text);
    return t;
}

void EText3DManager::SetPriority(void *text, unsigned int priority) // 0x00559d60
{
    EHUDText *t = m_hudTexts->ElementTryToGet(m_hudTextIds[(int)(size_t)text]);
    if (!t)
        return;
    t->m_priority = priority;
}

void EText3DManager::FadeOnHUD(void *text, bool in) // 0x00559da0
{
    EHUDText *t = m_hudTexts->ElementTryToGet(m_hudTextIds[(int)(size_t)text]);
    if (!t)
        return;
    t->m_fadeOnHUD = in;
}

struct EHUDCounter {
    void Add(int count, EMeshEntity *from, int flags);
    void Show(bool show);
    void Rankup(Vector2 pos, int rank);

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
    Vector2 m_rankupPos;            // 0x1fc
    bool m_rankupDone;              // 0x204
    char pad205[0x20c - 0x205];
    int m_rank;                     // 0x20c
};

static const float kRankupFadeTime = 3000.0f;

void EHUDCounter::Rankup(Vector2 pos, int rank) // 0x0061a870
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

void ELine2DManager::Remove(void *line) // 0x00555480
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
    g_game->m_resources->Load(path, 1, 0);
    return 0;
}

static inline void SetSaylinePos(Vector2 pos)
{
    g_game->GetSaylines()->m_position = pos;
}

LUA_FUNCTION(SetSaylinePosition)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 2, 2))
        return 0;
    Vector2 pos(32.0f, 325.0f);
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
        bool done = g_game->m_saylines->IsDone(pSpeaker);
        if (done)
            lua_pushint(L, 1);
        else
            lua_pushint(L, 0);
        return 1;
    }
    lua_pushint(L, 0);
    return 1;
}

LUA_FUNCTION_TODO(SetMeshSayLineParams)

LUA_FUNCTION(RemoveSayline)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 0, 1))
        return 0;
    bool all = n >= 1 ? GetNumberArg(L, 1, true) != 0 : true;
    g_game->m_saylines->Remove(all);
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
    if (so && so == g_game->m_saylines->GetSpeaker())
        lua_pushnumber(L, 1.0f);
    else
        lua_pushnumber(L, 0.0f);
    return 1;
}

LUA_FUNCTION_TODO(SetPrintMessageParams)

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
    g_game->m_hudElements.m_cheering->Set(time, 1, 0.0f);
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
    g_game->m_hudElements.m_cheering->Set(2000.0f, 0, 1000.0f);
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
    g_game->m_hudElements.m_cheering->Set(time, 1, 0.0f);
    return 0;
}

LUA_FUNCTION(RestoreFordCheering)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 0, 0))
        return 0;
    g_game->m_hudElements.m_cheering->Set(2000.0f, 0, 1000.0f);
    return 0;
}

LUA_FUNCTION(Text3DAttachToBone)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 3, 3))
        return 0;
    void *szText = lua_torawvalue(L, 1);
    EMeshEntity *e = GetTriggerArg(L, 2, false);
    if (!e)
        return 0;
    const char *szBone = GetStringArg(L, 3, false);
    g_game->m_text3d->AttachToBone(szText, e, szBone);
    return 0;
}

LUA_FUNCTION_TODO(DisplayText3)

LUA_FUNCTION_TODO(AdjustColor3)

LUA_FUNCTION(AdjustPos3)
{
    int aN = lua_gettop(L);
    if (!CheckArgs(L, 4, 4))
        return 0;
    void *id = lua_torawvalue(L, 1);
    float x = GetNumberArg(L, 2, false);
    float y = GetNumberArg(L, 3, false);
    float z = GetNumberArg(L, 4, false);
    EText3D *pText = g_game->m_text3d->Find(id);
    if (!pText)
        return 0;
    Vector3 myPos(x, y, z);
    pText->m_offset = myPos;
    return 0;
}

LUA_FUNCTION(AdjustScale3)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 4, 4))
        return 0;
    void *theId = lua_torawvalue(L, 1);
    float fXVal = GetNumberArg(L, 2, false);
    float y = GetNumberArg(L, 3, false);
    float z = GetNumberArg(L, 4, false);
    EText3D *pText = g_game->m_text3d->Find(theId);
    if (!pText)
        return 0;
    Vector3 pos(fXVal, y, z);
    pText->m_scale = pos;
    return 0;
}

LUA_FUNCTION(RemoveText3)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    void *text = lua_torawvalue(L, 1);
    g_game->m_text3d->Remove3(text);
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

LUA_FUNCTION_TODO(DrawStringWorldSpace)

LUA_FUNCTION_TODO(DisplayText)

LUA_FUNCTION(TextFadeOnHUD)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 2, 2))
        return 0;
    void *s = lua_torawvalue(L, 1);
    bool in = GetNumberArg(L, 2, false) != 0;
    g_game->m_text3d->FadeOnHUD(s, in);
    return 0;
}

LUA_FUNCTION(SetTextPriority)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 2, 2))
        return 0;
    void *str = lua_torawvalue(L, 1);
    unsigned int nPriority = GetNumberArg(L, 2, false);
    g_game->m_text3d->SetPriority(str, nPriority);
    return 0;
}

LUA_FUNCTION(RemoveText)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    unsigned int text = (unsigned int)lua_torawvalue(L, 1);
    if (text < 0)
        ;
    else
        g_game->m_text3d->Remove((void *)text);
    return 0;
}

LUA_FUNCTION_TODO(AdjustTextLine)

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

LUA_FUNCTION_TODO(CollectiblePickedUp)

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
    EResource *u = (EResource *)GetResourceArg(L, 1);
    float n = GetNumberArg(L, 2, false);
    float g = GetNumberArg(L, 3, false);
    float f = GetNumberArg(L, 4, false);
    float q = GetNumberArg(L, 5, false);
    float i = GetNumberArg(L, 6, false);
    int v = (int)GetNumberArg(L, 7, false);
    if (u) {
        Color b(f / 255.0, q / 255.0, i / 255.0, 1.0f);
        Vector2 z(n, g);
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

LUA_FUNCTION_TODO(RecordControllerInput)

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
    g_game->m_recorder->PlaybackUseSaveGame(name);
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
    int iId = g_game->m_lines2d->Add(kL);
    lua_pushint(L, iId);
    return 1;
}

LUA_FUNCTION(Remove2DLine)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    void *pLine = lua_torawvalue(L, 1);
    g_game->m_lines2d->Remove(pLine);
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
    int nId;  // not used, the original has one more local here
    Vector2 cTo(fX, theY2);
    Vector2 src(x1, inY);
    g_game->m_lines2d->DrawLine(src, cTo, scale, curC, 20);
    return 1;
}

LUA_FUNCTION_TODO(AddSprite)

LUA_FUNCTION_TODO(AddSpriteHandle)

LUA_FUNCTION_TODO(SpriteAdjust)

LUA_FUNCTION(SpriteColor)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 5, 5))
        return 0;
    void *sprite = lua_torawvalue(L, 1);
    Color colorNum = GetColorArg(L, 2, false);
    g_game->m_overlay->SetSpriteColor(sprite, colorNum);
    return 0;
}

LUA_FUNCTION(SpriteFadeOnHUD)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 2, 3))
        return 0;
    void *pSprite = lua_torawvalue(L, 1);
    bool in = GetNumberArg(L, 2, false) != 0;
    int nFrames1 = n >= 3 ? (int)GetNumberArg(L, 3, true) : 0;
    g_game->m_overlay->FadeSprite(pSprite, in, nFrames1);
    return 0;
}

LUA_FUNCTION(RemoveSprite)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 1, 1))
        return 0;
    void *sprite = lua_torawvalue(L, 1);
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

LUA_FUNCTION_TODO(RegisterCollectible)

LUA_FUNCTION_TODO(DialogChoiceAddOatmealTextures)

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

LUA_FUNCTION_TODO(SetDialogBubbleFontColors)

LUA_FUNCTION(SetDialogBubbleFontScale)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 2, 2))
        return 0;
    float theText = GetNumberArg(L, 1, false);
    float choices = GetNumberArg(L, 2, false);
    SetDialogFontScale(Vector2(theText, theText), Vector2(choices, choices));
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
    EGameMenuPage *i = (EGameMenuPage *)g_game->m_menus->GetPage("InGameMenu");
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
    EGameMenuPage *page = (EGameMenuPage *)g_game->m_menus->GetPage("InGameMenu");
    if (page)
        page->GetJournal()->CompletedGoal(name);
    return 0;
}

LUA_FUNCTION(JournalRemoveAllGoals)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 0, 0))
        return 0;
    EGameMenuPage *page = (EGameMenuPage *)g_game->m_menus->GetPage("InGameMenu");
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
    EGameMenuPage *thePage = (EGameMenuPage *)g_game->m_menus->GetPage("InGameMenu");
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
    EGameMenuPage *thePage = (EGameMenuPage *)g_game->m_menus->GetPage("InGameMenu");
    if (thePage) {
        EScrapbook *book = thePage->m_scrapbook;
        if (book)
            book->AddEmoBagItem(b, szA, c);
    }
    return 0;
}

LUA_FUNCTION_TODO(JournalAddMovie)

LUA_FUNCTION(RegisterScrapbookEnvelope)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 3, 3))
        return 0;
    const char *fAngle = GetStringArg(L, 1, false);
    const char *b = GetStringArg(L, 2, false);
    const char *c = GetStringArg(L, 3, false);
    EGameMenuPage *pPageArg = (EGameMenuPage *)g_game->m_menus->GetPage("InGameMenu");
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
        g_game->m_menus->ShowQuickPickMenu(0);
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
        EGameMenuPage *menu = (EGameMenuPage *)g_game->m_menus->GetPage("InGameMenu");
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
    EGameMenuPage *pPage = (EGameMenuPage *)g_game->m_menus->GetPage("InGameMenu");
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
    EGameMenuPage *page = (EGameMenuPage *)g_game->m_menus->GetPage("InGameMenu");
    if (page) {
        EGameMenuList *list = page->m_gameMenu;
        if (list)
            list->Remove();
    }
    return 0;
}

void EGameMenuPage::Clear() // 0x00641450
{
    m_items->Clear();
    memset(m_text, 0, 100);
    m_selected = 0;
}

void EGameMenuPage::ShowAll() // 0x00641650
{
    m_showAll = 1;
}

void EMenuManager::ShowQuickPickMenu(bool all) // 0x00653c00
{
    m_state = 2;
    g_game->PauseForMenu();
    g_game->m_sound->PauseNonMenu();
    m_quickPickAll = all;
    if (!all)
        m_quickPickPage->ShowAvailable();
    else
        m_quickPickPage->ShowAll();
}

bool EBunkhouseUI::IsAnimating() // 0x005447c0
{
    bool animating = false;
    if (g_game->GetCamera()->GetTime() >= m_animStartTime)
        animating = true;
    return animating;
}

void EBunkhouseUI::AnimComplete(bool done) // 0x00544ff0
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
        if (g_game->m_bunkhouse->IsAnimating())
            g_game->m_bunkhouse->AnimComplete(1);
    } else {
        g_game->m_bunkhouse->AnimComplete(0);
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
    EGameMenuPage *page = (EGameMenuPage *)g_game->m_menus->GetPage("OfficialLevelMenu");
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
    EGameMenuPage *page = (EGameMenuPage *)g_game->m_menus->GetPage("OfficialLevelMenu");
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
    EGameMenuPage *page = (EGameMenuPage *)g_game->m_menus->GetPage("QuickMenu");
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
    EGameMenuPage *page = (EGameMenuPage *)g_game->m_menus->GetPage("QuickMenu");
    if (!page)
        return 0;
    page->Clear();
    return 0;
}

LUA_FUNCTION(SetQuickMenuTextColor)
{
    int w = lua_gettop(L);
    if (!CheckArgs(L, 3, 3))
        return 0;
    EGameMenuPage *v = (EGameMenuPage *)g_game->m_menus->GetPage("QuickMenu");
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
    EGameMenuPage *page = (EGameMenuPage *)g_game->m_menus->GetPage("QuickMenu");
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
    EResource *q = n >= 2 ? (EResource *)GetResourceArg(L, 2) : 0;
    const char *i = n >= 3 ? GetStringArg(L, 3, true) : 0;
    const char *v = n >= 4 ? GetStringArg(L, 4, true) : 0;
    EScriptObject *g = n >= 5 ? GetScriptObjectArg(L, 5, false, false) : 0;
    if (g_game->m_recorder->IsPlaying() || g_game->m_recorder->IsRecording())
        return 0;
    if (!b) {
        lua_pushrawnumber(L, -1);
        return 1;
    }
    void *u = q ? *q->m_data : 0;
    int w = ((ETutorialBoxMgr *)g_game->m_88dc)->AddTutorialBox(b, u, i, v, g);
    lua_pushrawnumber(L, w);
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

LUA_FUNCTION_TODO(AddMapLabel)

LUA_FUNCTION(CollectibleToJournalDisplay)
{
    int w = lua_gettop(L);
    if (!CheckArgs(L, 6, 6))
        return 0;
    EResource *v = (EResource *)GetResourceArg(L, 1);
    const char *q = GetStringArg(L, 2, false);
    float f = GetNumberArg(L, 3, false);
    float b = GetNumberArg(L, 4, false);
    float i = GetNumberArg(L, 5, false);
    float u = GetNumberArg(L, 6, false);
    Vector2 k(i, u);
    Vector2 l(f, b);
    ((EHUDElementsExt *)&g_game->m_hudElements)->AddJournalCollectible(q, *v->m_data, l, k);
    g_game->m_hudElements.m_cheering->Set(500.0f, 1, 0.0f);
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
    g_game->m_hudElements.m_rank->Rankup(Vector2(val, fY), nRank);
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
    g_game->PushControlHandler(19);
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
    g_game->PushControlHandler(17);
    g_game->m_slideshow->Start(name, c, music);
    return 0;
}

LUA_FUNCTION(DeactivateSlideshowControlHandler)
{
    g_game->PushControlHandler(-1);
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
    g_game->m_hudElements.m_rankupCheer->NoPower(Vector2(val, fY), s);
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
    EResource *pTex2 = (EResource *)GetResourceArg(L, 4);
    g_game->m_hudElements.m_cheering->NewPower(Vector2(val, fY), s, *pTex2->m_data);
    return 0;
}

LUA_FUNCTION(RemoveRankupCheer)
{
    int n = lua_gettop(L);
    if (!CheckArgs(L, 0, 0))
        return 0;
    g_game->m_hudElements.m_cheering->Remove();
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
    g_game->m_hudElements.m_rankupCheer->Remove();
    g_game->m_hudElements.m_cheering->Remove();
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
        EGameMenuPage *page = (EGameMenuPage *)g_game->m_menus->GetPage("InGameMenu");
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

LUA_FUNCTION_TODO(AddCreditsTextToMesh)

LUA_FUNCTION_TODO(SetCreditsText)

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

LUA_FUNCTION_TODO(AddFontTexturedMesh)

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
    float secs = g_game->GetGameTimePlayed();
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
