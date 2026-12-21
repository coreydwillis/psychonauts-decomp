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

EPlayerControl *EControlHandler::GetPlayerControl() // 0x004e5d90
{
    return m_game->GetPlayerControl();
}

void EPlayer::EnablePower(int power, bool coolDown) // 0x004c5d30
{
    if (power < 0 || power >= 8)
        return;
    bool wasEnabled = s_powerEnabled[power];
    s_powerEnabled[power] = true;
    s_powerHasCoolDown[power] = coolDown;
    if (!wasEnabled && g_game->GetCurrentControlHandlerId() == GetId())
        AssignPowerButton(true, power);
}

// set off the psi blast the player launched, at the player's head
bool EPlayer::CancelPsiBlast() // 0x004c30c0
{
    EPlayerControl *pc = GetPlayerControl();
    int slot = g_game->m_psiBlasts->FindBlast(pc, 0);
    if (slot == -1)
        return false;
    Vector3 pos = pc->GetMesh()->GetBonePosition("HeadJA_1");
    g_game->m_psiBlasts->Explode(pos, -1);
    return true;
}

// button 0 shows in the second slot and button 1 in the first
void EPowerHUD::SetButton(int button) // 0x00621600
{
    EPowerSlot *slot = 0;
    switch (button) {
    case 1:
        slot = &m_slots[0];
        break;
    case 0:
        slot = &m_slots[1];
        break;
    case 2:
        slot = &m_slots[2];
        break;
    }
    if (slot) {
        slot->m_shown = true;
        slot->m_power = g_game->m_player->GetButtonPower(button);
    }
}

extern int g_ladderAction;  // 0x0077e980, provisional name: action index of the ladder grab

// hand control to the ladder handler and stop the player
void EActionItems::SetLadderEntity(EEntity *ent) // 0x004e9c70
{
    if (!ent)
        return;
    EPlayerControl *pc = GetPlayerControl();
    g_game->SetControlHandler(15, (int)(size_t)ent);
    ((ELookTrigger *)pc)->ChangeAction(g_ladderAction, 0, true, 0);   // the player control is a look trigger
    pc->GetPhysics()->GetVelocity() = Vector3(0.0f, 0.0f, 0.0f);
}

