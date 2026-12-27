// The widgets of the menus.
#include "widgets.h"
#include "font.h"
#include "classes.h"
#include "lines2d.h"

bool IsMouseButtonPressed(int button);      // 0x00405db0, provisional name
void ClearMouseInput(int button);           // 0x004058e0, provisional name
bool IsKeyPressed(int key);                 // 0x00405910, provisional name

extern Color g_widgetColor;                 // 0x0078d318
extern Color g_widgetHoverColor;            // 0x0078d308
extern Color g_widgetDisabledColor;         // 0x0078d2f8
extern Color g_widgetShadowColor;           // 0x0079155c
extern ERect g_wholeTexture;                // 0x007915fc

EWidget::EWidget() // 0x00676740, not matched yet: the original reserves three more stack slots
    : m_flags(0), m_color(g_widgetColor), m_hoverColor(g_white), m_scale(0.75f, 0.75f), m_58(0), m_parent(0)
{
    m_active = true;
    m_rect.Clear();
    m_screenRect.Clear();
    SetLayer(60);
}

EWidget::~EWidget() // 0x00676860
{
    ResourceListNode *it = m_children.GetLast();
    while (it) {
        EWidget *child = m_children.Next(it);
        delete child;
    }
}

void EWidget::Update() // 0x006768e0
{
    if (!IsEnabled())
        return;
    UpdateLayout();
    ResourceListNode *it = m_children.GetLast();
    while (it) {
        EWidget *child = m_children.Next(it);
        child->Update();
    }
}

// Works out where the widget is on the screen and if the mouse is on it. A widget
// that lies outside one of its parents is hidden.
void EWidget::UpdateLayout() // 0x00676950
{
    m_flags &= ~(ENTERED | LEFT | VISIBLE);
    m_screenRect = m_rect;
    EWidget *up = m_parent;
    while (up) {
        if (up->m_parent)
            m_screenRect.Move(up->m_rect);
        else
            m_screenRect.Move(up->m_screenRect);
        up = up->m_parent;
    }
    m_screenRect.x1 = m_screenRect.x0 + m_rect.GetWidth();
    m_screenRect.y1 = m_screenRect.y0 + m_rect.GetHeight();
    bool hovered = m_screenRect.Contains(g_game->GetMousePosition());
    if (hovered) {
        if (!HasFlag(HOVERED))
            m_flags |= ENTERED;
        m_flags |= HOVERED;
        if (m_parent)
            m_parent->m_flags &= ~HOVERED;
    } else {
        if (HasFlag(HOVERED))
            m_flags |= LEFT;
        m_flags &= ~HOVERED;
    }
    m_flags |= VISIBLE;
    up = m_parent;
    while (up) {
        if (!m_screenRect.Overlaps(&up->m_screenRect)) {
            m_flags &= ~VISIBLE;
            break;
        }
        up = up->m_parent;
    }
}

bool EWidget::IsClicked() // 0x00676b90
{
    return HasFlag(HOVERED) && IsMouseButtonPressed(0);
}

void EWidget::HandleInput() // 0x00676be0
{
    if (!HasFlag(VISIBLE) || !IsEnabled())
        return;
    if (m_flags & ENTERED)
        OnEnter(this);
    if (m_flags & LEFT)
        OnLeave(this);
    if (HasFlag(HOVERED)) {
        if (IsMouseButtonPressed(0))
            OnClick(this);
        else if (IsKeyPressed(0x102))
            OnCancel(this);
    }
    ResourceListNode *it = m_children.GetLast();
    while (it) {
        EWidget *child = m_children.Next(it);
        child->HandleInput();
    }
}

void EWidget::Draw() // 0x00676d00
{
    if (!this)
        return;
    if (!HasFlag(VISIBLE))
        return;
    OnDraw();
    ResourceListNode *it = m_children.GetLast();
    while (it && m_active) {
        EWidget *child = m_children.Next(it);
        child->Draw();
    }
}

