// The constants of the vertex shaders that change with each mesh. Names are provisional.
#include "engine.h"
#include "classes.h"
#include "geometry.h"
#include "draw_state.h"

EMat4 ScaleMatrix(float x, float y, float z);         // 0x00691eb0
EMat4 TranslationMatrix(float x, float y, float z);   // 0x00691d70

extern Color g_widgetShadowColor;           // 0x0079155c, black
extern Color g_black;                       // 0x007952c4, not visible

inline int Smaller(int a, int b) { return a < b ? a : b; }

// List 1 is drawn at the far end of the depth range, behind everything else.
void GameApp::SetTransformConstants() // 0x0051d080
{
    EScene *level = g_game->m_levels->GetLevel();
    float range = 0.01f;
    EMat4 world = *(EMat4 *)m_world;
    EMat4 projection(EMat4::IDENTITY);
    if (m_drawList == 1) {
        ECamera *camera = GetRenderCamera();
        EMat4 view = GetRenderCamera()->GetMatrix();
        EMat4 lens = GetRenderCamera()->GetMatrix_d0();
        EMat4 scale = ScaleMatrix(1.0f, 1.0f, range);
        EMat4 offset = TranslationMatrix(0.0f, 0.0f, 1.0f - range);
        view.m[3][0] = g_soundOrigin.x;
        view.m[3][1] = g_soundOrigin.y;
        view.m[3][2] = g_soundOrigin.z;
        projection = offset * scale * lens * view;
    } else {
        EMat4 scale = ScaleMatrix(1.0f, 1.0f, 1.0f - range);
        projection = scale * GetRenderCamera()->GetViewProjection();
    }
    EMat4 transform = projection * world;
    transform = transform.Transposed();
    m_renderer->SetVertexShaderConstant(6, (const EShaderConstant *)&transform, 4);
    float value = m_330;
    EShaderConstant constant(value, value, value, 1.0f);
    m_renderer->SetVertexShaderConstant(0x5e, &constant, 1);
}

void GameApp::SetFogVertexConstants() // 0x0051d3a0
{
    if (!m_renderer->m_caps.m_fogSupported)
        return;
    EScene *level = g_game->m_levels->GetLevel();
    if (!level->m_distanceFog && !level->m_heightFog)
        return;
    EShaderConstant fog(0.0f, 1.0f, 0.0f, 1.0f);
    if (level->m_distanceFog) {
        float scale = SafeDivide(1.0f, level->m_fogEnd - level->m_fogStart);
        fog.x = -scale;
        fog.y = level->m_fogEnd * scale;
    }
    if (level->m_heightFog) {
        float scale = SafeDivide(1.0f, level->m_heightFogRange.y - level->m_heightFogRange.x);
        fog.z = -scale;
        fog.w = level->m_heightFogRange.y * scale;
    }
    m_renderer->SetVertexShaderConstant(4, &fog, 1);
    EVec3 position = GetRenderCamera()->GetPositionRef();
    EMat4 inverse = *(EMat4 *)m_worldInverse;
    EShaderConstant eye(inverse.TransformPoint(position), 1.0f);
    m_renderer->SetVertexShaderConstant(0x33, &eye, 1);
    EMat4 world = *(EMat4 *)m_world;
    EMat4 rows = world.Transposed();
    EShaderConstant up(rows.m[1][0], rows.m[1][1], rows.m[1][2], rows.m[1][3]);
    m_renderer->SetVertexShaderConstant(0x34, &up, 1);
}

void GameApp::SetShaderEdgeAlpha(const Color &color, void *texture, bool other) // 0x0051dfb0
{
    EScene *level = g_game->m_levels->GetLevel();
    EVec2 velocity = *(EVec2 *)m_texCoordVel;
    bool moves = velocity.x != 0.0 || velocity.y != 0.0;
    int bones = m_bonesPerVertex;
    int kind = other ? 12 : 11;
    int fog = level->m_distanceFog || level->m_heightFog;
    int variant = moves ? 11 : 1;
    m_renderer->SetVertexShader(m_meshShaders[bones][kind][fog][variant]);
    SetMaterialVertexConstants(color);
    SetTransformConstants();
    SetFogVertexConstants();
    EVec3 position = g_game->GetRenderCamera()->GetPositionRef();
    EMat4 inverse = *(EMat4 *)m_worldInverse;
    EShaderConstant eye(inverse.TransformPoint(position), 1.0f);
    m_renderer->SetVertexShaderConstant(0xa, &eye, 1);
    if (moves) {
        EShaderConstant ones(1.0f, 1.0f, 1.0f, 1.0f);
        m_renderer->SetVertexShaderConstant(0xc, &ones, 1);
        EShaderConstant offset = MakeConstant(velocity, 0.0f, 0.0f);
        m_renderer->SetVertexShaderConstant(0xd, &offset, 1);
    }
    m_renderer->SetPixelShader(m_meshPixelShaders[0][0][0]);
    ETextureState state;
    state.m_texture = texture;
    g_game->m_renderer->SetTextureStages(&state, 1);
}

