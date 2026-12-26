// The keypad puzzle screen and the input frame it reads. File name made up.
#include <string.h>

#include "engine.h"
#include "classes.h"

EControllerInput::EControllerInput() // 0x004ea720
{
    memset(this, 0, sizeof(*this));
    for (int i = 0; i < 4; i++) {
        m_stickA[i] = -1;
        m_stickB[i] = -1;
        m_stickC[i] = -1;
    }
    m_7c = false;
}

void EKeypad::Exit() // 0x0064b130
{
    for (int i = 0; i < 6; i++)
        g_game->m_resources->ReleaseTexture(m_digitTextures[i], true);
    m_active = false;
    SetPlayerDontRun(false);
    g_game->m_hudHidden = false;
    m_listener = 0;
}

// select a key (0 is the eleventh key) and press it
void EKeypad::AddNumber(int number) // 0x0064b1b0
{
    if (number == 0)
        number = 11;
    m_selected = number - 1;
    int key;                // unused, but the original frame keeps its slot
    EControllerInput input;
    input.m_accept = true;
    HandleInput(&input);
}

#ifdef _M_IX86
struct EResMgr_64ae40 {
    int LoadTex(const char *path, int flags, int a);
    void *GetTexture(int handle, int a);
};

struct EApp_64ae40 {
    unsigned char m_pad0[0xd6];
    unsigned char m_d6;
    unsigned char m_pad1[0xc5];
    EResMgr_64ae40 *m_19c;
    void SetPaused(bool p);
    const char *GetText(const char *key);
};

extern EApp_64ae40 *g_pApp_64ae40;

struct EColor4_64ae40 {
    float r, g, b, a;
    void Set(float r_, float g_, float b_, float a_) {
        r = r_;
        g = g_;
        b = b_;
        a = a_;
    }
};

struct EKeypad_64ae40 {
    void *m_0;
    void *m_4;
    void *m_8;
    void *m_c;
    void *m_10;
    void *m_14;
    int m_18;
    int m_1c;
    int m_20;
    int m_24;
    int m_28;
    int m_2c;
    char m_30[0xff];
    char m_12f[0xff];
    unsigned char m_pad22e[0x12];
    int m_240;
    int m_244;
    float m_248;
    unsigned char m_24c;
    unsigned char m_pad24d[3];
    EColor4_64ae40 m_250;
    float m_260;
    int m_264;
    bool m_268;
    unsigned char m_pad269[3];
    int m_26c;

    void Open(const char *key, bool b, int c);
};

void EKeypad_64ae40::Open(const char *key, bool b, int c) {
    g_pApp_64ae40->SetPaused(true);
    m_18 = g_pApp_64ae40->m_19c->LoadTex("workresource\\textures\\UI\\Keypad\\MM_keypad_base.tga", 8, 0);
    m_0 = g_pApp_64ae40->m_19c->GetTexture(m_18, 0);
    m_1c = g_pApp_64ae40->m_19c->LoadTex("workresource\\textures\\UI\\Keypad\\MM_keypad_button_on.tga", 8, 0);
    m_8 = g_pApp_64ae40->m_19c->GetTexture(m_1c, 0);
    m_20 = g_pApp_64ae40->m_19c->LoadTex("workresource\\textures\\UI\\Keypad\\MM_keypad_button_off.tga", 8, 0);
    m_4 = g_pApp_64ae40->m_19c->GetTexture(m_20, 0);
    m_24 = g_pApp_64ae40->m_19c->LoadTex("workresource\\textures\\UI\\Keypad\\MM_keypad_shine.tga", 8, 0);
    m_c = g_pApp_64ae40->m_19c->GetTexture(m_24, 0);
    m_28 = g_pApp_64ae40->m_19c->LoadTex("workresource\\textures\\UI\\Keypad\\MM_keypad_big_button_off.tga", 8, 0);
    m_14 = g_pApp_64ae40->m_19c->GetTexture(m_28, 0);
    m_2c = g_pApp_64ae40->m_19c->LoadTex("workresource\\textures\\UI\\Keypad\\MM_keypad_big_button_on.tga", 8, 0);
    m_10 = g_pApp_64ae40->m_19c->GetTexture(m_2c, 0);
    g_pApp_64ae40->SetPaused(false);
    m_240 = 0;
    strncpy(m_30, "", 0xff);
    m_30[0xfe] = 0;
    m_244 = 0;
    m_248 = 250.0f;
    m_24c = 1;
    strncpy(m_12f, g_pApp_64ae40->GetText(key), 0xff);
    m_12f[0xfe] = 0;
    m_250.Set(0.0f, 1.0f, 0.0f, 1.0f);
    m_264 = 0;
    m_260 = 0.0f;
    m_268 = b;
    g_pApp_64ae40->m_d6 = 1;
    m_26c = c;
}
#endif

