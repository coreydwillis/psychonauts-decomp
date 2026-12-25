// The base class of the menu pages. Names are provisional.
#include "engine.h"
#include "classes.h"
#include "widgets.h"

extern ERect g_wholeTexture;                // 0x007915fc
extern bool g_showMouseCursor;              // 0x00782f01

void EMenuPage::DrawMouseCursor(void *texture) // 0x00655ed0
{
    if (!g_showMouseCursor)
        return;
    Vector2 offset(-8.0f, -4.0f);
    Vector2 position = *g_game->GetMousePosition();
    g_game->m_sprites->Draw(texture, position.x + offset.x, position.y + offset.y, 9999, g_wholeTexture, 0, 0, 0, 0.0f, 0, 0, 0, 0);
}

EMenuPage::EMenuPage() // 0x00655fd0
    : m_rect(0.0f, 0.0f, 0.0f, 0.0f)
{
    m_14 = 10;
    m_saving = false;
    m_10c = false;
    m_10d = false;
    m_10e = false;
    m_shown = 1.0f;
    m_fadeTime = 0.0f;
    m_11c = 0.0f;
    m_turnTime = 0.0f;
    m_subPage = this;
    m_selected = 0;
    m_leaveLater = false;
    m_messageShown = false;
    m_messageTime = 0.0f;
    m_message = 0;
}

int EMenuPage::Vf34() // 0x00656120
{
    return 0;
}

void EMenuPage::SetOwner(EMenuPage *owner) // 0x00656400
{
    m_owner = owner;
}

// Draws a picture that turns over in half a second, and returns how far it is.
float EMenuPage::DrawTurningPicture(bool secondHalf, float width, float height, Vector2 *position, int unknown, int layer, bool centered, void *texture) // 0x00656420
{
    void *drawTex = texture ? texture : g_game->m_menuTexture;
    const int totalTime = 500;
    float ratio = 0.0f;
    m_turnTime += g_game->GetRealFrameMs();
    ratio = m_turnTime / totalTime;
    if (ratio > 1.0) {
        ratio = 1.0f;
        m_turnTime = totalTime;
    }
    Color vColor(1.0f, 1.0f, 1.0f, 1.0f);
    unsigned int texW, uHeight;
    g_game->m_renderer->GetTextureSize(drawTex, (int *)&texW, (int *)&uHeight);
    float sizeX = texW;
    float th = uHeight;
    Vector2 middle(sizeX / 2.0, th / 2.0);
    Vector2 scaling(width / sizeX, height / th);
    float facing = 1.0f + ratio * -2.0f;
    if (secondHalf)
        facing = ratio * 2.0f + -1.0f;
    scaling.x *= facing;
    if (centered) {
        position->x -= middle.x;
        position->y -= middle.y;
    }
    g_game->m_sprites->Draw(drawTex, position->x, position->y, layer, g_wholeTexture, &vColor, &middle, &scaling, 0.0f, 0, 0, 0, 0);
    return ratio;
}

void EMenuPage::Start() // 0x00656970
{
    m_11c = 0.0f;
    m_fadeTime = 0.0f;
    m_started = true;
}

float EMenuPage::GetFadeIn() // 0x006569a0
{
    const int FADE_MS = 500;
    m_fadeTime += g_game->GetRealFrameMs();
    float done = m_fadeTime / FADE_MS;
    if (done > 1.0)
        done = 1.0f;
    return done;
}

void EMenuPage::SetSubPage(EMenuPage *page, bool start) // 0x00627030
{
    if (start)
        page->Start();
    m_subPage = page;
}

void EMenuPage::HandleInput(int input) // 0x00627060
{
    if (m_subPage != this)
        m_subPage->HandleInput(input);
}

bool EMenuPage::IsShown() // 0x006270a0
{
    return m_shown == 1.0;
}

void EMenuPage::ClearSelection() // 0x0062af70
{
    m_selected = 0;
}

void EMenuPage::SetName(const char *name) // 0x00656c50
{
    strncpy(m_name, name, sizeof(m_name));
    m_name[sizeof(m_name) - 1] = 0;
}

void EMenuPage::SetTitle(const char *title) // 0x00656ce0
{
    strncpy(m_title, title, sizeof(m_title));
    m_title[sizeof(m_title) - 1] = 0;
}