void GameApp::SetShaderInvEdgeAlpha(const Color &color, void *texture, bool other) // 0x0051e310
{
    EScene *level = g_game->m_levels->GetLevel();
    EVec2 velocity = *(EVec2 *)m_texCoordVel;
    bool moves = velocity.x != 0.0 || velocity.y != 0.0;
    int bones = m_bonesPerVertex;
    int kind = other ? 14 : 13;
    int fog = level->m_distanceFog || level->m_heightFog;
    int variant = moves ? 11 : 1;
    m_renderer->SetVertexShader(m_meshShaders[bones][kind][fog][variant]);
    SetMaterialVertexConstants(color);
    SetTransformConstants();
    SetFogVertexConstants();
    EVec3 position = g_game->GetRenderCamera()->GetPositionRef();
    EMat4 inverse = *(EMat4 *)m_worldInverse;
    EShaderConstant eye(inverse.TransformPoint(position), 1.0f);
    m_renderer->SetVertexShaderConstant(0xa, &eye, 1);
    if (moves) {
        EShaderConstant ones(1.0f, 1.0f, 1.0f, 1.0f);
        m_renderer->SetVertexShaderConstant(0xc, &ones, 1);
        EShaderConstant offset = MakeConstant(velocity, 0.0f, 0.0f);
        m_renderer->SetVertexShaderConstant(0xd, &offset, 1);
    }
    m_renderer->SetPixelShader(m_meshPixelShaders[0][0][0]);
    ETextureState state;
    state.m_texture = texture;
    state.m_colorOp = 3;
    state.m_colorArg1 = 2;
    g_game->m_renderer->SetTextureStages(&state, 1);
}

void GameApp::SetShaderXRay(const Color &color, void *) // 0x0051e680
{
    m_renderer->SetVertexShader(m_xRayVertexShader);
    SetMaterialVertexConstants(color);
    SetTransformConstants();
    EVec3 position = g_game->GetRenderCamera()->GetPositionRef();
    EMat4 inverse = *(EMat4 *)m_worldInverse;
    EShaderConstant eye(inverse.TransformPoint(position), 1.0f);
    m_renderer->SetVertexShaderConstant(0xa, &eye, 1);
    EShaderConstant values(0.6f, 0.2f, 0.5f, 0.5f);
    m_renderer->SetVertexShaderConstant(0xb, &values, 1);
    EMat4 world(EMat4::IDENTITY);
    EMat4 view(EMat4::IDENTITY);
    EMat4 unused1(EMat4::IDENTITY);
    EMat4 worldView(EMat4::IDENTITY);
    EMat4 unused2(EMat4::IDENTITY);
    EMat4 current = *(EMat4 *)m_world;
    world = current;
    view = GetRenderCamera()->GetMatrix();
    worldView = view * world;
    worldView = worldView.Transposed();
    m_renderer->SetVertexShaderConstant(0xe, (const EShaderConstant *)&worldView, 4);
    m_renderer->SetPixelShader(m_meshPixelShaders[0][0][0]);
    ETextureState state;
    state.m_texture = m_80a4;
    g_game->m_renderer->SetTextureStages(&state, 1);
}

void GameApp::SetShaderAttenLight(const Color *color, ELight *light, void *texture, void *other, bool useColor, bool half) // 0x0051e990
{
    EScene *level = g_game->m_levels->GetLevel();
    int bones = m_bonesPerVertex;
    int fog = useColor ? 1 : 0;
    int variant = 30;
    Color vertexColor = useColor ? *color : g_widgetShadowColor;
    if (texture)
        variant = 31;
    else if (other)
        variant = 32;
    m_renderer->SetVertexShader(m_meshShaders[bones][fog][0][variant]);
    SetMaterialVertexConstants(vertexColor);
    SetTransformConstants();
    EMeshEntity *entity = m_entity;
    EMat4 inverse = *(EMat4 *)m_entityInverse;
    EShaderConstant eye(inverse.TransformPoint(light->GetPosition(&m_viewer, entity)), 1.0f);
    m_renderer->SetVertexShaderConstant(0xa, &eye, 1);
    float inverseRadius = light->m_radius != 0.0 ? 1.0 / light->m_radius : g_huge;
    EShaderConstant radius(inverseRadius, inverseRadius, inverseRadius, 1.0f);
    m_renderer->SetVertexShaderConstant(0xb, &radius, 1);
    EShaderConstant half4(0.5f, 0.5f, 0.5f, 0.5f);
    m_renderer->SetVertexShaderConstant(0xc, &half4, 1);
    if (texture)
        m_renderer->SetPixelShader(m_attenLightBaseShader);
    else if (other)
        m_renderer->SetPixelShader(m_attenLightBumpShader);
    else
        m_renderer->SetPixelShader(m_attenLightShader);
    float scale = half ? 0.5f : 1.0f;
    EMeshEntity *lit = m_entity;
    EShaderConstant diffuse(light->GetInclusivePosition(lit) * scale, 1.0f);
    EShaderConstant product = diffuse * *color;
    m_renderer->SetNamedConstants(0, &product, 1);
    ETextureState states[4];
    states[0].m_texture = m_80bc;
    states[0].m_wrap = ETextureState::CLAMP;
    states[1].m_texture = m_80bc;
    states[1].m_wrap = ETextureState::CLAMP;
    states[2].m_texture = m_80c0;
    states[2].m_wrap = ETextureState::CLAMP;
    if (texture) {
        states[3].m_texture = texture;
        SetAnisotropicFiltering(&states[3], 1);
        m_renderer->SetTextureStages(states, 4);
    } else if (other) {
        states[3].m_texture = other;
        if (m_renderer->GetTextureFormat(other) == 14)
            states[3].m_3c = m_defaultPalette;
        m_renderer->SetTextureStages(states, 4);
    } else {
        m_renderer->SetTextureStages(states, 3);
    }
}

