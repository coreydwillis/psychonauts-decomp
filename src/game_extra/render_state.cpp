// Direct3D 9 render state setters of the renderer, and the engine's blend and
// compare modes translated to Direct3D's. Names are provisional.
#include "engine.h"
#include "classes.h"
#include "direct3d.h"
#include "draw_state.h"
#include "texture_entry.h"

// Engine modes to Direct3D's. Unknown modes give 0.
unsigned long TranslateBlendOp(int op) // 0x00688e80
{
    switch (op) {
    case 1: return 1;               // D3DBLENDOP_ADD
    case 2: return 3;               // D3DBLENDOP_REVSUBTRACT
    default: return 0;
    }
}

unsigned long TranslateBlend(int blend) // 0x00688eb0
{
    switch (blend) {
    case 1: return 2;               // D3DBLEND_ONE
    case 2: return 1;               // D3DBLEND_ZERO
    case 3: return 3;               // D3DBLEND_SRCCOLOR
    case 4: return 9;               // D3DBLEND_DESTCOLOR
    case 5: return 5;               // D3DBLEND_SRCALPHA
    case 6: return 7;               // D3DBLEND_DESTALPHA
    case 7: return 6;               // D3DBLEND_INVSRCALPHA
    case 8: return 8;               // D3DBLEND_INVDESTALPHA
    default: return 0;
    }
}

unsigned long TranslateCompare(int compare) // 0x00688f40
{
    switch (compare) {
    case 1: return 1;               // D3DCMP_NEVER
    case 2: return 2;               // D3DCMP_LESS
    case 3: return 3;               // D3DCMP_EQUAL
    case 4: return 4;               // D3DCMP_LESSEQUAL
    case 5: return 5;               // D3DCMP_GREATER
    case 6: return 6;               // D3DCMP_NOTEQUAL
    case 7: return 7;               // D3DCMP_GREATEREQUAL
    case 8: return 8;               // D3DCMP_ALWAYS
    default: return 0;
    }
}

unsigned long TranslateStencilOp(int op) // 0x00688fd0
{
    switch (op) {
    case 1: return 1;               // D3DSTENCILOP_KEEP
    case 2: return 2;               // D3DSTENCILOP_ZERO
    case 3: return 3;               // D3DSTENCILOP_REPLACE
    case 4: return 4;               // D3DSTENCILOP_INCRSAT
    case 5: return 5;               // D3DSTENCILOP_DECRSAT
    case 6: return 6;               // D3DSTENCILOP_INVERT
    case 7: return 7;               // D3DSTENCILOP_INCR
    case 8: return 8;               // D3DSTENCILOP_DECR
    default: return 0;
    }
}

unsigned long TranslateAddress(int value) // 0x00689270
{
    switch (value) {
    case 1: return 1;               // D3DTADDRESS_WRAP
    case 2: return 2;               // D3DTADDRESS_MIRROR
    case 3: return 3;               // D3DTADDRESS_CLAMP
    case 4: return 4;               // D3DTADDRESS_BORDER
    default: return 0;
    }
}

unsigned long TranslateFilter(int value) // 0x006892d0
{
    switch (value) {
    case 1: return 0;               // D3DTEXF_NONE
    case 2: return 1;               // D3DTEXF_POINT
    case 3: return 2;               // D3DTEXF_LINEAR
    case 4: return 3;               // D3DTEXF_ANISOTROPIC
    default: return 0;
    }
}

unsigned long TranslateTextureOp(int value) // 0x00689330
{
    switch (value) {
    case 1: return 1;               // D3DTOP_DISABLE
    case 2: return 4;               // D3DTOP_MODULATE
    case 3: return 2;               // D3DTOP_SELECTARG1
    case 4: return 3;               // D3DTOP_SELECTARG2
    case 5: return 7;               // D3DTOP_ADD
    case 6: return 8;               // D3DTOP_ADDSIGNED
    case 7: return 10;              // D3DTOP_SUBTRACT
    case 8: return 24;              // D3DTOP_DOTPRODUCT3
    default: return 0;
    }
}

unsigned long TranslateTextureArg(int value) // 0x006893c0
{
    switch (value) {
    case 1: return 1;               // D3DTA_CURRENT
    case 2: return 2;               // D3DTA_TEXTURE
    case 3: return 0;               // D3DTA_DIFFUSE
    case 4: return 4;               // D3DTA_SPECULAR
    case 5: return 3;               // D3DTA_TFACTOR
    default: return 0;
    }
}

