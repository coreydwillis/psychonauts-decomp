// The base class of the menu pages. Names are provisional.
#include <stdio.h>
#include <string.h>
#include "engine.h"
#include "classes.h"
#include "widgets.h"

extern ERect g_wholeTexture;                // 0x007915fc
extern bool g_showMouseCursor;              // 0x00782f01

void EMenuPage::DrawMouseCursor(void *texture) // 0x00655ed0
{
    if (!g_showMouseCursor)
        return;
    EVec2 offset(-8.0f, -4.0f);
    EVec2 position = *g_game->GetMousePosition();
    g_game->m_sprites->AddSprite(texture, position.x + offset.x, position.y + offset.y, 9999, g_wholeTexture, 0, 0, 0, 0.0f, 0, 0, 0, 0);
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

int EMenuPage::GoBack() // 0x00656120
{
    return 0;
}

void EMenuPage::StartUp(EMenuPage *owner) // 0x00656400
{
    m_owner = owner;
}

// Draws a picture that turns over in half a second, and returns how far it is.
float EMenuPage::RenderFlipBubbleBackground(bool secondHalf, float width, float height, EVec2 *position, int unknown, int layer, bool centered, void *texture) // 0x00656420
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
    EVec2 middle(sizeX / 2.0, th / 2.0);
    EVec2 scaling(width / sizeX, height / th);
    float facing = 1.0f + ratio * -2.0f;
    if (secondHalf)
        facing = ratio * 2.0f + -1.0f;
    scaling.x *= facing;
    if (centered) {
        position->x -= middle.x;
        position->y -= middle.y;
    }
    g_game->m_sprites->AddSprite(drawTex, position->x, position->y, layer, g_wholeTexture, &vColor, &middle, &scaling, 0.0f, 0, 0, 0, 0);
    return ratio;
}

void EMenuPage::Activate() // 0x00656970
{
    m_11c = 0.0f;
    m_fadeTime = 0.0f;
    m_started = true;
}

float EMenuPage::GetMenuTextAlpha() // 0x006569a0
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
        page->Activate();
    m_subPage = page;
}

void EMenuPage::Handle_ControlsInt(int input) // 0x00627060
{
    if (m_subPage != this)
        m_subPage->Handle_ControlsInt(input);
}

bool EMenuPage::IsShown() // 0x006270a0
{
    return m_shown == 1.0;
}

void EMenuPage::ResetMenuSelection() // 0x0062af70
{
    m_selected = 0;
}

void EMenuPage::SetPageName(const char *name) // 0x00656c50
{
    strncpy(m_name, name, sizeof(m_name));
    m_name[sizeof(m_name) - 1] = 0;
}

void EMenuPage::SetParentName(const char *title) // 0x00656ce0
{
    strncpy(m_title, title, sizeof(m_title));
    m_title[sizeof(m_title) - 1] = 0;
}

class EScrapBookPopup : public EMenuPage {
public:
    EScrapBookPopup();                                // 0x00639de0
    virtual void DrawMenu() {}                              // 0x00639e40
    virtual void Shutdown() {}                              // 0x00639e50
    virtual void IncrementMenuSelectionRow();                                // 0x0063b900
    virtual void DecrementMenuSelectionRow();                                // 0x0063b980
    virtual void IncrementTabSelectionColumn();                                // 0x0063b800
    virtual void DecrementTabSelectionColumn();                                // 0x0063b880
    virtual void IncrementMenuSelectionColumn() {}                              // 0x00639e60
    virtual void DecrementMenuSelectionColumn() {}                              // 0x00639e70
    virtual void ItemSelected();                                // 0x00639e90
    virtual void ReInit() {}                              // 0x00639e80
    virtual void RenderMenu();                                // 0x0063a1b0
    virtual int GoBack();                                 // 0x0063ba00

    int m_130;                      // 0x130
    int m_134;                      // 0x134
    char pad138[0x140 - 0x138];
    int m_140;                      // 0x140
};

EScrapBookPopup::EScrapBookPopup() // 0x00639de0
{
    m_130 = 0;
    m_134 = 0;
    m_f8 = true;
    m_140 = 0;
    m_owner = 0;
}

void EScrapBookPopup::IncrementTabSelectionColumn() // 0x0063b800
{
    m_selected++;
    if (m_selected >= m_numItems)
        m_selected = 0;
    g_game->m_sound->PlaySoundCue(g_game->m_menuMoveSound, 0, 0);
}

void EScrapBookPopup::DecrementTabSelectionColumn() // 0x0063b880
{
    m_selected--;
    if (m_selected < 0)
        m_selected = m_numItems - 1;
    g_game->m_sound->PlaySoundCue(g_game->m_menuMoveSound, 0, 0);
}

void EScrapBookPopup::IncrementMenuSelectionRow() // 0x0063b900
{
    int next = m_selected + 5;
    if (next >= m_numItems) {
        next = m_selected - 5;
        if (next < 0)
            return;
    }
    m_selected = next;
    g_game->m_sound->PlaySoundCue(g_game->m_menuMoveSound, 0, 0);
}

void EScrapBookPopup::DecrementMenuSelectionRow() // 0x0063b980
{
    int next = m_selected - 5;
    if (next < 0) {
        next = m_selected + 5;
        if (next >= m_numItems)
            return;
    }
    m_selected = next;
    g_game->m_sound->PlaySoundCue(g_game->m_menuMoveSound, 0, 0);
}

int EScrapBookPopup::GoBack() // 0x0063ba00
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
            sub->Activate();
        m_subPage = sub;
    }

    char pad130[0x204 - 0x130];
    bool m_204;                     // 0x204
};

class EPCOptionsPage : public EMenuPage {
public:
    EPCOptionsPage();                                   // 0x0066b890
    ~EPCOptionsPage();                                  // 0x0066b8e0
    virtual void DrawMenu();                                // 0x0066ba00
    virtual void StartUp(EMenuPage *owner);            // 0x0066b930
    virtual void Shutdown() {}                              // 0x0066b9b0
    virtual void ReInit() {}                              // 0x0066b9c0
    virtual void RenderMenu();                                // 0x0066b8c0
    virtual int GoBack();                                 // 0x0066ba80
    virtual void Activate();                               // 0x0066b9d0

    EWidgetMenu *m_menu;            // 0x130
};

EPCOptionsPage::EPCOptionsPage() // 0x0066b890
{
    m_menu = 0;
}

void EPCOptionsPage::RenderMenu() // 0x0066b8c0
{
    DrawMenu();
}

EPCOptionsPage::~EPCOptionsPage() // 0x0066b8e0
{
    delete m_menu;
}

void EPCOptionsPage::Activate() // 0x0066b9d0
{
    m_menu->Open();
}

void EPCOptionsPage::DrawMenu() // 0x0066ba00
{
    if (!EWidgetMenu::s_current) {
        ((EInGamePageRef *)g_game->m_menus->GetScavengerSheet())->SetSubPageAndFlag((EMenuPage *)g_game->m_menus->GetScavengerSheet(), true);
    } else {
        EWidgetMenu::UpdateAndDrawMenu();
    }
}

int EPCOptionsPage::GoBack() // 0x0066ba80
{
    g_game->m_sound->PlaySoundCue(g_game->m_sound->FindSound("JournalDown"), 0, 0);
    return (int)this;
}

class EVideoPage : public EMenuPage {
public:
    EVideoPage();                                       // 0x0065f8c0
    virtual void DrawMenu();                                // 0x0065fa40
    virtual void StartUp(EMenuPage *owner);            // 0x0065fd90
    virtual void Shutdown();                                // 0x0065f920
    virtual void IncrementMenuSelectionRow();                                // 0x0065f930
    virtual void DecrementMenuSelectionRow();                                // 0x0065f9b0
    virtual void ItemSelected();                                // 0x0065fe70
    virtual void ReInit();                                // 0x0065fe40
    virtual void RenderMenu();                                // 0x0065fa20
    virtual int GoBack();                                 // 0x0065fe80
};

EVideoPage::EVideoPage() // 0x0065f8c0
{
    EMenuPage();
    m_bgTexture = 0;
    m_selected = 0;
}

void EVideoPage::Shutdown() // 0x0065f920
{
}

void EVideoPage::IncrementMenuSelectionRow() // 0x0065f930
{
    if (m_subPage == this && m_selected < m_numItems) {
        g_game->m_sound->PlaySoundCue(g_game->m_menuMoveSound, 0, 0);
        m_selected++;
    }
}

void EVideoPage::DecrementMenuSelectionRow() // 0x0065f9b0
{
    if (m_subPage == this && m_selected > 1) {
        m_selected--;
        g_game->m_sound->PlaySoundCue(g_game->m_menuMoveSound, 0, 0);
    }
}

void EVideoPage::RenderMenu() // 0x0065fa20
{
    DrawMenu();
}

inline int MenuCount(int n) { return n; }

void EVideoPage::StartUp(EMenuPage *owner) // 0x0065fd90
{
    m_numItems = MenuCount(2) - 1;
    m_bgTexture = g_game->m_resources->AddTexture("Workresource\\Textures\\MenuUi\\SoundBackground.tga", 0, 0);
    void *tex = g_game->m_resources->GetTexture(m_bgTexture, 0);
    m_pos.Set(0.0f, 0.0f);
    SetParentName("OptionsMenu");
    SetPageName("GraphicsMenu");
    EMenuPage::StartUp(owner);
}

void EVideoPage::ReInit() // 0x0065fe40
{
    m_bgTexture = g_game->m_resources->AddTexture("Workresource\\Textures\\MenuUi\\SoundBackground.tga", 0, 0);
}

