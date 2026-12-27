// The base class of the HUD counters. Names are provisional.
#include <math.h>
#include "hud_items.h"

static const float s_stepSeconds = 0.03f;   // 0x00714434, provisional name
static const float s_pulseSpeed = 20.0f;    // 0x00714430, provisional name
static const float s_pulseSize = 0.3f;      // 0x00714438, provisional name

void EUserItems::UnloadLevel() // 0x00618340
{
    m_1a = true;
    m_state = STATE_HIDDEN;
    m_visible = 0.0f;
    m_scale = 1.0f;
    m_showTime = 0.0f;
    m_moveTime = 0.5f;
    for (int i = 0; i < 5; i++) {
        if (m_items[i].m_flying) {
            m_items[i].m_flying = false;
            m_items[i].m_ready = true;
            m_items[i].m_time = 0.0f;
            m_items[i].m_state = 2;
        }
    }
}

// Counts down one step at a time, and makes the counter swell with each step.
void EUserItems::frameMove() // 0x00618520
{
    if (m_state != STATE_HIDDEN)
        showCollectible();
    if (m_forceVisible) {
        m_1a = true;
        m_visible = 1.0f;
        m_showTime = 2700.0f;
    }
    if (m_visible < 0.3)
        return;
    float seconds = g_game->GetFrameMs() * 0.001;
    float swell = 0.0f;
    if (m_change < 0) {
        m_countTime += seconds;
        if (m_countTime > s_stepSeconds) {
            m_count--;
            m_change++;
            if (m_count < 0) {
                m_count = 0;
                m_change = 0;
            } else
                m_pulsing = true;
            m_countTime = 0.0f;
        }
    }
    if (m_pulsing == true) {
        m_pulseTime += seconds;
        float phase = s_pulseSpeed * m_pulseTime;
        float wave = sinf(phase);
        // OB-021 (docs/original-bugs.md): the swell is never added to m_scale
        swell = wave * s_pulseSize;
        if (swell < 0.0) {
            m_pulseTime = 0.0f;
            m_scale = 1.0f;
            m_pulsing = false;
        }
    }
}