void EWidget::OnDraw() // 0x00676d80
{
}

void EWidget::OnClick(EWidget *widget) // 0x00676d90
{
    if (m_parent && m_active)
        m_parent->OnClick(widget);
}

void EWidget::OnChange(EWidget *widget) // 0x00676dd0
{
    if (m_parent)
        m_parent->OnChange(widget);
}

void EWidget::OnCancel(EWidget *widget) // 0x00676e00
{
    if (m_parent)
        m_parent->OnCancel(widget);
}

void EWidget::OnEnter(EWidget *widget) // 0x00676e30
{
    if (m_parent)
        m_parent->OnEnter(widget);
}

void EWidget::OnLeave(EWidget *widget) // 0x00676e60
{
    if (m_parent)
        m_parent->OnLeave(widget);
}

void EWidget::SetPosition(const Vector2 &position) // 0x00676e90
{
    float w = m_rect.GetWidth();
    float h = m_rect.GetHeight();
    m_rect.TopLeft() = position;
    SetSize(Vector2(w, h));
}

void EWidget::SetSize(const Vector2 &size) // 0x00676f20
{
    m_rect.x1 = m_rect.x0 + size.x;
    m_rect.y1 = m_rect.y0 + size.y;
}

void EWidget::SetColor(const Color &color) // 0x00676f50
{
    m_color = color;
}

Vector2 EWidget::GetPosition() // 0x00676f80
{
    return m_rect.TopLeft();
}

Vector2 EWidget::GetSize() // 0x00676fb0
{
    return Vector2(m_rect.GetWidth(), m_rect.GetHeight());
}

Color EWidget::GetColor() // 0x00677030
{
    return m_color;
}

void EWidget::SetEnabled(bool enabled) // 0x00677060
{
    if (enabled) {
        m_flags &= ~DISABLED;
    } else {
        m_flags &= ~(ENTERED | LEFT);
        m_flags |= DISABLED;
    }
}

// Original bug: turning it on clears every other flag instead of setting this one.
// OB-018: showing the widget clears all its other flags
void EWidget::SetVisible(bool visible) // 0x006770b0
{
    if (visible)
        m_flags &= VISIBLE;
    else
        m_flags &= ~VISIBLE;
}

void EWidget::AddChild(EWidget *child) // 0x006770f0
{
    m_children.PushFront(child);
    child->m_parent = this;
    child->SetLayer(m_layer + 1);
}

void EWidget::DrawTexture(void *texture, const ERect &rect, const Color &color, int layer, bool shadow, float angle) // 0x00677130
{
    if (!texture)
        return;
    unsigned int sizeX;
    unsigned int ih;
    g_game->m_renderer->GetTextureSize(texture, (int *)&sizeX, (int *)&ih);
    Vector2 stretch(rect.GetWidth() / sizeX, rect.GetHeight() / ih);
    Vector2 pivot(sizeX * 0.5f, ih * 0.5f);
    Vector2 position;
    position.x = rect.x0 - (sizeX - rect.GetWidth()) * 0.5f;
    position.y = rect.y0 - (ih - rect.GetHeight()) * 0.5f;
    if (shadow) {
        float offset = 2.0f;
        Color shadowColor = color;
        shadowColor *= 0.25f;
        shadowColor.a = color.a;
        g_game->m_sprites->Draw(texture, position.x + offset, position.y + offset, layer, g_wholeTexture, &shadowColor, &pivot, &stretch, angle, 0, 0, 0, 0);
        layer++;
    }
    g_game->m_sprites->Draw(texture, position.x, position.y, layer, g_wholeTexture, &color, &pivot, &stretch, angle, 0, 0, 0, 0);
}

void EWidget::SetLayer(int layer) // 0x006773a0
{
    m_layer = layer;
    ResourceListNode *it = m_children.GetLast();
    while (it) {
        EWidget *child = m_children.Next(it);
        child->SetLayer(layer + 1);
    }
}

