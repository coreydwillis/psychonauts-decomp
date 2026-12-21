// Action-table lookup helpers reconstructed from the supported Steam PE32.
// Roles come from original-only Boyd fixtures (docs/native-boyd-actions.md).
// Type, member and method names are provisional; only observed fields appear.
#include "engine.h"
#include "luafunc.h"
#include "classes.h"
#include <stdarg.h>

// Eight-byte header row.
struct EActionRow {
    const char *m_name;         // 0x0
    bool m_locked;              // 0x4, blocks switching away
    char pad05[3];
};

// 24-byte instruction record selected by the transition matrix.
struct EActionInstruction {
    int m_opcode;               // 0x0, 1 and 8 (end) observed here
    unsigned int m_args[3];     // 0x4
    unsigned char m_flag0 : 1;  // 0x10
    unsigned char m_flag1 : 1;
    unsigned char pad11[3];
    unsigned int m_arg14;       // 0x14
};

// Instruction cursor; the actor keeps a persistent one at 0xbc.
struct EActionCursor {
    EActionCursor(EActionInstruction *instruction);
    EActionInstruction *m_instruction; // 0x0, null when finished
    int m_elapsed;                     // 0x4
    bool m_active;                     // 0x8
};

// Partial, nonallocating view of a loaded action table.
struct EActionTable {
    EActionRow *GetRow(unsigned short index);
    const char *GetName(unsigned short index);
    unsigned short FindAction(const char *name);
    EActionInstruction *GetEntryTransition(unsigned short action);
    EActionInstruction *GetExitTransition(unsigned short action);
    EActionInstruction *GetTransition(unsigned short from, unsigned short to);

    // Row-major matrix offset.
    unsigned int GetMatrixIndex(unsigned short from, unsigned short to) {
        return from * m_count + to;
    }
    bool IsValidPair(unsigned short from, unsigned short to) {
        return from < m_count && to < m_count;
    }

    unsigned int m_flags : 5;                // 0x0, low bits
    unsigned int m_count : 27;               // 0x0
    unsigned int m_field04;                  // 0x4
    EActionRow *m_rows;                      // 0x8
    unsigned short *m_transitions;           // 0xc, row-major count x count
    unsigned int m_field10;                  // 0x10
    unsigned int m_field14;                  // 0x14
    EActionInstruction *m_instructions;      // 0x18
    unsigned short m_entryAction;            // 0x1c
    unsigned short m_exitAction;             // 0x1e
};

EActionCursor::EActionCursor(EActionInstruction *instruction) // 0x00407b70, 41
{
    m_instruction = instruction;
    m_elapsed = 0;
    m_active = false;
}

EActionRow *EActionTable::GetRow(unsigned short index) // 0x00407cf0, 52
{
    if (index >= m_count)
        return 0;
    return &m_rows[index];
}

const char *EActionTable::GetName(unsigned short index) // 0x00407d30, 52
{
    if (index >= m_count)
        return 0;
    return m_rows[index].m_name;
}

// Case-sensitive, first match wins; a miss returns 0xffff.
unsigned short EActionTable::FindAction(const char *name) // 0x00407d70, 170
{
    for (unsigned int i = 0; i < m_count; i++) {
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
        unsigned short *entry = &m_transitions[from * m_count + to];
        return &m_instructions[*entry];
    }
}

// Actor-side switching. Offsets 0xac/0xb0 are observed; 0x00440c70 remains external.
const char *ELookTrigger::GetActionState(int index) // 0x00440ac0, 79
{
    if (index == -1)
        index = m_currentAction;
    return m_actionTable ? m_actionTable->GetName((unsigned short)index) : 0;
}

bool ELookTrigger::ChangeAction(int index, int debug, bool flag, const char *state) // 0x00440b30, 117
{
    if (index == m_currentAction)
        return true;
    if (debug && index != m_currentAction)
        DebugPrintf("%s -> %s (%s)", GetActionState(-1), GetActionState(index), state ? state : "");
    return SwitchAction(index, flag, state);
}

bool ELookTrigger::SetNewActionState(const char *action, int debug, bool flag, const char *state) // 0x00440bb0, 80
{
    if (!m_actionTable)
        return false;
    int index = m_actionTable->FindAction(action);
    return ChangeAction(index, debug, flag, state);
}

bool ELookTrigger::SetNewAction(const char *action, bool flag) // 0x00440c00, 108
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
bool ELookTrigger::AdvanceStep(EActionCursor &step, bool flag) // 0x00441b00, 234
{
    while (step.m_instruction) {
        if (step.m_instruction->m_opcode == 8) {
            step.m_instruction = 0;
            step.m_elapsed = 0;
            return false;
        }
        if (!ExecuteStep(step, flag)) {
            if (!step.m_instruction)
                return false;
            EActionInstruction *instruction = step.m_instruction;
            if (instruction->m_opcode == 1 && instruction->m_flag0 && instruction->m_flag1 && step.m_elapsed) {
                return true;
            } else {
                return false;
            }
        } else {
            if (!step.m_instruction)
                return false;
            step.m_instruction++;
            step.m_elapsed = 0;
            if (step.m_instruction->m_opcode == 8)
                step.m_instruction = 0;
        }
    }
    return false;
}

static const float kIdleAnimationDelay = 15.0f;

void ELookTrigger::ResetIdleAnimationTimer() // 0x00440f50, 51
{
    m_idleAnimationTime = (float)g_game->GetTime() + kIdleAnimationDelay;
}

void ELookTrigger::ResetAction() // 0x00440b10, 24
{
    m_currentAction = -1;
}

bool ELookTrigger::IsCurrentAction(int index) // 0x00441bf0, 32 (name provisional)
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

// Action indices cached by name when the action table is set up.
extern int g_actionIdleGeneral; // "Idle General"
extern int g_actionJump;        // "Jump"
extern int g_actionMovement;    // "Movement"
extern int g_actionStand;       // "Stand"

// Only the virtual slot used below is observed.
struct ELookTriggerVirtuals {
    virtual void Vf00();
    virtual void Vf04();
    virtual void Vf08();
    virtual void Vf0c();
    virtual void Vf10();
    virtual void Vf14();
    virtual void Vf18();
    virtual void Vf1c();
    virtual void Vf20();
    virtual void OnActionChanged(); // 0x24
};

// Runs the exit transition, commits the new action, then runs the entry transition.
bool ELookTrigger::SwitchAction(int index, bool flag, const char *state) // 0x00440c70, 734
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
        ((ELookTriggerVirtuals *)this)->OnActionChanged();
        if (flag && m_currentAction == index)
            AdvanceStep(*m_actionCursor, false);
        return true;
    }
}
// true when the entity runs one of the listed actions (indexes 1 to 150)
bool IsInAnyAction(ELookTrigger *ent, int action, ...) // 0x00441c10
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
