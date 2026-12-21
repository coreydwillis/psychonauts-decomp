// Small psi-power manager helpers.
#include "engine.h"
#include "classes.h"
#include <string.h>

void EFirestarting::PunchBalloon()
{
    m_mode = 2;
}

void EFirestarting::SlamGround()
{
}

void EPsiBlastManager::SetAmmo(int ammo)
{
    m_ammo = ammo;
}

void EPsiBlastManager::SetColor(int index, const Color &color)
{
}

bool EPsiBlastManager::Detonate(const Vector3 &pos, int owner)
{
    return true;
}

static const float kChargeMsPerUnit = 1000.0f;

float EPsiBlast::GetCharge()
{
    return m_charge / kChargeMsPerUnit;
}

void EPlayer::FirestartingIgnited()
{
    m_powerAnim = "Stand";
    m_powerState = 3;
}

void EPlayer::FirestartingDetonated()
{
    m_powerAnim = 0;
    m_powerState = 3;
}

float EPsiBlastManager::GetCharge(int index)
{
    if (index == -1)
        index = m_current;
    if (m_blasts[index]->m_charging)
        return m_blasts[index]->GetCharge();
    else
        return 0.0f;
}

void EPsiBlastManager::SetTexture(int index, void *texture)
{
    EPsiBlast *blast = GetBlast(index);
}

void ELevitationControlHandler::InhibitJump(float secs) // 0x004b7c60
{
    m_jumpInhibitUntil = Max(m_jumpInhibitUntil, (float)g_game->GetTime() + secs);
}

// power 0 has no cool down in MI and power 7 none in SA
bool EPlayer::IsPowerCoolingDown(int power) // 0x004c9710
{
    if (!s_powerHasCoolDown[power])
        return false;
    if ((power == 0 && strncmp(g_game->GetLevelName(), "MI", 2)) ||
        (power == 7 && strncmp(g_game->GetLevelName(), "SA", 2)))
        return true;
    return false;
}

bool EPlayer::CanMapPower(int power) // 0x004c76a0
{
    return IsPowerCoolingDown(power) || IsPowerBlocked(power);
}

// 0x004c62a0. Confusion saves the first three button mappings into the last
// three slots, and clearing it puts them back.
void EPlayer::SetConfused(bool on)
{
    m_confused = on;
    g_game->m_hudElements.m_powers->Refresh();
    if (on) {
        m_buttons[3].m_power = m_buttons[0].m_power;
        m_buttons[4].m_power = m_buttons[1].m_power;
        m_buttons[5].m_power = m_buttons[2].m_power;
    } else {
        m_buttons[0].m_power = m_buttons[3].m_power;
        m_buttons[1].m_power = m_buttons[4].m_power;
        m_buttons[2].m_power = m_buttons[5].m_power;
    }
}

// 0x004c6190. Negative b or c leaves that setting alone; d scales a only when positive.
void EPlayer::SetInvisibilityShader(float a, float b, float c, float d)
{
    m_invisShader->m_amount = a;
    if (d > 0.0)
        m_invisShader->m_scaledFade = d * a;
    if (b >= 0.0)
        m_invisShader->m_paramB = b;
    if (c >= 0.0)
        m_invisShader->m_paramC = c;
}