void EVideoPage::ItemSelected() // 0x0065fe70
{
}

int EVideoPage::GoBack() // 0x0065fe80
{
    m_pos.Set(640.0f, 0.0f);
    ResetMenuSelection();
    return (int)m_owner;
}

class ECameraPage : public EMenuPage {
public:
    ECameraPage();                                      // 0x0065fed0
    virtual void DrawMenu();                                // 0x00660090
    virtual void StartUp(EMenuPage *owner);            // 0x00661620
    virtual void Shutdown();                                // 0x0065ff70
    virtual void IncrementMenuSelectionRow();                                // 0x0065ff80
    virtual void DecrementMenuSelectionRow();                                // 0x00660000
    virtual void IncrementTabSelectionColumn();                                // 0x006617d0
    virtual void DecrementTabSelectionColumn();                                // 0x00661820
    virtual void ItemSelected();                                // 0x00661870
    virtual void ReInit();                                // 0x006617c0
    virtual void RenderMenu();                                // 0x00660070
    virtual int GoBack();                                 // 0x006619d0
    virtual void Activate();                               // 0x006616b0
    virtual void AcceptSettings();                               // 0x00661730

    bool m_130;                     // 0x130
    bool m_131;                     // 0x131
    bool m_invertCamX;              // 0x132
    bool m_invertCamY;              // 0x133
    bool m_camAssist;               // 0x134
};

ECameraPage::ECameraPage() // 0x0065fed0
{
    EMenuPage();
    m_bgTexture = 0;
    m_selected = 0;
    m_130 = false;
    m_131 = false;
    m_10e = true;
    m_114 = -1;
    m_f8 = true;
}

void ECameraPage::Shutdown() // 0x0065ff70
{
}

void ECameraPage::IncrementMenuSelectionRow() // 0x0065ff80
{
    if (m_subPage == this && m_selected < m_numItems) {
        g_game->m_sound->PlaySoundCue(g_game->m_menuMoveSound, 0, 0);
        m_selected++;
    }
}

void ECameraPage::DecrementMenuSelectionRow() // 0x00660000
{
    if (m_subPage == this && m_selected > 0) {
        m_selected--;
        g_game->m_sound->PlaySoundCue(g_game->m_menuMoveSound, 0, 0);
    }
}

void ECameraPage::RenderMenu() // 0x00660070
{
    DrawMenu();
}

void ECameraPage::StartUp(EMenuPage *owner) // 0x00661620
{
    m_numItems = MenuCount(3) - 1;
    m_pos.Set(0.0f, 0.0f);
    SetParentName("OptionsMenu");
    SetPageName("ControllerMenu");
    m_invertCamX = g_game->m_ad;
    m_invertCamY = g_game->m_ae;
    EMenuPage::StartUp(owner);
}

void ECameraPage::Activate() // 0x006616b0
{
    EProfileSettings *settings = g_game->m_save->GetCurrentProfileSettings();
    m_invertCamX = settings->m_invertCamX;
    m_invertCamY = settings->m_invertCamY;
    m_camAssist = settings->m_camAssist;
    m_turnTime = 0.0f;
    EMenuPage::Activate();
}

void ECameraPage::AcceptSettings() // 0x00661730
{
    EProfileSettings *settings = g_game->m_save->GetCurrentProfileSettings();
    settings->m_invertCamX = m_invertCamX;
    settings->m_invertCamY = m_invertCamY;
    settings->m_camAssist = m_camAssist;
    g_game->m_save->GetCurrentProfile()->Save();
}

void ECameraPage::ReInit() // 0x006617c0
{
}

void ECameraPage::IncrementTabSelectionColumn() // 0x006617d0
{
    switch (m_selected) {
    case 0:
        m_invertCamX = false;
        break;
    case 1:
        m_invertCamY = false;
        break;
    case 2:
        m_camAssist = false;
        break;
    }
}

void ECameraPage::DecrementTabSelectionColumn() // 0x00661820
{
    switch (m_selected) {
    case 0:
        m_invertCamX = true;
        break;
    case 1:
        m_invertCamY = true;
        break;
    case 2:
        m_camAssist = true;
        break;
    }
}

class EControllerPage : public EMenuPage {
public:
    EControllerPage();                                  // 0x00661aa0
    virtual void DrawMenu();                                // 0x00661cb0
    virtual void StartUp(EMenuPage *owner);            // 0x006629a0
    virtual void Shutdown();                                // 0x00661b30
    virtual void IncrementMenuSelectionRow();                                // 0x00661b40
    virtual void DecrementMenuSelectionRow();                                // 0x00661bc0
    virtual void IncrementTabSelectionColumn();                                // 0x00661c50
    virtual void DecrementTabSelectionColumn();                                // 0x00661c80
    virtual void ItemSelected();                                // 0x00662b20
    virtual void ReInit();                                // 0x00662af0
    virtual void RenderMenu();                                // 0x00661c30
    virtual int GoBack();                                 // 0x00662bb0
    virtual void Activate();                               // 0x00662a20
    virtual void AcceptSettings();                               // 0x00662a80

    bool m_vibration;               // 0x130
};

EControllerPage::EControllerPage() // 0x00661aa0
{
    EMenuPage();
    m_bgTexture = 0;
    m_selected = 0;
    m_10e = true;
    m_114 = -1;
    m_f8 = true;
}

void EControllerPage::Shutdown() // 0x00661b30
{
}

void EControllerPage::IncrementMenuSelectionRow() // 0x00661b40
{
    if (m_subPage == this && m_selected < m_numItems - 1) {
        g_game->m_sound->PlaySoundCue(g_game->m_menuMoveSound, 0, 0);
        m_selected++;
    }
}

void EControllerPage::DecrementMenuSelectionRow() // 0x00661bc0
{
    if (m_subPage == this && m_selected > 0) {
        m_selected--;
        g_game->m_sound->PlaySoundCue(g_game->m_menuMoveSound, 0, 0);
    }
}

void EControllerPage::RenderMenu() // 0x00661c30
{
    DrawMenu();
}

void EControllerPage::IncrementTabSelectionColumn() // 0x00661c50
{
    switch (m_selected) {
    case 0:
        m_vibration = false;
        break;
    }
}

void EControllerPage::DecrementTabSelectionColumn() // 0x00661c80
{
    switch (m_selected) {
    case 0:
        m_vibration = true;
        break;
    }
}

void EControllerPage::StartUp(EMenuPage *owner) // 0x006629a0
{
    m_numItems = MenuCount(2) - 1;
    m_pos.Set(0.0f, 0.0f);
    SetParentName("OptionsMenu");
    SetPageName("ControllerMenu");
    m_vibration = g_game->m_b9;
    EMenuPage::StartUp(owner);
}

void EControllerPage::Activate() // 0x00662a20
{
    EProfileSettings *settings = g_game->m_save->GetCurrentProfileSettings();
    m_vibration = settings->m_vibration;
    m_turnTime = 0.0f;
    EMenuPage::Activate();
}

void EControllerPage::AcceptSettings() // 0x00662a80
{
    EProfileSettings *settings = g_game->m_save->GetCurrentProfileSettings();
    settings->m_vibration = m_vibration;
    g_game->m_save->GetCurrentProfile()->Save();
}

void EControllerPage::ReInit() // 0x00662af0
{
    m_bgTexture = g_game->m_resources->AddTexture("WorkResource\\Textures\\SaylineCloud.tga", 0, 0);
}

int ECameraPage::GoBack() // 0x006619d0
{
    ResetMenuSelection();
    EProfileSettings *settings = g_game->m_save->GetCurrentProfileSettings();
    g_game->m_save->SetCurrentProfileSettings(settings);
    if (!m_saving) {
        m_saving = true;
        m_turnTime = 0.0f;
    }
    g_game->m_sound->PlaySoundCue(g_game->m_sound->FindSound("MenuBack"), 0, 0);
    return (int)this;
}

void EControllerPage::ItemSelected() // 0x00662b20
{
    if (m_114 == 0) {
        ShowSaveWarning(false);
    } else if (m_114 == 1) {
        m_owner->GoBack();
    } else if (m_114 == 2) {
        m_vibration = true;
    } else if (m_114 == 3) {
        m_vibration = false;
    }
    if (m_114 != -1)
        return;
    ShowSaveWarning(false);
}

int EControllerPage::GoBack() // 0x00662bb0
{
    ResetMenuSelection();
    EProfileSettings *settings = g_game->m_save->GetCurrentProfileSettings();
    g_game->m_save->SetCurrentProfileSettings(settings);
    if (!m_saving) {
        m_saving = true;
        m_turnTime = 0.0f;
    }
    g_game->m_sound->PlaySoundCue(g_game->m_sound->FindSound("MenuBack"), 0, 0);
    return (int)this;
}

struct EOfficialLevelGroup {
    char pad0[0x24];
    bool m_expanded;                // 0x24
};

class EOfficialLevelsPage : public EMenuPage {
public:
    EOfficialLevelsPage();                              // 0x0065b810
    virtual void DrawMenu();                                // 0x0065bd70
    virtual void StartUp(EMenuPage *owner);            // 0x0065d140
    virtual void Shutdown();                                // 0x0065b8b0
    virtual void IncrementMenuSelectionRow();                                // 0x0065ba30
    virtual void DecrementMenuSelectionRow();                                // 0x0065baf0
    virtual void ItemSelected();                                // 0x0065d380
    virtual void ReInit();                                // 0x0065d2d0
    virtual void RenderMenu();                                // 0x0065bb80
    virtual int GoBack();                                 // 0x0065d410

