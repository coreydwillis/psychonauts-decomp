// Action-table lookup helpers reconstructed from the supported Steam PE32.
// Roles come from original-only Boyd fixtures (docs/native-boyd-actions.md).
// Type, member and method names are provisional; only observed fields appear.
#include "engine.h"
#include "luafunc.h"
#include "classes.h"
#include "estring.h"
#include "player_actions.h"
#include "anim_manager.h"
#include <stdarg.h>

void FreeActionString(const char *text);     // 0x00406bd0, provisional name

EActionListItem::~EActionListItem() // 0x00407b00
{
    if (m_opcode == 3) {
        if (m_ref != -1)
            lua_unref(g_game->GetScriptManager()->GetState(), m_ref);
    } else if (m_opcode == 1 || m_opcode == 7) {
        FreeActionString(m_play.m_name);
    }
}

EActionState::~EActionState() // 0x00407c20
{
    FreeActionString(m_name);
}

EActionPos::EActionPos(EActionListItem *instruction) // 0x00407b70, 41
{
    m_instruction = instruction;
    m_anim = 0;
    m_done = false;
}

EActionState *EActionTable::GetState(unsigned short index) // 0x00407cf0, 52
{
    if (index >= m_rows.m_count)
        return 0;
    return &m_rows[index];
}

const char *EActionTable::GetStateName(unsigned short index) // 0x00407d30, 52
{
    if (index >= m_rows.m_count)
        return 0;
    return m_rows[index].m_name;
}

// Case-sensitive, first match wins; a miss returns 0xffff.
unsigned short EActionTable::GetStateIndex(const char *name) // 0x00407d70, 170
{
    for (unsigned int i = 0; i < m_rows.m_count; i++) {
        if (strcmp(name, m_rows[i].m_name) == 0)
            return (unsigned short)i;
    }
    return 0xffff;
}

EActionListItem *EActionTable::GetBeginStateEntry(unsigned short action) // 0x00407e20, 34
{
    return GetEntry(m_entryAction, action);
}

EActionListItem *EActionTable::GetEndStateEntry(unsigned short action) // 0x00407e50, 34
{
    return GetEntry(m_exitAction, action);
}

// Bounds-checked matrix lookup; 0xffff marks no transition.
EActionListItem *EActionTable::GetEntry(unsigned short from, unsigned short to) // 0x00407e80, 197
{
    if (!IsValidPair(from, to))
        return 0;
    unsigned short index = m_transitions[GetMatrixIndex(from, to)];
    if (index == 0xffff) {
        return 0;
    } else {
        unsigned short *entry = &m_transitions[from * m_rows.m_count + to];
        return &m_instructions[*entry];
    }
}

// Actor-side switching. Offsets 0xac/0xb0 are observed; 0x00440c70 remains external.
const char *EMeshEntity::GetActionName(int index) // 0x00440ac0, 79
{
    if (index == -1)
        index = m_currentAction;
    return m_actionTable ? m_actionTable->GetStateName((unsigned short)index) : 0;
}

bool EMeshEntity::SetNewActionEx(int index, int debug, bool flag, const char *state) // 0x00440b30, 117
{
    if (index == m_currentAction)
        return true;
    if (debug && index != m_currentAction)
        DebugPrintf("%s -> %s (%s)", GetActionName(-1), GetActionName(index), state ? state : "");
    return SetNewAction_internal(index, flag, state);
}

bool EMeshEntity::SetNewActionEx(const char *action, int debug, bool flag, const char *state) // 0x00440bb0, 80
{
    if (!m_actionTable)
        return false;
    int index = m_actionTable->GetStateIndex(action);
    return SetNewActionEx(index, debug, flag, state);
}