void GameApp::SetShaderAttenLightLM(const Color *color, ELight *light, void *texture, unsigned int palette, int offset, bool half) // 0x0051ef70
{
    EScene *level = g_game->m_levels->GetLevel();
    int bones = m_bonesPerVertex;
    int variant = offset + 32;
    m_renderer->SetVertexShader(m_meshShaders[bones][0][0][variant]);
    SetMaterialVertexConstants(*color);
    SetTransformConstants();
    EMeshEntity *entity = m_entity;
    EMat4 inverse = *(EMat4 *)m_entityInverse;
    EShaderConstant eye(inverse.TransformPoint(light->GetPosition(&m_viewer, entity)), 1.0f);
    m_renderer->SetVertexShaderConstant(0xa, &eye, 1);
    float inverseRadius = light->m_radius != 0.0 ? 1.0 / light->m_radius : g_huge;
    EShaderConstant radius(inverseRadius, inverseRadius, inverseRadius, 1.0f);
    m_renderer->SetVertexShaderConstant(0xb, &radius, 1);
    EShaderConstant half4(0.5f, 0.5f, 0.5f, 0.5f);
    m_renderer->SetVertexShaderConstant(0xc, &half4, 1);
    m_renderer->SetPixelShader(m_attenLightLightmapShader);
    float scale = half ? 0.5f : 1.0f;
    EMeshEntity *lit = m_entity;
    EShaderConstant diffuse(light->GetInclusivePosition(lit) * scale, 1.0f);
    m_renderer->SetNamedConstants(0, &diffuse, 1);
    ETextureState states[4];
    states[0].m_texture = m_80bc;
    states[0].m_wrap = ETextureState::CLAMP;
    states[1].m_texture = m_80bc;
    states[1].m_wrap = ETextureState::CLAMP;
    states[2].m_texture = m_80c0;
    states[2].m_wrap = ETextureState::CLAMP;
    states[3].m_texture = texture;
    states[3].m_wrap = ETextureState::CLAMP;
    if (palette)
        states[3].m_3c = palette;
    m_renderer->SetTextureStages(states, 4);
}

void GameApp::SetShaderDiffuseLightPixel(ELight *light, float scale, void *texture) // 0x0051f9a0
{
    int bones = m_bonesPerVertex;
    int variant = (light->m_type == 4) + 14;
    m_renderer->SetVertexShader(m_meshShaders[bones][0][0][variant]);
    SetMaterialVertexConstants(g_widgetShadowColor);
    SetTransformConstants();
    EMeshEntity *entity = m_entity;
    EMat4 inverse = *(EMat4 *)m_entityInverse;
    EShaderConstant eye(inverse.TransformPoint(light->GetPosition(&m_viewer, entity)), 1.0f);
    m_renderer->SetVertexShaderConstant(0xa, &eye, 1);
    EShaderConstant falloff(light->m_24, 1.0f);
    m_renderer->SetVertexShaderConstant(0xb, &falloff, 1);
    if (light->m_type == 4) {
        EVec3 direction = light->GetDirection();
        EMat4 world = *(EMat4 *)m_world;
        EShaderConstant to(world.Transposed().TransformPoint(direction), 1.0f);
        m_renderer->SetVertexShaderConstant(0xc, &to, 1);
        float factor = SafeDivide(1.0f, light->m_cone->m_8 - light->m_cone->m_c);
        float start = factor * light->m_cone->GetFar();
        EShaderConstant cone(-factor, start, 0.0f, 0.0f);
        m_renderer->SetVertexShaderConstant(0xd, &cone, 1);
    }
    m_renderer->SetPixelShader(m_diffuseLightBumpShader);
    EMeshEntity *lit = m_entity;
    EShaderConstant diffuse(light->GetInclusivePosition(lit) * scale, 1.0f);
    m_renderer->SetPixelShaderConstant(0, &diffuse, 1);
    ETextureState states[2];
    states[0].m_texture = texture;
    if (m_renderer->GetTextureFormat(texture) == 14)
        states[0].m_3c = m_defaultPalette;
    states[1].m_texture = m_80c0;
    states[1].m_wrap = ETextureState::CLAMP;
    m_renderer->SetTextureStages(states, 2);
}

