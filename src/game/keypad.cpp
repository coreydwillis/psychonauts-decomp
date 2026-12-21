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
