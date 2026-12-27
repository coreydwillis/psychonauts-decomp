// The base class of the player's control handlers, one for each state such as walking,
// climbing or hanging. Names marked provisional in the headers are guesses.
#include <stdarg.h>
#include <string.h>
#include "engine.h"
#include "classes.h"
#include "player_actions.h"

extern int g_playerDontRun;             // 0x0078bb10
extern int g_playerControlsPaused;      // 0x0078bb14
extern EEntity *g_controlTarget;        // 0x0078bb00, provisional name
extern float g_controlTimes[12];        // 0x0078bad0, provisional name
extern float g_controlTimes2[2];        // 0x0078bac8, provisional name

void ResetControlTimes() // 0x004e5c10, provisional name
{
    for (int i = 0; i < 12; i++)
        g_controlTimes[i] = -10.0f;
    for (unsigned int j = 0; j < 2; j++)
        g_controlTimes2[j] = -10.0f;
}

EControlHandler::EControlHandler(GameApp *game) // 0x004e5c70
{
    m_10 = -1;
    m_14 = 0;
    m_game = game;
    m_1d = false;
    m_130 = g_identityMatrix;
    m_previousHandler = -1;
    m_178.Zero();
    m_190 = g_identityMatrix;
    LevelInit();
}

int EControlHandler::Type() // 0x004e5d20
{
    return -1;
}

const char *EControlHandler::GetOwner() // 0x004e5d30
{
    return "none";
}

EControlHandler::~EControlHandler() // 0x004e5d70
{
}

void EControlHandler::LevelInit() // 0x004e5db0
{
    m_1e = false;
    m_210 = 0.0f;
    m_leftAnim = 0;
    m_rightAnim = 0;
    m_20c = 0;
    m_sideAnimAction = 0;
    m_218 = 0.0f;
    m_224 = 1.0f;
    m_228 = 1.0f;
    m_1d0 = 0.0f;
    m_blink1 = 0.25f;
    m_blink2 = 3.0f;
    m_blink3 = 0.5f;
    m_1e0 = 0.0f;
    m_active = false;
    m_activateTime = 0.0f;
}

void EControlHandler::CleanupReferences() // 0x004e5e80
{
    if (g_controlTarget && g_controlTarget->IsDeleted())
        g_controlTarget = 0;
}

bool EControlHandler::Activate(int flags) // 0x004e5ec0
{
    EControlHandler *active = g_game->m_activeHandler;
    const bool again = this == active;
    if (!again) {
        g_playerDontRun = 0;
        g_playerControlsPaused = 0;
    }
    m_1d0 = 2.0f;
    m_active = true;
    m_124 = 0;
    m_130 = g_identityMatrix;
    m_activateTime = g_game->GetTime();
    m_174 = false;
    m_178 = g_zeroVector;
    return true;
}

bool EControlHandler::Deactivate() // 0x004e5f90
{
    m_active = false;
    return true;
}

void EControlHandler::LevelCleanup()
{
}

void EControlHandler::Vf18()
{
}

void EControlHandler::DrawDebug(int unknown)
{
}

void EControlHandler::Vf28(int unknown)
{
}

void EControlHandler::Vf2c(int unknown1, int unknown2)
{
}

EEntity *EControlHandler::GetItem()
{
    return 0;
}

void EControlHandler::PostHandleControls_Internal(int unknown) // 0x004bc780
{
}

bool IsPowerEnabled(int power) // 0x004e5fb0, provisional name
{
    EBubbleControlHandler_4c30c0 *player = g_game->GetPlayer();
    return player->IsPowerEnabled(power);
}

bool EControlHandler::IsPlayerOnFire() // 0x004e6010
{
    int fire = 0;
    EScriptVM *scripts = g_game->GetScriptManager();
    EPlayerEntity *plyr = g_game->GetPlayerControl();
    EScriptObject *script = plyr->m_scriptObject;
    if (script)
        scripts->GetScriptTableValueFromFloat(script, "bOnFire", &fire);
    return fire == 1;
}

bool EControlHandler::HasPlayerPhysicsBit(int bit) // 0x004e6070
{
    EPlayerEntity *player = g_game->GetPlayerControl();
    return player->HasPhysicsBit(bit);
}

bool EControlHandler::InActionType(const char *text) // 0x004e60d0
{
    EPlayerEntity *player = m_game->GetPlayerControl();
    return player->InActionType(text);
}

bool EControlHandler::InAction(int action) // 0x004e6100
{
    EPlayerEntity *player = m_game->GetPlayerControl();
    return player->InAction(action);
}

bool IsInAnyAction(EControlHandler *handler, int action, ...) // 0x004e6130
{
    EPlayerEntity *player = handler->m_game->GetPlayerControl();
    va_list args;
    va_start(args, action);
    while (!player->InAction(action)) {
        action = va_arg(args, int);
        if (!action)
            return false;
        if (action == -1)
            return false;
        if (action < 0 || action > 150)
            return false;
    }
    return true;
}

ESkelAnim_4954c0 *EControlHandler::GetCurrentAnim(int channel) // 0x004e61a0
{
    TList<ESkelAnim_4954c0> *list = &GetPlayerControl()->GetMesh()->m_joints[0]->m_skelAnims;
    TList<ESkelAnim_4954c0> &jointAnims = *list;
    ResourceListNode *entry;
    for (entry = jointAnims.Begin(true); jointAnims.IsValid(entry); jointAnims.StepForward(entry)) {
        if (jointAnims.Get(entry)->m_channel == channel)
            return jointAnims.Get(entry);
    }
    return 0;
}