void EWidget::ScaleRect(ERect &rect, const Vector2 &scale) // 0x00677400
{
    Vector2 size(rect.GetWidth(), rect.GetHeight());
    Vector2 delta = size * scale - size;
    rect.TopLeft() -= delta;
    rect.BottomRight() += delta;
}

void EWidget::SetScale(const Vector2 &scale) // 0x006774f0
{
    m_scale = scale;
}

void EWidget::DrawLine(const Vector2 &from, const Vector2 &to, const Color &color, float width) // 0x00677510
{
    g_game->m_lines2d->DrawLine(from, to, width, color, m_layer);
}

void EWidget::DrawFrame(const ERect &rect, const Color &color) // 0x00677560
{
    Vector2 from;
    Vector2 to;
    from.Set(rect.x0, rect.y0);
    to.Set(rect.x1, rect.y0);
    DrawLine(from, to, color, 0.3f);
    from.Set(rect.x0, rect.y1);
    to.Set(rect.x1, rect.y1);
    DrawLine(from, to, color, 0.3f);
    from.Set(rect.x0, rect.y0);
    to.Set(rect.x0, rect.y1);
    DrawLine(from, to, color, 0.3f);
    from.Set(rect.x1, rect.y0);
    to.Set(rect.x1, rect.y1);
    DrawLine(from, to, color, 0.3f);
}

EWidgetMenu::EWidgetMenu() // 0x006776e0
{
    m_next = 0;
    m_texture = 0;
    m_opening = true;
    m_accepted = false;
    m_previous = 0;
    m_texture = g_game->m_menuTexture;
    m_time = 0.0f;
}

EWidgetMenu::~EWidgetMenu() // 0x00677790
{
}

void EWidgetMenu::Open() // 0x006777b0
{
    ClearMouseInput(0);
    if (s_current == this)
        return;
    if (s_current)
        s_current->Close(false);
    s_current = this;
    SetEnabled(true);
    SetVisible(true);
    m_time = 0.0f;
    m_opening = true;
    m_accepted = false;
    g_game->m_sound->Play(g_game->m_sound->FindSound("JournalUp"), 0, 0);
}

void EWidgetMenu::Close(bool accept) // 0x00677880
{
    if (s_current == this) {
        m_accepted = accept;
        m_time = 0.0f;
        m_opening = false;
        g_game->m_sound->Play(g_game->m_sound->FindSound("JournalDown"), 0, 0);
    }
}

static const float kSlideMs = 400.0f;

Vector2 GetBezierPoint(float t, const Vector2 &p0, const Vector2 &p1, const Vector2 &p2, const Vector2 &p3);  // 0x00651990

// Slides the page of the menu in or out along a curve.
void EWidgetMenu::OnDraw() // 0x00677900
{
    EWidget::OnDraw();
    float tick = g_game->m_realFrameSecs * 1000.0f;
    float limit = 20.0f;
    if (tick > limit)
        tick = limit;
    m_time += tick;
    float progress = m_time / kSlideMs;
    if (progress > 1.0f)
        progress = 1.0f;
    if (m_opening && progress == 1.0f)
        m_active = true;
    else
        m_active = false;
    Vector2 bezier[4];
    Vector2 rest = m_screenRect.TopLeft();
    float turn = progress * 180.0f + -180.0f;
    if (m_opening) {
        bezier[0].Set(300.0f, 650.0f);
        bezier[1].Set(-50.0f, 460.0f);
        bezier[2].Set(-10.0f, 380.0f);
        bezier[3] = rest;
    } else {
        bezier[0] = rest;
        bezier[1].Set(160.0f, 380.0f);
        bezier[2].Set(-50.0f, 460.0f);
        bezier[3].Set(-10.0f, 650.0f);
        turn = progress * -180.0f + 180.0f;
    }
    Vector2 at = GetBezierPoint(progress, bezier[0], bezier[1], bezier[2], bezier[3]);
    ERect rect;
    rect.x0 = at.x;
    rect.y0 = at.y;
    rect.x1 = at.x + m_screenRect.GetWidth();
    rect.y1 = at.y + m_screenRect.GetHeight();
    if (m_texture)
        DrawTexture(m_texture, rect, g_white, m_layer, false, turn);
    if (!m_opening && progress == 1.0f) {
        s_current = 0;
        if (m_accepted && m_next) {
            m_next->Open();
            m_accepted = false;
        } else if (m_previous) {
            m_previous->Open();
            m_previous = 0;
        }
        SetEnabled(false);
    }
}