// The blend and stencil modes stand for several settings of the card.
void ERenderState::convertBlendModeToSubStates() // 0x0067fb80
{
    switch (m_blendMode) {
    case BLEND_DEPTH_ONLY:
        m_colorWrite = 1;
        m_blend = true;
        m_blendOp = 1;
        m_sourceBlend = 2;
        m_destBlend = 1;
        break;
    case BLEND_NONE:
        m_colorWrite = 4;
        m_blend = false;
        m_blendOp = 1;
        m_sourceBlend = 1;
        m_destBlend = 2;
        break;
    case BLEND_ALPHA:
        m_colorWrite = 4;
        m_blend = true;
        m_blendOp = 1;
        m_sourceBlend = 5;
        m_destBlend = 7;
        break;
    case BLEND_ADD:
        m_colorWrite = 4;
        m_blend = true;
        m_blendOp = 1;
        m_sourceBlend = 1;
        m_destBlend = 1;
        break;
    case BLEND_ADD_ALPHA:
        m_colorWrite = 4;
        m_blend = true;
        m_blendOp = 1;
        m_sourceBlend = 5;
        m_destBlend = 1;
        break;
    case BLEND_ADD_DEST_ALPHA:
        m_colorWrite = 4;
        m_blend = true;
        m_blendOp = 1;
        m_sourceBlend = 6;
        m_destBlend = 1;
        break;
    case BLEND_SUBTRACT:
        m_colorWrite = 4;
        m_blend = true;
        m_blendOp = 2;
        m_sourceBlend = 5;
        m_destBlend = 1;
        break;
    case BLEND_MULTIPLY:
        m_colorWrite = 4;
        m_blend = true;
        m_blendOp = 1;
        m_sourceBlend = 2;
        m_destBlend = 3;
        break;
    case BLEND_MULTIPLY_ADD:
        m_colorWrite = 4;
        m_blend = true;
        m_blendOp = 1;
        m_sourceBlend = 4;
        m_destBlend = 1;
        break;
    case BLEND_MULTIPLY_2X:
        m_colorWrite = 4;
        m_blend = true;
        m_blendOp = 1;
        m_sourceBlend = 4;
        m_destBlend = 3;
        break;
    case BLEND_ALPHA_ONLY:
        m_colorWrite = 3;
        m_blend = false;
        m_blendOp = 1;
        m_sourceBlend = 1;
        m_destBlend = 2;
        break;
    }
}

void ERenderState::convertStencilModeToSubStates() // 0x0067fe10
{
    switch (m_stencilMode) {
    case STENCIL_OFF:
        m_stencil = false;
        m_stencilCompare = 8;
        m_stencilPass = 1;
        m_stencilFail = 1;
        m_stencilDepthFail = 1;
        m_stencilReference = 0;
        m_stencilMask = 0xff;
        m_stencilWriteMask = 0xff;
        break;
    case STENCIL_WRITE:
        m_stencil = true;
        m_stencilCompare = 8;
        m_stencilPass = 3;
        m_stencilFail = 1;
        m_stencilDepthFail = 1;
        m_stencilReference = m_stencilValue;
        m_stencilMask = 0xff;
        m_stencilWriteMask = 0xff;
        break;
    case STENCIL_EQUAL:
        m_stencil = true;
        m_stencilCompare = 3;
        m_stencilPass = 1;
        m_stencilFail = 1;
        m_stencilDepthFail = 1;
        m_stencilReference = m_stencilValue;
        m_stencilMask = 0xff;
        m_stencilWriteMask = 0xff;
        break;
    case STENCIL_NOT_EQUAL:
        m_stencil = true;
        m_stencilCompare = 6;
        m_stencilPass = 1;
        m_stencilFail = 1;
        m_stencilDepthFail = 1;
        m_stencilReference = m_stencilValue;
        m_stencilMask = 0xff;
        m_stencilWriteMask = 0xff;
        break;
    case STENCIL_WRITE_BITS:
        m_stencil = true;
        m_stencilCompare = 8;
        m_stencilPass = 3;
        m_stencilFail = 1;
        m_stencilDepthFail = 1;
        m_stencilReference = m_stencilValue;
        m_stencilMask = 0xff;
        m_stencilWriteMask = m_stencilValue;
        break;
    case STENCIL_CLEAR_BITS:
        m_stencil = true;
        m_stencilCompare = 8;
        m_stencilPass = 3;
        m_stencilFail = 1;
        m_stencilDepthFail = 1;
        m_stencilReference = 0;
        m_stencilMask = 0xff;
        m_stencilWriteMask = m_stencilValue;
        break;
    case STENCIL_BITS_EQUAL:
        m_stencil = true;
        m_stencilCompare = 3;
        m_stencilPass = 1;
        m_stencilFail = 1;
        m_stencilDepthFail = 1;
        m_stencilReference = m_stencilValue;
        m_stencilMask = m_stencilValue;
        m_stencilWriteMask = 0xff;
        break;
    case STENCIL_BITS_NOT_EQUAL:
        m_stencil = true;
        m_stencilCompare = 6;
        m_stencilPass = 1;
        m_stencilFail = 1;
        m_stencilDepthFail = 1;
        m_stencilReference = m_stencilValue;
        m_stencilMask = m_stencilValue;
        m_stencilWriteMask = 0xff;
        break;
    }
}