bool EMeshEntity::SetNewAction(const char *action, bool flag) // 0x00440c00, 108
{
    if (!m_actionTable)
        return false;
    unsigned short index = m_actionTable->GetStateIndex(action);
    if (m_currentAction == index)
        return true;
    if (index == 0xffff)
        return false;
    return SetNewAction_internal(index, flag, 0);
}
// Runs instructions until one waits; opcode 8 ends the sequence. 0x00441240 is external.
bool EMeshEntity::RunActions(EActionPos &step, bool flag) // 0x00441b00, 234
{
    while (step.m_instruction) {
        if (step.m_instruction->m_opcode == EActionListItem::END) {
            step.m_instruction = 0;
            step.m_anim = 0;
            return false;
        }
        if (!ExecuteAction(step, flag)) {
            if (!step.m_instruction)
                return false;
            EActionListItem *instruction = step.m_instruction;
            if (instruction->m_opcode == EActionListItem::PLAY_ANIM && instruction->m_play.m_looping && instruction->m_play.m_1 && step.m_anim) {
                return true;
            } else {
                return false;
            }
        } else {
            if (!step.m_instruction)
                return false;
            step.m_instruction++;
            step.m_anim = 0;
            if (step.m_instruction->m_opcode == EActionListItem::END)
                step.m_instruction = 0;
        }
    }
    return false;
}

static const float kIdleAnimationDelay = 15.0f;

void EMeshEntity::ResetIdleAnimationTimer() // 0x00440f50, 51
{
    m_idleAnimationTime = (float)g_game->GetTime() + kIdleAnimationDelay;
}

void EMeshEntity::ResetAction() // 0x00440b10, 24
{
    m_currentAction = -1;
}

bool EMeshEntity::InAction(int index) // 0x00441bf0, 32 (name provisional)
{
    return index == m_currentAction;
}
// Debug output switches; only the enabled byte of each eight-byte entry is read here.
struct EDebugChannel {
    bool m_enabled;
    char pad01[7];
};
extern EDebugChannel g_debugChannels[];
inline bool IsDebugChannelEnabled(int channel) { return g_debugChannels[channel].m_enabled; }

// Runs the exit transition, commits the new action, then runs the entry transition.
bool EMeshEntity::SetNewAction_internal(int index, bool flag, const char *state) // 0x00440c70, 734
{
    if (!m_actionTable)
        return false;
    if (IsDebugChannelEnabled(11)) {
        bool fromBase = m_currentAction == g_actionStand || m_currentAction == g_actionMovement ||
                        m_currentAction == g_actionIdleGeneral;
        bool toBase = index == g_actionStand || index == g_actionJump || index == g_actionMovement ||
                      index == g_actionIdleGeneral;
        if (1)
            DebugPrintf("%s -> %s", GetActionName(-1), GetActionName(index));
    }
    if (m_currentAction == -1) {
        unsigned short init = m_actionTable->GetStateIndex("Init");
        if (init == 0xffff)
            init = 0;
        m_currentAction = init;
    }
    if (m_currentAction == index)
        return true;
    if (index == -1)
        return false;
    EActionState *row = m_actionTable->GetState(m_currentAction);
    if (row->m_locked)
        return false;
    EActionListItem *transition = m_actionTable->GetEntry(m_currentAction, index);
    if (!transition) {
        const char *from = m_actionTable->GetStateName(m_currentAction);
        {
            const char *to = m_actionTable->GetStateName(index);
            DebugPrintf("no transition %s -> %s", from, to);
        }
        return false;
    }
    {
        *m_actionCursor = EActionPos(transition);
        int previous = m_currentAction;
        RunActions(EActionPos(m_actionTable->GetEndStateEntry(m_currentAction)), true);
        if (m_currentAction != previous)
            return true;
        m_previousAction = m_currentAction;
        m_currentAction = index;
        m_actionState = state;
        RunActions(EActionPos(m_actionTable->GetBeginStateEntry(m_currentAction)), true);
        onActionChanged();
        if (flag && m_currentAction == index)
            RunActions(*m_actionCursor, false);
        return true;
    }
}
void _AdjustAnimRoot(ESkelAnim_4954c0 *anim);     // 0x004418f0

int EMeshEntity::GetActionNumber(const char *name) // 0x00440a70
{
    if (!m_actionTable || !name)
        return m_currentAction;
    else
        return m_actionTable->GetStateIndex(name);
}

static bool s_playerActionsFound = false;   // 0x00783464
static bool s_bubbleActionsFound = false;   // 0x00783465