bool EControlHandler::InLeanAction() // 0x004e6270
{
    if (!m_sideAnimAction)
        return false;
    return !_stricmp(m_sideAnimAction, GetPlayerControl()->GetActionName(-1));
}

bool EControlHandler::isLeanAction(const char *action) // 0x004e62c0
{
    if (m_sideAnimAction)
        return !_stricmp(action, m_sideAnimAction);
    else
        return false;
}

void EControlHandler::disableLean() // 0x004e6300
{
    if (m_leftAnim) {
        m_leftAnim->Release();
        m_leftAnim = 0;
    }
    if (m_rightAnim) {
        m_rightAnim->Release();
        m_rightAnim = 0;
    }
    m_210 = 0.0f;
    for (int i = 0; i < 10; i++)
        m_1e4[i] = 0.0f;
    m_20c = 0;
    m_sideAnimAction = 0;
    m_218 = 0.0f;
}

void EControlHandler::enableLean(const char *action, ESkelAnim_4954c0 *left, ESkelAnim_4954c0 *right) // 0x004e65d0
{
    disableLean();
    m_sideAnimAction = action;
    m_218 = 0.0f;
    m_leftAnim = left;
    m_rightAnim = right;
    m_leftAnim->Keep();
    left->SetStopping(true);
    m_rightAnim->Keep();
    right->SetStopping(true);
}

// Always false. The checks have no effect.
bool EControlHandler::CanOpenThoughtBubble() // 0x004ea690
{
    if (!IsInAnyAction(this, g_actionMovement, g_actionStand, g_actionStandReady, g_actionIdleGeneral, g_actionLand, 0))
        return false;
    if (IsPlayerOnFire())
        return false;
    int monsterActive = 0;
    EPlayerEntity *ent = g_game->GetPlayerControl();
    ent->GetScriptInt("bTKMonsterActive", &monsterActive);
    if (monsterActive)
        return false;
    return false;
}

struct EInput {
    int m_00;
    int m_04;
    int m_08;
    int m_0c;
    union {
        unsigned char m_buttonState[12];
        struct {
            char pad10[0x14 - 0x10];
            unsigned char m_14;
        };
    };
    union {
        unsigned char m_buttonPressed[12];
        struct {
            char pad1c;
            bool m_1d;
            bool m_1e;
            char pad1f;
            bool m_20;
            bool m_21;
            char pad22;
            bool m_23;
        };
    };
    unsigned char m_buttonReleased[12];
    char pad34[0x6c - 0x34];
    int m_pov;
};

extern EInput g_emptyInput;             // 0x0078bb20
bool CallScriptFunction(EScriptObject *so, const char *name, const char *fmt, ...); // 0x005ceb20

class EPlayerControlHandler : public EControlHandler {
public:
    void onActionChanged(int oldAction, int newAction);     // 0x00537560
    void SetMusicState(int state);                          // 0x005375c0
    bool RecentlyHitWall();                                 // 0x00537620
    void BeginPsiFloat();                                   // 0x0053f510
    void EndPsiFloat();                                     // 0x0053f580
    void CleanupReferences();                               // 0x0053f5f0

    char pad230[0x28c - 0x230];
    float m_lastWallHitTime;            // 0x28c
    char pad290[0x2a4 - 0x290];
    float m_doubleJumpStart;            // 0x2a4
    float m_doubleJumpEnd;              // 0x2a8
    char pad2ac[0x2b3 - 0x2ac];
    bool m_psiFloating;                 // 0x2b3
    char pad2b4[0x2bc - 0x2b4];
    int m_musicState;                   // 0x2bc
};

void EControlHandler::EnableDoubleJump(float delay, float duration) // 0x004e63d0
{
    EPlayerControlHandler *handler = (EPlayerControlHandler *)g_game->GetControlHandlerByType(0);
    handler->m_doubleJumpStart = (float)(delay + g_game->GetTime());
    handler->m_doubleJumpEnd = handler->m_doubleJumpStart + duration;
}

bool EControlHandler::ButtonPressed(int button, float window) // 0x004e68a0
{
    if (g_playerControlsPaused)
        return false;
    float dt = (float)(g_game->GetTime() - g_controlTimes[button]);
    return dt <= window;
}

bool EControlHandler::POVPressed(int pov, float window) // 0x004e6900
{
    if (g_playerControlsPaused)
        return false;
    float dt = (float)(g_game->GetTime() - g_controlTimes2[pov]);
    return dt <= window;
}

void EControlHandler::MaybeApplyConfusion(EInput &input) // 0x004e7180
{
    int id = Type();
    EPlayerEntity *owner = GetPlayerControl();
    bool confused = owner->m_confused;
    if (!confused)
        return;
    if (id != 0 && id != 3)
        return;
    input.m_0c *= -1;
    input.m_00 *= -1;
}

void EControlHandler::PostHandleControls(EInput &input) // 0x004e7410
{
    if (g_playerDontRun)
        return;
    if (g_playerControlsPaused)
        PostHandleControls_Internal((int)&g_emptyInput);
    else
        PostHandleControls_Internal((int)&input);
}