// Gives the card the settings that differ from the last ones.
void ERenderer::SetRenderState(ERenderState &state) // 0x0067e840
{
    bool isSet = m_drawState.m_isSet;
    if (!isSet || state.m_blendMode != m_drawState.m_blendMode)
        setBlendMode(state, isSet);
    if (!isSet || state.m_stencilMode != m_drawState.m_stencilMode || state.m_stencilValue != m_drawState.m_stencilValue)
        setStencilMode(state, isSet);
    if (!isSet || state.m_shadeMode != m_drawState.m_shadeMode)
        setShadeMode(state.m_shadeMode);
    if (!isSet || state.m_fillMode != m_drawState.m_fillMode)
        setFillMode(state.m_fillMode);
    if (!isSet || state.m_cullMode != m_drawState.m_cullMode)
        setCullMode(state.m_cullMode);
    if (!isSet || state.m_depthTest != m_drawState.m_depthTest)
        setZBufferEnable(state.m_depthTest);
    if (!isSet || state.m_depthWrite != m_drawState.m_depthWrite)
        setZBufferWriteEnable(state.m_depthWrite);
    if (!isSet || state.m_depthCompare != m_drawState.m_depthCompare)
        setZBufferCompareFunc(state.m_depthCompare);
    if (!isSet || state.m_depthBias != m_drawState.m_depthBias)
        setZBias(state.m_depthBias);
    if (!isSet || state.m_alphaTest != m_drawState.m_alphaTest)
        setAlphaTestEnable(state.m_alphaTest);
    if (!isSet || state.m_alphaCompare != m_drawState.m_alphaCompare)
        setAlphaTestCompareFunc(state.m_alphaCompare);
    if (!isSet || state.m_alphaReference != m_drawState.m_alphaReference)
        setAlphaTestRefValue(state.m_alphaReference);
    if (!isSet || state.m_pointSprites != m_drawState.m_pointSprites) {
        setSpecularEnable(state.m_pointSprites);
        SetPointSize(state.m_pointSize, state.m_minPointSize, state.m_pointScaleA, state.m_pointScaleB, state.m_pointScaleC);
    }
    if (!isSet || state.m_specular != m_drawState.m_specular)
        setFogEnable(state.m_specular);
    if (!isSet || state.m_fog != m_drawState.m_fog)
        SetFog(state.m_fog);
    if (!isSet || state.m_fogColor != m_drawState.m_fogColor)
        SetFogColor(state.m_fogColor);
    if (!isSet || state.m_4c != m_drawState.m_4c)
        setWireframeOffset(state.m_4c);
    if (!isSet || state.m_halfSize != m_drawState.m_halfSize)
        setFastColorFillEnable(state.m_halfSize);
    m_drawState.m_isSet = true;
}

// Vertices already in the coordinates of the screen are moved by half a point of the target.
void ERenderer::setDefaultShaderConstants() // 0x00680190
{
    if (m_targetConstantsSet)
        return;
    static EShaderConstant zeroAndOne[2] = { EShaderConstant(0.0f, 0.0f, 0.0f, 0.0f), EShaderConstant(1.0f, 1.0f, 1.0f, 1.0f) };
    SetVertexShaderConstant(0, zeroAndOne, 2);
    unsigned int columns, intHeight;
    GetTextureSize(m_target, (int *)&columns, (int *)&intHeight);
    float sizeX = (float)columns;
    float height = (float)intHeight;
    if (m_drawState.m_halfSize) {
        if (!(m_59c & 2))
            sizeX *= 0.5;
        height *= 0.5;
    }
    float half = 1.0f;
    EShaderConstant offset(-half / sizeX, half / height, 0.0f, 0.0f);
    SetVertexShaderConstant(0x32, &offset, 1);
    m_targetConstantsSet = true;
}

