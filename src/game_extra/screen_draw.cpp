// Draws flat images over the whole target or a part of it. The names of BlitTexture and
// BlitTextureFiltered come from their profile sections, the others are provisional.
#include "engine.h"
#include "classes.h"
#include "draw_state.h"
#include "font.h"
#include "sprites.h"
#include "profile_scope.h"

extern Color g_black;                       // 0x007952c4, not visible
extern EProfileGroup g_profileBlit;         // 0x0078be70

static const float ALMOST_ONE = 0.999f;     // 0x0070d254
static const float TWO_THIRDS = 2.0f / 3.0f;    // 0x0070a49c

void ERenderer::GetViewportDimensions(unsigned int *width, unsigned int *height) // 0x0067ebc0
{
    *width = m_targetWidth;
    *height = m_targetHeight;
}

void *GameApp::GetScreenImageTexture() // 0x0050d000
{
    return m_screenCopy;
}

void *GameApp::GetScreenDepthTexture() // 0x0050d020
{
    return m_screenCopyDepth;
}

void *GameApp::GetSquareImageTexture() // 0x0050d040
{
    return m_80f8;
}

void GameApp::RenderUnitScreenTri() // 0x0050db90
{
    m_renderer->DrawUnindexedVertexBuffer(m_screenVertices, 4, 3, 0);
}

// The target is drawn at half its size, so the image is twice as high.
void GameApp::RenderColorClear(const Color &color, const EPixelRect *clip) // 0x0050df50
{
    unsigned int width, h;
    m_renderer->GetViewportDimensions(&width, &h);
    ERenderState drawState;
    drawState.SetDefaults();
    drawState.m_blendMode = ERenderState::BLEND_NONE;
    drawState.m_alphaTest = false;
    drawState.m_depthTest = false;
    drawState.m_depthWrite = false;
    drawState.m_halfSize = true;
    m_renderer->SetRenderState(drawState);
    EVec2 image((float)width, h * 2.0f);
    EVec2 whole((float)width, (float)h);
    SetShaderColorBlit(image, g_origin, whole, color);
    if (clip && m_clipScreen)
        g_game->m_renderer->Unused67fa20(*clip, 0);
    RenderUnitScreenTri();
    if (clip && m_clipScreen)
        m_renderer->PersistDisplay();
}

void GameApp::RenderStencilClear(const EPixelRect *clip) // 0x0050e100
{
    unsigned int width, h;
    m_renderer->GetViewportDimensions(&width, &h);
    ERenderState drawState;
    drawState.SetDefaults();
    drawState.m_blendMode = ERenderState::BLEND_DEPTH_ONLY;
    drawState.m_depthTest = false;
    drawState.m_depthWrite = false;
    drawState.m_stencilMode = ERenderState::STENCIL_WRITE;
    drawState.m_stencilValue = 0;
    drawState.m_halfSize = true;
    m_renderer->SetRenderState(drawState);
    EVec2 image((float)width, h * 2.0f);
    EVec2 whole((float)width, (float)h);
    SetShaderColorBlit(image, g_origin, whole, g_white);
    if (clip && m_clipScreen)
        g_game->m_renderer->Unused67fa20(*clip, 0);
    RenderUnitScreenTri();
    if (clip && m_clipScreen)
        m_renderer->PersistDisplay();
}