// Loads an action table. The tables of the player and of the thought bubble also set the
// action numbers, the first time only.
bool EMeshEntity::SetActionTable(const char *name, bool preload, int unknown) // 0x00440050
{
    ELogFile tableFile;
    if (!tableFile.OpenLog(name, 1))
        return false;
    if (m_actionTable) {
        delete m_actionTable;
        m_currentAction = -1;
        m_actionTable = 0;
    }
    unsigned int size = tableFile.CloseLog();
    void *buffer = new (0) EMemStorage[size];
    unsigned int amount = tableFile.Read(buffer, 1, size);
    tableFile.Close();
    if (amount != size) {
        // the release build leaves out a message here
    }
    EMemFile memory;
    memory.Open(buffer, amount, false, true);
    m_actionTable = new EActionTable;
    if (!m_actionTable->ReadActionTable(memory))
        return false;
    tableFile.Close();
    if (preload)
        m_actionTable->PreloadAnims();
    if (!s_playerActionsFound && (strstr(name, "dart.asd") || strstr(name, "Dart.asd") || strstr(name, "RazNew.asd"))) {
        g_actionPreload = GetActionNumber("_Preload");
        g_actionBubbleFall = GetActionNumber("Bubble Fall");
        g_actionBubbleHitHead = GetActionNumber("Bubble Hit Head");
        g_actionBubbleHover = GetActionNumber("Bubble Hover");
        g_actionBubbleIdle = GetActionNumber("Bubble Idle");
        g_actionBubbleJump = GetActionNumber("Bubble Jump");
        g_actionBubbleDoubleJump = GetActionNumber("Bubble Double Jump");
        g_actionBubbleMount = GetActionNumber("Bubble Mount");
        g_actionBubbleMountFast = GetActionNumber("Bubble Mount Fast");
        g_actionBubbleMountAir = GetActionNumber("Bubble Mount Air");
        g_actionBubbleSuperJump = GetActionNumber("Bubble Super Jump");
        g_actionBubbleWalk = GetActionNumber("Bubble Walk");
        g_actionCantileverGrab = GetActionNumber("Cantilever Grab");
        g_actionCantileverHang = GetActionNumber("Cantilever Hang");
        g_actionCantileverTurn = GetActionNumber("Cantilever Turn");
        g_actionCantileverDismountFwd = GetActionNumber("Cantilever Dismount Fwd");
        g_actionCantileverDismountBkwd = GetActionNumber("Cantilever Dismount Bkwd");
        g_actionZLockJump = GetActionNumber("ZLock Jump");
        g_actionClairvoyance = GetActionNumber("Clairvoyance");
        g_actionClimbLedge = GetActionNumber("Climb Ledge");
        g_actionCanoeIdle = GetActionNumber("Canoe Idle");
        g_actionCanoeMove = GetActionNumber("Canoe Move");
        g_actionCower = GetActionNumber("Cower");
        g_actionCreep = GetActionNumber("Creep");
        g_actionDeath = GetActionNumber("Death");
        g_actionDoNothing = GetActionNumber("Do Nothing");
        g_actionFall = GetActionNumber("Fall");
        g_actionFirestarting = GetActionNumber("Firestarting");
        g_actionFirestartingEnd = GetActionNumber("Firestarting End");
        g_actionHangLedge = GetActionNumber("Hang Ledge");
        g_actionHangShimmyL = GetActionNumber("Hang Shimmy L");
        g_actionHangShimmyR = GetActionNumber("Hang Shimmy R");
        g_actionHangStill = GetActionNumber("Hang Still");
        g_actionHangDismount = GetActionNumber("Hang Dismount");
        g_actionHit = GetActionNumber("Hit");
        g_actionHitHead = GetActionNumber("Hit Head");
        g_actionIdleGeneral = GetActionNumber("Idle General");
        g_actionInit = GetActionNumber("Init");
        g_actionIntoTheMind = GetActionNumber("Into The Mind");
        g_actionInvisibility = GetActionNumber("Invisibility");
        g_actionJump = GetActionNumber("Jump");
        g_actionDoubleJump = GetActionNumber("Double Jump");
        g_actionKnockBack = GetActionNumber("Knock Back");
        g_actionLadderDismountTop = GetActionNumber("Ladder Dismount Top");
        g_actionLadderDown = GetActionNumber("Ladder Down");
        g_actionLadderMountTop = GetActionNumber("Ladder Mount Top");
        g_actionLadderStill = GetActionNumber("Ladder Still");
        g_actionLadderUp = GetActionNumber("Ladder Up");
        g_actionLand = GetActionNumber("Land");
        g_actionLandHard = GetActionNumber("Land Hard");
        g_actionLandTumble = GetActionNumber("Land Tumble");
        g_actionLandHop = GetActionNumber("Land Hop");
        g_actionLedgeMount = GetActionNumber("Ledge Mount");
        g_actionMovement = GetActionNumber("Movement");
        g_actionMelee = GetActionNumber("Melee");
        g_actionAirMelee = GetActionNumber("Air Melee");
        g_actionMeleeFall = GetActionNumber("Melee Fall");
        g_actionBubbleAirMelee = GetActionNumber("Bubble Air Melee");
        g_actionBubbleMeleeFall = GetActionNumber("Bubble Melee Fall");
        g_actionPoleDismount = GetActionNumber("Pole Dismount");
        g_actionPoleDown = GetActionNumber("Pole Down");
        g_actionPoleStill = GetActionNumber("Pole Still");
        g_actionPoleUp = GetActionNumber("Pole Up");
        g_actionPopperFill = GetActionNumber("Popper Fill");
        g_actionPopperDrop = GetActionNumber("Popper Drop");
        g_actionPopperToss = GetActionNumber("Popper Toss");
        g_actionPsiActivate = GetActionNumber("PsiActivate");
        g_actionPsiBlast = GetActionNumber("Psi Blast");
        g_actionPsiBlastRecoil = GetActionNumber("Psi Blast Recoil");
        g_actionPsiFloat = GetActionNumber("Psi Float");
        g_actionRun = GetActionNumber("Run");
        g_actionShield = GetActionNumber("Shield");
        g_actionSlide = GetActionNumber("Slide");
        g_actionStand = GetActionNumber("Stand");
        g_actionStandReady = GetActionNumber("Stand Ready");
        g_actionTeeter = GetActionNumber("Teeter");
        g_actionTelekinesis = GetActionNumber("Telekinesis");
        g_actionTightropeFall = GetActionNumber("Tightrope Fall");
        g_actionTightropeIdle = GetActionNumber("Tightrope Idle");
        g_actionTightropeWalk = GetActionNumber("Tightrope Walk");
        g_actionTightropeTurn = GetActionNumber("Tightrope Turn");
        g_actionTrampolineLaunch = GetActionNumber("Trampoline Launch");
        g_actionTrapezeIdle = GetActionNumber("Trapeze Idle");
        g_actionTrapezeTurn = GetActionNumber("Trapeze Turn");
        g_actionWalk = GetActionNumber("Walk");
        g_actionWallDismountTop = GetActionNumber("Wall Dismount Top");
        g_actionWallStill = GetActionNumber("Wall Still");
        g_actionWallMove = GetActionNumber("Wall Move");
        g_actionWince = GetActionNumber("Wince");
        s_playerActionsFound = true;
    }
    if (!s_bubbleActionsFound && strstr(name, "ThoughtBubble.asd")) {
        g_bubbleActionFirestarting = GetActionNumber("Firestarting");
        g_bubbleActionInvisibility = GetActionNumber("Invisibility");
        g_bubbleActionTelekinesis = GetActionNumber("Telekinesis");
        g_bubbleActionOpen = GetActionNumber("Open");
        g_bubbleActionOpenPsiFloat = GetActionNumber("Open Psi Float");
        g_bubbleActionPsiFloat = GetActionNumber("Psi Float");
        g_bubbleActionClosePsiFloat = GetActionNumber("Close Psi Float");
        g_bubbleActionMount = GetActionNumber("Mount");
        g_bubbleActionMountFast = GetActionNumber("Mount Fast");
        g_bubbleActionMountAir = GetActionNumber("Mount Air");
        g_bubbleActionBallPop = GetActionNumber("Ball Pop");
        g_bubbleActionBallPopLinger = GetActionNumber("Ball Pop Linger");
        g_bubbleActionRoll = GetActionNumber("Roll");
        g_bubbleActionClose = GetActionNumber("Close");
        g_bubbleActionClosing = GetActionNumber("Closing");
        g_bubbleActionInactive = GetActionNumber("Inactive");
        g_bubbleActionPopperFill = GetActionNumber("Popper Fill");
        g_bubbleActionSnapTrap = GetActionNumber("Snap Trap");
        g_bubbleActionDoubleJump = GetActionNumber("Double Jump");
        g_bubbleActionIntoTheMind = GetActionNumber("Into The Mind");
        g_bubbleActionAirMelee = GetActionNumber("Bubble Air Melee");
        g_bubbleActionMeleeFall = GetActionNumber("Bubble Melee Fall");
        g_bubbleActionMeleeLand = GetActionNumber("Bubble Melee Land");
        s_bubbleActionsFound = true;
    }
    return true;
}