void GameApp::SetShaderColor1Tex(const Color &color, void *texture, unsigned int palette, bool other, bool b5, bool b6) // 0x00520400
{
    EScene *lev = g_game->m_levels->GetLevel();
    EVec2 speed = *(EVec2 *)m_texCoordVel;
    bool scrolls = speed.x != 0.0 || speed.y != 0.0;
    void *detailMap = m_detailTexture;
    EVec2 tiling = *(EVec2 *)m_detailScale;
    int bones = m_bonesPerVertex;
    int lightKind = other ? 1 : 0;
    int myFog = lev->m_distanceFog || lev->m_heightFog;
    int outVariant = scrolls ? 11 : 1;
    if (detailMap)
        outVariant = scrolls ? 13 : 5;
    m_renderer->SetVertexShader(m_meshShaders[bones][lightKind][myFog][outVariant]);
    SetMaterialVertexConstants(color);
    SetTransformConstants();
    SetFogVertexConstants();
    if (detailMap) {
        EShaderConstant scale = MakeConstant(tiling, 1.0f, 1.0f);
        m_renderer->SetVertexShaderConstant(5, &scale, 1);
    }
    if (scrolls) {
        EShaderConstant ones(1.0f, 1.0f, 1.0f, 1.0f);
        m_renderer->SetVertexShaderConstant(0xc, &ones, 1);
        EShaderConstant offset = MakeConstant(speed, 0.0f, 0.0f);
        m_renderer->SetVertexShaderConstant(0xd, &offset, 1);
    }
    if (b6)
        m_renderer->SetPixelShader(m_distortionAlphaShader);
    else if (detailMap)
        m_renderer->SetPixelShader(b5 ? m_meshPixelShaders[0][1][1] : m_meshPixelShaders[0][1][0]);
    else
        m_renderer->SetPixelShader(b5 ? m_meshPixelShaders[0][0][1] : m_meshPixelShaders[0][0][0]);
    ETextureState theStates[2];
    theStates[0].m_texture = texture;
    if (palette)
        theStates[0].m_3c = palette;
    theStates[1].m_texture = detailMap;
    SetAnisotropicFiltering(theStates, 1);
    g_game->m_renderer->SetTextureStages(theStates, (detailMap != 0) + 1);
}

void GameApp::SetAnisotropicFiltering(ETextureState *states, int count) // 0x00528f20
{
    if (!m_renderer->m_caps.m_anisotropicMinSupported && !m_renderer->m_caps.m_anisotropicMagSupported)
        return;
    EScene *curLevel = g_game->m_levels->GetLevel();
    int amount = GetAnisotropy();
    if (amount == 0)
        return;
    for (int j = 0; j < count; j++) {
        states[j].m_filter = 4;
        states[j].m_maxAnisotropy = amount;
    }
}

// Original bug OB-044: "end" does not take "first" into account, so later lights can be missing.
void GameApp::SetVertexLightingConstants(ELightList *lights, int first, const Color &color, bool cones, bool fewer) // 0x0051d6a0
{
    EScene *level = g_game->m_levels->GetLevel();
    SetMaterialVertexConstants(color);
    SetTransformConstants();
    EShaderConstant ambient(level->m_ambientColor * level->m_staticLightIntensity, 1.0f);
    m_renderer->SetVertexShaderConstant(3, &ambient, 1);
    static EShaderConstant constants[36];
    int most = fewer ? 5 : 8;
    int end = Smaller(lights->m_count, most);
    int total = most * 3;
    int used = 0;
    for (int i = first; i < first + most; i++) {
        if (i >= end) {
            constants[used++].Set(0.0f, 0.0f, 0.0f, 1.0f);
            constants[used++].Set(0.0f, 0.0f, 0.0f, 1.0f);
            constants[used++].Set(1.0f, 0.0f, 0.0f, 0.0f);
            continue;
        }
        ELight *light = lights->m_lights[i];
        EMeshEntity *entity = m_entity;
        EMat4 inverse = *(EMat4 *)m_entityInverse;
        EShaderConstant position(inverse.TransformPoint(light->GetPosition(&m_viewer, entity)), 1.0f);
        float scale = lights->m_scales[i];
        EMeshEntity *lit = m_entity;
        EShaderConstant diffuse(light->GetInclusivePosition(lit) * scale, 1.0f);
        EShaderConstant falloff(light->m_24, 1.0f);
        constants[used++] = position;
        constants[used++] = diffuse;
        constants[used++] = falloff;
    }
    m_renderer->SetVertexShaderConstant(0x40, constants, total);
    if (cones) {
        static EShaderConstant coneConstants[4];
        int coneTotal = 4;
        int coneUsed = 0;
        for (int i = first; i < first + 2; i++) {
            if (i >= end || lights->GetLight(i)->m_type != 4) {
                coneConstants[coneUsed++].Set(0.0f, 1.0f, 0.0f, 0.0f);
                coneConstants[coneUsed++].Set(0.0f, 1.0f, 0.0f, 0.0f);
                continue;
            }
            ELight *light = lights->m_lights[i];
            EVec3 direction = light->GetDirection();
            EMat4 inverse = *(EMat4 *)m_entityInverse;
            EShaderConstant to(inverse.RigidInverse().Transposed().TransformPoint(direction), 1.0f);
            float factor = SafeDivide(1.0f, light->m_cone->m_8 - light->m_cone->m_c);
            float start = factor * light->m_cone->GetFar();
            EShaderConstant range(-factor, start, 0.0f, 0.0f);
            coneConstants[coneUsed++] = to;
            coneConstants[coneUsed++] = range;
        }
        m_renderer->SetVertexShaderConstant(0x58, coneConstants, coneTotal);
    }
}

