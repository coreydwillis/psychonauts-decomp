// The keys and buttons of the player's controls. Names are provisional.
#include <string.h>
#include "input_names.h"

extern "C" {
__declspec(dllimport) void *__stdcall GetKeyboardLayout(unsigned long thread);
__declspec(dllimport) unsigned int __stdcall MapVirtualKeyExA(unsigned int code, unsigned int type, void *layout);
}

enum { INPUT_DOWN = 1, INPUT_PRESSED = 2, INPUT_RELEASED = 4 };

extern int g_gamepadCount;                          // 0x00782ef4
extern bool g_gamepadAllowed;                       // 0x0077e060
extern bool g_gamepadFound;                         // 0x00782f00
extern bool g_useKeyboardLayout;                    // 0x0077e061
extern int g_bindings[NUM_SLOTS][NUM_ACTIONS];      // 0x00782008
extern unsigned char g_inputState[];                // 0x00782130
extern const char *g_virtualKeyNames[];             // 0x00782420
extern const char *g_inputNames[];                  // 0x00782820
extern const char *g_actionSettings[];              // 0x00782d20
extern int g_77e080[];                              // 0x0077e080

int IsGamepadInUse() // 0x00402700
{
    return g_gamepadCount || (g_gamepadAllowed && g_gamepadFound);
}

bool IsInputDown(int input) // 0x00405910
{
    return (g_inputState[input] & INPUT_DOWN) != 0;
}

bool IsInputPressed(int input) // 0x00405930
{
    return (g_inputState[input] & INPUT_PRESSED) != 0;
}

bool IsInputReleased(int input) // 0x00405950
{
    return (g_inputState[input] & INPUT_RELEASED) != 0;
}

void ClearBinding(int action, int slot) // 0x00405970
{
    g_bindings[slot][action] = 0;
}

void ClearAllBindings() // 0x00405990
{
    memset(g_bindings, 0, sizeof(g_bindings));
}

// Takes the input away from the action that had it. The inputs that come in pairs only work
// for actions 17 to 20, and are then set for both actions of a pair.
bool SetBinding(int action, int input, int slot) // 0x004059b0
{
    if (!input) {
        ClearBinding(action, slot);
        return true;
    }
    if (!g_inputNames[input])
        return false;
    bool isPair = input >= FIRST_PAIR_INPUT && input <= LAST_PAIR_INPUT;
    if (isPair && action != 17 && action != 18 && action != 19 && action != 20)
        return false;
    for (unsigned int i = 0; i < NUM_SLOTS; i++) {
        for (int j = 0; j < NUM_ACTIONS; j++) {
            if (g_bindings[i][j] == input)
                g_bindings[i][j] = 0;
        }
    }
    g_bindings[slot][action] = input;
    if (isPair) {
        if (action == 17)
            g_bindings[slot][18] = input;
        else if (action == 18)
            g_bindings[slot][17] = input;
        else if (action == 19)
            g_bindings[slot][20] = input;
        else if (action == 20)
            g_bindings[slot][19] = input;
    }
    return true;
}

int GetBinding(int action, int slot) // 0x00405b30
{
    return g_bindings[slot][action];
}

const char *GetBindingName(int action, int slot) // 0x00405b50
{
    return GetInputName(g_bindings[slot][action]);
}

const char *GetActionSetting(int action) // 0x00405b70
{
    return g_actionSettings[action];
}

int Get77e080(int index) // 0x00405b80
{
    return g_77e080[index];
}

// Prefers the name on the player's own keyboard.
const char *GetInputName(int input) // 0x00405b90
{
    int key = g_useKeyboardLayout ? KeyToVirtualKey(input) : 0;
    if (key && g_virtualKeyNames[key])
        return g_virtualKeyNames[key];
    else
        return g_inputNames[input];
}

int KeyToVirtualKey(int key) // 0x00405bf0
{
    int result = MapVirtualKeyExA(key, 1, GetKeyboardLayout(0));
    return result;
}

bool IsActionPressed(int action) // 0x00405d50
{
    for (unsigned int i = 0; i < NUM_SLOTS; i++) {
        int input = g_bindings[i][action];
        if (input && IsInputPressed(input))
            return true;
    }
    return false;
}

// 0 to accept, 1 to go back.
bool IsMenuInputPressed(int type) // 0x00405db0
{
    switch (type) {
    case 0:
        if (IsInputPressed(KEY_RETURN) || IsInputPressed(KEY_SPACE) || IsInputPressed(INPUT_ACCEPT) || IsActionPressed(4))
            return true;
        break;
    case 1:
        if (IsInputPressed(KEY_ESCAPE) || IsActionPressed(7))
            return true;
        break;
    }
    return false;
}