bool EControlHandler::ShouldInterrupt(EInput &input) // 0x004e76c0
{
    EVec3 dir;
    dir.Zero();
    float mag = GetPlayerControlInput(input, dir, false);
    return mag > 0.5;
}

void EControlHandler::LockInputTransform(bool flag) // 0x004e7900
{
    if (!m_174) {
        m_174 = true;
        m_175 = flag;
        ECamera *cam = g_game->GetRenderCamera();
        m_190 = cam->m_90;
        m_178 = g_soundOrigin;
    }
}

float EControlHandler::GetPlayerControlInputWorldSpace(const EInput &input, EVec3 &dir, const EVec3 &up, bool flag) // 0x004e7e70
{
    float mag = GetPlayerControlInput(input, dir, flag);
    ConvertControlInputToWorldSpace(dir, mag, up, false);
    return mag;
}

void EControlHandler::playJumpSound() // 0x004e80a0
{
    EPlayerEntity *player = GetPlayerControl();
    EScriptObject *obj = player->GetScriptObject();
    CallScriptFunction(obj, "onJumpSound", 0);
}

float EControlHandler::GetPlayerControlInputWorldSpace(const EInput &input, EVec3 &dir, bool flag1, bool flag2) // 0x004e7db0
{
    float mMag = GetPlayerControlInput(input, dir, flag1);
    if (flag1) {
        float aScale = g_game->m_ad ? 1.0f : -1.0f;
        dir.x *= aScale;
    }
    EPhysics *zPhys = m_game->GetPlayerControl()->GetPhysics();
    EVec3 uUp = zPhys->m_up;
    ConvertControlInputToWorldSpace(dir, mMag, uUp, flag2);
    return mMag;
}

bool EControlHandler::CheckHotkeys(const EInput &input, int &power, int &slot) // 0x004e84b0
{
    EBubbleControlHandler_4c30c0 *player = g_game->GetPlayer();
    power = -1;
    if (input.m_21) {
        slot = 1;
        int p = player->m_buttons[slot].m_power;
        power = p;
    }
    if (input.m_1e) {
        slot = 0;
        int p = player->m_buttons[slot].m_power;
        power = p;
    }
    if (input.m_23) {
        slot = 2;
        int p = player->m_buttons[slot].m_power;
        power = p;
    }
    return power != -1;
}

bool EControlHandler::HC_DoHotkeys(EInput &input, bool flag) // 0x004e87e0
{
    bool handled = HC_CheckOneHotkey(input, flag, 1) || HC_CheckOneHotkey(input, flag, 0) || HC_CheckOneHotkey(input, flag, 2);
    if (handled) {
        GetPlayerControl()->ResetIdleAnimationTimer();
        if (!InAction(g_actionStandReady))
            return OpenThoughtBubble(0, true);
        else
            return true;
    } else {
        return g_game->GetControlHandlerType() != Type();
    }
}

bool EControlHandler::TryAttachTrapeze() // 0x004e89e0
{
    if (!InAction(g_actionTrapezeIdle) && HasPlayerPhysicsBit(0xa)) {
        attachToTrapeze();
        return true;
    }
    return false;
}

void EControlHandler::PutAwayItem() // 0x004ea2e0
{
    EScriptObject *script = GetPlayerControl()->GetScriptObject();
    CallScriptFunction(script, "replaceSelectedItemInPsack", "b", 0);
}

void EControlHandler::ControlsNeedBothHands(bool needed) // 0x004ea320
{
    signed char state = !needed ? 0 : (Type() == 0 && InAction(g_actionPsiFloat) ? 1 : 2);
    if (state != m_1e) {
        m_1e = state;
        EScriptObject *script = GetPlayerControl()->GetScriptObject();
        CallScriptFunction(script, "onControlsNeedBothHands", "bb", m_1e > 0, m_1e == 1);
    }
}

inline bool IsCamFirstPerson(ECamera *cam) { return cam->m_positionMode == 2; }

void EControlHandler::HC_CheckForPutAwayItem(EInput &input) // 0x004ea3f0
{
    if (input.m_1d) {
        ECamera *cam = g_game->GetCamera();
        if (!IsCamFirstPerson(cam))
            PutAwayItem();
    }
}

extern float g_disableControlUntil;     // 0x0078bb18
extern float g_disableAirControlUntil;  // 0x0078bb0c

void EControlHandler::Detach_DisableControl(float secs) // 0x004ea510
{
    g_disableControlUntil = (float)(g_game->m_time * 1000.0) + secs * 1000.0;
}

void EControlHandler::Detach_DisableAirControl(float secs) // 0x004ea550
{
    g_disableAirControlUntil = (float)(g_game->m_time * 1000.0) + secs * 1000.0;
}

void EControlHandler::Detach_DisableAttach(float secs) // 0x004ea580
{
    GetPlayerControl()->GetPhysics()->m_10c = secs;
}

void EControlHandler::Detach_IgnoreEntity(EEntity *ent, float secs) // 0x004ea5b0
{
    GetPlayerControl()->GetPhysics()->SetIgnoreEntity(ent, secs);
    GetPlayerControl()->GetPhysics()->m_a0 = 0;
}

EMat4 TranslationMatrix(const EVec3 &pos); // 0x00691e00