void GameApp::SetShaderAttenLightVL(const Color &color, ELight *light, void *texture, void *other, bool half, ELightList *lights, int first) // 0x0051f3d0
{
    EScene *level = g_game->m_levels->GetLevel();
    bool newCone = lights->m_count > first && lights->GetLight(first)->m_type == 4;
    int bones = m_bonesPerVertex;
    int kind = newCone ? 3 : 2;
    int variant = 30;
    if (texture)
        variant = 31;
    else if (other)
        variant = 32;
    m_renderer->SetVertexShader(m_meshShaders[bones][kind][0][variant]);
    SetVertexLightingConstants(lights, first, color, newCone, false);
    EMeshEntity *entity = m_entity;
    EMat4 inverse = *(EMat4 *)m_entityInverse;
    EShaderConstant eye(inverse.TransformPoint(light->GetPosition(&m_viewer, entity)), 1.0f);
    m_renderer->SetVertexShaderConstant(0xa, &eye, 1);
    float inverseRadius = light->m_radius != 0.0 ? 1.0 / light->m_radius : g_huge;
    EShaderConstant radius(inverseRadius, inverseRadius, inverseRadius, 1.0f);
    m_renderer->SetVertexShaderConstant(0xb, &radius, 1);
    EShaderConstant half4(0.5f, 0.5f, 0.5f, 0.5f);
    m_renderer->SetVertexShaderConstant(0xc, &half4, 1);
    if (texture)
        m_renderer->SetPixelShader(m_attenLightBaseShader);
    else if (other)
        m_renderer->SetPixelShader(m_attenLightBumpShader);
    else
        m_renderer->SetPixelShader(m_attenLightShader);
    float scale = half ? 0.5f : 1.0f;
    EMeshEntity *lit = m_entity;
    EShaderConstant diffuse(light->GetInclusivePosition(lit) * scale, 1.0f);
    m_renderer->SetNamedConstants(0, &diffuse, 1);
    ETextureState states[4];
    states[0].m_texture = m_80bc;
    states[0].m_wrap = ETextureState::CLAMP;
    states[1].m_texture = m_80bc;
    states[1].m_wrap = ETextureState::CLAMP;
    states[2].m_texture = m_80c0;
    states[2].m_wrap = ETextureState::CLAMP;
    if (texture) {
        states[3].m_texture = texture;
        SetAnisotropicFiltering(&states[3], 1);
        m_renderer->SetTextureStages(states, 4);
    } else if (other) {
        states[3].m_texture = other;
        if (m_renderer->GetTextureFormat(other) == 14)
            states[3].m_3c = m_defaultPalette;
        m_renderer->SetTextureStages(states, 4);
    } else {
        m_renderer->SetTextureStages(states, 3);
    }
}

void GameApp::SetShaderDiffuseLightPixelVL(ELight *light, float scale, void *texture, ELightList *lights, int first) // 0x0051fe90
{
    bool newCone = lights->m_count > first && lights->GetLight(first)->m_type == 4;
    int bones = m_bonesPerVertex;
    int kind = newCone ? 3 : 2;
    int variant = (light->m_type == 4) + 14;
    m_renderer->SetVertexShader(m_meshShaders[bones][kind][0][variant]);
    SetVertexLightingConstants(lights, first, g_white, newCone, false);
    EMeshEntity *entity = m_entity;
    EMat4 inverse = *(EMat4 *)m_entityInverse;
    EShaderConstant eye(inverse.TransformPoint(light->GetPosition(&m_viewer, entity)), 1.0f);
    m_renderer->SetVertexShaderConstant(0xa, &eye, 1);
    EShaderConstant falloff(light->m_24, 1.0f);
    m_renderer->SetVertexShaderConstant(0xb, &falloff, 1);
    if (light->m_type == 4) {
        EVec3 direction = light->GetDirection();
        EMat4 world = *(EMat4 *)m_world;
        EShaderConstant to(world.Transposed().TransformPoint(direction), 1.0f);
        m_renderer->SetVertexShaderConstant(0xc, &to, 1);
        float factor = SafeDivide(1.0f, light->m_cone->m_8 - light->m_cone->m_c);
        float start = factor * light->m_cone->GetFar();
        EShaderConstant newCone(-factor, start, 0.0f, 0.0f);
        m_renderer->SetVertexShaderConstant(0xd, &newCone, 1);
    }
    m_renderer->SetPixelShader(m_diffuseLightBumpShader);
    EMeshEntity *lit = m_entity;
    EShaderConstant diffuse(light->GetInclusivePosition(lit) * scale, 1.0f);
    m_renderer->SetPixelShaderConstant(0, &diffuse, 1);
    ETextureState states[2];
    states[0].m_texture = texture;
    if (m_renderer->GetTextureFormat(texture) == 14)
        states[0].m_3c = m_defaultPalette;
    states[1].m_texture = m_80c0;
    states[1].m_wrap = ETextureState::CLAMP;
    m_renderer->SetTextureStages(states, 2);
}