// Plays the animations of an action, changes to other actions and so on. False: wait.
bool EMeshEntity::ExecuteAction(EActionPos &cursor, bool flag) // 0x00441240
{
    EActionListItem *instruction = cursor.m_instruction;
    switch (instruction->m_opcode) {
    case EActionListItem::NOTHING:
    case EActionListItem::END:
        return true;
    case EActionListItem::PLAY_ANIM: {
        EPlayAnimStep *play = &instruction->m_play;
        if (cursor.m_anim && play->m_looping) {
            if (!IsPlayingAnim(cursor.m_anim)) {
                cursor.m_anim = 0;
                return true;
            } else if (cursor.m_done || cursor.m_anim->m_frame >= cursor.m_anim->m_numFrames) {
                cursor.m_done = false;
                cursor.m_anim = 0;
                return true;
            }
            return false;
        }
        if (!play->m_name) {
            // the release build leaves out a message here
        }
        EAnimPlayParams playParams;
        if (play->m_channel > 0)
            playParams.m_channel = play->m_channel;
        if (play->m_atFront)
            playParams.m_position = 0;
        EString newName;
        const char *file = play->m_name;
        float speed = 1.0f;
        if (play->m_replaceable && GetAlternateAnim(file, &newName, &speed))
            file = newName.GetData();
        if (m_actionState) {
            file = m_actionState;
            m_actionState = 0;
        }
        cursor.m_anim = LoadAnim(file, play->m_blend, play->m_looping != true, &playParams);
        if (play->m_stopOthers && cursor.m_anim) {
            EJoint *joint = cursor.m_anim->m_joint;
            TList<ESkelAnim_4954c0> &jointAnims = joint->m_skelAnims;
            ResourceListNode *entry;
            for (entry = jointAnims.Begin(false); jointAnims.IsValid(entry); jointAnims.StepBack(entry)) {
                if (jointAnims.Get(entry) == cursor.m_anim)
                    continue;
                jointAnims.Get(entry)->SetStopping(true);
            }
        }
        cursor.m_done = false;
        if (!cursor.m_anim) {
        } else {
            cursor.m_anim->m_speed *= speed;
            if (play->m_3)
                cursor.m_anim->m_48_6 = true;
            if (play->m_fixRoot)
                _AdjustAnimRoot(cursor.m_anim);
        }
        if (play->m_looping)
            return false;
        else
            cursor.m_anim = 0;
        break;
    }
    case EActionListItem::CHANGE_ACTION:
        SetNewActionEx(instruction->m_action, 0, !flag, 0);
        return false;
    case EActionListItem::CALL_SCRIPT: {
        lua_State *L = g_game->GetScriptManager()->GetState();
        lua_getref(L, instruction->m_ref);
        if (m_scriptObject)
            lua_getref(L, m_scriptObject->m_ref);
        else
            lua_pushnil(L);
        lua_call(L, 1, 0);
        return true;
    }
    case EActionListItem::WAIT:
        if (flag)
            return false;
        else
            return true;
    case EActionListItem::SET_PHYSICS:
        if (instruction->m_physics.m_isBit) {
            if (instruction->m_physics.m_warn && HasPhysicsBit(instruction->m_physics.m_bit) != instruction->m_physics.m_on) {
                GetActionName(m_previousAction);
                GetActionName(m_currentAction);
            }
            if (instruction->m_physics.m_on)
                SetPhysicsBit(instruction->m_physics.m_bit);
            else
                ClearPhysicsBit(instruction->m_physics.m_bit);
        } else {
            if (instruction->m_physics.m_warn && GetPhysics()->HasFlag(instruction->m_physics.m_mode) != instruction->m_physics.m_on) {
                GetActionName(m_previousAction);
                GetActionName(m_currentAction);
            }
            GetPhysics()->SetMode(instruction->m_physics.m_mode, instruction->m_physics.m_on);
            if (instruction->m_physics.m_mode == 2 && instruction->m_physics.m_on) {
                EPhysics *physics = m_physics;
                physics->SafeSetAbsPosition(EVec3(physics->GetLocalMatrix().GetTranslation()), 3, false);
            }
        }
        return true;
    case EActionListItem::EVENT:
        return ExecuteCustomAction(&cursor, flag, instruction);
    default:
        return false;
    }
    return true;
}