class EJournalPropSheet : public EMenuPage {
public:
    EJournalPropSheet();                                // 0x00639de0
    virtual void Vf00() {}                              // 0x00639e40
    virtual void Vf08() {}                              // 0x00639e50
    virtual void Vf0c();                                // 0x0063b900
    virtual void Vf10();                                // 0x0063b980
    virtual void Vf14();                                // 0x0063b800
    virtual void Vf18();                                // 0x0063b880
    virtual void Vf1c() {}                              // 0x00639e60
    virtual void Vf20() {}                              // 0x00639e70
    virtual void Vf24();                                // 0x00639e90
    virtual void Vf28() {}                              // 0x00639e80
    virtual void Vf30();                                // 0x0063a1b0
    virtual int Vf34();                                 // 0x0063ba00

    int m_130;                      // 0x130
    int m_134;                      // 0x134
    char pad138[0x140 - 0x138];
    int m_140;                      // 0x140
};

EJournalPropSheet::EJournalPropSheet() // 0x00639de0
{
    m_130 = 0;
    m_134 = 0;
    m_f8 = true;
    m_140 = 0;
    m_owner = 0;
}

void EJournalPropSheet::Vf14() // 0x0063b800
{
    m_selected++;
    if (m_selected >= m_numItems)
        m_selected = 0;
    g_game->m_sound->Play(g_game->m_menuMoveSound, 0, 0);
}

void EJournalPropSheet::Vf18() // 0x0063b880
{
    m_selected--;
    if (m_selected < 0)
        m_selected = m_numItems - 1;
    g_game->m_sound->Play(g_game->m_menuMoveSound, 0, 0);
}

void EJournalPropSheet::Vf0c() // 0x0063b900
{
    int next = m_selected + 5;
    if (next >= m_numItems) {
        next = m_selected - 5;
        if (next < 0)
            return;
    }
    m_selected = next;
    g_game->m_sound->Play(g_game->m_menuMoveSound, 0, 0);
}

void EJournalPropSheet::Vf10() // 0x0063b980
{
    int next = m_selected - 5;
    if (next < 0) {
        next = m_selected + 5;
        if (next >= m_numItems)
            return;
    }
    m_selected = next;
    g_game->m_sound->Play(g_game->m_menuMoveSound, 0, 0);
}

int EJournalPropSheet::Vf34() // 0x0063ba00
{
    m_selected = 0;
    return (int)g_game->m_menus->GetScavengerSheet();
}

class EInGamePageRef : public EMenuPage {
public:
    void SetSubPageAndFlag(EMenuPage *sub, bool start)
    {
        m_204 = true;
        if (start)
            sub->Start();
        m_subPage = sub;
    }

    char pad130[0x204 - 0x130];
    bool m_204;                     // 0x204
};

class EPCOptionsPage : public EMenuPage {
public:
    EPCOptionsPage();                                   // 0x0066b890
    ~EPCOptionsPage();                                  // 0x0066b8e0
    virtual void Vf00();                                // 0x0066ba00
    virtual void SetOwner(EMenuPage *owner);            // 0x0066b930
    virtual void Vf08() {}                              // 0x0066b9b0
    virtual void Vf28() {}                              // 0x0066b9c0
    virtual void Vf30();                                // 0x0066b8c0
    virtual int Vf34();                                 // 0x0066ba80
    virtual void Start();                               // 0x0066b9d0

    EWidgetMenu *m_menu;            // 0x130
};

EPCOptionsPage::EPCOptionsPage() // 0x0066b890
{
    m_menu = 0;
}

void EPCOptionsPage::Vf30() // 0x0066b8c0
{
    Vf00();
}

EPCOptionsPage::~EPCOptionsPage() // 0x0066b8e0
{
    delete m_menu;
}

void EPCOptionsPage::Start() // 0x0066b9d0
{
    m_menu->Open();
}

void EPCOptionsPage::Vf00() // 0x0066ba00
{
    if (!EWidgetMenu::s_current) {
        ((EInGamePageRef *)g_game->m_menus->GetScavengerSheet())->SetSubPageAndFlag((EMenuPage *)g_game->m_menus->GetScavengerSheet(), true);
    } else {
        EWidgetMenu::UpdateCurrent();
    }
}

int EPCOptionsPage::Vf34() // 0x0066ba80
{
    g_game->m_sound->Play(g_game->m_sound->FindSound("JournalDown"), 0, 0);
    return (int)this;
}