    void ResetMenuSelection();                              // 0x0065ba00
    void ExpandMenu();                                 // 0x0065d300

    int m_130;                                          // 0x130
    TArray<EOfficialLevelGroup> m_groups;               // 0x134
    float m_140;                                        // 0x140
    int m_scroll;                                       // 0x144
    int m_148;                                          // 0x148
    EOfficialLevelGroup *m_14c;                         // 0x14c
    EOfficialLevelGroup *m_150;                         // 0x150
    char m_levelName[256];                              // 0x154
};

EOfficialLevelsPage::EOfficialLevelsPage() // 0x0065b810
{
    EMenuPage();
    m_bgTexture = 0;
    m_selected = 0;
    m_7c = false;
    m_scroll = 0;
    m_140 = 0.0f;
}

void EOfficialLevelsPage::ResetMenuSelection() // 0x0065ba00
{
    m_selected = 0;
    m_scroll = 0;
}

void EOfficialLevelsPage::IncrementMenuSelectionRow() // 0x0065ba30
{
    int visible = 8;
    if (m_selected < m_numItems - 1) {
        g_game->m_sound->PlaySoundCue(g_game->m_menuMoveSound, 0, 0);
        m_selected++;
    }
    if (m_selected >= m_scroll + 8 && m_scroll + 8 <= m_numItems) {
        m_scroll++;
    }
}

void EOfficialLevelsPage::DecrementMenuSelectionRow() // 0x0065baf0
{
    if (m_selected > 0) {
        g_game->m_sound->PlaySoundCue(g_game->m_menuMoveSound, 0, 0);
        m_selected--;
    }
    if (m_selected < m_scroll) {
        m_scroll--;
    }
}

void EOfficialLevelsPage::RenderMenu() // 0x0065bb80
{
    DrawMenu();
}

void EOfficialLevelsPage::ReInit() // 0x0065d2d0
{
    m_bgTexture = g_game->m_resources->AddTexture("WorkResource\\Textures\\MenuBg.tga", 0, 0);
}

void EOfficialLevelsPage::ExpandMenu() // 0x0065d300
{
    int visible = 8;
    if (m_150) {
        m_150->m_expanded = !m_150->m_expanded;
        if (m_selected - m_scroll >= 7 && m_150->m_expanded) {
            m_scroll++;
        }
    }
}

void EOfficialLevelsPage::ItemSelected() // 0x0065d380
{
    char buf[256];
    if (m_150 && m_150 == m_14c) {
        m_owner->CloseOwner();
    } else {
        _snprintf(buf, 255, "%s", m_levelName);
        buf[254] = 0;
        g_game->ResetLevel(buf, true);
    }
}

int EOfficialLevelsPage::GoBack() // 0x0065d410
{
    return (int)this;
    m_selected = 0;
    m_scroll = 0;
    ResetMenuSelection();
    return (int)m_owner;
}

class EPlaybackPage : public EMenuPage {
public:
    EPlaybackPage();                                    // 0x0065d450
    virtual void DrawMenu();                                // 0x0065d650
    virtual void StartUp(EMenuPage *owner);            // 0x0065da30
    virtual void Shutdown();                                // 0x0065d4e0
    virtual void IncrementMenuSelectionRow();                                // 0x0065d4f0
    virtual void DecrementMenuSelectionRow();                                // 0x0065d5a0
    virtual void ItemSelected();                                // 0x0065db50
    virtual void ReInit();                                // 0x0065db20
    virtual void RenderMenu();                                // 0x0065d630
    virtual int GoBack();                                 // 0x0065dc10

    int m_scroll;                                       // 0x130
    int m_134;                                          // 0x134
    TArray< TArray<char> > m_files;                     // 0x138
};

EPlaybackPage::EPlaybackPage() // 0x0065d450
{
    EMenuPage();
    m_bgTexture = 0;
    m_selected = 0;
    m_scroll = 0;
    m_134 = 0;
}

void EPlaybackPage::Shutdown() // 0x0065d4e0
{
}

void EPlaybackPage::IncrementMenuSelectionRow() // 0x0065d4f0
{
    if (m_selected < m_numItems - 1) {
        g_game->m_sound->PlaySoundCue(g_game->m_menuMoveSound, 0, 0);
        m_selected++;
    }
    if (m_selected >= m_scroll + 10 && m_scroll + 10 <= m_numItems) {
        m_scroll++;
    }
}

void EPlaybackPage::DecrementMenuSelectionRow() // 0x0065d5a0
{
    if (m_selected > 0) {
        g_game->m_sound->PlaySoundCue(g_game->m_menuMoveSound, 0, 0);
        m_selected--;
    }
    if (m_selected < m_scroll) {
        m_scroll--;
    }
}

void EPlaybackPage::RenderMenu() // 0x0065d630
{
    DrawMenu();
}

void EPlaybackPage::ReInit() // 0x0065db20
{
    m_bgTexture = g_game->m_resources->AddTexture("WorkResource\\Textures\\MenuBg.tga", 0, 0);
}

void EPlaybackPage::ItemSelected() // 0x0065db50
{
    char buf[256];
    strncpy(buf, "Playback\\", 255);
    TArray<char> *entry = &m_files[m_selected];
    const char *name = (const char *)entry->m_data;
    strncat(buf, name, 255);
    g_game->m_menus->GoBack();
    g_game->m_recorder->InitPlayback(buf, true);
    m_scroll = 0;
}

int EPlaybackPage::GoBack() // 0x0065dc10
{
    ResetMenuSelection();
    return (int)m_owner;
}

class ESoundPage : public EMenuPage {
public:
    ESoundPage();                                       // 0x0065dc40
    virtual void DrawMenu();                                // 0x0065e040
    virtual void StartUp(EMenuPage *owner);            // 0x0065f180
    virtual void Shutdown();                                // 0x0065df20
    virtual void IncrementMenuSelectionRow();                                // 0x0065df30
    virtual void DecrementMenuSelectionRow();                                // 0x0065dfb0
    virtual void IncrementTabSelectionColumn();                                // 0x0065dd60
    virtual void DecrementTabSelectionColumn();                                // 0x0065dd80
    virtual void IncrementMenuSelectionColumn();                                // 0x0065f340
    virtual void DecrementMenuSelectionColumn();                                // 0x0065f6d0
    virtual void ItemSelected();                                // 0x0065f720
    virtual void ReInit();                                // 0x0065f6e0
    virtual void RenderMenu();                                // 0x0065e020
    virtual int GoBack();                                 // 0x0065f830
    virtual void Activate();                               // 0x0065de80

    void SaveCurrentProfileOptions();                                // 0x0065f7d0

    int m_130;                                          // 0x130
    int m_134;                                          // 0x134
    int m_138;                                          // 0x138
    int m_13c;                                          // 0x13c
    int m_140;                                          // 0x140
    bool m_144;                                         // 0x144
    bool m_subtitles;                                   // 0x145
    char pad146[2];
    float m_musicVol;                                   // 0x148
    float m_masterVol;                                  // 0x14c
    float m_sfxVol;                                     // 0x150
    float m_voiceVol;                                   // 0x154
};

ESoundPage::ESoundPage() // 0x0065dc40
{
    EMenuPage();
    m_bgTexture = 0;
    m_selected = 0;
    m_144 = true;
    m_134 = 0;
    m_138 = 0;
    m_13c = 0;
    m_130 = 0;
    m_masterVol = 0.0f;
    m_musicVol = 0.0f;
    m_sfxVol = 0.0f;
    m_voiceVol = 0.0f;
    m_114 = -1;
    m_subtitles = false;
    m_f8 = true;
    m_10e = true;
}

void ESoundPage::IncrementTabSelectionColumn() // 0x0065dd60
{
    IncrementMenuSelectionColumn();
}

void ESoundPage::DecrementTabSelectionColumn() // 0x0065dd80
{
    DecrementMenuSelectionColumn();
}

void ESoundPage::Activate() // 0x0065de80
{
    EProfileSettings *settings = g_game->m_save->GetCurrentProfileSettings();
    m_masterVol = settings->m_masterVol;
    m_musicVol = settings->m_musicVol;
    m_sfxVol = settings->m_sfxVol;
    m_voiceVol = settings->m_voiceVol;
    settings->m_subtitles = g_game->m_subtitles;
    m_subtitles = settings->m_subtitles;
    EMenuPage::Activate();
}

void ESoundPage::Shutdown() // 0x0065df20
{
}

void ESoundPage::IncrementMenuSelectionRow() // 0x0065df30
{
    if (m_subPage == this && m_selected < m_numItems - 1) {
        g_game->m_sound->PlaySoundCue(g_game->m_menuMoveSound, 0, 0);
        m_selected++;
    }
}

void ESoundPage::DecrementMenuSelectionRow() // 0x0065dfb0
{
    if (m_subPage == this && m_selected > 0) {
        g_game->m_sound->PlaySoundCue(g_game->m_menuMoveSound, 0, 0);
        m_selected--;
    }
}

void ESoundPage::RenderMenu() // 0x0065e020
{
    DrawMenu();
}

void ESoundPage::IncrementMenuSelectionColumn() // 0x0065f340
{
}

void ESoundPage::DecrementMenuSelectionColumn() // 0x0065f6d0
{
}

void ESoundPage::ReInit() // 0x0065f6e0
{
    m_bgTexture = g_game->m_resources->AddTexture("WorkResource\\Textures\\MenuBg.tga", 8, 0);
    m_bgTexture = m_bgTexture;
}