inline EMat4 MulMatrix(const EMat4 &a, const EMat4 &b) { return a * b; }

bool EControlHandler::IsOwnerObstructed(const EVec3 &offset) // 0x004ea610
{
    EPhysics *phys = GetPlayerControl()->GetPhysics();
    return phys->PointCheck(MulMatrix(phys->GetMatrix(), TranslationMatrix(offset)), 0, 0);
}

bool CanAttachClimbWall(const EVec3 &normal, EPhysics *phys); // 0x00567340

bool EControlHandler::TryAttachClimbWall(const EVec3 &normal) // 0x004e9cf0
{
    EPhysics *phys;
    EPlayerEntity *player = GetPlayerControl();
    phys = player->GetPhysics();
    if (IsPlayerOnFire())
        return false;
    if (!CanAttachClimbWall(normal, phys))
        return false;
    g_game->SetControlHandler(9, 0);
    player->GetPhysics()->GetVelocity() = EVec3(0.0f, 0.0f, 0.0f);
    return true;
}

extern bool g_checkedUseItem;           // 0x0078bb04

void EControlHandler::HC_CheckForUseItem(EInput &input) // 0x004ea250
{
    g_checkedUseItem = true;
    if (!input.m_20)
        return;
    EScriptObject *script = GetPlayerControl()->GetScriptObject();
    if (input.m_14 < 200)
        CallScriptFunction(script, "useSelectedItem", "i", 0);
    else
        CallScriptFunction(script, "useSelectedItem", "i", 1);
    GetPlayerControl()->ResetIdleAnimationTimer();
}

extern float g_doubleJumpDelay;         // 0x0077f3f8
extern float g_doubleJumpDuration;      // 0x0077f3fc

inline EVec3 TransformVecCH(const EMat4 &m, const EVec3 &v) { return m.TransformVector(v); }

void EControlHandler::Detach_JumpBackwards() // 0x004ea440
{
    static EVec3 jumpVel(0.0f, 800.0f, -300.0f);
    Detach_DisableAirControl(0.6f);
    EPhysics *zPhys = GetPlayerControl()->GetPhysics();
    const EMat4 &aMat = zPhys->GetMatrix();
    zPhys->GetVelocity() += TransformVecCH(aMat, jumpVel);
    GetPlayerControl()->SetNewActionEx(g_actionFall, 0, true, 0);
    EnableDoubleJump(g_doubleJumpDelay, g_doubleJumpDuration);
}

struct EScriptButtonMap {
    const char *name;
    int index;
};

static EScriptButtonMap g_scriptButtonMap[12] = {
    { "JOY_A", 0 },
    { "JOY_B", 1 },
    { "JOY_X", 3 },
    { "JOY_Y", 4 },
    { "JOY_WHITE", 5 },
    { "JOY_BLACK", 2 },
    { "JOY_START", 11 },
    { "JOY_SELECT", 10 },
    { "JOY_XBTRIG_L", 6 },
    { "JOY_XBTRIG_R", 7 },
    { "JOY_THUMB_L", 8 },
    { "JOY_THUMB_R", 9 },
};

EScriptControlHandler::EScriptControlHandler(GameApp *game) : EControlHandler(game) // 0x00558330
{
    m_script = 0;
}

int EScriptControlHandler::Type() // 0x00558370
{
    return 11;
}

const char *EScriptControlHandler::GetOwner() // 0x00558380
{
    return "script";
}

EScriptControlHandler::~EScriptControlHandler() // 0x005583c0
{
}

bool EScriptControlHandler::Activate(int flags) // 0x005583e0
{
    if (!m_script) {
        ScriptError("ScriptControlHandler ERROR: There is no controlling script set up for the script control handler");
        return false;
    }
    m_game->m_scripts.SendMessage("ActivateScriptController", "", m_script, 0, 1);
    return EControlHandler::Activate(flags);
}

bool EScriptControlHandler::Deactivate() // 0x00558460
{
    if (m_script)
        m_game->m_scripts.SendMessage("DeactivateScriptController", "", m_script, 0, 1);
    m_script = 0;
    return EControlHandler::Deactivate();
}

void EScriptControlHandler::HandleControls_Internal(EInput &input) // 0x005584c0
{
    if (!m_script) {
        g_game->SetControlHandler(0, 0);
        return;
    }

    EScriptVM *scripts = &m_game->m_scripts;
    lua_State *L = scripts->m_L;

    lua_getglobal(L, "ControlTable");

    lua_pushstring(L, "forward");
    lua_pushint(L, input.m_00);
    lua_settable(L, -3);

    lua_pushstring(L, "side");
    lua_pushint(L, input.m_0c);
    lua_settable(L, -3);

    lua_pushstring(L, "rotatex");
    lua_pushint(L, input.m_08);
    lua_settable(L, -3);

    lua_pushstring(L, "rotatey");
    lua_pushint(L, input.m_04);
    lua_settable(L, -3);

    lua_pushstring(L, "button_pressed");
    lua_gettable(L, -2);
    for (unsigned int i = 0; i < 12; i++) {
        lua_pushstring(L, g_scriptButtonMap[i].name);
        if (g_game->m_skipSounds && g_scriptButtonMap[i].index == 0)
            lua_pushnumber(L, 1.0f);
        else
            lua_pushnumber(L, (float)input.m_buttonPressed[g_scriptButtonMap[i].index]);
        lua_settable(L, -3);
    }
    lua_pushstring(L, "pov");
    lua_pushint(L, input.m_pov);
    lua_settable(L, -3);
    lua_pop(L, 1);

    lua_pushstring(L, "button_released");
    lua_gettable(L, -2);
    for (unsigned int i = 0; i < 12; i++) {
        lua_pushstring(L, g_scriptButtonMap[i].name);
        lua_pushnumber(L, (float)input.m_buttonReleased[g_scriptButtonMap[i].index]);
        lua_settable(L, -3);
    }
    lua_pop(L, 1);

    lua_pushstring(L, "button_state");
    lua_gettable(L, -2);
    for (unsigned int i = 0; i < 12; i++) {
        lua_pushstring(L, g_scriptButtonMap[i].name);
        lua_pushnumber(L, (float)input.m_buttonState[g_scriptButtonMap[i].index]);
        lua_settable(L, -3);
    }
    lua_pop(L, 1);

    lua_pop(L, 1);

    CallScriptFunction(m_script, "handleScriptControls", 0);
}