void GameApp::SetShaderColor1TexLM(const Color &color, void *texture, void *second, unsigned int palette, bool b5) // 0x00520870
{
    EScene *lev = g_game->m_levels->GetLevel();
    EVec2 speed = *(EVec2 *)m_texCoordVel;
    bool scrolls = speed.x != 0.0 || speed.y != 0.0;
    void *detailMap = m_detailTexture;
    EVec2 tiling = *(EVec2 *)m_detailScale;
    int bones = m_bonesPerVertex;
    int myFog = lev->m_distanceFog || lev->m_heightFog;
    int outVariant = scrolls ? 12 : 2;
    if (detailMap)
        outVariant = 6;
    m_renderer->SetVertexShader(m_meshShaders[bones][0][myFog][outVariant]);
    SetMaterialVertexConstants(color);
    SetTransformConstants();
    SetFogVertexConstants();
    if (detailMap) {
        EShaderConstant scale = MakeConstant(tiling, 1.0f, 1.0f);
        m_renderer->SetVertexShaderConstant(5, &scale, 1);
    }
    if (scrolls) {
        EShaderConstant ones(1.0f, 1.0f, 1.0f, 1.0f);
        m_renderer->SetVertexShaderConstant(0xc, &ones, 1);
        m_renderer->SetVertexShaderConstant(0xd, &ones, 1);
        EShaderConstant offset = MakeConstant(speed, 0.0f, 0.0f);
        m_renderer->SetVertexShaderConstant(0xd, &offset, 1);
        m_renderer->SetVertexShaderConstant(0xe, (const EShaderConstant *)&g_black, 1);
    }
    if (detailMap)
        m_renderer->SetPixelShader(b5 ? m_meshPixelShaders[1][1][1] : m_meshPixelShaders[1][1][0]);
    else
        m_renderer->SetPixelShader(b5 ? m_meshPixelShaders[1][0][1] : m_meshPixelShaders[1][0][0]);
    ETextureState theStates[3];
    theStates[0].m_texture = texture;
    theStates[1].m_texture = second;
    theStates[1].m_wrap = ETextureState::CLAMP;
    if (palette)
        theStates[1].m_3c = palette;
    theStates[2].m_texture = detailMap;
    SetAnisotropicFiltering(theStates, 1);
    g_game->m_renderer->SetTextureStages(theStates, (detailMap != 0) + 2);
}

void GameApp::SetShaderColor1TexVL(const Color &color, void *texture, bool b5, ELightList *lights, int first) // 0x00520cd0
{
    EScene *lev = g_game->m_levels->GetLevel();
    EVec2 speed = *(EVec2 *)m_texCoordVel;
    bool scrolls = speed.x != 0.0 || speed.y != 0.0;
    void *detailMap = m_detailTexture;
    EVec2 tiling = *(EVec2 *)m_detailScale;
    bool newCone = lights->m_count > first && lights->GetLight(first)->m_type == 4;
    int bones = m_bonesPerVertex;
    int lightKind = newCone ? 3 : 2;
    int myFog = lev->m_distanceFog || lev->m_heightFog;
    int outVariant = scrolls ? 11 : 1;
    if (detailMap)
        outVariant = scrolls ? 13 : 5;
    m_renderer->SetVertexShader(m_meshShaders[bones][lightKind][myFog][outVariant]);
    SetVertexLightingConstants(lights, first, color, newCone, false);
    SetFogVertexConstants();
    if (detailMap) {
        EShaderConstant scale = MakeConstant(tiling, 1.0f, 1.0f);
        m_renderer->SetVertexShaderConstant(5, &scale, 1);
    }
    if (scrolls) {
        EShaderConstant ones(1.0f, 1.0f, 1.0f, 1.0f);
        m_renderer->SetVertexShaderConstant(0xc, &ones, 1);
        EShaderConstant offset = MakeConstant(speed, 0.0f, 0.0f);
        m_renderer->SetVertexShaderConstant(0xd, &offset, 1);
    }
    if (detailMap)
        m_renderer->SetPixelShader(b5 ? m_meshPixelShaders[0][1][1] : m_meshPixelShaders[0][1][0]);
    else
        m_renderer->SetPixelShader(b5 ? m_meshPixelShaders[0][0][1] : m_meshPixelShaders[0][0][0]);
    ETextureState theStates[2];
    theStates[0].m_texture = texture;
    theStates[1].m_texture = detailMap;
    SetAnisotropicFiltering(theStates, 1);
    g_game->m_renderer->SetTextureStages(theStates, (detailMap != 0) + 1);
}