void ERenderer::setBlendMode(ERenderState &state, bool isSet) // 0x006802d0
{
    state.convertBlendModeToSubStates();
    if (!isSet || state.m_colorWrite != m_drawState.m_colorWrite)
        setColorWriteMode(state.m_colorWrite);
    if (!isSet || state.m_blend != m_drawState.m_blend)
        SetBlend(state.m_blend);
    if (!isSet || state.m_blendOp != m_drawState.m_blendOp)
        SetBlendOp(state.m_blendOp);
    if (!isSet || state.m_sourceBlend != m_drawState.m_sourceBlend)
        SetSourceBlend(state.m_sourceBlend);
    if (!isSet || state.m_destBlend != m_drawState.m_destBlend)
        SetDestBlend(state.m_destBlend);
    m_drawState.m_blendMode = state.m_blendMode;
}

void ERenderer::setStencilMode(ERenderState &state, bool isSet) // 0x006803d0
{
    state.convertStencilModeToSubStates();
    if (!isSet || state.m_stencil != m_drawState.m_stencil)
        SetStencil(state.m_stencil);
    if (!isSet || state.m_stencilCompare != m_drawState.m_stencilCompare)
        SetStencilCompare(state.m_stencilCompare);
    if (!isSet || state.m_stencilPass != m_drawState.m_stencilPass)
        SetStencilPass(state.m_stencilPass);
    if (!isSet || state.m_stencilFail != m_drawState.m_stencilFail)
        SetStencilFail(state.m_stencilFail);
    if (!isSet || state.m_stencilDepthFail != m_drawState.m_stencilDepthFail)
        SetStencilDepthFail(state.m_stencilDepthFail);
    if (!isSet || state.m_stencilReference != m_drawState.m_stencilReference)
        SetStencilReference(state.m_stencilReference);
    if (!isSet || state.m_stencilMask != m_drawState.m_stencilMask)
        SetStencilMask(state.m_stencilMask);
    if (!isSet || state.m_stencilWriteMask != m_drawState.m_stencilWriteMask)
        SetStencilWriteMask(state.m_stencilWriteMask);
    m_drawState.m_stencilMode = state.m_stencilMode;
    m_drawState.m_stencilValue = state.m_stencilValue;
}

void ERenderer::setShadeMode(int mode) // 0x00680560
{
    unsigned long value;
    switch (mode) {
    case 1: value = 1; break;       // D3DSHADE_FLAT
    case 2: value = 2; break;       // D3DSHADE_GOURAUD
    }
    m_owner->m_device->SetRenderState(9, value); // D3DRS_SHADEMODE
    m_drawState.m_shadeMode = mode;
}

void ERenderer::setFillMode(int mode) // 0x006805d0
{
    unsigned long value;
    switch (mode) {
    case 1: value = 3; break;       // D3DFILL_SOLID
    case 2: value = 2; break;       // D3DFILL_WIREFRAME
    }
    m_owner->m_device->SetRenderState(8, value); // D3DRS_FILLMODE
    m_drawState.m_fillMode = mode;
}

void ERenderer::setCullMode(int mode) // 0x00680640
{
    unsigned long value;
    switch (mode) {
    case 1: value = 1; break;       // D3DCULL_NONE
    case 2: value = 2; break;       // D3DCULL_CW
    case 3: value = 3; break;       // D3DCULL_CCW
    }
    m_owner->m_device->SetRenderState(0x16, value); // D3DRS_CULLMODE
    m_drawState.m_cullMode = mode;
}

void ERenderer::setZBufferEnable(bool enabled) // 0x006806c0
{
    m_owner->m_device->SetRenderState(7, enabled); // D3DRS_ZENABLE
    m_drawState.m_depthTest = enabled;
}

void ERenderer::setZBufferWriteEnable(bool enabled) // 0x00680700
{
    m_owner->m_device->SetRenderState(0xe, enabled); // D3DRS_ZWRITEENABLE
    m_drawState.m_depthWrite = enabled;
}

void ERenderer::setZBufferCompareFunc(int compare) // 0x00680740
{
    m_owner->m_device->SetRenderState(0x17, TranslateCompare(compare)); // D3DRS_ZFUNC
    m_drawState.m_depthCompare = compare;
}

