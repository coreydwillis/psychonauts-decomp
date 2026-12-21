// Small psi-power manager helpers.
#include "engine.h"
#include "classes.h"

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