void GameApp::SetShaderColor2Tex(const Color &color, void *texture, void *second, bool other, bool b5, bool clamp) // 0x00521150
{
    EScene *lev = g_game->m_levels->GetLevel();
    void *detailMap = m_detailTexture;
    EVec2 tiling = *(EVec2 *)m_detailScale;
    int bones = m_bonesPerVertex;
    int lightKind = other ? 1 : 0;
    int myFog = lev->m_distanceFog || lev->m_heightFog;
    int outVariant = 2;
    if (detailMap)
        outVariant = 6;
    m_renderer->SetVertexShader(m_meshShaders[bones][lightKind][myFog][outVariant]);
    SetMaterialVertexConstants(color);
    SetTransformConstants();
    SetFogVertexConstants();
    if (detailMap) {
        EShaderConstant scale = MakeConstant(tiling, 1.0f, 1.0f);
        m_renderer->SetVertexShaderConstant(5, &scale, 1);
    }
    if (detailMap)
        m_renderer->SetPixelShader(b5 ? m_meshPixelShaders[2][1][1] : m_meshPixelShaders[2][1][0]);
    else
        m_renderer->SetPixelShader(b5 ? m_meshPixelShaders[2][0][1] : m_meshPixelShaders[2][0][0]);
    ETextureState theStates[3];
    theStates[0].m_texture = texture;
    theStates[1].m_texture = second;
    theStates[2].m_texture = detailMap;
    SetAnisotropicFiltering(theStates, 1);
    if (clamp) {
        theStates[0].m_wrap = ETextureState::CLAMP;
        theStates[1].m_wrap = ETextureState::CLAMP;
    }
    g_game->m_renderer->SetTextureStages(theStates, (detailMap != 0) + 2);
}

void GameApp::SetShaderColor2TexLM(const Color &color, void *texture, void *second, void *third, unsigned int palette, bool b5) // 0x005214a0
{
    EScene *lev = g_game->m_levels->GetLevel();
    void *detailMap = m_detailTexture;
    EVec2 tiling = *(EVec2 *)m_detailScale;
    int bones = m_bonesPerVertex;
    int myFog = lev->m_distanceFog || lev->m_heightFog;
    int outVariant = 3;
    if (detailMap)
        outVariant = 7;
    m_renderer->SetVertexShader(m_meshShaders[bones][0][myFog][outVariant]);
    SetMaterialVertexConstants(color);
    SetTransformConstants();
    SetFogVertexConstants();
    if (detailMap) {
        EShaderConstant scale = MakeConstant(tiling, 1.0f, 1.0f);
        m_renderer->SetVertexShaderConstant(5, &scale, 1);
    }
    if (detailMap)
        m_renderer->SetPixelShader(b5 ? m_meshPixelShaders[3][1][1] : m_meshPixelShaders[3][1][0]);
    else
        m_renderer->SetPixelShader(b5 ? m_meshPixelShaders[3][0][1] : m_meshPixelShaders[3][0][0]);
    ETextureState theStates[4];
    theStates[0].m_texture = texture;
    theStates[1].m_texture = second;
    theStates[2].m_texture = third;
    theStates[2].m_wrap = ETextureState::CLAMP;
    if (palette)
        theStates[2].m_3c = palette;
    theStates[3].m_texture = detailMap;
    SetAnisotropicFiltering(theStates, 1);
    g_game->m_renderer->SetTextureStages(theStates, (detailMap != 0) + 3);
}

// Original bug OB-043: never sends the third texture, so the detail texture is missing.
void GameApp::SetShaderColor2TexVL(const Color &color, void *texture, void *second, bool b5, ELightList *lights, int first) // 0x005217d0
{
    EScene *lev = g_game->m_levels->GetLevel();
    void *detailMap = m_detailTexture;
    EVec2 tiling = *(EVec2 *)m_detailScale;
    bool newCone = lights->m_count > first && lights->GetLight(first)->m_type == 4;
    int bones = m_bonesPerVertex;
    int lightKind = newCone ? 3 : 2;
    int myFog = lev->m_distanceFog || lev->m_heightFog;
    int outVariant = 2;
    if (detailMap)
        outVariant = 6;
    m_renderer->SetVertexShader(m_meshShaders[bones][lightKind][myFog][outVariant]);
    SetVertexLightingConstants(lights, first, color, newCone, false);
    SetFogVertexConstants();
    if (detailMap) {
        EShaderConstant scale = MakeConstant(tiling, 1.0f, 1.0f);
        m_renderer->SetVertexShaderConstant(5, &scale, 1);
    }
    if (detailMap)
        m_renderer->SetPixelShader(b5 ? m_meshPixelShaders[2][1][1] : m_meshPixelShaders[2][1][0]);
    else
        m_renderer->SetPixelShader(b5 ? m_meshPixelShaders[2][0][1] : m_meshPixelShaders[2][0][0]);
    ETextureState theStates[3];
    theStates[0].m_texture = texture;
    theStates[1].m_texture = second;
    theStates[2].m_texture = detailMap;
    SetAnisotropicFiltering(theStates, 1);
    g_game->m_renderer->SetTextureStages(theStates, 2);
}