struct EScreenListMenu {
    char pad0[0x10];
    int m_count;
};

struct EScreenList88d8 {
    bool IsActive() { return m_list->m_count > 0; }
    int m_0;
    EScreenListMenu *m_list;
};

struct EScreenList88dc {
    bool IsActive() { return m_list->m_count > 0; }
    int m_0;
    int m_4;
    EScreenListMenu *m_list;
};

bool IsMenuInputPressed(int type); // 0x00405db0

void EWidgetMenu::UpdateCurrent() // 0x00677c40
{
    bool blocked;
    EWidgetMenu *menu = s_current;
    if (!menu)
        return;
    if (IsMenuInputPressed(1) && menu->m_active)
        menu->Close(true);
    blocked = g_game->m_88d8->IsActive() || g_game->m_88dc->IsActive();
    if (!blocked)
        menu->Update();
    if (menu->m_active && !blocked)
        menu->HandleInput();
    menu->Draw();
    if (menu && menu != s_current)
        menu->SetVisible(false);
}

ETextButton::ETextButton(const char *text) // 0x00677d40
{
    m_centered = true;
    m_shadowColor = g_widgetShadowColor;
    m_text = text;
    ResourceListNode *node = g_game->m_fonts.GetFromBack(g_game->m_defaultFontIndex - 1);
    m_font = (EFont *)node->m_data;
}

ETextButton::~ETextButton() // 0x00677e10
{
}

void ETextButton::SetText(const char *text) // 0x00677fb0
{
    m_text = text;
}

void ETextButton::OnDraw() // 0x00677e30
{
    if (!IsEnabled())
        return;
    if (!m_font || !m_text)
        return;
    EWidget::OnDraw();
    const char *str = g_game->GetText(m_text);
    int align = 0;
    Vector2 at;
    if (m_centered) {
        at.x = m_screenRect.x0 + m_screenRect.GetWidth() * 0.5f;
        at.y = m_screenRect.y1;
        align |= EFont::CENTER;
    } else {
        at.x = m_screenRect.x0;
        at.y = m_screenRect.y1;
    }
    const Color *color;
    if (!IsEnabled())
        color = &g_widgetDisabledColor;
    else
        color = HasFlag(HOVERED) ? &m_hoverColor : &m_color;
    m_font->DrawText(at.x, at.y, str, align, color, &m_shadowColor, &m_scale, m_layer, 0.0f, false, 0, 0.0f, 0);
}

void ETextButton::FitToText() // 0x00677fd0
{
    if (!m_font || !m_text)
        return;
    const char *str = g_game->GetText(m_text);
    int height;
    int unused;
    m_font->GetTextSize(str, &height, &unused);
    unsigned int wide = m_font->GetTextWidth(str);
    float scaledWidth = wide * m_scale.x;
    float y = (float)height;
    y *= m_scale.y;
    SetSize(Vector2(scaledWidth, y));
}