// Without a target of its own (-1) it draws to the screen.
void GameApp::BlitTexture(void *texture, void *target, int blendMode, const EVec2 *pos, const EVec2 *scale, const Color *color, float brightness, const EPixelRect *clip, bool meshCoords) // 0x005163b0
{
    EProfileScope section("Blit Texture", &g_profileBlit);
    ERenderState theState;
    theState.SetDefaults();
    theState.m_cullMode = 1;
    theState.m_blendMode = blendMode;
    theState.m_depthTest = false;
    theState.m_depthWrite = false;
    theState.m_alphaTest = blendMode != ERenderState::BLEND_NONE;
    g_game->m_renderer->SetRenderState(theState);
    if (target == (void *)-1)
        m_renderer->RestoreRenderTarget();
    else
        m_renderer->SetRenderTarget(target, 0, 0);
    if (clip && m_clipScreen)
        g_game->m_renderer->Unused67fa20(*clip, 0);
    int srcWidth, inHeight;
    m_renderer->GetTextureSize(texture, &srcWidth, &inHeight);
    int outWidth, uHeight;
    m_renderer->GetTextureSize(target, &outWidth, &uHeight);
    EVec2 texSize((float)(unsigned int)srcWidth, (float)(unsigned int)inHeight);
    EVec2 area((float)(unsigned int)outWidth, (float)(unsigned int)uHeight);
    EVec2 toSize((float)(unsigned int)outWidth, (float)(unsigned int)uHeight);
    EVec2 topLeft = g_origin;
    if (pos)
        topLeft = *pos;
    if (scale)
        area *= *scale;
    Color tint = color ? *color : g_white;
    SetShaderTextureBlit(texture, texSize, area, topLeft, toSize, tint, brightness, false, meshCoords);
    RenderUnitScreenTri();
    if (clip && m_clipScreen)
        m_renderer->PersistDisplay();
}

void GameApp::BlitTextureFiltered(void *texture, void *target, int blendMode, int filter, const EVec2 *pos, const EVec2 *scale, const Color *color, const EPixelRect *clip) // 0x00516700
{
    EProfileScope section("Blit Texture Filtered", &g_profileBlit);
    ERenderState theState;
    theState.SetDefaults();
    theState.m_cullMode = 1;
    theState.m_blendMode = blendMode;
    theState.m_depthTest = false;
    theState.m_depthWrite = false;
    theState.m_alphaTest = blendMode != ERenderState::BLEND_NONE;
    g_game->m_renderer->SetRenderState(theState);
    if (target == (void *)-1)
        m_renderer->RestoreRenderTarget();
    else
        m_renderer->SetRenderTarget(target, 0, 0);
    if (clip && m_clipScreen)
        g_game->m_renderer->Unused67fa20(*clip, 0);
    int srcWidth, inHeight;
    m_renderer->GetTextureSize(texture, &srcWidth, &inHeight);
    int outWidth, uHeight;
    m_renderer->GetTextureSize(target, &outWidth, &uHeight);
    EVec2 texSize((float)(unsigned int)srcWidth, (float)(unsigned int)inHeight);
    EVec2 area((float)(unsigned int)outWidth, (float)(unsigned int)uHeight);
    EVec2 toSize((float)(unsigned int)outWidth, (float)(unsigned int)uHeight);
    EVec2 topLeft = g_origin;
    if (pos)
        topLeft = *pos;
    if (scale)
        area *= *scale;
    Color tint = color ? *color : g_white;
    SetShaderFilterBlit(texture, texSize, area, topLeft, toSize, filter, tint);
    RenderUnitScreenTri();
    if (clip && m_clipScreen)
        m_renderer->PersistDisplay();
}

void GameApp::SetShaderColorBlit(const EVec2 &size, const EVec2 &pos, const EVec2 &screen, const Color &color) // 0x00525f00
{
    m_renderer->SetVertexShader(m_meshShaders[GEOMETRY_TRANSFORM][DIFFUSE_MATERIAL][FOG_NONE][TEXTURE_NONE]);
    SetMaterialVertexConstants(color);
    EShaderConstant scale(size.x * 2.0f / screen.x, -size.y * 2.0f / screen.y, 1.0f, 1.0f);
    m_renderer->SetVertexShaderConstant(0xa, &scale, 1);
    EShaderConstant offset(pos.x * 2.0f / screen.x + -1.0f, 1.0f - pos.y * 2.0f / screen.y, 0.0f, 0.0f);
    m_renderer->SetVertexShaderConstant(0xb, &offset, 1);
    m_renderer->SetPixelShader(m_diffuseColorShader);
    m_renderer->SetTextureStages(0, 0);
}