void EScriptControlHandler::CleanupReferences() // 0x00558830
{
    EControlHandler::CleanupReferences();
    if (m_script && m_script->IsPendingKill()) {
        m_script = 0;
        g_game->SetControlHandler(0, 0);
    }
}

class ESelectionControlHandler : public EControlHandler {
public:
    ESelectionControlHandler(GameApp *game);                // 0x0055b0f0
    virtual ~ESelectionControlHandler();                    // 0x0055b1a0
    virtual bool Activate(int flags);                       // 0x0055b1c0
    virtual bool Deactivate();                              // 0x0055b1e0
    virtual int Type();                                    // 0x0055b150
    virtual const char *GetOwner();                          // 0x0055b160
    virtual void HandleControls_Internal(EInput &input);    // 0x0055b200

    int m_230;                      // 0x230
    int m_234;                      // 0x234
    EVec3 m_238;                  // 0x238
};

inline void ZeroVec(EVec3 *v)
{
    v->z = 0.0f;
    v->y = 0.0f;
    v->x = 0.0f;
}

ESelectionControlHandler::ESelectionControlHandler(GameApp *game) : EControlHandler(game) // 0x0055b0f0
{
    m_234 = 0;
    ZeroVec(&m_238);
}

int ESelectionControlHandler::Type() // 0x0055b150
{
    return 13;
}

const char *ESelectionControlHandler::GetOwner() // 0x0055b160
{
    return "Selection";
}

ESelectionControlHandler::~ESelectionControlHandler() // 0x0055b1a0
{
}

bool ESelectionControlHandler::Activate(int flags) // 0x0055b1c0
{
    EControlHandler::Activate(flags);
    return true;
}

bool ESelectionControlHandler::Deactivate() // 0x0055b1e0
{
    EControlHandler::Deactivate();
    return true;
}

void ESelectionControlHandler::HandleControls_Internal(EInput &input) // 0x0055b200
{
}

class ECanoeControlHandler : public EControlHandler {
public:
    ECanoeControlHandler(GameApp *game);                    // 0x004d5170
    virtual ~ECanoeControlHandler();                        // 0x004d5230
    virtual bool Activate(int flags);                       // 0x004d5250
    virtual bool Deactivate();                              // 0x004d5330
    virtual int Type();                                    // 0x004d51e0
    virtual const char *GetOwner();                          // 0x004d51f0
    virtual void HandleControls_Internal(EInput &input);    // 0x004d53a0

    EEntity *m_canoe;               // 0x230
    float m_waterLine;              // 0x234
    float m_238;                    // 0x238
    float m_23c;                    // 0x23c
    float m_240;                    // 0x240
};

ECanoeControlHandler::ECanoeControlHandler(GameApp *game) : EControlHandler(game) // 0x004d5170
{
    m_canoe = 0;
    m_waterLine = 275.0f;
    m_238 = 1.0f;
    m_23c = 50.0f;
    m_240 = 0.2f;
}

int ECanoeControlHandler::Type() // 0x004d51e0
{
    return 10;
}

const char *ECanoeControlHandler::GetOwner() // 0x004d51f0
{
    return "canoe";
}

ECanoeControlHandler::~ECanoeControlHandler() // 0x004d5230
{
}

bool ECanoeControlHandler::Activate(int flags) // 0x004d5250
{
    if (!flags)
        return false;
    EControlHandler::Activate(flags);
    m_canoe = (EEntity *)flags;
    m_canoe->GetScriptNumber("fWaterLine", &m_waterLine);
    EPlayerEntity *player = GetPlayerControl();
    EPhysics *phys = player->GetPhysics();
    phys->m_flags.Set(0x32);
    phys->onEnterCanoe(true);
    player->SetNewActionEx(g_actionStand, 0, true, 0);
    player->SetNewActionEx(g_actionCanoeIdle, 0, true, 0);
    return true;
}

bool ECanoeControlHandler::Deactivate() // 0x004d5330
{
    EControlHandler::Deactivate();
    EPlayerEntity *player = GetPlayerControl();
    EPhysics *phys = player->GetPhysics();
    phys->onEnterCanoe(false);
    player->ClearPhysicsBit(0x32);
    player->GetScriptObject()->SendMessage("ExitCanoeControlHandler", 0, 0, 0);
    player->ClearPhysicsBit(0x31);
    return true;
}