void ESoundPage::ItemSelected() // 0x0065f720
{
    if (m_114 != -1) {
        switch (m_114) {
        case 0:
            ShowSaveWarning(false);
            break;
        case 1:
            m_owner->GoBack();
            break;
        case 2:
            m_subtitles = true;
            m_selected = 4;
            break;
        case 3:
            m_subtitles = false;
            m_selected = 4;
            break;
        }
    } else {
        ShowSaveWarning(false);
    }
}

void ESoundPage::SaveCurrentProfileOptions() // 0x0065f7d0
{
    EProfileSettings *settings = g_game->m_save->GetCurrentProfileSettings();
    g_game->m_save->SetCurrentProfileSettings(settings);
}

int ESoundPage::GoBack() // 0x0065f830
{
    SaveCurrentProfileOptions();
    ResetMenuSelection();
    if (!m_saving) {
        m_saving = true;
        m_turnTime = 0.0f;
    }
    g_game->m_sound->PlaySoundCue(g_game->m_sound->FindSound("MenuBack"), 0, 0);
    return (int)this;
}

struct EDebugMenuPageBase {
    virtual void Vf00();
    virtual void Vf04();
    virtual void Vf08();
    virtual void Vf0c();
    virtual void Vf10();
    virtual void Vf14();
    virtual void Vf18();
    virtual void Vf1c();
    virtual void Vf20();
    virtual void Vf24();
    virtual void Vf28();
    virtual void Vf2c();
    virtual void Vf30();
    virtual EDebugMenuPageBase *Vf34();
    virtual void Vf38();
    virtual void Vf3c();

    const char *GetTitle();             // 0x00655f80
    void RefreshLevels();               // 0x00659bb0
};

struct EDebugMenuGameView {
    void LoadLevelByPath(const char *path, int flags); // 0x004ffa40

    char pad0[0x88c4];
    struct EDebugMenuSaveSlot {
        char pad0[0x240];
        int m_levelId;                  // 0x240
    } *m_88c4;                          // 0x88c4
    char pad88c8[0x8c80 - 0x88c8];
    struct EDebugMenuHud {
        void SetFlag(int flag);         // 0x00552aa0
    } *m_8c80;                          // 0x8c80
};

class EMainPage {
public:
    virtual void Vf00();
    virtual void Vf04();
    virtual void Vf08();
    virtual void IncrementMenuSelectionRow();                // 0x00657b20
    virtual void DecrementMenuSelectionRow();                // 0x00657b70
    virtual void Vf14();
    virtual void Vf18();
    virtual void Vf1c();
    virtual void Vf20();
    virtual void ItemSelected();                // 0x00657a70
    virtual void Vf28();
    virtual void Vf2c();
    virtual void Vf30();
    virtual EDebugMenuPageBase *GoBack(); // 0x00657120

    void ResetAllMenuSelection();             // 0x00656e20
    void RefreshLevelMenu();               // 0x00657160
    void StartGame();             // 0x00657190
    void LoadBunkhouseUI(int id);         // 0x00657a10
    void SetCurrentPage(const char *name); // 0x00657ab0

    char pad4[0xf0 - 0x04];
    int m_f0;                           // 0xf0
    char padf4[0x100 - 0xf4];
    EDebugMenuPageBase *m_activePage;   // 0x100
    char pad104[0x130 - 0x104];
    bool m_130;                         // 0x130
    char pad131[0x144 - 0x131];
    ResourceListNode *m_pageListHead;   // 0x144
    char pad148[0x14c - 0x148];
    EDebugMenuPageBase *m_14c;          // 0x14c
    EDebugMenuPageBase *m_150;          // 0x150
    EDebugMenuPageBase *m_154;          // 0x154
    EDebugMenuPageBase *m_158;          // 0x158
};

void EMainPage::ResetAllMenuSelection() // 0x00656e20
{
    m_f0 = 0;
    m_14c->Vf3c();
    m_150->Vf3c();
    m_154->Vf3c();
    m_158->Vf3c();
}

EDebugMenuPageBase *EMainPage::GoBack() // 0x00657120
{
    if (m_activePage != (EDebugMenuPageBase *)this)
        m_activePage = m_activePage->Vf34();
    return 0;
}

void EMainPage::RefreshLevelMenu() // 0x00657160
{
    if (m_14c)
        m_14c->RefreshLevels();
}

void EMainPage::StartGame() // 0x00657190
{
    m_activePage = (EDebugMenuPageBase *)this;
}

void EMainPage::LoadBunkhouseUI(int id) // 0x00657a10
{
    ((EDebugMenuGameView *)g_game)->LoadLevelByPath("workresource\\Levels\\cabu.plb", 0);
    EDebugMenuGameView::EDebugMenuSaveSlot *a = ((EDebugMenuGameView *)g_game)->m_88c4;
    a->m_levelId = id;
    EDebugMenuGameView::EDebugMenuHud *z = ((EDebugMenuGameView *)g_game)->m_8c80;
    z->SetFlag(0);
}

void EMainPage::ItemSelected() // 0x00657a70
{
    if (m_activePage == (EDebugMenuPageBase *)this)
        return;
    m_activePage->Vf24();
}

void EMainPage::SetCurrentPage(const char *name) // 0x00657ab0
{
    ResourceListNode *f = m_pageListHead;
    ResourceListNode *a = f;
    while (a) {
        ResourceListNode *z = a;
        a = a->m_prev;
        EDebugMenuPageBase *m = (EDebugMenuPageBase *)z->m_data;
        if (m && _stricmp(name, m->GetTitle()) == 0) {
            m_activePage = m;
            break;
        }
    }
}

void EMainPage::IncrementMenuSelectionRow() // 0x00657b20
{
    if (!m_130)
        return;
    if (m_activePage == (EDebugMenuPageBase *)this)
        return;
    m_activePage->Vf0c();
}

void EMainPage::DecrementMenuSelectionRow() // 0x00657b70
{
    if (!m_130)
        return;
    if (m_activePage == (EDebugMenuPageBase *)this)
        return;
    m_activePage->Vf10();
}

struct EMenuNameEntry {
    char pad0[8];
    const char *m_name;                 // 0x08
};

int CompareMenuEntryName(void *p1, void *p2) // 0x00659d00
{
    EMenuNameEntry *b = (EMenuNameEntry *)p1;
    EMenuNameEntry *a = (EMenuNameEntry *)p2;
    const char *c = a->m_name;
    const char *d = b->m_name;
    return _stricmp(d, c);
}

struct ESaveEntry256 {
    char pad0[0x100];
};

class ELevelPage : public EDebugMenuPageBase {
public:
    void Shutdown();              // 0x0065a220
    void ResetMenuSelection();                       // 0x0065a240
    void freeLevelDirectory();                     // 0x0065a270
    void freeLevelSeparatorMem();                   // 0x00659fa0

    char pad4[0xf0 - 0x04];
    int m_f0;                           // 0xf0
    char padf4[0x134 - 0xf4];
    int m_134;                          // 0x134
    char pad138[0x144 - 0x138];
    TArray<ESaveEntry256> m_saves;      // 0x144
};

void ELevelPage::Shutdown() // 0x0065a220
{
    freeLevelDirectory();
}

void ELevelPage::ResetMenuSelection() // 0x0065a240
{
    m_f0 = 0;
    m_134 = 0;
}

void ELevelPage::freeLevelDirectory() // 0x0065a270
{
    m_saves.Clear();
    freeLevelSeparatorMem();
    Vf3c();
}

struct EMenuCursorVec2 {
    __forceinline void Zero() { x = 0.0f; y = 0.0f; }
    float x, y;
};

struct EMenuSlider {
    EMenuSlider();                      // 0x00662c80
    void SetPos(float x, float y);      // 0x00662cc0
    void Startup(float w);             // 0x00662d10

    float m_00;                         // 0x00
    float m_04;                         // 0x04
    EMenuCursorVec2 m_08;               // 0x08
    float m_10;                         // 0x10
};

EMenuSlider::EMenuSlider() // 0x00662c80
{
    m_00 = 0.0f;
    m_04 = 0.0f;
    m_08.Zero();
}

void EMenuSlider::SetPos(float x, float y) // 0x00662cc0
{
    int z = 0;
    int a = 0;
    m_00 = x;
    m_04 = y;
    m_08.x = m_00 + m_10;
    m_08.y = y;
}

void EMenuSlider::Startup(float w) // 0x00662d10
{
    m_10 = w;
}

#ifdef _M_IX86
#include <string.h>

struct EUIMenu_655990 {
    void AddMapLabel(const char *, float, float, float, float, float, float, float, int); // 0x00655990
};

void EUIMenu_655990::AddMapLabel(const char *, float, float, float, float, float, float, float, int) // 0x00655990
{
}

struct EGoalSub24 {
    char pad0[0x20];
    bool m_20;
    void Add(const char *s); // 0x00623680
};

struct EGoalSub28 {
    char pad0[0x1c];
    bool m_1c;
    void Add(const char *s); // 0x00623dd0
};

struct EUserInterfaceManager {
    char pad0[0x24];
    EGoalSub24 *m_24;
    EGoalSub28 *m_28;
    void AddGoalDisplay(const char *s); // 0x0061e450
    void AddCompletedGoalDisplay(const char *s); // 0x0061e470
    bool IsNewGoalDisplayDone(); // 0x0061e490
    bool IsCompletedGoalDisplayDone(); // 0x0061e4b0
};

void EUserInterfaceManager::AddGoalDisplay(const char *s) // 0x0061e450
{
    m_24->Add(s);
}