void ERenderer::setZBias(unsigned char bias) // 0x00680790
{
    float offset = (float)(bias * -5e-06);
    m_owner->m_device->SetRenderState(0xc3, *(unsigned long *)&offset); // D3DRS_DEPTHBIAS
    m_drawState.m_depthBias = bias;
}

void ERenderer::setAlphaTestEnable(bool enabled) // 0x006807f0
{
    m_owner->m_device->SetRenderState(0xf, enabled); // D3DRS_ALPHATESTENABLE
    m_drawState.m_alphaTest = enabled;
}

void ERenderer::setAlphaTestCompareFunc(int compare) // 0x00680830
{
    m_owner->m_device->SetRenderState(0x19, TranslateCompare(compare)); // D3DRS_ALPHAFUNC
    m_drawState.m_alphaCompare = compare;
}

void ERenderer::setAlphaTestRefValue(unsigned char value) // 0x00680880
{
    m_owner->m_device->SetRenderState(0x18, value); // D3DRS_ALPHAREF
    m_drawState.m_alphaReference = value;
}

void ERenderer::setSpecularEnable(bool enabled) // 0x006808c0
{
    m_owner->m_device->SetRenderState(0x9c, enabled); // D3DRS_POINTSPRITEENABLE
    m_owner->m_device->SetRenderState(0x9d, enabled); // D3DRS_POINTSCALEENABLE
    m_drawState.m_pointSprites = enabled;
}

void ERenderer::SetPointSize(float size, float minSize, float scaleA, float scaleB, float scaleC) // 0x00680930
{
    m_owner->m_device->SetRenderState(0x9a, *(unsigned long *)&size);       // D3DRS_POINTSIZE
    m_owner->m_device->SetRenderState(0x9b, *(unsigned long *)&minSize);    // D3DRS_POINTSIZE_MIN
    m_owner->m_device->SetRenderState(0x9e, *(unsigned long *)&scaleA);     // D3DRS_POINTSCALE_A
    m_owner->m_device->SetRenderState(0x9f, *(unsigned long *)&scaleB);     // D3DRS_POINTSCALE_B
    m_owner->m_device->SetRenderState(0xa0, *(unsigned long *)&scaleC);     // D3DRS_POINTSCALE_C
    m_drawState.m_pointSize = size;
    m_drawState.m_minPointSize = minSize;
    m_drawState.m_pointScaleA = scaleA;
    m_drawState.m_pointScaleB = scaleB;
    m_drawState.m_pointScaleC = scaleC;
}

void ERenderer::setFogEnable(bool enabled) // 0x00680a40
{
    m_owner->m_device->SetRenderState(0x1d, enabled); // D3DRS_SPECULARENABLE
    m_drawState.m_specular = enabled;
}

void ERenderer::SetFog(bool enabled) // 0x00680a80
{
    if (m_caps.m_fogSupported) {
        m_owner->m_device->SetRenderState(0x1c, enabled); // D3DRS_FOGENABLE
        m_drawState.m_fog = enabled;
    }
}

void ERenderer::SetFogColor(int color) // 0x00680ad0
{
    if (m_caps.m_fogSupported) {
        m_owner->m_device->SetRenderState(0x22, color); // D3DRS_FOGCOLOR
        m_drawState.m_fogColor = color;
    }
}

void ERenderer::setWireframeOffset(float value) // 0x00680b20
{
    m_drawState.m_4c = value;
}

void ERenderer::setFastColorFillEnable(bool halfSize) // 0x00680b40
{
    m_drawState.m_halfSize = halfSize;
    m_targetConstantsSet = false;
}

void ERenderer::setColorWriteMode(int mode) // 0x00680b70
{
    unsigned long value;
    switch (mode) {
    case 1: value = 0; break;       // nothing
    case 2: value = 7; break;       // the color
    case 3: value = 8; break;       // the alpha
    case 4: value = 0xf; break;     // both
    }
    m_owner->m_device->SetRenderState(0xa8, value); // D3DRS_COLORWRITEENABLE
    m_drawState.m_colorWrite = mode;
}

void ERenderer::SetBlend(bool enabled) // 0x00680c10
{
    m_owner->m_device->SetRenderState(0x1b, enabled); // D3DRS_ALPHABLENDENABLE
    m_drawState.m_blend = enabled;
}

void ERenderer::SetBlendOp(int op) // 0x00680c50
{
    m_owner->m_device->SetRenderState(0xab, TranslateBlendOp(op)); // D3DRS_BLENDOP
    m_drawState.m_blendOp = op;
}

