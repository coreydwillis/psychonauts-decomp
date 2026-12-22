// Default drawing settings.
#include "draw_state.h"

ETextureState::ETextureState() // 0x00402100
{
    m_isSet = true;
    m_texture = 0;
    m_colorOp = 2;
    m_colorArg1 = 2;
    m_colorArg2 = 3;
    m_alphaOp = 2;
    m_alphaArg1 = 2;
    m_alphaArg2 = 3;
    m_wrap = 1;
    m_filter = 3;
    m_mipFilter = 3;
    m_maxAnisotropy = 1;
    m_mipBias = 0.0f;
    m_borderColor = 0;
    m_38 = false;
    m_39 = false;
    m_3c = 0;
    m_projected = false;
}

void EDrawState::SetDefaults() // 0x004021c0
{
    m_isSet = true;
    m_blendMode = 3;
    m_stencilMode = 1;
    m_stencilValue = 0;
    m_shadeMode = 2;
    m_fillMode = 1;
    m_cullMode = 3;
    m_depthTest = true;
    m_depthWrite = true;
    m_depthCompare = 4;
    m_depthBias = 0;
    m_alphaTest = true;
    m_alphaCompare = 6;
    m_alphaReference = 0;
    m_pointSprites = false;
    m_pointSize = 1.0f;
    m_minPointSize = 1.0f;
    m_pointScaleA = 1.0f;
    m_pointScaleB = 1.0f;
    m_pointScaleC = 1.0f;
    m_specular = false;
    m_fog = false;
    m_fogColor = -1;
    m_4c = 0.0f;
    m_halfSize = false;
}