ECheckBox::ECheckBox() // 0x00678090
{
    m_checked = false;
    m_boxTexture = 0;
    m_checkTexture = 0;
    void *resource = g_game->m_resources->Load("WorkResource/textures/MenuUI/Journal/Check.dds", 1, 0);
    m_checkTexture = g_game->m_resources->GetTexture(resource, 0);
    resource = g_game->m_resources->Load("WorkResource/textures/MenuUI/Journal/CheckBox.dds", 1, 0);
    m_boxTexture = g_game->m_resources->GetTexture(resource, 0);
    unsigned int width;
    unsigned int height;
    g_game->m_renderer->GetTextureSize(m_boxTexture, (int *)&width, (int *)&height);
    SetSize(Vector2((float)width, (float)height));
    m_checkColor = g_white;
}

ECheckBox::~ECheckBox() // 0x00678250
{
}

void ECheckBox::SetChecked(bool checked) // 0x006781e0
{
    m_checked = checked;
}

bool ECheckBox::IsChecked() // 0x00678200
{
    return m_checked;
}

void ECheckBox::OnDraw() // 0x00678270
{
    EWidget::OnDraw();
    const Color *color = 0;
    if (!IsEnabled())
        color = &g_widgetDisabledColor;
    else
        color = HasFlag(HOVERED) ? &m_hoverColor : &m_color;
    DrawTexture(m_boxTexture, m_screenRect, *color, m_layer, false, 0.0f);
    if (m_checked && IsEnabled())
        DrawTexture(m_checkTexture, m_screenRect, m_checkColor, m_layer + 1, true, 0.0f);
}

void ECheckBox::OnClick(EWidget *widget) // 0x00678360
{
    m_checked = !m_checked;
    EWidget::OnClick(widget);
}

ELabelCheckBox::ELabelCheckBox() // 0x00678390
{
    m_checkBox = new ECheckBox;
    m_label = new ETextButton(0);
    AddChild(m_checkBox);
    AddChild(m_label);
    m_label->m_hoverColor = m_label->m_color;
    m_label->SetCentered(false);
    SetSize(Vector2(120.0f, 32.0f));
}

ELabelCheckBox::~ELabelCheckBox() // 0x006784e0
{
}

void ELabelCheckBox::SetSize(const Vector2 &size) // 0x00678500
{
    EWidget::SetSize(size);
    m_checkBox->SetSize(Vector2(size.y, size.y));
    m_checkBox->SetPosition(g_origin);
    Vector2 margin(8.0f, 3.0f);
    m_label->SetSize(Vector2(m_rect.GetWidth() - m_rect.GetHeight(), m_rect.GetHeight() - margin.y));
    m_label->SetPosition(Vector2(m_rect.GetHeight() + margin.x, 0.0f));
}

void ELabelCheckBox::SetText(const char *text) // 0x00678690
{
    m_label->SetText(text);
}

bool ELabelCheckBox::IsChecked() // 0x006786c0
{
    return m_checkBox->IsChecked();
}

void ELabelCheckBox::SetChecked(bool checked) // 0x006786e0
{
    m_checkBox->SetChecked(checked);
}

void ELabelCheckBox::OnClick(EWidget *widget) // 0x00678710
{
    if (widget == m_checkBox)
        EWidget::OnClick(this);
    else
        EWidget::OnClick(widget);
}

EBitmapButton::EBitmapButton(void *texture) // 0x00678750
{
    m_shadow = true;
    m_texture = texture;
    m_angle = 0.0f;
    m_color = g_white;
    m_hoverColor = g_white;
    m_pressedColor = g_white;
    if (texture)
        FitToTexture();
}

EBitmapButton::~EBitmapButton() // 0x00678850
{
}

void EBitmapButton::OnDraw() // 0x00678870
{
    EWidget::OnDraw();
    if (!m_texture)
        return;
    const Color *color = &m_color;
    if (HasFlag(HOVERED)) {
        if (IsKeyPressed(0x102))
            color = &m_pressedColor;
        else
            color = &m_hoverColor;
    }
    DrawTexture(m_texture, m_screenRect, *color, m_layer, m_shadow, m_angle);
}