class ETrapezeControlHandler : public EControlHandler {
public:
    ETrapezeControlHandler(GameApp *game);                  // 0x00564a80
    virtual void LevelInit();                                   // 0x00564b20
    virtual bool Activate(int flags);                       // 0x00564b50
    virtual bool Deactivate();                              // 0x00565440
    virtual int Type();                                    // 0x00564ab0
    virtual const char *GetOwner();                          // 0x00564ac0
    virtual EEntity *GetItem();                             // 0x00564ad0
    virtual void HandleControls_Internal(EInput &input);    // 0x005655d0

    EEntity *m_trapeze;             // 0x230
    float m_234;                    // 0x234
    float m_238;                    // 0x238
};

ETrapezeControlHandler::ETrapezeControlHandler(GameApp *game) : EControlHandler(game) // 0x00564a80
{
}

int ETrapezeControlHandler::Type() // 0x00564ab0
{
    return 4;
}

const char *ETrapezeControlHandler::GetOwner() // 0x00564ac0
{
    return "trapeze";
}

EEntity *ETrapezeControlHandler::GetItem() // 0x00564ad0
{
    return m_trapeze;
}

void ETrapezeControlHandler::LevelInit() // 0x00564b20
{
    m_234 = 0.0f;
    m_238 = 0.0f;
}

struct EZeroVec3 {
    EZeroVec3() { z = 0.0f; y = 0.0f; x = 0.0f; }
    float x, y, z;
};

struct EInitVec3 {
    EInitVec3(float a, float b, float c) { x = a; y = b; z = c; }
    float x, y, z;
};

class ETightropeControlHandler : public EControlHandler {
public:
    ETightropeControlHandler(GameApp *game);                // 0x0055e4f0
    virtual void CleanupReferences();                                  // 0x0055e630
    virtual void LevelInit();                                   // 0x0055e600
    virtual bool Activate(int flags);                       // 0x0055e670
    virtual bool Deactivate();                              // 0x0055eb60
    virtual int Type();                                    // 0x0055e590
    virtual const char *GetOwner();                          // 0x0055e5a0
    virtual void DrawDebug(int unknown);                         // 0x00560ba0
    virtual EEntity *GetItem();                             // 0x0055e5b0
    virtual void HandleControls_Internal(EInput &input);    // 0x0055ec10
    virtual void PostHandleControls_Internal(int unknown);                         // 0x00560290

    EEntity *m_rope;                // 0x230
    int m_234;                      // 0x234
    char pad238[0x244 - 0x238];
    EZeroVec3 m_244;                // 0x244
    EZeroVec3 m_250;                // 0x250
    EZeroVec3 m_25c;                // 0x25c
};

ETightropeControlHandler::ETightropeControlHandler(GameApp *game) :
    EControlHandler(game),
    m_rope(0) // 0x0055e4f0
{
}

int ETightropeControlHandler::Type() // 0x0055e590
{
    return 7;
}

const char *ETightropeControlHandler::GetOwner() // 0x0055e5a0
{
    return "Tightrope";
}

EEntity *ETightropeControlHandler::GetItem() // 0x0055e5b0
{
    return m_rope;
}

void ETightropeControlHandler::LevelInit() // 0x0055e600
{
    EControlHandler::LevelInit();
    m_rope = 0;
    m_234 = 0;
}

ETKControlHandler::ETKControlHandler(GameApp *game) : EControlHandler(game) // 0x00560c30
{
    m_23c = 0;
    m_244 = 0;
    m_248 = 0;
    m_requireHeldButton = true;
    m_requireTarget = true;
    m_oldWay = false;
    m_258 = false;
    m_259 = false;
    ZeroVec(&m_25c);
    m_268 = 0;
    m_270 = 0;
    memset(m_230, 0, sizeof(m_230));
}

int ETKControlHandler::Type() // 0x00560d00
{
    return 8;
}

const char *ETKControlHandler::GetOwner() // 0x00560d10
{
    return "Telekinesis";
}

ETKControlHandler::~ETKControlHandler() // 0x00560d50
{
    DestroyClaws();
}

struct EWallTri {
    EZeroVec3 v[3];
};

class EWallControlHandler : public EControlHandler {
public:
    EWallControlHandler(GameApp *game);                     // 0x00567530
    virtual bool Activate(int flags);                       // 0x00567680
    virtual bool Deactivate();                              // 0x00567760
    virtual int Type();                                    // 0x00567630
    virtual const char *GetOwner();                          // 0x00567640
    virtual void HandleControls_Internal(EInput &input);    // 0x00567980

    char pad230[0x238 - 0x230];
    EWallTri m_238;                 // 0x238
    EZeroVec3 m_25c;                // 0x25c
    EZeroVec3 m_268;                // 0x268
    EInitVec3 m_274;                // 0x274
    EInitVec3 m_280;                // 0x280
};

EWallControlHandler::EWallControlHandler(GameApp *game) :
    EControlHandler(game),
    m_274(0.0f, 0.0f, 0.0f),
    m_280(1.0f, 0.0f, 0.0f) // 0x00567530
{
}

int EWallControlHandler::Type() // 0x00567630
{
    return 9;
}

