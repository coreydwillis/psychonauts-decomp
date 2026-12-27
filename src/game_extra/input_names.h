// The keys and buttons of the player's controls. Keyboard keys use DirectInput numbers.
// Names are provisional.
#ifndef PSY_INPUT_NAMES_H
#define PSY_INPUT_NAMES_H

enum {
    KEY_ESCAPE = 0x01,
    KEY_RETURN = 0x1c,
    KEY_SPACE = 0x39,
    INPUT_ACCEPT = 0x102,
    FIRST_GAMEPAD_INPUT = 0x110,
    LAST_GAMEPAD_INPUT = 0x137,
    FIRST_PAIR_INPUT = 0x13a,       // these are for two actions at once
    LAST_PAIR_INPUT = 0x13f
};

enum { NUM_ACTIONS = 21, NUM_SLOTS = 3 };

int IsGamepadInUse();                       // 0x00402700
bool IsInputDown(int input);                // 0x00405910
bool IsInputPressed(int input);             // 0x00405930
bool IsInputReleased(int input);            // 0x00405950
void ClearBinding(int action, int slot);    // 0x00405970
void ClearAllBindings();                    // 0x00405990
bool SetBinding(int action, int input, int slot);   // 0x004059b0
int GetBinding(int action, int slot);       // 0x00405b30
const char *GetBindingName(int action, int slot);   // 0x00405b50
const char *GetInputName(int input);        // 0x00405b90
int KeyToVirtualKey(int key);               // 0x00405bf0
bool IsActionPressed(int action);           // 0x00405d50
bool IsMenuInputPressed(int type);          // 0x00405db0
bool IsActiveGamepadInput(int input);       // 0x00504f20

#endif