void ERenderer::SetSourceBlend(int blend) // 0x00680ca0
{
    m_owner->m_device->SetRenderState(0x13, TranslateBlend(blend)); // D3DRS_SRCBLEND
    m_drawState.m_sourceBlend = blend;
}

void ERenderer::SetDestBlend(int blend) // 0x00680cf0
{
    m_owner->m_device->SetRenderState(0x14, TranslateBlend(blend)); // D3DRS_DESTBLEND
    m_drawState.m_destBlend = blend;
}

void ERenderer::SetStencil(bool enabled) // 0x00680d40
{
    m_owner->m_device->SetRenderState(0x34, enabled); // D3DRS_STENCILENABLE
    m_drawState.m_stencil = enabled;
}

void ERenderer::SetStencilCompare(int compare) // 0x00680d80
{
    m_owner->m_device->SetRenderState(0x38, TranslateCompare(compare)); // D3DRS_STENCILFUNC
    m_drawState.m_stencilCompare = compare;
}

void ERenderer::SetStencilPass(int op) // 0x00680dd0
{
    m_owner->m_device->SetRenderState(0x37, TranslateStencilOp(op)); // D3DRS_STENCILPASS
    m_drawState.m_stencilPass = op;
}

void ERenderer::SetStencilFail(int op) // 0x00680e20
{
    m_owner->m_device->SetRenderState(0x35, TranslateStencilOp(op)); // D3DRS_STENCILFAIL
    m_drawState.m_stencilFail = op;
}

void ERenderer::SetStencilDepthFail(int op) // 0x00680e70
{
    m_owner->m_device->SetRenderState(0x36, TranslateStencilOp(op)); // D3DRS_STENCILZFAIL
    m_drawState.m_stencilDepthFail = op;
}

void ERenderer::SetStencilReference(unsigned char value) // 0x00680ec0
{
    m_owner->m_device->SetRenderState(0x39, value); // D3DRS_STENCILREF
    m_drawState.m_stencilReference = value;
}

void ERenderer::SetStencilMask(unsigned char mask) // 0x00680f00
{
    m_owner->m_device->SetRenderState(0x3a, mask); // D3DRS_STENCILMASK
    m_drawState.m_stencilMask = mask;
}

void ERenderer::SetStencilWriteMask(unsigned char mask) // 0x00680f40
{
    m_owner->m_device->SetRenderState(0x3b, mask); // D3DRS_STENCILWRITEMASK
    m_drawState.m_stencilWriteMask = mask;
}

// Gives the card the settings of its textures that differ from the last ones. The places after
// "count" get no texture.
void ERenderer::SetTextureStages(ETextureState *states, unsigned int count) // 0x00685430
{
    for (unsigned int i = 0; i < count; i++) {
        ETextureState *entry = &states[i];
        bool isSet = m_textureStates[i].m_isSet;
        if (entry->m_texture && entry->m_wrap == ETextureState::REPEAT) {
            int flags = GetTextureFlags(entry->m_texture);
            if (!IsRenderTargetTexture(entry->m_texture) && (flags & 1))
                entry->m_wrap = ETextureState::MIRROR;
            if (IsRenderTargetTexture(entry->m_texture) || (flags & 6))
                entry->m_wrap = ETextureState::CLAMP;
        }
        if (!isSet || entry->m_texture != m_textureStates[i].m_texture)
            setTexture(i, entry->m_texture);
        if (!isSet || entry->m_wrap != m_textureStates[i].m_wrap)
            SetTextureWrap(i, entry->m_wrap);
        if (!isSet || entry->m_filter != m_textureStates[i].m_filter)
            SetTextureFilter(i, entry->m_filter);
        if (!isSet || entry->m_mipFilter != m_textureStates[i].m_mipFilter)
            setColorOp(i, entry->m_mipFilter);
        if (!isSet || entry->m_colorOp != m_textureStates[i].m_colorOp)
            setColorArg1(i, entry->m_colorOp);
        if (!isSet || entry->m_colorArg1 != m_textureStates[i].m_colorArg1)
            setColorArg2(i, entry->m_colorArg1);
        if (!isSet || entry->m_colorArg2 != m_textureStates[i].m_colorArg2)
            setAlphaOp(i, entry->m_colorArg2);
        if (!isSet || entry->m_alphaOp != m_textureStates[i].m_alphaOp)
            setAlphaArg1(i, entry->m_alphaOp);
        if (!isSet || entry->m_alphaArg1 != m_textureStates[i].m_alphaArg1)
            setAlphaArg2(i, entry->m_alphaArg1);
        if (!isSet || entry->m_alphaArg2 != m_textureStates[i].m_alphaArg2)
            setTextureBorderColor(i, entry->m_alphaArg2);
        if (!isSet || entry->m_borderColor != m_textureStates[i].m_borderColor)
            SetTextureBorderColor(i, entry->m_borderColor);
        if (!isSet || entry->m_maxAnisotropy != m_textureStates[i].m_maxAnisotropy)
            SetTextureMaxAnisotropy(i, entry->m_maxAnisotropy);
        if (!isSet || entry->m_mipBias != m_textureStates[i].m_mipBias)
            SetTextureMipBias(i, entry->m_mipBias);
        if (!isSet || entry->m_38 != m_textureStates[i].m_38)
            setSigned(i, entry->m_38);
        if (!isSet || entry->m_39 != m_textureStates[i].m_39)
            setAlphaKill(i, entry->m_39);
        if (!isSet || entry->m_3c != m_textureStates[i].m_3c)
            setPalette(i, entry->m_3c);
        if (!isSet || entry->m_projected != m_textureStates[i].m_projected)
            setProjected(i, entry->m_projected);
        m_textureStates[i] = *entry;
    }
    for (unsigned int j = count; j < NUM_TEXTURES; j++) {
        if (m_textureStates[j].m_texture) {
            setTexture(j, 0);
            m_textureStates[j].m_texture = 0;
        }
    }
}

