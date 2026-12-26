// The widgets of the menus. Class names come from the game's type information;
// member and function names are provisional.
#ifndef PSY_WIDGETS_H
#define PSY_WIDGETS_H

#include "engine.h"
#include "sprites.h"

struct EDataElement {
    unsigned int m_dataId;          // 0x04 in a widget
};

class EWidget : public EDataElement {
public:
    enum { DISABLED = 1, HOVERED = 2, ENTERED = 4, LEFT = 8, VISIBLE = 0x10 };

    EWidget();
    virtual ~EWidget();                                 // 0x00676860
    virtual void Update();                              // 0x04, 0x006768e0
    virtual void HandleInput();                         // 0x08, 0x00676be0
    virtual void Draw();                                // 0x0c, 0x00676d00
    virtual void UpdateLayout();                        // 0x10, 0x00676950
    virtual void OnDraw();                              // 0x14, 0x00676d80
    virtual void OnClick(EWidget *widget);              // 0x18, 0x00676d90
    virtual void OnChange(EWidget *widget);             // 0x1c, 0x00676dd0
    virtual void OnCancel(EWidget *widget);             // 0x20, 0x00676e00
    virtual void OnEnter(EWidget *widget);              // 0x24, 0x00676e30
    virtual void OnLeave(EWidget *widget);              // 0x28, 0x00676e60
    virtual void SetPosition(const Vector2 &position);  // 0x2c, 0x00676e90
    virtual void SetSize(const Vector2 &size);          // 0x30, 0x00676f20
    virtual void SetColor(const Color &color);          // 0x34, 0x00676f50
    virtual Vector2 GetPosition();                      // 0x38, 0x00676f80
    virtual Vector2 GetSize();                          // 0x3c, 0x00676fb0
    virtual Color GetColor();                           // 0x40, 0x00677030
    virtual bool IsClicked();                           // 0x44, 0x00676b90
    virtual void SetEnabled(bool enabled);              // 0x48, 0x00677060

    void SetVisible(bool visible);
    void AddChild(EWidget *child);
    void SetLayer(int layer);
    void SetScale(const Vector2 &scale);
    void DrawTexture(void *texture, const ERect &rect, const Color &color, int layer, bool shadow, float angle);
    void ScaleRect(ERect &rect, const Vector2 &scale);
    void DrawLine(const Vector2 &from, const Vector2 &to, const Color &color, float width);
    void DrawFrame(const ERect &rect, const Color &color);

    bool HasFlag(int flag) const { return (m_flags & flag) != 0; }
    bool IsEnabled() const { return !(m_flags & DISABLED); }
    POOL_ELEMENT_DELETE

    int m_flags;                    // 0x08
    ERect m_rect;                   // 0x0c, relative to the parent
    ERect m_screenRect;             // 0x1c
    Color m_color;                  // 0x2c
    Color m_hoverColor;             // 0x3c
    Vector2 m_scale;                // 0x4c
    int m_layer;                    // 0x54
    int m_58;                       // 0x58
    EWidget *m_parent;              // 0x5c
    TList<EWidget> m_children;      // 0x60
    bool m_active;                  // 0x78
};

class EWidgetMenu : public EWidget {
public:
    EWidgetMenu();
    virtual ~EWidgetMenu();                             // 0x00677790
    virtual void OnDraw();                              // 0x14, 0x00677900
    virtual void Open();                                // 0x4c, 0x006777b0
    virtual void Close(bool accept);                    // 0x50, 0x00677880

    static void UpdateCurrent();
    static EWidgetMenu *s_current;  // 0x0078d2e4

    EWidgetMenu *m_next;            // 0x7c, opens when this one was accepted
    void *m_texture;                // 0x80
    float m_time;                   // 0x84
    bool m_opening;                 // 0x88
    bool m_accepted;                // 0x89
    EWidgetMenu *m_previous;        // 0x8c, opens when this one was left
};

class ETextButton : public EWidget {
public:
    ETextButton(const char *text);
    virtual ~ETextButton();                             // 0x00677e10
    virtual void OnDraw();                              // 0x14, 0x00677e30
    virtual void SetText(const char *text);             // 0x4c, 0x00677fb0

    void FitToText();

    Color m_shadowColor;            // 0x7c
    const char *m_text;             // 0x8c, a text id
    class EFont *m_font;            // 0x90
    bool m_centered;                // 0x94
    void SetCentered(bool centered) { m_centered = centered; }
    POOL_ELEMENT_NEW
};