void EUserInterfaceManager::AddCompletedGoalDisplay(const char *s) // 0x0061e470
{
    m_28->Add(s);
}

bool EUserInterfaceManager::IsNewGoalDisplayDone() // 0x0061e490
{
    bool b = m_24->m_20;
    return b;
}

bool EUserInterfaceManager::IsCompletedGoalDisplayDone() // 0x0061e4b0
{
    bool b = m_28->m_1c;
    return b;
}

struct EDebugItem_628ec0 {
    char pad0[0x12c];
};

struct ETab_628ec0 {
    char pad0[0x1c];
    EDebugItem_628ec0 *m_items;
    EDebugItem_628ec0 *GetItem(int i); // 0x00628ec0
};

EDebugItem_628ec0 *ETab_628ec0::GetItem(int i) // 0x00628ec0
{
    return &m_items[i];
}

struct EDebugMenuNode_627d10 {
    void Append(); // 0x00629440
};

struct EDebugMenuRoot_627d10 {
    EDebugMenuNode_627d10 *Find(const char *a, const char *b, const char *c); // 0x00628e60
};

struct EInGameDebugPage_627d10 {
    char pad0[0x13c];
    EDebugMenuRoot_627d10 *m_root;
    void AdddCustomTabItem(const char *a, const char *b, const char *c); // 0x00627d10
};

void EInGameDebugPage_627d10::AdddCustomTabItem(const char *a, const char *b, const char *c) // 0x00627d10
{
    m_root->Find(a, b, c)->Append();
}

struct EFadeState_5549f0 {
    int m_words[0x50];
};

struct EFadeManager_5549f0 {
    EFadeState_5549f0 m_state;
    EFadeState_5549f0 GetState(); // 0x005549f0
};

EFadeState_5549f0 EFadeManager_5549f0::GetState() // 0x005549f0
{
    return m_state;
}

struct GameApp_4fa3d0 {
    void *GetCameraByIndex(int a, int b); // 0x004fa560
    void SetCameraType(void *cam); // 0x004fa400
    void SetCameraType(int a, int b); // 0x004fa3d0
};

extern GameApp_4fa3d0 *g_appCam_78bc20; // 0x0078bc20

void GameApp_4fa3d0::SetCameraType(int a, int b) // 0x004fa3d0
{
    SetCameraType(g_appCam_78bc20->GetCameraByIndex(a, b));
}

struct GameApp_4faca0 {
    void RefreshGlobalSettings(); // 0x004facd0
    void RefreshInputSettings(); // 0x004faf20
    void RefreshGraphicsSettings(); // 0x004faf30
    void RefreshSoundSettings(); // 0x004faf40
    void RefreshAllSettings(); // 0x004faca0
};

void GameApp_4faca0::RefreshAllSettings() // 0x004faca0
{
    RefreshGlobalSettings();
    RefreshInputSettings();
    RefreshGraphicsSettings();
    RefreshSoundSettings();
}

struct EScriptVM_5d0780 {
    char pad0[8];
    lua_State *m_lua;
    void CollectGarbage(); // 0x005d0780
};

void EScriptVM_5d0780::CollectGarbage() // 0x005d0780
{
    lua_setgcthreshold(m_lua, 1);
}

struct EParticleEmitterVtbl_5cba40 {
    virtual void Vf00();
    virtual void Vf04();
    virtual void Vf08();
    virtual void Vf0c();
    virtual bool IsActive();
};

struct EScriptObject_5cba40 {
    EParticleEmitterVtbl_5cba40 *m_ptr;
    EParticleEmitterVtbl_5cba40 *GetMeshEntity(); // 0x005cba40
};

EParticleEmitterVtbl_5cba40 *EScriptObject_5cba40::GetMeshEntity() // 0x005cba40
{
    if (m_ptr && m_ptr->IsActive())
        return m_ptr;
    else
        return 0;
}

struct EBlendShapes_48f730 {
    int DebugDump(); // 0x0048f730
};

int EBlendShapes_48f730::DebugDump() // 0x0048f730
{
    int n = 0;
    return n;
}

struct ETimer_6aed80 {
    char pad0[8];
    __int64 m_time;
    void Sub1(); // 0x006aece0
    void Sub2(); // 0x006aec00
    __int64 Update(); // 0x006aed80
};

__int64 ETimer_6aed80::Update() // 0x006aed80
{
    Sub1();
    Sub2();
    return m_time;
}

struct ECamera_4e3b10 {
    EVec3 GetIdealPosition(); // 0x004e3a90
    EVec3 GetTargetPoint(bool b); // 0x004cf990
    EMat4 Sub4d1710(const EVec3 &v); // 0x004d1710
    EMat4 GetIdealRotation(); // 0x004e3b10
};

EMat4 ECamera_4e3b10::GetIdealRotation() // 0x004e3b10
{
    return Sub4d1710(GetTargetPoint(true) - GetIdealPosition());
}

struct EInGamePage_62bb90 {
    char pad0[0x100];
    EInGamePage_62bb90 *m_100;
    char pad104[0x70];
    bool m_174;
    char pad175[0x21];
    bool m_196;
    char pad197[0x45];
    bool m_1dc;
    void SetForceJournal(bool v); // 0x0062bb90
};

void EInGamePage_62bb90::SetForceJournal(bool v) // 0x0062bb90
{
    m_196 = v;
    if (m_196) {
        m_174 = true;
        m_1dc = false;
        m_100 = this;
    }
}

struct EMenuPageName_655f80 {
    char pad0[0x7d];
    char m_name[128];
    const char *GetName(); // 0x00655f80
};

const char *EMenuPageName_655f80::GetName() // 0x00655f80
{
    int n = strlen(m_name);
    m_name[n + 1] = 0;
    return m_name;
}

struct ETelekinesisEntity_606f00 {
    char pad0[0x15f];
    bool m_15f;
    char pad160[0x318 - 0x160];
    char m_318[100];
    void SetSnapEntityType(const char *s); // 0x00606f00
};

void ETelekinesisEntity_606f00::SetSnapEntityType(const char *s) // 0x00606f00
{
    if (!s || !*s) {
        m_15f = false;
    } else {
        m_15f = true;
        strncpy(m_318, s, 99);
        m_318[99] = 0;
    }
}

struct EClairvoyanceVtbl_503db0 {
    virtual void Vf00();
    virtual void Vf04();
    virtual void Vf08();
    virtual void Vf0c();
    virtual void Vf10();
    virtual void Vf14();
    virtual void Vf18();
    virtual void Vf1c();
    virtual void Vf20();
    virtual void Vf24();
    virtual void Vf28();
    virtual void Vf2c();
    virtual void Vf30();
    virtual void Vf34();
    virtual void Vf38();
    virtual void Vf3c();
    virtual void Vf40();
    virtual void Vf44();
    virtual void Vf48();
    virtual void Vf4c();
    virtual void Vf50();
    virtual void Vf54();
    virtual void Vf58();
    virtual void Vf5c();
    virtual void Vf60();
    virtual void Vf64();
    virtual void Vf68();
    virtual void Vf6c();
    virtual void Vf70();
    virtual void Vf74();
    virtual void Vf78();
    virtual void Vf7c();
    virtual void Vf80();
    virtual void Vf84();
    virtual void Vf88();
    virtual void Vf8c();
    virtual void Vf90();
    virtual void Vf94();
    virtual void Vf98();
    virtual void Vf9c();
    virtual void Vfa0();
    virtual void Vfa4();
};

struct GameApp_503db0 {
    char pad0[0x8464];
    bool m_8464;
    char pad8465[0x9d20 - 0x8465];
    EClairvoyanceVtbl_503db0 *m_9d20;
    void ExitClairvoyanceCloud(); // 0x00503db0
};

void GameApp_503db0::ExitClairvoyanceCloud() // 0x00503db0
{
    if (m_8464) {
        m_8464 = false;
        m_9d20->Vf70();
        m_9d20->Vfa4();
    }
}

struct EConfusedSub_621520 {
    void *Sub4c5610(int idx); // 0x004c5610
};

struct EConfusedGame_621520 {
    char pad0[0x823c];
    EConfusedSub_621520 *m_823c;
};

extern EConfusedGame_621520 *g_confusedGame_78bc20; // 0x0078bc20

struct EPersistentHUD_621520 {
    char pad0[0x20];
    void *m_20;
    char pad24[0x10];
    void *m_34;
    char pad38[0x10];
    void *m_48;
    void InitLevel(); // 0x00621520
};

void EPersistentHUD_621520::InitLevel() // 0x00621520
{
    m_20 = g_confusedGame_78bc20->m_823c->Sub4c5610(1);
    m_34 = g_confusedGame_78bc20->m_823c->Sub4c5610(0);
    m_48 = g_confusedGame_78bc20->m_823c->Sub4c5610(2);
}

struct ESteamVtbl_536920 {
    virtual void Vf00(); virtual void Vf04(); virtual void Vf08(); virtual void Vf0c();
    virtual void Vf10(); virtual void Vf14(); virtual void Vf18(); virtual void Vf1c();
    virtual void Vf20(); virtual void Vf24(); virtual void Vf28(); virtual void Vf2c();
    virtual void Vf30(); virtual void Vf34(); virtual void Vf38(); virtual void Vf3c();
    virtual void Vf40(); virtual void Vf44(); virtual void Vf48(); virtual void Vf4c();
    virtual void Vf50(); virtual void Vf54(); virtual void Vf58(); virtual void Vf5c();
    virtual void Vf60(); virtual void Vf64(); virtual void Vf68(); virtual void Vf6c();
    virtual void Vf70(); virtual void Vf74(); virtual void Vf78(); virtual void Vf7c();
    virtual void Vf80(); virtual void Vf84();
    virtual void SetRichPresence(const char *k, const char *v); // +0x88
};