// Mesh coordinates: the texture moves and scales like that of the mesh drawn last.
void GameApp::SetShaderTextureBlit(void *texture, const EVec2 &textureSize, const EVec2 &size, const EVec2 &pos, const EVec2 &screen, const Color &color, float brightness, bool smooth, bool meshCoords) // 0x00526010
{
    m_renderer->SetVertexShader(m_meshShaders[GEOMETRY_TRANSFORM][DIFFUSE_MATERIAL][FOG_NONE][TEXTURE_TRANSFORM1]);
    SetMaterialVertexConstants(color);
    EShaderConstant scale(size.x * 2.0f / screen.x, -size.y * 2.0f / screen.y, 1.0f, 1.0f);
    m_renderer->SetVertexShaderConstant(0xa, &scale, 1);
    EShaderConstant offset(pos.x * 2.0f / screen.x + -1.0f, 1.0f - pos.y * 2.0f / screen.y, 0.0f, 0.0f);
    m_renderer->SetVertexShaderConstant(0xb, &offset, 1);
    EShaderConstant tiling(1.0f, 1.0f, 1.0f, 1.0f);
    if (meshCoords) {
        tiling.x *= GetTexCoordScale().x;
        tiling.y *= GetTexCoordScale().y;
    }
    m_renderer->SetVertexShaderConstant(0xc, &tiling, 1);
    EShaderConstant shift(0.0f, 0.0f, 0.0f, 0.0f);
    if (meshCoords) {
        shift.x += GetTexCoordVel().x;
        shift.y += GetTexCoordVel().y;
    }
    m_renderer->SetVertexShaderConstant(0xd, &shift, 1);
    m_renderer->SetPixelShader(brightness != 0.0 ? m_constantAlphaBlitShader : m_meshPixelShaders[0][0][0]);
    if (brightness != 0.0) {
        EShaderConstant level(1.0f, 1.0f, 1.0f, brightness);
        m_renderer->SetNamedConstants(0, &level, 1);
    }
    ETextureState useState;
    useState.m_texture = texture;
    useState.m_wrap = ETextureState::BORDER;
    if (smooth) {
        useState.m_filter = 2;
        useState.m_mipFilter = 1;
    } else if (texture == m_80a4) {
        useState.m_wrap = ETextureState::CLAMP;
    } else if (meshCoords) {
        useState.m_wrap = ETextureState::REPEAT;
    }
    m_renderer->SetTextureStages(&useState, 1);
}