const char *EWallControlHandler::GetOwner() // 0x00567640
{
    return "wall";
}

bool EWallControlHandler::Deactivate() // 0x00567760
{
    EControlHandler::Deactivate();
    ControlsNeedBothHands(false);
    EPlayerEntity *player = GetPlayerControl();
    player->ClearPhysicsBit(0x2c);
    player->ClearPhysicsBit(0x2d);
    return true;
}

struct EPsackList : public ContextListBase {
    EPsackList() : ContextListBase(1) {}
};

class EPsackControlHandler : public EControlHandler {
public:
    EPsackControlHandler(GameApp *game);                    // 0x005470f0
    virtual ~EPsackControlHandler();                        // 0x00547240
    virtual bool Activate(int flags);                       // 0x00547270
    virtual bool Deactivate();                              // 0x00547330
    virtual int Type();                                    // 0x005471f0
    virtual const char *GetOwner();                          // 0x00547200
    virtual void HandleControls_Internal(EInput &input);    // 0x00547450

    char pad230[0x238 - 0x230];
    bool m_238;                     // 0x238
    char pad239[0x254 - 0x239];
    EZeroVec3 m_254;                // 0x254
    EZeroVec3 m_260;                // 0x260
    EZeroVec3 m_26c;                // 0x26c
    int m_278;                      // 0x278
    EZeroVec3 m_27c;                // 0x27c
    EZeroVec3 m_288;                // 0x288
    EPsackList m_294;               // 0x294
};

EPsackControlHandler::EPsackControlHandler(GameApp *game) :
    EControlHandler(game),
    m_238(true) // 0x005470f0
{
}

int EPsackControlHandler::Type() // 0x005471f0
{
    return 2;
}

const char *EPsackControlHandler::GetOwner() // 0x00547200
{
    return "psack";
}

EPsackControlHandler::~EPsackControlHandler() // 0x00547240
{
}

struct EZeroSeg3 {
    EZeroVec3 a;
    EZeroVec3 b;
};

struct EZeroVec2 {
    EZeroVec2() { x = 0.0f; y = 0.0f; }
    float x, y;
};

struct EIdentityMat {
    EMat4 m;
    EIdentityMat() { m = g_identityMatrix; }
};

class ELadderControlHandler : public EControlHandler {
public:
    ELadderControlHandler(GameApp *game);                   // 0x005291f0
    virtual void CleanupReferences();                                  // 0x00529680
    virtual void LevelInit();                                   // 0x00529390
    virtual bool Activate(int flags);                       // 0x005293e0
    virtual bool Deactivate();                              // 0x00529550
    virtual int Type();                                    // 0x00529320
    virtual const char *GetOwner();                          // 0x00529330
    virtual EEntity *GetItem();                             // 0x00529340
    virtual void HandleControls_Internal(EInput &input);    // 0x00529a10

    EEntity *m_ladder;              // 0x230
    EZeroVec3 m_234;                // 0x234
    char pad240[0x248 - 0x240];
    EZeroVec3 m_248;                // 0x248
    EZeroVec3 m_254;                // 0x254
    EZeroSeg3 m_260;                // 0x260
    EZeroVec3 m_278;                // 0x278
    EZeroVec3 m_284;                // 0x284
};

ELadderControlHandler::ELadderControlHandler(GameApp *game) :
    EControlHandler(game),
    m_ladder(0) // 0x005291f0
{
}

int ELadderControlHandler::Type() // 0x00529320
{
    return 15;
}

const char *ELadderControlHandler::GetOwner() // 0x00529330
{
    return "Ladder";
}

EEntity *ELadderControlHandler::GetItem() // 0x00529340
{
    return m_ladder;
}

void ELadderControlHandler::LevelInit() // 0x00529390
{
    EControlHandler::LevelInit();
    m_ladder = 0;
    *(EVec3 *)&m_234 = EVec3(0.0f, 1.0f, 0.0f);
}

class ECantileverControlHandler : public EControlHandler {
public:
    ECantileverControlHandler(GameApp *game);               // 0x004d5db0
    virtual void CleanupReferences();                                  // 0x004d72b0
    virtual bool Activate(int flags);                       // 0x004d5f40
    virtual bool Deactivate();                              // 0x004d7100
    virtual int Type();                                    // 0x004d5ed0
    virtual const char *GetOwner();                          // 0x004d5ee0
    virtual void DrawDebug(int unknown);                         // 0x004db310
    virtual EEntity *GetItem();                             // 0x004d5ef0
    virtual void HandleControls_Internal(EInput &input);    // 0x004d7e30
    virtual void PostHandleControls_Internal(int unknown);                         // 0x004da060

    char pad230[0x280 - 0x230];
    EEntity *m_cantilever;          // 0x280
    char pad284[0x290 - 0x284];
    EIdentityMat m_290;             // 0x290
    char pad2d0[0x2e0 - 0x2d0];
    EIdentityMat m_2e0;             // 0x2e0
    char pad320[0x324 - 0x320];
    EZeroVec3 m_324;                // 0x324
    EZeroVec3 m_330;                // 0x330
    EZeroVec3 m_33c;                // 0x33c
    int m_348;                      // 0x348
    float m_34c;                    // 0x34c
    bool m_350;                     // 0x350
    char pad351[3];
    int m_354;                      // 0x354
    char pad358[0x360 - 0x358];
    float m_360;                    // 0x360
    EZeroVec2 m_364;                // 0x364
};