int ERenderer::GetTextureFlags(void *texture) // 0x00685970
{
    if (IsRenderTargetTexture(texture))
        return 4;
    ETexture *entry = m_textures->ElementGet((unsigned int)texture);
    return entry->m_flags;
}

static float g_textureScaleY = 1.0f;    // 0x007817d0, provisional name
static float g_textureScaleX = 1.0f;    // 0x007817d4, provisional name

void ERenderer::setTexture(unsigned int stage, void *texture) // 0x006865b0
{
    if (texture == SCREEN_TEXTURE) {
        void *copy = CopyScreen();
        if (copy && m_owner->m_device->SetTexture(stage, copy) >= 0)
            return;
        texture = 0;
    } else if (texture == SCREEN_TEXTURE_2)
        texture = 0;
    else if (texture == SCREEN_TEXTURE_3)
        texture = 0;
    unsigned int id = (unsigned int)texture;
    if (id) {
        ETexture *entry = m_textures->ElementGet(id);
        switch (entry->m_type) {
        case 0: {
            void *data = entry->m_texture;
            m_owner->m_device->SetTexture(stage, data);
            break;
        }
        case 1: {
            void *data = entry->m_texture;
            m_owner->m_device->SetTexture(stage, data);
            break;
        }
        case 2: {
            void *data = entry->m_texture;
            m_owner->m_device->SetTexture(stage, data);
            break;
        }
        case 3: {
            void *data = entry->GetDepthTexture();
            m_owner->m_device->SetTexture(stage, data);
            break;
        }
        }
        bool used = false;
        if (false) {
            // Never done in this build.
            const unsigned int FIRST_SIZE = 0x10;
            float constants[4] = { (float)entry->m_width, (float)entry->m_height, g_textureScaleX, g_textureScaleY };
            m_owner->m_device->SetPixelShaderConstantF(stage + FIRST_SIZE, constants, 1);
        }
    } else
        m_owner->m_device->SetTexture(stage, 0);
}

void ERenderer::SetTextureWrap(unsigned int stage, int wrap) // 0x006867e0
{
    if (!m_caps.m_borderSupported && wrap == ETextureState::BORDER)
        wrap = ETextureState::CLAMP;
    unsigned long mode = TranslateAddress(wrap);
    m_owner->m_device->SetSamplerState(stage, 1, mode); // D3DSAMP_ADDRESSU
    m_owner->m_device->SetSamplerState(stage, 2, mode); // D3DSAMP_ADDRESSV
    m_owner->m_device->SetSamplerState(stage, 3, mode); // D3DSAMP_ADDRESSW
}