// The shader reads the texture at four places around each point.
void GameApp::SetShaderFilterBlit(void *texture, const EVec2 &textureSize, const EVec2 &size, const EVec2 &pos, const EVec2 &screen, int filter, const Color &color) // 0x00526350
{
    m_renderer->SetVertexShader(m_meshShaders[GEOMETRY_TRANSFORM][DIFFUSE_MATERIAL][FOG_NONE][TEXTURE_TRANSFORM4]);
    SetMaterialVertexConstants(color);
    EShaderConstant scale(size.x * 2.0f / screen.x, -size.y * 2.0f / screen.y, 1.0f, 1.0f);
    m_renderer->SetVertexShaderConstant(0xa, &scale, 1);
    EShaderConstant offset(pos.x * 2.0f / screen.x + -1.0f, 1.0f - pos.y * 2.0f / screen.y, 0.0f, 0.0f);
    m_renderer->SetVertexShaderConstant(0xb, &offset, 1);
    EShaderConstant plain(1.0f, 1.0f, 1.0f, 1.0f);
    m_renderer->SetVertexShaderConstant(0xc, &plain, 1);
    m_renderer->SetVertexShaderConstant(0xd, &plain, 1);
    m_renderer->SetVertexShaderConstant(0xe, &plain, 1);
    m_renderer->SetVertexShaderConstant(0xf, &plain, 1);
    EShaderConstant samples[4];
    EVec2 unit(1.0f / textureSize.x, 1.0f / textureSize.y);
    if (g_game->m_renderer->GetTextureFlags(texture) & 4) {
        unit.x = 1.0f;
        unit.y = 1.0f;
    }
    float middle = 0.0f;
    switch (filter) {
    case 0:
    case 3:
    case 8:
        samples[0] = (const EShaderConstant &)g_black;
        samples[1] = (const EShaderConstant &)g_black;
        samples[2] = (const EShaderConstant &)g_black;
        samples[3] = (const EShaderConstant &)g_black;
        break;
    case 1:
    case 2: {
        float distance = filter == 2 ? ALMOST_ONE : TWO_THIRDS;
        EVec2 low = EVec2(middle - distance, middle - distance) * unit;
        EVec2 fHigh = EVec2(middle + distance, middle + distance) * unit;
        samples[0].Set(low.x, low.y, 0.0f, 0.0f);
        samples[1].Set(low.x, fHigh.y, 0.0f, 0.0f);
        samples[2].Set(fHigh.x, fHigh.y, 0.0f, 0.0f);
        samples[3].Set(fHigh.x, low.y, 0.0f, 0.0f);
        break;
    }
    case 4: {
        float distance = ALMOST_ONE;
        samples[0].Set((middle - distance) * unit.x, middle * unit.y, 0.0f, 0.0f);
        samples[1].Set((middle - distance * 2.0f) * unit.x, middle * unit.y, 0.0f, 0.0f);
        samples[2].Set((middle + distance) * unit.x, middle * unit.y, 0.0f, 0.0f);
        samples[3].Set((middle + distance * 2.0f) * unit.x, middle * unit.y, 0.0f, 0.0f);
        break;
    }
    case 5: {
        float distance = ALMOST_ONE;
        samples[0].Set(middle * unit.x, (middle - distance) * unit.y, 0.0f, 0.0f);
        samples[1].Set(middle * unit.x, (middle - distance * 2.0f) * unit.y, 0.0f, 0.0f);
        samples[2].Set(middle * unit.x, (middle + distance) * unit.y, 0.0f, 0.0f);
        samples[3].Set(middle * unit.x, (middle + distance * 2.0f) * unit.y, 0.0f, 0.0f);
        break;
    }
    case 6:
    case 7: {
        float distance = TWO_THIRDS;
        EVec2 low = EVec2(middle - distance, middle - distance) * unit;
        samples[0].Set(low.x, low.y, 0.0f, 0.0f);
        samples[1] = (const EShaderConstant &)g_black;
        samples[2] = (const EShaderConstant &)g_black;
        samples[3] = (const EShaderConstant &)g_black;
        break;
    }
    }
    m_renderer->SetVertexShaderConstant(0x10, samples, 4);
    if (filter == 3 || filter == 7) {
        m_renderer->SetPixelShader(m_luminanceTextureShader);
    } else if (filter == 0 || filter == 6) {
        m_renderer->SetPixelShader(m_meshPixelShaders[0][0][0]);
    } else if (filter == 8) {
        EShaderConstant rows[3];
        rows[2].Set(1.0f, 0.0f, 0.0f, 0.0f);
        rows[0].Set(0.0f, 1.0f, 0.0f, 0.0f);
        rows[1].Set(0.0f, 0.0f, 1.0f, 0.0f);
        m_renderer->SetPixelShader(m_8098);
        m_renderer->SetPixelShaderConstant(0, rows, 3);
    } else {
        m_renderer->SetPixelShader(m_filterBlitShader);
    }
    if (filter == 0 || filter == 3 || filter == 8 || filter == 6 || filter == 7) {
        ETextureState state;
        state.m_texture = texture;
        state.m_wrap = ETextureState::CLAMP;
        m_renderer->SetTextureStages(&state, 1);
    } else {
        ETextureState states[4];
        for (int i = 0; i < 4; i++) {
            states[i].m_texture = texture;
            states[i].m_wrap = ETextureState::CLAMP;
        }
        m_renderer->SetTextureStages(states, 4);
    }
}