struct EGameSteam_536920 {
    char pad0[0x9e70];
    ESteamVtbl_536920 *m_steam;
    void SetSteamRichPresenceStatus(const char *k, const char *v); // 0x00536920
};

void EGameSteam_536920::SetSteamRichPresenceStatus(const char *k, const char *v) // 0x00536920
{
    (void)(v ? v : "<null>");
    if (m_steam && k)
        m_steam->SetRichPresence(k, v);
}

extern void SetPlayerControlsPaused_4e6960(int a, int b); // 0x004e6960

struct ECamResetGame_4cd9d0 {
    char pad0[0x8238];
    void *m_8238;
};

extern ECamResetGame_4cd9d0 *g_camResetGame_78bc20; // 0x0078bc20

struct ECamera_4cd9d0 {
    char pad0[0x458];
    float m_458;
    char pad45c[0x908 - 0x45c];
    int m_mode; // 0x908
    char pad90c[0x964 - 0x90c];
    unsigned char m_964_0 : 1;
    unsigned char m_964_1 : 1;
    void MoveToIdeal(); // 0x004cd6d0
    void ResetMode(); // 0x004cd9d0
};

void ECamera_4cd9d0::ResetMode() // 0x004cd9d0
{
    if (m_mode == 2) {
        m_964_1 = 0;
        void *p = g_camResetGame_78bc20->m_8238;
        if (p)
            SetPlayerControlsPaused_4e6960(0, 0);
    }
    m_mode = 0;
    MoveToIdeal();
    m_458 = 0.0f;
}

struct ECheerPair_671c50 {
    int a;
    int b;
};

struct ECheerNode_671c50 {
    char pad0[8];
    int m_8;
};

struct ECheerList_671c50 {
    ECheerNode_671c50 *GetFromBack(int idx); // 0x006a5620
};

struct ECheerGame_671c50 {
    char pad0[0x20c];
    ECheerList_671c50 m_list; // 0x20c
    char pad20d[0x83ac - 0x20d];
    int m_83ac;
};

extern ECheerGame_671c50 *g_cheerGame_78bc20; // 0x0078bc20

struct ERankupCheering_671c50 {
    char pad0[4];
    int m_4;
    float m_8;
    ECheerPair_671c50 m_c;
    char pad14[0x11c - 0x14];
    int m_11c;
    char pad120[0x144 - 0x120];
    float m_144;
    float m_148;
    float m_14c;
    void initGlobal(ECheerPair_671c50 pair); // 0x00671c50
};

void ERankupCheering_671c50::initGlobal(ECheerPair_671c50 pair) // 0x00671c50
{
    m_8 = 0.0f;
    m_c = pair;
    m_4 = 1;
    m_144 = 0.0f;
    m_148 = 0.0f;
    ECheerNode_671c50 *node = g_cheerGame_78bc20->m_list.GetFromBack(g_cheerGame_78bc20->m_83ac - 1);
    m_11c = node->m_8;
    m_14c = 0.0f;
}

struct EDebugItemTag_629270 {
    char pad0[0x14];
    int m_tag;
    void Update(); // 0x00629690
};

struct ETab_629270 {
    char pad0[0x14];
    TArray<int> m_items;
    EDebugItemTag_629270 *GetItem(int i); // 0x00628ec0
    void ItemSelected(int a, int tag); // 0x00629270
};

void ETab_629270::ItemSelected(int unused, int tag) // 0x00629270
{
    if (m_items.GetCount() <= 0)
        return;
    for (unsigned int i = 0; i < m_items.GetCount(); i++) {
        EDebugItemTag_629270 *a = GetItem(i);
        int z = a->m_tag;
        if (z == tag)
            a->Update();
    }
}

struct ESoundDbgFile_54d820 {
    virtual void Vf00();
    virtual void Vf04();
    virtual void Vf08();
    virtual void Write(const void *data, unsigned int size); // +0x0c
    void Write(const void *data, unsigned int size, unsigned int count) { Write(data, size * count); }
};

struct ERecordPlayback_54d820 {
    char pad0[0x120];
    ESoundDbgFile_54d820 *m_file;
    void RecordBlocking(bool b); // 0x0054d820
};

void ERecordPlayback_54d820::RecordBlocking(bool b) // 0x0054d820
{
    return;
    int v = 0;
    if (b) {
        v = 1;
        m_file->Write(&v, 4, 1);
    } else {
        m_file->Write(&v, 4, 1);
    }
}

struct ECamType_503870 {
    int m_type;
    int GetType() { return m_type; }
};

struct GameApp_503870 {
    char pad0[0x8238];
    void *m_8238;
    void *GetPlayer() { return m_8238; }
    int GetControlHandlerType(); // 0x005022c0
    void SetControlHandler(int id, int b); // 0x00502170
    ECamType_503870 *GetCurrentCamera(); // 0x004fa5a0
    void SetControlsFromCurrentCamera(); // 0x00503870
};

extern GameApp_503870 *g_gameCamCtrl_78bc20; // 0x0078bc20

void GameApp_503870::SetControlsFromCurrentCamera() // 0x00503870
{
    if (g_gameCamCtrl_78bc20->GetControlHandlerType() == 0xe)
        return;
    ECamType_503870 *cam = GetCurrentCamera();
    if (cam->GetType() == 2 || cam->GetType() == 3 || cam->GetType() == 5) {
        if (g_gameCamCtrl_78bc20->GetControlHandlerType() == -1)
            g_gameCamCtrl_78bc20->SetControlHandler(0, 0);
        SetPlayerControlsPaused_4e6960(0, 0);
    } else {
        if (g_gameCamCtrl_78bc20->GetPlayer())
            SetPlayerControlsPaused_4e6960(1, 0);
    }
}

struct ESaveMgr_54bec0 {
    void LoadSave(const char *path); // 0x005504a0
};

struct ESaveGame_54bec0 {
    char pad0[0x8c80];
    ESaveMgr_54bec0 *m_save;
};

extern ESaveGame_54bec0 *g_saveGame_78bc20; // 0x0078bc20

void ERecordPlayback::RecordUseSaveGame(const char *path) // 0x0054bec0
{
    const char *a = strrchr(path, '/');
    if (a)
        a++;
    else
        a = path;
    char buf[256];
    strncpy(buf, a, 255);
    buf[254] = 0;
    char *z = strchr(buf, '.');
    if (z)
        *z = 0;
    initRecordAttractMode(buf);
    g_saveGame_78bc20->m_save->LoadSave(path);
}

void ERecordPlayback::AttractModePlaybackUseSavedGame(const char *path) // 0x0054c850
{
    const char *a = strrchr(path, '/');
    if (a)
        a++;
    else
        a = path;
    char buf[256];
    strncpy(buf, a, 255);
    buf[254] = 0;
    char *z = strchr(buf, '.');
    if (z)
        *z = 0;
    initPlaybackAttractMode(buf);
    g_saveGame_78bc20->m_save->LoadSave(path);
}

extern "C" __declspec(dllimport) int __stdcall QueryPerformanceCounter(__int64 *lpPerformanceCount);

struct ESubTimer_6aec00 {
    __int64 m_start;
    char pad8[0xc];
    int m_depth; // 0x14
    void GetTime(); // 0x006aec00
};

void ESubTimer_6aec00::GetTime() // 0x006aec00
{
    if (m_depth == 0) {
        __int64 t;
        QueryPerformanceCounter(&t);
        m_start = t;
    }
    m_depth++;
}

struct ETabItem {
    char pad0[0x28];
    void *m_28;
    void Init(const char *a, const char *b, int kind); // 0x00629370
    void UpdateState(); // 0x00629490
    void Init(const char *a, const char *b, void *c); // 0x00629440
};

void ETabItem::Init(const char *a, const char *b, void *c) // 0x00629440
{
    if (b)
        Init(a, b, 4);
    else
        Init(a, a, 4);
    m_28 = c;
    UpdateState();
}

struct ESoundDbgReadFile_54d8a0 {
    virtual void Vf00();
    virtual void Vf04();
    virtual void Read(void *data, unsigned int size); // +0x08
    void Read(void *data, unsigned int size, unsigned int count) { Read(data, size * count); }
};

struct ERecordPlayback_54d8a0 {
    char pad0[0x120];
    ESoundDbgReadFile_54d8a0 *m_file;
    bool IsBlocking(); // 0x0054d8a0
};

bool ERecordPlayback_54d8a0::IsBlocking() // 0x0054d8a0
{
    return false;
    bool z = false;
    int a = 0;
    m_file->Read(&a, 4, 1);
    if (a != 1 && a != 0)
        a = 0;
    z = (bool)a;
    return z;
}

struct ECollectiblePair_622700 {
    int a;
    int b;
};

struct ECollectibleGame_622700 {
    const char *GetText(const char *key); // 0x00504bf0
};

extern ECollectibleGame_622700 *g_collectibleGame_78bc20; // 0x0078bc20

struct EJournalDisplay {
    char pad0[0x10];
    int m_10;
    ECollectiblePair_622700 m_14;
    ECollectiblePair_622700 m_1c;
    float m_24;
    bool m_28;
    char pad29[3];
    float m_2c;
    char m_30[0x100];
    char *m_130;
    char pad134[0xc];
    float m_140;
    void AddCollectible(const char *key, int a, ECollectiblePair_622700 p1, ECollectiblePair_622700 p2, float dur); // 0x00622700
};

