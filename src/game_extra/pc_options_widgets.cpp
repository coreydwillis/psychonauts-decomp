// PC Options menu widgets (advanced, camera, display, keyboard bindings, top-level options).
#include "widgets.h"
#include "classes.h"
#include "input_names.h"

typedef bool (*KeyBindCallbackFn)(int key, bool pressed, void *userData);
void SetKeyBindCallback(KeyBindCallbackFn fn, void *userData); // 0x00405b10

extern bool g_waitingForKeyBind;    // 0x0078d254
extern const float g_minGamma;      // 0x0071b708 (0.25f)
extern const float g_maxGamma;      // 0x0071b70c (2.5f)

class ECameraOptionsWidget : public EWidgetMenu {
public:
    virtual ~ECameraOptionsWidget();        // 0x00666740

    char pad90[0x10];
    EWidget *m_a0;                          // 0xa0
    EWidget *m_a4;                          // 0xa4
    EWidget *m_a8;                          // 0xa8
};

ECameraOptionsWidget::~ECameraOptionsWidget() // 0x00666740
{
    delete m_a0;
    delete m_a4;
    delete m_a8;
}

struct EDisplayModeInfo {
    int width;
    int height;
    int m_8;
};

class EDisplayOptionsWidget : public EWidgetMenu {
public:
    virtual void OnCancel(EWidget *widget); // 0x00667870
    EDisplayModeInfo *FindDisplayMode(int width, int height); // 0x00668510

    char pad90[0x24];
    ESlider *m_gammaSlider;                 // 0xb4
    TArray<EDisplayModeInfo> m_modes;       // 0xb8
};

void EDisplayOptionsWidget::OnCancel(EWidget *widget) // 0x00667870
{
    if (widget == m_gammaSlider) {
        float gamma = m_gammaSlider->GetValue() * (g_maxGamma - g_minGamma) + g_minGamma;
        g_game->m_renderer->SetGamma(Vector3(gamma, gamma, gamma), false);
    }
}

EDisplayModeInfo *EDisplayOptionsWidget::FindDisplayMode(int width, int height) // 0x00668510
{
    for (unsigned int i = 0; i < m_modes.GetCount(); i++) {
        EDisplayModeInfo *mode = &m_modes[i];
        if (mode->width == width && mode->height == height)
            return mode;
    }
    return 0;
}

class EKeyBindButton : public ETextButton {
public:
    EKeyBindButton(int action, int slot);   // 0x00668720
    virtual ~EKeyBindButton();              // 0x006687c0
    virtual void OnClick(EWidget *widget);  // 0x006689f0
    void OnKeyBound(int key);               // 0x00668a40

    int m_slot;                             // 0x98
    int m_action;                           // 0x9c
    bool m_waiting;                         // 0xa0
};

bool KeyBindCallback(int key, bool pressed, void *userData) // 0x006686e0
{
    if (pressed) {
        if (key != 1) {
            ((EKeyBindButton *)userData)->OnKeyBound(key);
        } else {
            g_waitingForKeyBind = false;
            ((EKeyBindButton *)userData)->m_waiting = false;
        }
        return false;
    }
    return true;
}

EKeyBindButton::EKeyBindButton(int action, int slot) // 0x00668720
    : ETextButton(0)
{
    m_waiting = false;
    m_slot = slot;
    m_action = action;
    SetSize(Vector2(175.0f, 16.0f));
}

EKeyBindButton::~EKeyBindButton() // 0x006687c0
{
}

void EKeyBindButton::OnClick(EWidget *widget) // 0x006689f0
{
    if (g_waitingForKeyBind)
        return;
    EWidget::OnClick(widget);
    SetKeyBindCallback(KeyBindCallback, this);
    g_waitingForKeyBind = true;
    m_waiting = true;
}

void EKeyBindButton::OnKeyBound(int key) // 0x00668a40
{
    SetBinding(m_action, key, m_slot);
    g_waitingForKeyBind = false;
    m_waiting = false;
}

struct EKBWidgetRow {
    ~EKBWidgetRow() {}
    POOL_ELEMENT_DELETE
    int m_0;
};

class EKBWidgetGrid : public EWidget {
public:
    virtual ~EKBWidgetGrid();               // 0x00669a60
    void Scroll(int dir);                   // 0x0066a150
    void ResetDefaults();                   // 0x0066a300
    void Cancel();                          // 0x0066a3f0
    void Save();                            // 0x0066a4e0

    void *m_7c;                             // 0x7c
    TArray<EKBWidgetRow *> m_rows;          // 0x80
};

EKBWidgetGrid::~EKBWidgetGrid() // 0x00669a60
{
    for (unsigned int i = 0; i < m_rows.GetCount(); i++)
        delete m_rows[i];
}

class EKeyboardBindingsWidget : public EWidgetMenu {
public:
    virtual ~EKeyboardBindingsWidget();     // 0x00669330
    virtual void OnClick(EWidget *widget);  // 0x00669350

    EKBWidgetGrid *m_grid;                  // 0x90
    EWidget *m_94;                          // 0x94
    EWidget *m_acceptButton;                // 0x98
    EWidget *m_defaultButton;               // 0x9c
    EWidget *m_cancelButton;                // 0xa0
    EWidget *m_upButton;                    // 0xa4
    EWidget *m_downButton;                  // 0xa8
};

EKeyboardBindingsWidget::~EKeyboardBindingsWidget() // 0x00669330
{
}

void EKeyboardBindingsWidget::OnClick(EWidget *widget) // 0x00669350
{
    if (widget == m_cancelButton) {
        m_grid->Cancel();
        Close(true);
    } else if (widget == m_defaultButton) {
        m_grid->ResetDefaults();
    } else if (widget == m_acceptButton) {
        m_grid->Save();
        Close(true);
    } else if (widget == m_upButton) {
        m_grid->Scroll(-1);
    } else if (widget == m_downButton) {
        m_grid->Scroll(1);
    }
}

class EPCOptionsWidget : public EWidgetMenu {
public:
    virtual ~EPCOptionsWidget();            // 0x0066b5c0

    char pad90[0x14];
    EWidgetMenu *m_soundOptions;            // 0xa4
    EWidgetMenu *m_displayOptions;          // 0xa8
    EWidgetMenu *m_controlsOptions;         // 0xac
};

EPCOptionsWidget::~EPCOptionsWidget() // 0x0066b5c0
{
    delete m_displayOptions;
    delete m_soundOptions;
    delete m_controlsOptions;
}