class ECheckBox : public EWidget {
public:
    ECheckBox();
    POOL_ELEMENT_NEW
    virtual ~ECheckBox();                               // 0x00678250
    virtual void OnDraw();                              // 0x14, 0x00678270
    virtual void OnClick(EWidget *widget);              // 0x18, 0x00678360
    virtual void SetChecked(bool checked);              // 0x4c, 0x006781e0
    virtual bool IsChecked();                           // 0x50, 0x00678200

    bool m_checked;                 // 0x7c
    void *m_boxTexture;             // 0x80
    void *m_checkTexture;           // 0x84
    Color m_checkColor;             // 0x88
};

class ELabelCheckBox : public EWidget {
public:
    ELabelCheckBox();
    virtual ~ELabelCheckBox();                          // 0x006784e0
    virtual void OnClick(EWidget *widget);              // 0x18, 0x00678710
    virtual void SetSize(const Vector2 &size);          // 0x30, 0x00678500
    virtual bool IsChecked();                           // 0x4c, 0x006786c0
    virtual void SetChecked(bool checked);              // 0x50, 0x006786e0
    virtual void SetText(const char *text);             // 0x54, 0x00678690

    ECheckBox *m_checkBox;          // 0x7c
    ETextButton *m_label;           // 0x80
};

class EBitmapButton : public EWidget {
public:
    EBitmapButton(void *texture);
    POOL_ELEMENT_NEW
    virtual ~EBitmapButton();                           // 0x00678850
    virtual void OnDraw();                              // 0x14, 0x00678870
    virtual void FitToTexture();                        // 0x4c, 0x00678920

    bool m_shadow;                  // 0x7c
    void *m_texture;                // 0x80
    float m_angle;                  // 0x84
    Color m_pressedColor;           // 0x88
};

struct ELeftRightSelectorItem {
    ELeftRightSelectorItem() { m_name = 0; m_data = 0; }
    ELeftRightSelectorItem(const char *name, void *data); // 0x006789b0
    ~ELeftRightSelectorItem();                            // 0x006789e0
    POOL_ELEMENT_DELETE

    char *m_name;                   // 0x00
    void *m_data;                   // 0x04
};

template <> inline void TArray<ELeftRightSelectorItem>::Clear()
{
    if (ArrayClearUsesElementLoop<ELeftRightSelectorItem>::value) {
        for (unsigned int i = 0; i < m_count; i++)
            ((ELeftRightSelectorItem *)m_data)[i].~ELeftRightSelectorItem();
    }
    Reserve(sizeof(ELeftRightSelectorItem), 0);
}

class ELeftRightSelector : public EWidget {
public:
    ELeftRightSelector();                               // 0x00678a10
    virtual ~ELeftRightSelector();                      // 0x00678cd0
    virtual void OnDraw();                              // 0x14, 0x00678f20
    virtual void OnClick(EWidget *widget);              // 0x18, 0x00679160
    virtual void SetSize(const Vector2 &size);          // 0x30, 0x00678d20
    virtual void SetEnabled(bool enabled);              // 0x48, 0x00678ec0

    void AddItem(const char *name, void *data);         // 0x00679230
    void SetIndex(int index);                           // 0x006792a0
    void ClearItems();                                  // 0x00679330
    ELeftRightSelectorItem *GetCurItem();               // 0x00679360

    void *m_7c;                     // 0x7c
    void *m_bgTexture;              // 0x80
    EBitmapButton *m_rightButton;   // 0x84
    EBitmapButton *m_leftButton;    // 0x88
    int m_index;                    // 0x8c
    class EFont *m_font;            // 0x90
    TArray<ELeftRightSelectorItem> m_items; // 0x94
};

class ESlider : public EWidget {
public:
    ESlider();                                          // 0x006793a0
    virtual ~ESlider();                                 // 0x006794a0
    virtual void OnDraw();                              // 0x14, 0x006794c0
    virtual void OnClick(EWidget *widget);              // 0x18, 0x00679b50
    virtual void OnCancel(EWidget *widget);             // 0x20, 0x00679b90
    virtual void SetValue(float value);                 // 0x4c, 0x00679bd0
    virtual float GetValue();                           // 0x50, 0x00679450
    virtual float GetMouseValue();                      // 0x54, 0x00679c20

    float m_value;                  // 0x7c
    void *m_barTexture;             // 0x80
    void *m_knobTexture;            // 0x84
    float m_margin;                 // 0x88
    bool m_8c;                      // 0x8c
    bool m_8d;                      // 0x8d
};

#endif