void EBitmapButton::FitToTexture() // 0x00678920
{
    if (!m_texture)
        return;
    unsigned int width;
    unsigned int height;
    g_game->m_renderer->GetTextureSize(m_texture, (int *)&width, (int *)&height);
    SetSize(Vector2((float)width, (float)height));
}

ELeftRightSelectorItem::ELeftRightSelectorItem(const char *name, void *data) // 0x006789b0
{
    m_name = StrDup(name, 0x1a);
    m_data = data;
}

ELeftRightSelectorItem::~ELeftRightSelectorItem() // 0x006789e0
{
    StrFree(m_name);
}

ELeftRightSelector::ELeftRightSelector() // 0x00678a10
    : m_7c(0), m_rightButton(0), m_leftButton(0), m_index(-1), m_font(0), m_items(0, false)
{
    void *pRes = g_game->m_resources->Load("Workresource\\Textures\\UI\\ArrowSquare.tga", 1, 0);
    void *arrowTexture = g_game->m_resources->GetTexture(pRes, 0);
    pRes = g_game->m_resources->Load("WorkResource/Textures/SaylineCloud.dds", 1, 0);
    m_bgTexture = g_game->m_resources->GetTexture(pRes, 0);

    EBitmapButton *button = new EBitmapButton(arrowTexture);
    button->m_angle = 180.0f;
    button->m_texture = arrowTexture;
    button->m_color = g_widgetColor;
    button->m_hoverColor = g_widgetHoverColor;
    m_rightButton = button;

    button = new EBitmapButton(arrowTexture);
    button->m_angle = 0.0f;
    button->m_texture = arrowTexture;
    button->m_color = g_widgetColor;
    button->m_hoverColor = g_widgetHoverColor;
    m_leftButton = button;

    AddChild(m_rightButton);
    AddChild(m_leftButton);

    ResourceListNode *node = g_game->m_fonts.GetFromBack(g_game->m_defaultFontIndex - 1);
    m_font = (EFont *)node->m_data;
}

ELeftRightSelector::~ELeftRightSelector() // 0x00678cd0
{
    ClearItems();
}

void ELeftRightSelector::SetSize(const Vector2 &size) // 0x00678d20
{
    EWidget::SetSize(size);
    m_rightButton->SetSize(Vector2(m_rect.GetHeight(), m_rect.GetHeight()));
    m_leftButton->SetSize(Vector2(m_rect.GetHeight(), m_rect.GetHeight()));
    m_rightButton->SetPosition(Vector2(m_rect.GetWidth() - m_rightButton->m_rect.GetWidth(), 0.0f));
}

void ELeftRightSelector::SetEnabled(bool enabled) // 0x00678ec0
{
    EWidget::SetEnabled(enabled);
    m_rightButton->SetEnabled(enabled);
    m_leftButton->SetEnabled(enabled);
}

void ELeftRightSelector::OnDraw() // 0x00678f20
{
    EWidget::OnDraw();
    ELeftRightSelectorItem *item = GetCurItem();
    if (item) {
        const char *str = item->m_name;
        Vector2 pt;
        pt.x = (float)(m_screenRect.GetWidth() * 0.5 + m_screenRect.x0);
        pt.y = m_screenRect.y1;
        const Color *pColor = 0;
        if (!IsEnabled())
            pColor = &g_widgetDisabledColor;
        else
            pColor = HasFlag(HOVERED) ? &m_hoverColor : &m_color;
        Vector2 scl;
        scl.x = 1.0f;
        scl.y = 1.0f;
        Color shadow = m_color;
        shadow *= 0.25f;
        shadow.a = m_color.a;
        m_font->DrawText(pt.x, pt.y, str, EFont::CENTER, pColor, &shadow, &scl, m_layer + 1, 0.0f, false, 0, 0.0f, 0);
    }
    if (m_bgTexture) {
        Color col;
        col.r = 1.0f;
        col.g = 1.0f;
        col.b = 1.0f;
        col.a = 0.5f;
        ERect rect;
        rect.x0 = m_screenRect.x0 + m_leftButton->m_rect.GetWidth();
        rect.y0 = m_screenRect.y0;
        rect.x1 = m_screenRect.x1 - m_rightButton->m_rect.GetWidth();
        rect.y1 = m_screenRect.y1;
        Vector2 scale;
        scale.x = 1.0f;
        scale.y = 1.2f;
        ScaleRect(rect, scale);
        DrawTexture(m_bgTexture, rect, col, m_layer, false, 0.0f);
    }
}

