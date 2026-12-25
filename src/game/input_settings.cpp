// Mouse and joystick settings and the menus that change them.
#include "widgets.h"

extern float g_mouseSensitivity;            // 0x0077e070
extern float g_joystickDeadzone;            // 0x0077e074

void ClearMouseInput(int button);           // 0x004058e0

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

void SetKeyBindCallback(KeyBindCallbackFn fn, void *userData) // 0x00405b10
{
    ClearMouseInput(0);
    g_keyBindCallback = fn;
    g_keyBindUserData = userData;
}

void SetJoystickDeadzone(float deadzone) // 0x00403600
{
    g_joystickDeadzone = Clamp(deadzone, 0.0f, 1.0f);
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