void EJournalDisplay::AddCollectible(const char *key, int a, ECollectiblePair_622700 p1, ECollectiblePair_622700 p2, float dur) // 0x00622700
{
    m_10 = a;
    m_14 = p1;
    m_1c = p2;
    m_24 = dur;
    m_28 = true;
    m_2c = 0.0f;
    strncpy(m_30, g_collectibleGame_78bc20->GetText(key), 255);
    m_130 = m_30;
    m_140 = 0.0f;
}

struct EGoalFont_623680 {
    float WrapText(const char *text, float width, void *outLines, float scale); // 0x00426580
};

struct EGoalFontNode_623680 {
    char pad0[8];
    EGoalFont_623680 *m_font;
};

struct EGoalFontList_623680 {
    EGoalFontNode_623680 *GetFromBack(int idx); // 0x006a5620
};

struct EGoalGame_623680 {
    char pad0[0x20c];
    EGoalFontList_623680 m_fonts;
    char pad20d[0x83ac - 0x20d];
    int m_83ac;
    const char *GetText(const char *key); // 0x00504bf0
};

extern EGoalGame_623680 *g_goalGame_78bc20; // 0x0078bc20

struct ENewGoalDisplay {
    char pad0[0x20];
    bool m_20;
    char pad21[0x38 - 0x21];
    float m_38;
    float m_3c;
    char m_40[0xc];
    float m_4c;
    char pad50[0x66 - 0x50];
    bool m_66;
    void ClearGoal(); // 0x006233a0
    void AddGoal(const char *key); // 0x00623680
};

void ENewGoalDisplay::AddGoal(const char *key) // 0x00623680
{
    ClearGoal();
    EGoalFontNode_623680 *z = g_goalGame_78bc20->m_fonts.GetFromBack(g_goalGame_78bc20->m_83ac - 1);
    EGoalFont_623680 *a = z->m_font;
    m_3c = a->WrapText(g_goalGame_78bc20->GetText(key), 320.0f, m_40, m_4c);
    m_20 = false;
    m_38 = 1.0f;
    m_66 = true;
}

struct EQuickPoolElem_642210 {
    unsigned int m_id;
    char m_name[0xff];
    char m_desc[0x101];
};

struct EQuickPool_642210 {
    char pad0[0x14];
    int m_lastIndex;
    unsigned int ElementNew(); // 0x0064aa40
    EQuickPoolElem_642210 *ElementGet(unsigned int id); // 0x0064ad10
};

struct EQuickPage_642210 {
    char pad0[0xe4];
    int m_count; // 0xe4
    char pade8[0x130 - 0xe8];
    EQuickPool_642210 *m_pool; // 0x130
    unsigned int *m_ids; // 0x134
    void AddMenuItem(const char *name, const char *desc); // 0x00642210
};

void EQuickPage_642210::AddMenuItem(const char *name, const char *desc) // 0x00642210
{
    unsigned int a = m_pool->ElementNew();
    if (!a)
        return;
    EQuickPoolElem_642210 *z = m_pool->ElementGet(a);
    strncpy(z->m_desc, desc, 255);
    strncpy(z->m_name, name, 255);
    m_ids[m_pool->m_lastIndex] = a;
    m_count++;
}

struct EPrintMsg_5dbd00 {
    ~EPrintMsg_5dbd00(); // 0x005d9770
    void operator delete(void *p) { _aligned_free(p); }
};

struct EPrintList_5dbd00 {
    int m_count;
    bool IsEmpty() { return m_count == 0; }
    int GetCount() { return m_count; }
    EPrintMsg_5dbd00 *PopBack(); // 0x006a5400
    void Clear(); // 0x006a5090
};

struct ESaylineMgr_5dbd00 {
    bool Remove(int idx); // 0x005dbff0
};

struct EPrintGame_5dbd00 {
    char pad0[0x8c70];
    ESaylineMgr_5dbd00 *m_saylines;
};

extern EPrintGame_5dbd00 *g_printGame_78bc20; // 0x0078bc20

struct EDialogManager_5dbd00 {
    char pad0[0x294];
    EPrintList_5dbd00 m_list;
    bool OverrideCurrentDialog(); // 0x005dbd00
};

bool EDialogManager_5dbd00::OverrideCurrentDialog() // 0x005dbd00
{
    bool a = g_printGame_78bc20->m_saylines ? g_printGame_78bc20->m_saylines->Remove(0) : false;
    if (!m_list.IsEmpty()) {
        a = true;
        while (m_list.GetCount()) {
            EPrintMsg_5dbd00 *z = m_list.PopBack();
            delete z;
        }
        m_list.Clear();
    }
    return a;
}

struct ECompletedGoalDisplay_623dd0 {
    char pad0[0x1c];
    bool m_1c; // 0x1c
    char pad1d[0x34 - 0x1d];
    float m_34; // 0x34
    float m_38; // 0x38
    char m_3c[0xc]; // 0x3c
    float m_48; // 0x48
    char pad4c[4];
    float m_50; // 0x50
    void ClearGoal(); // 0x00623a80
    void AddGoal(const char *key); // 0x00623dd0
};

void ECompletedGoalDisplay_623dd0::AddGoal(const char *key) // 0x00623dd0
{
    ClearGoal();
    EGoalFontNode_623680 *z = g_goalGame_78bc20->m_fonts.GetFromBack(g_goalGame_78bc20->m_83ac - 1);
    EGoalFont_623680 *a = z->m_font;
    m_38 = a->WrapText(g_goalGame_78bc20->GetText(key), 320.0f, m_3c, m_48);
    m_1c = false;
    m_34 = 1.0f;
    m_50 = 1e-5f;
}

struct EDemoAudio_61c170 {
    virtual void Vf00();
    virtual void Vf04();
    virtual void Vf08();
    virtual void Vf0c();
    virtual void Vf10();
    virtual void Vf14();
    virtual void Vf18();
    virtual void Vf1c();
    virtual void Vf20();
    virtual void Vf24();
    virtual void Vf28();
    virtual void Vf2c();
    virtual void Vf30();
    virtual void Vf34();
    virtual void Vf38();
    virtual void Vf3c();
    virtual void Vf40();
    virtual void Vf44();
    virtual void Vf48();
    virtual void Vf4c();
    virtual void Vf50();
    virtual void Vf54();
    virtual void Vf58();
    virtual void Vf5c();
    virtual void Vf60();
    virtual void Vf64();
    virtual void Vf68();
    virtual void Vf6c();
    virtual void Vf70();
    virtual void Vf74();
    virtual void Vf78();
    virtual void Vf7c();
};

struct EDemoGame_61c170 {
    char pad0[0x100];
    float m_100; // 0x100
    char pad104[0x198 - 0x104];
    EDemoAudio_61c170 *m_198; // 0x198
    char pad19c[0x205 - 0x19c];
    bool m_205; // 0x205
    bool m_206; // 0x206
};

extern EDemoGame_61c170 *g_demoGame_78bc20; // 0x0078bc20

struct EUserInterfaceManager_61c170 {
    char pad0[0x328];
    bool m_328; // 0x328
    bool m_329; // 0x329
    char pad32a[2];
    float m_32c; // 0x32c
    float m_330; // 0x330
    void EnableEndDemoTexture(bool visible, bool timed); // 0x0061c170
};

void EUserInterfaceManager_61c170::EnableEndDemoTexture(bool visible, bool timed) // 0x0061c170
{
    m_328 = visible;
    m_329 = timed;
    if (visible && m_329) {
        m_32c = 5000.0f;
        m_330 = 25000.0f;
    }
    if (m_328) {
        g_demoGame_78bc20->m_100 = 0.0f;
        g_demoGame_78bc20->m_198->Vf74();
        g_demoGame_78bc20->m_206 = true;
    } else {
        g_demoGame_78bc20->m_100 = 1.0f;
        g_demoGame_78bc20->m_198->Vf7c();
        g_demoGame_78bc20->m_205 = true;
    }
}

struct EGoalPool_636db0 {
    void ElementDeleteAll(); // 0x0064a7c0
};

struct EGoalSheet_636db0 {
    char pad0[4];
    int m_4; // 0x4
    char pad8[8];
    int m_10; // 0x10
    char pad14[0x114 - 0x14];
    int m_114; // 0x114
    EGoalPool_636db0 *m_118; // 0x118
    int m_11c; // 0x11c
    char m_120[0x50]; // 0x120
    char pad170[0x184 - 0x170];
    int m_184; // 0x184
    int m_188; // 0x188
    void clearGoalsRecurse(EGoalPool_636db0 *pool, void *slots); // 0x00636e50
    void JournalClearAllGoals(); // 0x00636db0
};

void EGoalSheet_636db0::JournalClearAllGoals() // 0x00636db0
{
    if (m_118) {
        clearGoalsRecurse(m_118, m_120);
        m_118->ElementDeleteAll();
    }
    memset(m_120, 0, 0x50);
    m_11c = 0;
    m_10 = 0;
    m_114 = 0;
    m_4 = 0;
    m_184 = 0;
    m_188 = 11;
}

extern bool IsInputPressed_405930(int key); // 0x00405930
extern bool IsActionPressed_405d50(int action); // 0x00405d50

