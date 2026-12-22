// Action-table lookup helpers reconstructed from the supported Steam PE32.
// Roles come from original-only Boyd fixtures (docs/native-boyd-actions.md).
// Type, member and method names are provisional; only observed fields appear.
#include "engine.h"
#include "luafunc.h"
#include "classes.h"
#include "player_actions.h"
#include "anim_manager.h"
#include <stdarg.h>

void FreeActionString(const char *text);     // 0x00406bd0, provisional name

EActionInstruction::~EActionInstruction() // 0x00407b00
{
    if (m_opcode == 3) {
        if (m_ref != -1)
            lua_unref(g_game->GetScriptManager()->GetState(), m_ref);
    } else if (m_opcode == 1 || m_opcode == 7) {
        FreeActionString(m_play.m_name);
    }
}

EActionRow::~EActionRow() // 0x00407c20
{
    FreeActionString(m_name);
}

EActionCursor::EActionCursor(EActionInstruction *instruction) // 0x00407b70, 41
{
    m_instruction = instruction;
    m_anim = 0;
    m_done = false;
}

EActionRow *EActionTable::GetRow(unsigned short index) // 0x00407cf0, 52
{
    if (index >= m_rows.m_count)
        return 0;
    return &m_rows[index];
}

const char *EActionTable::GetName(unsigned short index) // 0x00407d30, 52
{
    if (index >= m_rows.m_count)
        return 0;
    return m_rows[index].m_name;
}

// Case-sensitive, first match wins; a miss returns 0xffff.
unsigned short EActionTable::FindAction(const char *name) // 0x00407d70, 170
{
    for (unsigned int i = 0; i < m_rows.m_count; i++) {
        if (strcmp(name, m_rows[i].m_name) == 0)
            return (unsigned short)i;
    }
    return 0xffff;
}

EActionInstruction *EActionTable::GetEntryTransition(unsigned short action) // 0x00407e20, 34
{
    return GetTransition(m_entryAction, action);
}

EActionInstruction *EActionTable::GetExitTransition(unsigned short action) // 0x00407e50, 34
{
    return GetTransition(m_exitAction, action);
}

// Bounds-checked matrix lookup; 0xffff marks no transition.
EActionInstruction *EActionTable::GetTransition(unsigned short from, unsigned short to) // 0x00407e80, 197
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
const char *EMeshEntity::GetActionState(int index) // 0x00440ac0, 79
{
    if (index == -1)
        index = m_currentAction;
    return m_actionTable ? m_actionTable->GetName((unsigned short)index) : 0;
}

bool EMeshEntity::ChangeAction(int index, int debug, bool flag, const char *state) // 0x00440b30, 117
{
    if (index == m_currentAction)
        return true;
    if (debug && index != m_currentAction)
        DebugPrintf("%s -> %s (%s)", GetActionState(-1), GetActionState(index), state ? state : "");
    return SwitchAction(index, flag, state);
}

bool EMeshEntity::SetNewActionState(const char *action, int debug, bool flag, const char *state) // 0x00440bb0, 80
{
    if (!m_actionTable)
        return false;
    int index = m_actionTable->FindAction(action);
    return ChangeAction(index, debug, flag, state);
}