void GameApp::SetShaderColor2TexMask(const Color &color, void *texture, void *second, bool other, bool b5) // 0x00521b40
{
    EScene *lev = g_game->m_levels->GetLevel();
    void *detailMap = m_detailTexture;
    EVec2 tiling = *(EVec2 *)m_detailScale;
    b5 = false;
    detailMap = 0;
    int bones = m_bonesPerVertex;
    int lightKind = other ? 1 : 0;
    int myFog = lev->m_distanceFog || lev->m_heightFog;
    int outVariant = 2;
    if (detailMap)
        outVariant = 6;
    m_renderer->SetVertexShader(m_meshShaders[bones][lightKind][myFog][outVariant]);
    SetMaterialVertexConstants(color);
    SetTransformConstants();
    SetFogVertexConstants();
    if (detailMap) {
        EShaderConstant scale = MakeConstant(tiling, 1.0f, 1.0f);
        m_renderer->SetVertexShaderConstant(5, &scale, 1);
    }
    if (detailMap)
        m_renderer->SetPixelShader(b5 ? m_meshPixelShaders[2][1][1] : m_meshPixelShaders[2][1][0]);
    else
        m_renderer->SetPixelShader(b5 ? m_meshPixelShaders[2][0][1] : m_color2MaskShader);
    ETextureState theStates[3];
    theStates[0].m_texture = texture;
    theStates[1].m_texture = second;
    g_game->m_renderer->SetTextureStages(theStates, 2);
}

void GameApp::SetShaderShaderColor3Tex(const Color &color, void *texture, void *second, void *third, bool other, bool b5) // 0x00521e60
{
    EScene *lev = g_game->m_levels->GetLevel();
    void *detailMap = m_detailTexture;
    EVec2 tiling = *(EVec2 *)m_detailScale;
    int bones = m_bonesPerVertex;
    int lightKind = other ? 1 : 0;
    int myFog = lev->m_distanceFog || lev->m_heightFog;
    int outVariant = 3;
    if (detailMap)
        outVariant = 7;
    m_renderer->SetVertexShader(m_meshShaders[bones][lightKind][myFog][outVariant]);
    SetMaterialVertexConstants(color);
    SetTransformConstants();
    SetFogVertexConstants();
    if (detailMap) {
        EShaderConstant scale = MakeConstant(tiling, 1.0f, 1.0f);
        m_renderer->SetVertexShaderConstant(5, &scale, 1);
    }
    if (detailMap)
        m_renderer->SetPixelShader(b5 ? m_color3Shaders[1][1] : m_color3Shaders[1][0]);
    else
        m_renderer->SetPixelShader(b5 ? m_color3Shaders[0][1] : m_color3Shaders[0][0]);
    ETextureState theStates[4];
    theStates[0].m_texture = texture;
    theStates[1].m_texture = third;
    theStates[2].m_texture = second;
    theStates[3].m_texture = detailMap;
    SetAnisotropicFiltering(theStates, 1);
    g_game->m_renderer->SetTextureStages(theStates, 4);
}

void GameApp::SetShaderShaderColor3TexVL(const Color &color, void *texture, void *second, void *third, bool b5, ELightList *lights, int first) // 0x005223b0
{
    EScene *lev = g_game->m_levels->GetLevel();
    bool newCone = lights->m_count > first && lights->GetLight(first)->m_type == 4;
    int bones = m_bonesPerVertex;
    int lightKind = newCone ? 3 : 2;
    int myFog = lev->m_distanceFog || lev->m_heightFog;
    m_renderer->SetVertexShader(m_meshShaders[bones][lightKind][myFog][3]);
    SetVertexLightingConstants(lights, first, color, newCone, false);
    SetFogVertexConstants();
    m_renderer->SetPixelShader(b5 ? m_color3Shaders[0][1] : m_color3Shaders[0][0]);
    ETextureState theStates[3];
    theStates[0].m_texture = texture;
    theStates[1].m_texture = third;
    theStates[2].m_texture = second;
    SetAnisotropicFiltering(theStates, 1);
    g_game->m_renderer->SetTextureStages(theStates, 3);
}

void GameApp::SetShaderVertexLight(ELightList *lights, int first) // 0x005226a0
{
    bool newCone = lights->m_count > first && lights->GetLight(first)->m_type == 4;
    int bones = m_bonesPerVertex;
    int lightKind = newCone ? 3 : 2;
    m_renderer->SetVertexShader(m_meshShaders[bones][lightKind][0][0]);
    SetVertexLightingConstants(lights, first, g_white, newCone, false);
    SetTransformConstants();
    m_renderer->SetPixelShader(m_diffuseColorShader);
    m_renderer->SetTextureStages(0, 0);
}

void GameApp::SetShaderSpecularLightVL(const Color &color, float value, void *texture, ELightList *lights, int first) // 0x00523270
{
    EScene *level = g_game->m_levels->GetLevel();
    int bones = m_bonesPerVertex;
    int fog = level->m_distanceFog || level->m_heightFog;
    m_renderer->SetVertexShader(m_meshShaders[bones][4][fog][1]);
    SetVertexLightingConstants(lights, first, color, false, true);
    SetFogVertexConstants();
    EVec3 position = GetRenderCamera()->GetPositionRef();
    EMat4 inverse = *(EMat4 *)m_worldInverse;
    EShaderConstant eye(inverse.TransformPoint(position), 1.0f);
    m_renderer->SetVertexShaderConstant(0xa, &eye, 1);
    EShaderConstant values(value, 0.0f, 0.0f, 0.0f);
    m_renderer->SetVertexShaderConstant(0xb, &values, 1);
    m_renderer->SetPixelShader(m_meshPixelShaders[0][0][0]);
    ETextureState state;
    state.m_texture = texture;
    g_game->m_renderer->SetTextureStages(&state, 1);
}