struct EVideoGame_503950 {
    virtual void Vf00();
    virtual void Vf04();
    virtual void Vf08();
    virtual void Vf0c();
    virtual void Vf10();
    virtual void Vf14();
    virtual void Vf18();
    virtual void Vf1c();
    virtual void Vf20();
    virtual void Vf24();
    virtual void Vf28();
    virtual void Vf2c();
    virtual void Vf30(void *a, void *b);
    char pad4[0x8294 - 4];
    char m_8294[0x82b1 - 0x8294];
    unsigned char m_82b1; // 0x82b1
    char pad82b2[0x8314 - 0x82b2];
    char m_8314[0x9035 - 0x8314];
    unsigned char m_9035_b0 : 1; // 0x9035
};

extern EVideoGame_503950 *g_videoGame_78bc20; // 0x0078bc20

bool ShouldSkipVideo_503950() // 0x00503950
{
    g_videoGame_78bc20->Vf30(g_videoGame_78bc20->m_8294, g_videoGame_78bc20->m_8314);
    if (g_videoGame_78bc20->m_82b1) {
        g_videoGame_78bc20->m_82b1 = 0;
        g_videoGame_78bc20->m_9035_b0 = 1;
        return true;
    }
    if (IsInputPressed_405930(1) || IsActionPressed_405d50(7)) {
        g_videoGame_78bc20->m_82b1 = 0;
        g_videoGame_78bc20->m_9035_b0 = 1;
        return true;
    }
    return false;
}

struct EJournalSheet_633c90 {
    virtual void Vf00();
    virtual void Vf04();
    virtual void Vf08();
    virtual void Vf0c();
    virtual void Vf10();
    virtual void Vf14();
    virtual void Vf18();
    virtual void Vf1c();
    virtual void Vf20();
    virtual void Vf24();
    virtual void Vf28();
    virtual void Vf2c();
    virtual void Vf30();
    virtual void Vf34();
    virtual void Vf38();
};

struct EJournalMgr_633c90 {
    int m_0;
    char pad4[0x1d0 - 4];
    EInGamePage_62bb90 *m_1d0;
    void PrepareShow(); // 0x00653960
    bool IsOpen() { return (bool)m_0; }
    EInGamePage_62bb90 *GetJournal() { return m_1d0; }
};

struct EJournalGame_633c90 {
    char pad0[0x8c64];
    EJournalMgr_633c90 *m_8c64;
};

extern EJournalGame_633c90 *g_journalGame_78bc20; // 0x0078bc20

struct EInGamePage_633c90 {
    char pad0[0x100];
    EJournalSheet_633c90 *m_100; // 0x100
    char pad104[0x148 - 0x104];
    bool m_148; // 0x148
    char pad149[0x158 - 0x149];
    EJournalSheet_633c90 *m_158; // 0x158
    char pad15c[0x204 - 0x15c];
    bool m_204; // 0x204
    void SetSheet(EJournalSheet_633c90 *sheet, bool activate) {
        if (activate)
            sheet->Vf38();
        m_100 = sheet;
        m_148 = true;
    }
    void ShowScavengerHuntPage(bool show); // 0x00633c90
};

void EInGamePage_633c90::ShowScavengerHuntPage(bool show) // 0x00633c90
{
    if (show) {
        EJournalSheet_633c90 *sheet;
        EInGamePage_62bb90 *journal = g_journalGame_78bc20->m_8c64->GetJournal();
        journal->SetForceJournal(true);
        g_journalGame_78bc20->m_8c64->PrepareShow();
        sheet = m_158;
        m_204 = true;
        SetSheet(sheet, true);
    } else if (g_journalGame_78bc20->m_8c64->IsOpen()) {
        m_158->Vf34();
    }
}

struct ESaveGame_5504a0 {
    void ResetLevel(const char *level, int flag); // 0x004ffa40
};

extern ESaveGame_5504a0 *g_saveMgrGame_78bc20; // 0x0078bc20

struct ELoadSaveGame_5504a0 {
    bool m_0; // 0x0
    char pad1[3];
    int m_4; // 0x4
    char pad8[0x4580 - 8];
    char m_4580[0x46b2 - 0x4580]; // 0x4580
    char m_46b2[256]; // 0x46b2
    bool LoadTableToGame(int flag); // 0x00550980
    bool AttractModeLoadTable(const char *name); // 0x005504a0
};

bool ELoadSaveGame_5504a0::AttractModeLoadTable(const char *name) // 0x005504a0
{
    if (!name)
        return false;
    strncpy(m_4580, name, 255);
    m_4 = 9;
    if (!LoadTableToGame(0)) {
        m_0 = false;
    } else if (m_46b2[0]) {
        g_saveMgrGame_78bc20->ResetLevel(m_46b2, 0);
        m_0 = true;
    }
    return m_0;
}

struct EFadeColor_641670 {
    float r, g, b, a;
    EFadeColor_641670() {}
    EFadeColor_641670(float r_, float g_, float b_, float a_) : r(r_), g(g_), b(b_), a(a_) {}
};

struct EFadeState_641670 {
    int m[0x50];
};

struct EFadeMgr_641670 {
    void GetState(EFadeState_641670 *outBuf); // 0x005549f0
    void StartFade(EFadeState_641670 *fromBuf, const char *s1, const EFadeColor_641670 &toCol, const char *s2, float dur, int a, int b); // 0x00554a60
};

struct EFadeGame_641670 {
    char pad0[0x8c68];
    EFadeMgr_641670 *m_8c68;
};

extern EFadeGame_641670 *g_fadeGame_78bc20; // 0x0078bc20

struct EQuickPage_641670 {
    char pad0[0x158];
    int m_158; // 0x158
    float m_15c; // 0x15c
    void InitQuickMenu(); // 0x00641670
};

void EQuickPage_641670::InitQuickMenu() // 0x00641670
{
    m_158 = 0;
    m_15c = 0.0f;
    EFadeState_641670 state;
    g_fadeGame_78bc20->m_8c68->GetState(&state);
    g_fadeGame_78bc20->m_8c68->StartFade(&state, "", EFadeColor_641670(0.0f, 0.0f, 0.0f, 1.0f), "", 1.0f, 0, 50);
}

struct ETimerEntry_6ae7c0 {
    char pad0[0x18];
    char m_name[32];
};

struct ETimerNode_6ae7c0 {
    ETimerNode_6ae7c0 *m_next;
    ETimerNode_6ae7c0 *m_prev;
    ETimerEntry_6ae7c0 *m_val;
};

struct ETimerIter_6ae7c0 {
    ETimerNode_6ae7c0 *m_cur;
    ETimerIter_6ae7c0(ETimerNode_6ae7c0 *n) : m_cur(n) {}
    ETimerEntry_6ae7c0 *Next() {
        ETimerNode_6ae7c0 *p = m_cur;
        m_cur = m_cur->m_next;
        return p->m_val;
    }
};

struct ETiming_6ae7c0 {
    char pad0[0x20];
    ETimerNode_6ae7c0 *m_head;
    ETimerEntry_6ae7c0 *FindTimer(const char *name); // 0x006ae7c0
};

ETimerEntry_6ae7c0 *ETiming_6ae7c0::FindTimer(const char *name) // 0x006ae7c0
{
    ETimerIter_6ae7c0 it(m_head);
    while (it.m_cur) {
        ETimerEntry_6ae7c0 *t = it.Next();
        if (!strncmp(name, t->m_name, 31))
            return t;
    }
    return 0;
}

struct EGoalPool_637d50 {
    void ElementDeleteAll(); // 0x0064a7c0
    ~EGoalPool_637d50(); // 0x0064a530
    void operator delete(void *p) { _aligned_free(p); }
};

struct EJournalGoal_637d50 {
    int m_0;
    EGoalPool_637d50 *m_pool; // 0x4
    void Clear(); // 0x00637d50
};

void EJournalGoal_637d50::Clear() // 0x00637d50
{
    if (m_pool) {
        m_pool->ElementDeleteAll();
        delete m_pool;
        m_pool = 0;
    }
}

struct ESpriteItem_559080 {
    int m_0;
    int m_id; // 0x4
};

struct ESpriteNode_559080 {
    ESpriteNode_559080 *m_next;
    ESpriteNode_559080 *m_prev;
    ESpriteItem_559080 *m_val;
};

struct ESpriteIter_559080 {
    ESpriteNode_559080 *m_cur;
    ESpriteIter_559080(ESpriteNode_559080 *n) : m_cur(n) {}
    ESpriteItem_559080 *Next() {
        ESpriteNode_559080 *p = m_cur;
        m_cur = m_cur->m_next;
        return p->m_val;
    }
};

struct EScriptSpriteManager_559080 {
    char pad0[0x10];
    ESpriteNode_559080 *m_head;
    ESpriteItem_559080 *GetSprite(int id); // 0x00559080
};

ESpriteItem_559080 *EScriptSpriteManager_559080::GetSprite(int id) // 0x00559080
{
    ESpriteIter_559080 it(m_head);
    while (it.m_cur) {
        ESpriteItem_559080 *item = it.Next();
        if (item && item->m_id == id)
            return item;
    }
    return 0;
}

struct EDiagListBase_402450 {
    int m_count;
    char pad4[0x18];
    int GetCount() { return m_count; }
    void *PopFront(); // 0x006a5460
    ~EDiagListBase_402450(); // 0x006a50e0
};

struct EDiagLogStream_402450 {
    ~EDiagLogStream_402450(); // 0x006a4cb0
};

struct DFConsole_402450 : public EDiagListBase_402450 {
    EDiagLogStream_402450 m_stream; // 0x1c
    ~DFConsole_402450(); // 0x00402450
};

DFConsole_402450::~DFConsole_402450() // 0x00402450
{
    while (GetCount()) {
        void *p = PopFront();
        _aligned_free(p);
    }
}
#endif




