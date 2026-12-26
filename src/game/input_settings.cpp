// Mouse and joystick settings and the menus that change them.
#include "widgets.h"

extern float g_mouseSensitivity;            // 0x0077e070
extern float g_joystickDeadzone;            // 0x0077e074
extern bool g_xinputConnected;              // 0x00782f00
extern bool g_mouseCaptured;                // 0x00782f02
extern float g_mouseDeltaX;                 // 0x00782f04
extern float g_mouseDeltaY;                 // 0x00782f08
extern unsigned char g_keyState[0x140];     // 0x00782130

int GetBinding(int action, int slot);       // 0x00405b30
void ClearMouseInput(bool full);            // 0x004058e0

typedef bool (*KeyBindCallbackFn)(int key, bool pressed, void *userData);
extern KeyBindCallbackFn g_keyBindCallback; // 0x00782f14
extern void *g_keyBindUserData;             // 0x00782f18

void SetMouseSensitivity(float sensitivity) // 0x004053e0
{
    g_mouseSensitivity = Clamp(sensitivity, 0.0f, 1.0f);
}

float GetMouseSensitivity() // 0x00405430
{
    return g_mouseSensitivity;
}

bool IsMouseCaptured() // 0x00405440
{
    return g_mouseCaptured;
}

void GetMouseDelta(float *dx, float *dy) // 0x00405450
{
    *dx = g_mouseDeltaX;
    *dy = g_mouseDeltaY;
}

void NotifyKeyBindCallback(int key) // 0x00405550
{
    if (g_keyBindCallback) {
        if (!g_keyBindCallback(key, true, g_keyBindUserData)) {
            g_keyBindCallback = 0;
            g_keyBindUserData = 0;
        }
    }
}

void ClearKeyEdgeFlags() // 0x00405590
{
    for (unsigned int i = 0; i < 0x140; i++) {
        g_keyState[i] &= ~6;
    }
}

void ClearMouseInput(bool full) // 0x004058e0
{
    if (full)
        memset(g_keyState, 0, 0x140);
    else
        ClearKeyEdgeFlags();
}

void SetKeyBindCallback(KeyBindCallbackFn fn, void *userData) // 0x00405b10
{
    ClearMouseInput(false);
    g_keyBindCallback = fn;
    g_keyBindUserData = userData;
}

void SetJoystickDeadzone(float deadzone) // 0x00403600
{
    g_joystickDeadzone = Clamp(deadzone, 0.0f, 1.0f);
}

float GetJoystickDeadzone() // 0x00403650
{
    return g_joystickDeadzone;
}

struct EGamepadAxes {
    int m_00;                       // 0x00
    int m_04;                       // 0x04
    int m_axes[6];                  // 0x08..0x1c
};

int GetBoundAxisValue(int action, const EGamepadAxes *axes) // 0x00403960
{
    for (unsigned int i = 0; i < 3; i++) {
        int slot = i;
        int binding = GetBinding(action, slot);
        switch (binding) {
        case 0x13a: return axes->m_axes[0];
        case 0x13b: return axes->m_axes[1];
        case 0x13c: return axes->m_axes[2];
        case 0x13d: return axes->m_axes[3];
        case 0x13e: return axes->m_axes[4];
        case 0x13f: return axes->m_axes[5];
        }
    }
    return 0;
}

struct EGamepadState {
    int m_00;                       // 0x00
    int m_04;                       // 0x04
    int m_08;                       // 0x08
    int m_0c;                       // 0x0c
    unsigned char m_10[12];         // 0x10
    char pad1c[0x34 - 0x1c];
    unsigned char m_prevButtons[12];// 0x34
    unsigned char m_buttons[12];    // 0x40
    int m_4c;                       // 0x4c
    char pad50[0x6c - 0x50];
    int m_6c;                       // 0x6c
    char pad70[0x7c - 0x70];
    bool m_7c;                      // 0x7c
};

void ClearGamepadState(EGamepadState *state) // 0x00403a10
{
    state->m_0c = 0;
    state->m_00 = 0;
    state->m_08 = 0;
    state->m_04 = 0;
    for (int i = 0; i < 12; i++) {
        state->m_buttons[i] = 0;
        state->m_10[i] = 0;
    }
    state->m_4c = -1;
    state->m_6c = -1;
    state->m_7c = false;
}

void SavePrevGamepadButtons(EGamepadState *state) // 0x00403a90
{
    for (int i = 0; i < 12; i++) {
        state->m_prevButtons[i] = state->m_buttons[i];
    }
}

bool IsXInputConnected() // 0x004067c0
{
    return g_xinputConnected;
}

void *AlignedAlloc16(unsigned int size) // 0x00406bb0
{
    void *p = _aligned_malloc(size, 16);
    return p;
}

void AlignedFree16(void *ptr) // 0x00406bd0
{
    void *p = ptr;
    _aligned_free(p);
}

struct EProfileOptionEntry {
    EProfileOptionEntry(const char *name, bool flag); // 0x00407ba0

    char *m_name;                   // 0x00
    bool m_flag;                    // 0x04
};

EProfileOptionEntry::EProfileOptionEntry(const char *name, bool flag) // 0x00407ba0
{
    m_flag = flag;
    int len = strlen(name);
    char *copy = (char *)AlignedAlloc16(len + 1);
    strncpy(copy, name, len + 1);
    m_name = copy;
}

class EControlsMenu {
public:
    void OnChange(ESlider *item);

    char pad0[0x9c];
    ESlider *m_mouseSensitivity;            // 0x9c
    ESlider *m_joystickDeadzone;            // 0xa0
};

void EControlsMenu::OnChange(ESlider *item) // 0x00664330
{
    if (item == m_mouseSensitivity)
        SetMouseSensitivity(m_mouseSensitivity->GetValue());
    if (item == m_joystickDeadzone)
        SetJoystickDeadzone(m_joystickDeadzone->GetValue());
}

class EMouseOptionsWidget : public EWidgetMenu {
public:
    virtual ~EMouseOptionsWidget();         // 0x0066acc0
    virtual void OnClick(EWidget *widget);  // 0x0066ace0
    virtual void OnCancel(EWidget *widget); // 0x0066ad40
    virtual void Open();                    // 0x0066ad80

    EWidget *m_backButton;                  // 0x90
    ESlider *m_mouseSensitivity;            // 0x94
};

EMouseOptionsWidget::~EMouseOptionsWidget() // 0x0066acc0
{
}

void EMouseOptionsWidget::OnClick(EWidget *widget) // 0x0066ace0
{
    if (widget == m_backButton)
        Close(true);
    else if (widget == m_mouseSensitivity)
        SetMouseSensitivity(m_mouseSensitivity->GetValue());
}

void EMouseOptionsWidget::OnCancel(EWidget *widget) // 0x0066ad40
{
    if (widget == m_mouseSensitivity)
        SetMouseSensitivity(m_mouseSensitivity->GetValue());
}

void EMouseOptionsWidget::Open() // 0x0066ad80
{
    EWidgetMenu::Open();
    m_mouseSensitivity->SetValue(GetMouseSensitivity());
}