void ERenderer::SetTextureFilter(unsigned int stage, int filter) // 0x00686890
{
    unsigned long mode = TranslateFilter(filter);
    unsigned long shrunk = mode;
    if (shrunk == 3 && !m_caps.m_anisotropicMinSupported)
        shrunk = 2;
    m_owner->m_device->SetSamplerState(stage, 6, shrunk); // D3DSAMP_MINFILTER
    unsigned long mag = mode;
    if (mag == 3 && !m_caps.m_anisotropicMagSupported)
        mag = 2;
    m_owner->m_device->SetSamplerState(stage, 5, mag); // D3DSAMP_MAGFILTER
}

void ERenderer::setColorOp(unsigned int stage, int filter) // 0x00686940
{
    m_owner->m_device->SetSamplerState(stage, 7, TranslateFilter(filter)); // D3DSAMP_MIPFILTER
}

void ERenderer::setColorArg1(unsigned int stage, int op) // 0x00686980
{
    m_owner->m_device->SetTextureStageState(stage, 1, TranslateTextureOp(op)); // D3DTSS_COLOROP
}

void ERenderer::setColorArg2(unsigned int stage, int arg) // 0x006869c0
{
    m_owner->m_device->SetTextureStageState(stage, 2, TranslateTextureArg(arg)); // D3DTSS_COLORARG1
}

void ERenderer::setAlphaOp(unsigned int stage, int arg) // 0x00686a00
{
    m_owner->m_device->SetTextureStageState(stage, 3, TranslateTextureArg(arg)); // D3DTSS_COLORARG2
}

void ERenderer::setAlphaArg1(unsigned int stage, int op) // 0x00686a40
{
    m_owner->m_device->SetTextureStageState(stage, 4, TranslateTextureOp(op)); // D3DTSS_ALPHAOP
}

void ERenderer::setAlphaArg2(unsigned int stage, int arg) // 0x00686a80
{
    m_owner->m_device->SetTextureStageState(stage, 5, TranslateTextureArg(arg)); // D3DTSS_ALPHAARG1
}

void ERenderer::setTextureBorderColor(unsigned int stage, int arg) // 0x00686ac0
{
    m_owner->m_device->SetTextureStageState(stage, 6, TranslateTextureArg(arg)); // D3DTSS_ALPHAARG2
}

void ERenderer::SetTextureBorderColor(unsigned int stage, int color) // 0x00686b00
{
    m_owner->m_device->SetSamplerState(stage, 4, color); // D3DSAMP_BORDERCOLOR
}

void ERenderer::SetTextureMaxAnisotropy(unsigned int stage, int value) // 0x00686b40
{
    m_owner->m_device->SetSamplerState(stage, 0xa, value); // D3DSAMP_MAXANISOTROPY
}

void ERenderer::SetTextureMipBias(unsigned int stage, float bias) // 0x00686b80
{
    m_owner->m_device->SetSamplerState(stage, 8, *(unsigned long *)&bias); // D3DSAMP_MIPMAPLODBIAS
}

void ERenderer::setSigned(unsigned int stage, bool value) // 0x00686bc0
{
}

void ERenderer::setAlphaKill(unsigned int stage, bool value) // 0x00686bd0
{
}

void ERenderer::setPalette(unsigned int stage, int value) // 0x00686be0
{
}

void ERenderer::setProjected(unsigned int stage, bool projected) // 0x00686bf0
{
    if (projected)
        m_owner->m_device->SetTextureStageState(stage, 0x18, 0x100); // D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_PROJECTED
    else
        m_owner->m_device->SetTextureStageState(stage, 0x18, 0);
}

void *ETexture::GetDepthTexture() // 0x00686c80
{
    return m_24;
}

bool IsRenderTargetTexture(void *texture) // 0x00686ec0
{
    return texture >= SCREEN_TEXTURE_3 && texture <= SCREEN_TEXTURE;
}

EDirect3DTexture *g_screenCopy;     // 0x0078d388, provisional name

// Copies what is on the screen to a texture and returns it, or 0.
void *ERenderer::CopyScreen() // 0x0067c720
{
    EDirect3DSurface *screen = 0;
    EDirect3DSurface *copyTop = 0;
    long result = m_owner->m_device->GetBackBuffer(0, 0, 0, &screen);
    if (result < 0)
        return 0;
    result = g_screenCopy->GetSurfaceLevel(0, &copyTop);
    if (result < 0) {
        screen->Release();
        return 0;
    }
    result = m_owner->m_device->StretchRect(screen, 0, copyTop, 0, m_caps.m_filterCopies ? 2 : 0);
    if (result < 0) {
        screen->Release();
        copyTop->Release();
        return 0;
    }
    screen->Release();
    copyTop->Release();
    return g_screenCopy;
}