bool EMeshEntity::ExecuteCustomAction(EActionPos *cursor, bool flag, EActionListItem *instruction) // 0x00441080
{
    switch (instruction->m_event.m_kind) {
    case 1:
        return Action_PlayRandomIdle(cursor);
    case 2:
        SetPlayerControlsPaused(instruction->m_event.m_value != 0, false);
        return true;
    case 3:
        SetPlayerDontRun(instruction->m_event.m_value != 0);
        return true;
    case 4:
        if (cursor->m_startTime == 0.0f) {
            cursor->m_startTime = g_game->GetTime();
            return false;
        } else if (cursor->m_startTime + instruction->m_event.m_seconds < g_game->GetTime() || cursor->m_done) {
            cursor->m_done = false;
            return true;
        } else {
            return false;
        }
    }
    return false;
}

bool EMeshEntity::HasReachedActionAnim(float fraction) // 0x00441190
{
    EActionListItem *instruction = m_actionCursor->m_instruction;
    if (!instruction)
        return true;
    switch (instruction->m_opcode) {
    case EActionListItem::PLAY_ANIM:
        if (instruction->m_play.m_looping && m_actionCursor->m_anim && IsPlayingAnim(m_actionCursor->m_anim) &&
            m_actionCursor->m_anim->IsInterruptible(fraction))
            m_actionCursor->m_done = true;
        break;
    }
    return m_actionCursor->m_done;
}

// Loads the animations of all actions.
void EActionTable::PreloadAnims() // 0x004086f0
{
    for (TArrayIterator<EActionListItem> it(m_instructions); it.IsValid(); it.Next()) {
        if (it.Get().m_opcode == EActionListItem::PRELOAD_ANIM || it.Get().m_opcode == EActionListItem::PLAY_ANIM) {
            float priority = it.Get().m_opcode == EActionListItem::PLAY_ANIM ? 0.0f : it.Get().m_play.m_blend;
            EActionListItem *instruction = &it.Get();
            g_animManager->PreloadAnim(instruction->m_play.m_name, priority, 1);
        }
    }
}

bool EMeshEntity::InActionType(const char *text) // 0x00441c60
{
    const char *name = GetActionName(-1);
    if (!name)
        return false;
    return strstr(name, text) != 0;
}

// true when the entity runs one of the listed actions (indexes 1 to 150)
bool IsInAnyAction(EMeshEntity *ent, int action, ...) // 0x00441c10
{
    va_list args;
    va_start(args, action);
    while (action) {
        if (action < 0 || action > 150)
            return false;
        if (ent->m_currentAction == action)
            return true;
        action = va_arg(args, int);
    }
    return false;
}
