// Mouse and joystick settings and the menus that change them. The two settings are named
// after the saved variables they come from; the class names are made up.
#include "engine.h"

extern float g_mouseSensitivity;            // 0x0077e070
extern float g_joystickDeadzone;            // 0x0077e074

void SetMouseSensitivity(float sensitivity) // 0x004053e0
{
    g_mouseSensitivity = Clamp(sensitivity, 0.0f, 1.0f);
}

void SetJoystickDeadzone(float deadzone) // 0x00403600
{
    g_joystickDeadzone = Clamp(deadzone, 0.0f, 1.0f);
}

class EMenuSlider {
public:
    virtual void Vf00(); virtual void Vf04(); virtual void Vf08(); virtual void Vf0c();
    virtual void Vf10(); virtual void Vf14(); virtual void Vf18(); virtual void Vf1c();
    virtual void Vf20(); virtual void Vf24(); virtual void Vf28(); virtual void Vf2c();
    virtual void Vf30(); virtual void Vf34(); virtual void Vf38(); virtual void Vf3c();
    virtual void Vf40(); virtual void Vf44(); virtual void Vf48(); virtual void Vf4c();
    virtual float GetValue();               // 0x50, provisional name
};

class EControlsMenu {
public:
    void OnChange(EMenuSlider *item);

    char pad0[0x9c];
    EMenuSlider *m_mouseSensitivity;        // 0x9c
    EMenuSlider *m_joystickDeadzone;        // 0xa0
};

class EMouseMenu {
public:
    void OnChange(EMenuSlider *item);

    char pad0[0x94];
    EMenuSlider *m_mouseSensitivity;        // 0x94
};

void EControlsMenu::OnChange(EMenuSlider *item) // 0x00664330
{
    if (item == m_mouseSensitivity)
        SetMouseSensitivity(m_mouseSensitivity->GetValue());
    if (item == m_joystickDeadzone)
        SetJoystickDeadzone(m_joystickDeadzone->GetValue());
}

void EMouseMenu::OnChange(EMenuSlider *item) // 0x0066ad40
{
    if (item == m_mouseSensitivity)
        SetMouseSensitivity(m_mouseSensitivity->GetValue());
}
