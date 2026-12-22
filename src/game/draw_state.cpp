// Default drawing settings.
#include "draw_state.h"

EDrawState_402100::EDrawState_402100() // 0x00402100
{
    m_0 = true;
    m_4 = 0;
    m_8 = 2;
    m_c = 2;
    m_10 = 3;
    m_14 = 2;
    m_18 = 2;
    m_1c = 3;
    m_20 = 1;
    m_24 = 3;
    m_28 = 3;
    m_2c = 1;
    m_30 = 0.0f;
    m_34 = 0;
    m_38 = false;
    m_39 = false;
    m_3c = 0;
    m_40 = false;
}

void EDrawState_4021c0::SetDefaults() // 0x004021c0
{
    m_0 = true;
    m_4 = 3;
    m_8 = 1;
    m_c = false;
    m_10 = 2;
    m_14 = 1;
    m_18 = 3;
    m_1c = true;
    m_1d = true;
    m_20 = 4;
    m_24 = false;
    m_25 = true;
    m_28 = 6;
    m_2c = false;
    m_2d = false;
    m_30 = 1.0f;
    m_34 = 1.0f;
    m_38 = 1.0f;
    m_3c = 1.0f;
    m_40 = 1.0f;
    m_44 = false;
    m_45 = false;
    m_48 = -1;
    m_4c = 0.0f;
    m_50 = false;
}
