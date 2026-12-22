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
