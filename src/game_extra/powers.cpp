// Small psi-power manager helpers.
#include "engine.h"
#include "classes.h"
#include "player_actions.h"
#include <string.h>

void EFirestartingEntity_5e97d0::PunchBalloon()
{
    m_mode = 2;
}

void EFirestartingEntity_5e97d0::SlamGround()
{
}

void EPsiBlastManager::SetAmmo(int ammo)
{
    m_ammo = ammo;
}

void EPsiBlastManager::SetColor(int index, const Color &color)
{
}

bool EPsiBlastManager::Detonate(const EVec3 &pos, int owner)
{
    return true;
}

static const float kChargeMsPerUnit = 1000.0f;

float EPsiBlastEntity_5f5420::GetCurrentCharge()
{
    return m_charge / kChargeMsPerUnit;
}

void EBubbleControlHandler_4c30c0::FirestartingIgnited()
{
    m_powerAnim = "Stand";
    m_powerState = 3;
}

void EBubbleControlHandler_4c30c0::FirestartingDetonated()
{
    m_powerAnim = 0;
    m_powerState = 3;
}

float EPsiBlastManager::GetCurrentCharge(int index)
{
    if (index == -1)
        index = m_current;
    if (m_blasts[index]->m_charging)
        return m_blasts[index]->GetCurrentCharge();
    else
        return 0.0f;
}

void EPsiBlastManager::SetPsiBlastTexture(int index, void *texture)
{
    EPsiBlastEntity_5f5420 *blast = GetBlast(index);
}

void EBallControlHandler::InhibitJump(float secs) // 0x004b7c60
{
    m_jumpInhibitUntil = Max(m_jumpInhibitUntil, (float)g_game->GetTime() + secs);
}

// power 0 has no cool down in MI and power 7 none in SA
bool EBubbleControlHandler_4c30c0::TrainerInRealWorld(int power) // 0x004c9710
{
    if (!s_powerHasCoolDown[power])
        return false;
    if ((power == 0 && strncmp(g_game->GetLevelName(), "MI", 2)) ||
        (power == 7 && strncmp(g_game->GetLevelName(), "SA", 2)))
        return true;
    return false;
}

bool EBubbleControlHandler_4c30c0::IsPowerDisabled(int power) // 0x004c76a0
{
    return TrainerInRealWorld(power) || IsPowerBlocked(power);
}

// 0x004c62a0. Confusion saves the first three button mappings into the last
// three slots, and clearing it puts them back.
void EBubbleControlHandler_4c30c0::SetConfused(bool on)
{
    m_confused = on;
    g_game->m_hudElements.m_powers->InitLevel();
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
void EBubbleControlHandler_4c30c0::SetSpindleScale(float a, float b, float c, float d)
{
    m_invisShader->m_amount = a;
    if (d > 0.0)
        m_invisShader->m_scaledFade = d * a;
    if (b >= 0.0)
        m_invisShader->m_paramB = b;
    if (c >= 0.0)
        m_invisShader->m_paramC = c;
}

EPlayerEntity *EControlHandler::GetPlayerControl() // 0x004e5d90
{
    return m_game->GetPlayerControl();
}

void EBubbleControlHandler_4c30c0::AllowPower(int power, bool coolDown) // 0x004c5d30
{
    if (power < 0 || power >= 8)
        return;
    bool wasEnabled = s_powerEnabled[power];
    s_powerEnabled[power] = true;
    s_powerHasCoolDown[power] = coolDown;
    if (!wasEnabled && g_game->GetControlHandlerType() == Type())
        LoadPowersIntoLayout(true, power);
}

// set off the psi blast the player launched, at the player's head
bool EBubbleControlHandler_4c30c0::FirePsiBlast() // 0x004c30c0
{
    EPlayerEntity *pc = GetPlayerControl();
    int slot = g_game->m_psiBlasts->Activate(pc, 0);
    if (slot == -1)
        return false;
    EVec3 pos = pc->GetMesh()->GetBonePosition("HeadJA_1");
    g_game->m_psiBlasts->Launch(pos, -1);
    return true;
}

// button 0 shows in the second slot and button 1 in the first
void EPersistentHUD_621600::SetQuickPowerButton(int button) // 0x00621600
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
        slot->m_power = g_game->m_player->GetTextureForPresetPower(button);
    }
}


// hand control to the ladder handler and stop the player
void EActionItems::SetLadderEntity(EEntity *ent) // 0x004e9c70
{
    if (!ent)
        return;
    EPlayerEntity *pc = GetPlayerControl();
    g_game->SetControlHandler(15, (int)(size_t)ent);
    pc->SetNewActionEx(g_actionLadderStill, 0, true, 0);
    pc->GetPhysics()->GetVelocity() = EVec3(0.0f, 0.0f, 0.0f);
}