bool EMeshEntity::SetNewAction(const char *action, bool flag) // 0x00440c00, 108
{
    if (!m_actionTable)
        return false;
    unsigned short index = m_actionTable->FindAction(action);
    if (m_currentAction == index)
        return true;
    if (index == 0xffff)
        return false;
    return SwitchAction(index, flag, 0);
}
// Runs instructions until one waits; opcode 8 ends the sequence. 0x00441240 is external.
bool EMeshEntity::AdvanceStep(EActionCursor &step, bool flag) // 0x00441b00, 234
{
    while (step.m_instruction) {
        if (step.m_instruction->m_opcode == EActionInstruction::END) {
            step.m_instruction = 0;
            step.m_anim = 0;
            return false;
        }
        if (!ExecuteStep(step, flag)) {
            if (!step.m_instruction)
                return false;
            EActionInstruction *instruction = step.m_instruction;
            if (instruction->m_opcode == EActionInstruction::PLAY_ANIM && instruction->m_play.m_looping && instruction->m_play.m_1 && step.m_anim) {
                return true;
            } else {
                return false;
            }
        } else {
            if (!step.m_instruction)
                return false;
            step.m_instruction++;
            step.m_anim = 0;
            if (step.m_instruction->m_opcode == EActionInstruction::END)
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

bool EMeshEntity::IsCurrentAction(int index) // 0x00441bf0, 32 (name provisional)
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
bool EMeshEntity::SwitchAction(int index, bool flag, const char *state) // 0x00440c70, 734
{
    if (!m_actionTable)
        return false;
    if (IsDebugChannelEnabled(11)) {
        bool fromBase = m_currentAction == g_actionStand || m_currentAction == g_actionMovement ||
                        m_currentAction == g_actionIdleGeneral;
        bool toBase = index == g_actionStand || index == g_actionJump || index == g_actionMovement ||
                      index == g_actionIdleGeneral;
        if (1)
            DebugPrintf("%s -> %s", GetActionState(-1), GetActionState(index));
    }
    if (m_currentAction == -1) {
        unsigned short init = m_actionTable->FindAction("Init");
        if (init == 0xffff)
            init = 0;
        m_currentAction = init;
    }
    if (m_currentAction == index)
        return true;
    if (index == -1)
        return false;
    EActionRow *row = m_actionTable->GetRow(m_currentAction);
    if (row->m_locked)
        return false;
    EActionInstruction *transition = m_actionTable->GetTransition(m_currentAction, index);
    if (!transition) {
        const char *from = m_actionTable->GetName(m_currentAction);
        {
            const char *to = m_actionTable->GetName(index);
            DebugPrintf("no transition %s -> %s", from, to);
        }
        return false;
    }
    {
        *m_actionCursor = EActionCursor(transition);
        int previous = m_currentAction;
        AdvanceStep(EActionCursor(m_actionTable->GetExitTransition(m_currentAction)), true);
        if (m_currentAction != previous)
            return true;
        m_previousAction = m_currentAction;
        m_currentAction = index;
        m_actionState = state;
        AdvanceStep(EActionCursor(m_actionTable->GetEntryTransition(m_currentAction)), true);
        Vf24();
        if (flag && m_currentAction == index)
            AdvanceStep(*m_actionCursor, false);
        return true;
    }
}
void FixLedgeAnim(ESkelAnimInstance *anim);     // 0x004418f0, provisional name

int EMeshEntity::FindAction(const char *name) // 0x00440a70
{
    if (!m_actionTable || !name)
        return m_currentAction;
    else
        return m_actionTable->FindAction(name);
}

static bool s_playerActionsFound = false;   // 0x00783464
static bool s_bubbleActionsFound = false;   // 0x00783465

// Loads an action table. The tables of the player and of the thought bubble also set the
// action numbers, the first time only.
bool EMeshEntity::SetActionTable(const char *name, bool preload, int unknown) // 0x00440050
{
    EFile tableFile;
    if (!tableFile.Open(name, 1))
        return false;
    if (m_actionTable) {
        delete m_actionTable;
        m_currentAction = -1;
        m_actionTable = 0;
    }
    unsigned int size = tableFile.GetSize();
    void *buffer = new (0) EMemStorage[size];
    unsigned int amount = tableFile.Read(buffer, 1, size);
    tableFile.Close();
    if (amount != size) {
        // the release build leaves out a message here
    }
    EMemFile memory;
    memory.Open(buffer, amount, false, true);
    m_actionTable = new EActionTable;
    if (!m_actionTable->Load(memory))
        return false;
    tableFile.Close();
    if (preload)
        m_actionTable->PreloadAnims();
    if (!s_playerActionsFound && (strstr(name, "dart.asd") || strstr(name, "Dart.asd") || strstr(name, "RazNew.asd"))) {
        g_actionPreload = FindAction("_Preload");
        g_actionBubbleFall = FindAction("Bubble Fall");
        g_actionBubbleHitHead = FindAction("Bubble Hit Head");
        g_actionBubbleHover = FindAction("Bubble Hover");
        g_actionBubbleIdle = FindAction("Bubble Idle");
        g_actionBubbleJump = FindAction("Bubble Jump");
        g_actionBubbleDoubleJump = FindAction("Bubble Double Jump");
        g_actionBubbleMount = FindAction("Bubble Mount");
        g_actionBubbleMountFast = FindAction("Bubble Mount Fast");
        g_actionBubbleMountAir = FindAction("Bubble Mount Air");
        g_actionBubbleSuperJump = FindAction("Bubble Super Jump");
        g_actionBubbleWalk = FindAction("Bubble Walk");
        g_actionCantileverGrab = FindAction("Cantilever Grab");
        g_actionCantileverHang = FindAction("Cantilever Hang");
        g_actionCantileverTurn = FindAction("Cantilever Turn");
        g_actionCantileverDismountFwd = FindAction("Cantilever Dismount Fwd");
        g_actionCantileverDismountBkwd = FindAction("Cantilever Dismount Bkwd");
        g_actionZLockJump = FindAction("ZLock Jump");
        g_actionClairvoyance = FindAction("Clairvoyance");
        g_actionClimbLedge = FindAction("Climb Ledge");
        g_actionCanoeIdle = FindAction("Canoe Idle");
        g_actionCanoeMove = FindAction("Canoe Move");
        g_actionCower = FindAction("Cower");
        g_actionCreep = FindAction("Creep");
        g_actionDeath = FindAction("Death");
        g_actionDoNothing = FindAction("Do Nothing");
        g_actionFall = FindAction("Fall");
        g_actionFirestarting = FindAction("Firestarting");
        g_actionFirestartingEnd = FindAction("Firestarting End");
        g_actionHangLedge = FindAction("Hang Ledge");
        g_actionHangShimmyL = FindAction("Hang Shimmy L");
        g_actionHangShimmyR = FindAction("Hang Shimmy R");
        g_actionHangStill = FindAction("Hang Still");
        g_actionHangDismount = FindAction("Hang Dismount");
        g_actionHit = FindAction("Hit");
        g_actionHitHead = FindAction("Hit Head");
        g_actionIdleGeneral = FindAction("Idle General");
        g_actionInit = FindAction("Init");
        g_actionIntoTheMind = FindAction("Into The Mind");
        g_actionInvisibility = FindAction("Invisibility");
        g_actionJump = FindAction("Jump");
        g_actionDoubleJump = FindAction("Double Jump");
        g_actionKnockBack = FindAction("Knock Back");
        g_actionLadderDismountTop = FindAction("Ladder Dismount Top");
        g_actionLadderDown = FindAction("Ladder Down");
        g_actionLadderMountTop = FindAction("Ladder Mount Top");
        g_actionLadderStill = FindAction("Ladder Still");
        g_actionLadderUp = FindAction("Ladder Up");
        g_actionLand = FindAction("Land");
        g_actionLandHard = FindAction("Land Hard");
        g_actionLandTumble = FindAction("Land Tumble");
        g_actionLandHop = FindAction("Land Hop");
        g_actionLedgeMount = FindAction("Ledge Mount");
        g_actionMovement = FindAction("Movement");
        g_actionMelee = FindAction("Melee");
        g_actionAirMelee = FindAction("Air Melee");
        g_actionMeleeFall = FindAction("Melee Fall");
        g_actionBubbleAirMelee = FindAction("Bubble Air Melee");
        g_actionBubbleMeleeFall = FindAction("Bubble Melee Fall");
        g_actionPoleDismount = FindAction("Pole Dismount");
        g_actionPoleDown = FindAction("Pole Down");
        g_actionPoleStill = FindAction("Pole Still");
        g_actionPoleUp = FindAction("Pole Up");
        g_actionPopperFill = FindAction("Popper Fill");
        g_actionPopperDrop = FindAction("Popper Drop");
        g_actionPopperToss = FindAction("Popper Toss");
        g_actionPsiActivate = FindAction("PsiActivate");
        g_actionPsiBlast = FindAction("Psi Blast");
        g_actionPsiBlastRecoil = FindAction("Psi Blast Recoil");
        g_actionPsiFloat = FindAction("Psi Float");
        g_actionRun = FindAction("Run");
        g_actionShield = FindAction("Shield");
        g_actionSlide = FindAction("Slide");
        g_actionStand = FindAction("Stand");
        g_actionStandReady = FindAction("Stand Ready");
        g_actionTeeter = FindAction("Teeter");
        g_actionTelekinesis = FindAction("Telekinesis");
        g_actionTightropeFall = FindAction("Tightrope Fall");
        g_actionTightropeIdle = FindAction("Tightrope Idle");
        g_actionTightropeWalk = FindAction("Tightrope Walk");
        g_actionTightropeTurn = FindAction("Tightrope Turn");
        g_actionTrampolineLaunch = FindAction("Trampoline Launch");
        g_actionTrapezeIdle = FindAction("Trapeze Idle");
        g_actionTrapezeTurn = FindAction("Trapeze Turn");
        g_actionWalk = FindAction("Walk");
        g_actionWallDismountTop = FindAction("Wall Dismount Top");
        g_actionWallStill = FindAction("Wall Still");
        g_actionWallMove = FindAction("Wall Move");
        g_actionWince = FindAction("Wince");
        s_playerActionsFound = true;
    }
    if (!s_bubbleActionsFound && strstr(name, "ThoughtBubble.asd")) {
        g_bubbleActionFirestarting = FindAction("Firestarting");
        g_bubbleActionInvisibility = FindAction("Invisibility");
        g_bubbleActionTelekinesis = FindAction("Telekinesis");
        g_bubbleActionOpen = FindAction("Open");
        g_bubbleActionOpenPsiFloat = FindAction("Open Psi Float");
        g_bubbleActionPsiFloat = FindAction("Psi Float");
        g_bubbleActionClosePsiFloat = FindAction("Close Psi Float");
        g_bubbleActionMount = FindAction("Mount");
        g_bubbleActionMountFast = FindAction("Mount Fast");
        g_bubbleActionMountAir = FindAction("Mount Air");
        g_bubbleActionBallPop = FindAction("Ball Pop");
        g_bubbleActionBallPopLinger = FindAction("Ball Pop Linger");
        g_bubbleActionRoll = FindAction("Roll");
        g_bubbleActionClose = FindAction("Close");
        g_bubbleActionClosing = FindAction("Closing");
        g_bubbleActionInactive = FindAction("Inactive");
        g_bubbleActionPopperFill = FindAction("Popper Fill");
        g_bubbleActionSnapTrap = FindAction("Snap Trap");
        g_bubbleActionDoubleJump = FindAction("Double Jump");
        g_bubbleActionIntoTheMind = FindAction("Into The Mind");
        g_bubbleActionAirMelee = FindAction("Bubble Air Melee");
        g_bubbleActionMeleeFall = FindAction("Bubble Melee Fall");
        g_bubbleActionMeleeLand = FindAction("Bubble Melee Land");
        s_bubbleActionsFound = true;
    }
    return true;
}

// Plays the animations of an action, changes to other actions and so on. False: wait.
bool EMeshEntity::ExecuteStep(EActionCursor &cursor, bool flag) // 0x00441240
{
    EActionInstruction *instruction = cursor.m_instruction;
    switch (instruction->m_opcode) {
    case EActionInstruction::NOTHING:
    case EActionInstruction::END:
        return true;
    case EActionInstruction::PLAY_ANIM: {
        EPlayAnimStep *play = &instruction->m_play;
        if (cursor.m_anim && play->m_looping) {
            if (!HasSkelAnim(cursor.m_anim)) {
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
        TArray<char> newName(0x1a, false, TArray<char>::VIA_BASE);
        const char *file = play->m_name;
        float speed = 1.0f;
        if (play->m_replaceable && ReplaceAnim(file, &newName, &speed))
            file = newName.GetData();
        if (m_actionState) {
            file = m_actionState;
            m_actionState = 0;
        }
        cursor.m_anim = PlayAnim(file, play->m_blend, play->m_looping != true, &playParams);
        if (play->m_stopOthers && cursor.m_anim) {
            EJoint *joint = cursor.m_anim->m_joint;
            TList<ESkelAnimInstance> &jointAnims = joint->m_skelAnims;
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
                FixLedgeAnim(cursor.m_anim);
        }
        if (play->m_looping)
            return false;
        else
            cursor.m_anim = 0;
        break;
    }
    case EActionInstruction::CHANGE_ACTION:
        ChangeAction(instruction->m_action, 0, !flag, 0);
        return false;
    case EActionInstruction::CALL_SCRIPT: {
        lua_State *L = g_game->GetScriptManager()->GetState();
        lua_getref(L, instruction->m_ref);
        if (m_scriptObject)
            lua_getref(L, m_scriptObject->m_ref);
        else
            lua_pushnil(L);
        lua_call(L, 1, 0);
        return true;
    }
    case EActionInstruction::WAIT:
        if (flag)
            return false;
        else
            return true;
    case EActionInstruction::SET_PHYSICS:
        if (instruction->m_physics.m_isBit) {
            if (instruction->m_physics.m_warn && HasPhysicsBit(instruction->m_physics.m_bit) != instruction->m_physics.m_on) {
                GetActionState(m_previousAction);
                GetActionState(m_currentAction);
            }
            if (instruction->m_physics.m_on)
                SetPhysicsBit(instruction->m_physics.m_bit);
            else
                ClearPhysicsBit(instruction->m_physics.m_bit);
        } else {
            if (instruction->m_physics.m_warn && GetPhysics()->HasFlag(instruction->m_physics.m_mode) != instruction->m_physics.m_on) {
                GetActionState(m_previousAction);
                GetActionState(m_currentAction);
            }
            GetPhysics()->SetMode(instruction->m_physics.m_mode, instruction->m_physics.m_on);
            if (instruction->m_physics.m_mode == 2 && instruction->m_physics.m_on) {
                EPhysics *physics = m_physics;
                physics->MoveTo(Vector3(physics->GetLocalMatrix().GetTranslation()), 3, false);
            }
        }
        return true;
    case EActionInstruction::EVENT:
        return RunActionEvent(&cursor, flag, instruction);
    default:
        return false;
    }
    return true;
}

bool EMeshEntity::RunActionEvent(EActionCursor *cursor, bool flag, EActionInstruction *instruction) // 0x00441080
{
    switch (instruction->m_event.m_kind) {
    case 1:
        return OnActionEvent(cursor);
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
    EActionInstruction *instruction = m_actionCursor->m_instruction;
    if (!instruction)
        return true;
    switch (instruction->m_opcode) {
    case EActionInstruction::PLAY_ANIM:
        if (instruction->m_play.m_looping && m_actionCursor->m_anim && HasSkelAnim(m_actionCursor->m_anim) &&
            m_actionCursor->m_anim->HasReached(fraction))
            m_actionCursor->m_done = true;
        break;
    }
    return m_actionCursor->m_done;
}

// Loads the animations of all actions.
void EActionTable::PreloadAnims() // 0x004086f0
{
    for (TArrayIterator<EActionInstruction> it(m_instructions); it.IsValid(); it.Next()) {
        if (it.Get().m_opcode == EActionInstruction::PRELOAD_ANIM || it.Get().m_opcode == EActionInstruction::PLAY_ANIM) {
            float priority = it.Get().m_opcode == EActionInstruction::PLAY_ANIM ? 0.0f : it.Get().m_play.m_blend;
            EActionInstruction *instruction = &it.Get();
            g_animManager->PreloadAnim(instruction->m_play.m_name, priority, 1);
        }
    }
}

bool EMeshEntity::IsCurrentActionNamed(const char *text) // 0x00441c60
{
    const char *name = GetActionState(-1);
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