void ELeftRightSelector::OnClick(EWidget *widget) // 0x00679160
{
    if (!m_items.GetCount())
        return;
    if (m_leftButton->HasFlag(HOVERED) && m_index > 0)
        m_index--;
    else if (m_rightButton->HasFlag(HOVERED) && m_index < (int)m_items.GetCount() - 1)
        m_index++;
    EWidget::OnClick(widget);
}

void ELeftRightSelector::AddItem(const char *name, void *data) // 0x00679230
{
    int idx = m_items.AddCount(1, false);
    m_items[idx].m_name = StrDup(name, 0x1a);
    m_items[idx].m_data = data;
    m_index = 0;
}

inline int ClampIndex(int v, int lo, int hi)
{
    if (v > hi)
        return hi;
    else if (v < lo)
        return lo;
    else
        return v;
}

void ELeftRightSelector::SetIndex(int index) // 0x006792a0
{
    int count = m_items.GetCount();
    m_index = ClampIndex(index, 0, count - 1);
    if (!m_items.GetCount())
        m_index = -1;
}

void ELeftRightSelector::ClearItems() // 0x00679330
{
    m_items.Clear();
    m_index = -1;
}

ELeftRightSelectorItem *ELeftRightSelector::GetCurItem() // 0x00679360
{
    if (!m_items.GetCount())
        return 0;
    return &m_items[m_index];
}

ESlider::ESlider() // 0x006793a0
{
    m_value = 0.5f;
    m_barTexture = 0;
    m_knobTexture = 0;
    m_margin = 4.0f;
    m_8c = true;
    m_8d = true;
    void *resource = g_game->m_resources->Load("WorkResource/Textures/MenuUI/Journal/SliderBar.dds", 1, 0);
    m_barTexture = g_game->m_resources->GetTexture(resource, 0);
}

float ESlider::GetValue() // 0x00679450
{
    return m_value;
}

ESlider::~ESlider() // 0x006794a0
{
}

void ESlider::OnClick(EWidget *widget) // 0x00679b50
{
    if (widget == this)
        SetValue(GetMouseValue());
    EWidget::OnClick(widget);
}

void ESlider::OnCancel(EWidget *widget) // 0x00679b90
{
    if (widget == this)
        SetValue(GetMouseValue());
    EWidget::OnCancel(widget);
}

inline float ClampSlider(float v, float lo, float hi)
{
    if (v > hi)
        return hi;
    else if (v < lo)
        return lo;
    else
        return v;
}

void ESlider::SetValue(float value) // 0x00679bd0
{
    m_value = ClampSlider(value, 0.0f, 1.0f);
}

float ESlider::GetMouseValue() // 0x00679c20
{
    float x = g_game->GetMousePosition()->x - m_screenRect.x0 - m_margin;
    float width = m_rect.GetWidth() - m_margin * 2.0f;
    return x / width;
}

bool ERect::Contains(const Vector2 *point) const // 0x00679e20
{
    return point->x >= x0 && point->x <= x1 && point->y >= y0 && point->y <= y1;
}

bool ERect::Overlaps(const ERect *other) const // 0x00679ea0
{
    return x1 >= other->x0 && x0 <= other->x1 && y1 >= other->y0 && y0 <= other->y1;
}