ECantileverControlHandler::ECantileverControlHandler(GameApp *game) :
    EControlHandler(game),
    m_cantilever(0),
    m_34c(0.0f),
    m_350(false),
    m_354(0),
    m_360(0.0f) // 0x004d5db0
{
}

int ECantileverControlHandler::Type() // 0x004d5ed0
{
    return 5;
}

const char *ECantileverControlHandler::GetOwner() // 0x004d5ee0
{
    return "cantilever";
}

EEntity *ECantileverControlHandler::GetItem() // 0x004d5ef0
{
    return m_cantilever;
}

class RailControlHandler : public EControlHandler {
public:
    RailControlHandler(GameApp *game);                     // 0x00549240
    virtual void CleanupReferences();                                  // 0x00549720
    virtual bool Activate(int flags);                       // 0x005493d0
    virtual bool Deactivate();                              // 0x00549830
    virtual int Type();                                    // 0x00549360
    virtual const char *GetOwner();                          // 0x00549370
    virtual void DrawDebug(int unknown);                         // 0x005497a0
    virtual EEntity *GetItem();                             // 0x00549380
    virtual void HandleControls_Internal(EInput &input);    // 0x00549d60
    virtual void PostHandleControls_Internal(int unknown);                         // 0x00549f00

    EEntity *m_rail;                // 0x230
    EZeroVec3 m_234;                // 0x234
    char pad240[0x25c - 0x240];
    EZeroVec3 m_25c;                // 0x25c
    EZeroVec3 m_268;                // 0x268
    EZeroVec3 m_274;                // 0x274
    int m_280;                      // 0x280
    EZeroVec3 m_284;                // 0x284
    EZeroVec3 m_290;                // 0x290
    int m_29c;                      // 0x29c
    int m_2a0;                      // 0x2a0
};

RailControlHandler::RailControlHandler(GameApp *game) :
    EControlHandler(game),
    m_rail(0),
    m_2a0(0) // 0x00549240
{
}

int RailControlHandler::Type() // 0x00549360
{
    return 16;
}

const char *RailControlHandler::GetOwner() // 0x00549370
{
    return "RailSlide";
}

EEntity *RailControlHandler::GetItem() // 0x00549380
{
    return m_rail;
}

inline void ZeroVecXYZ(EVec3 *v)
{
    v->x = 0.0f;
    v->y = 0.0f;
    v->z = 0.0f;
}

EBallControlHandler::EBallControlHandler(GameApp *game) : EControlHandler(game) // 0x004b7600
{
    ZeroVecXYZ(&m_230);
    m_23c = 0;
    m_244 = false;
    m_245 = false;
    m_246 = false;
    m_247 = false;
    m_248 = 0;
    m_24c = 0.0f;
    ZeroVec(&m_250);
    m_25c = 0.0f;
    m_jumpInhibitUntil = 0.0f;
}

int EBallControlHandler::Type() // 0x004b7730
{
    return 3;
}

const char *EBallControlHandler::GetOwner() // 0x004b7740
{
    return "ball";
}

EBallControlHandler::~EBallControlHandler() // 0x004b7780
{
}

void EBallControlHandler::LevelInit() // 0x004b77a0
{
    m_25c = 0.0f;
    ZeroVecXYZ(&m_230);
}

void EPlayerControlHandler::onActionChanged(int oldAction, int newAction) // 0x00537560
{
    bool needBoth = IsInAnyAction(this, g_actionHangLedge, g_actionHangDismount, g_actionHangStill, g_actionHangShimmyL, g_actionHangShimmyR, g_actionPsiFloat, 0);
    ControlsNeedBothHands(needBoth);
}

void EPlayerControlHandler::SetMusicState(int state) // 0x005375c0
{
    if (state == m_musicState)
        return;
    EPlayerEntity *player = GetPlayerControl();
    EScriptObject *script = player->GetScriptObject();
    CallScriptFunction(script, "onSetMusicState", "i", state);
    m_musicState = state;
}

bool EPlayerControlHandler::RecentlyHitWall() // 0x00537620
{
    return g_game->GetTime() - m_lastWallHitTime < 0.1f;
}

extern bool g_endedPsiFloat;            // 0x0078bb05

void EPlayerControlHandler::BeginPsiFloat() // 0x0053f510
{
    EPlayerEntity *player = GetPlayerControl();
    if (m_psiFloating)
        EndPsiFloat();
    m_psiFloating = true;
    player->SetPhysicsBit(0xe);
    player->ResetIdleAnimationTimer();
    player->GetThoughtBubble()->SetNewActionEx(g_bubbleActionOpenPsiFloat, 0, true, 0);
}

void EPlayerControlHandler::EndPsiFloat() // 0x0053f580
{
    if (!m_psiFloating)
        return;
    m_psiFloating = false;
    g_endedPsiFloat = true;
    GetPlayerControl()->ClearPhysicsBit(0xe);
    GetPlayerControl()->GetThoughtBubble()->SetNewActionEx(g_bubbleActionClosePsiFloat, 0, true, 0);
}

void EPlayerControlHandler::CleanupReferences() // 0x0053f5f0
{
    EControlHandler::CleanupReferences();
}









