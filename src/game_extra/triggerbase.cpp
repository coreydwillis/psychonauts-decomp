// EMeshEntity render and glow setters reconstructed from the supported Steam PE32.
// The setters copy the shared default settings on first change; field names are provisional.
#include "engine.h"
#include "classes.h"
#include "line_query.h"

extern const EVec3 g_unitY;           // 0x007952e0

static const float kSolidColorMsPerSec = 1000.0f;
static const float kInvisibleAlpha = 0.2f;     // what is left of an invisible entity

// Moves a part of the way, but not slower than a speed.
EVec3 Approach(const EVec3 &from, const EVec3 &to, float time, float rate, float minSpeed) // 0x004441f0
{
    EVec3 offset = to - from;
    float factor = Min(1.0f, time * rate);
    EVec3 step = offset * factor;
    float least = minSpeed * time;
    for (int i = 0; i < 3; i++) {
        if (Abs((&step.x)[i]) < least)
            (&step.x)[i] = Min(Max((&offset.x)[i], -least), least);
    }
    return from + step;
}

// The plane of the ground below, up to 1000 away. It is looked for once in a frame. Returns
// false without ground or if it is too steep.
bool EMeshEntity::GetGroundPlane(EPlane *plane) // 0x00444300
{
    if (m_d4 != g_game->m_frameCount) {
        EVec3 up = GetPhysics() ? GetPhysics()->m_up : g_unitY;
        ELineQuery query(0);
        query.SetLine(GetPosition() + up * 5.0f, GetPosition() + up * -1000.0f);
        query.m_radius = 1.0f;
        query.m_flags |= ELineQuery::NO_CHARACTERS | ELineQuery::NO_CLASS_6;
        query.m_ignore = this;
        EDomain *domain = (EDomain *)g_game->m_levels->GetLevel()->GetMeshAnims();
        if (!domain->CheckForCollision(&query)) {
            m_10c_1 = false;
        } else {
            EPlane found = *(EPlane *)&query.m_normal;
            if (found.normal.Dot(up) < 0.3) {
                m_10c_1 = false;
            } else {
                *(EPlane *)&m_c4 = found;
                m_10c_1 = true;
            }
        }
        m_d4 = g_game->m_frameCount;
    }
    if (m_10c_1)
        *plane = *(EPlane *)&m_c4;
    return m_10c_1;
}

// The two Make functions replace the shared default with a copy of its own.
void EMeshEntity::InstanceRenderOptionsSemiCommon() // 0x00444610
{
    if (m_glow == &g_defaultGlowProps)
        m_glow = new EGlowProps;
}

void EMeshEntity::InstanceRenderOptionsRare() // 0x00444700
{
    if (m_render == &g_defaultRenderProps)
        m_render = new ERenderProps;
}

float EMeshEntity::GetAlpha() // 0x00444a90
{
    return m_glow->m_alpha;
}

void EMeshEntity::SetAmbientLightColor(const EVec3 &color) // 0x00444ab0
{
    InstanceRenderOptionsRare();
    m_render->m_ambientLight = color;
    m_render->m_dirty = true;
}

void EMeshEntity::SetAlpha(float alpha, float ms) // 0x00444a00
{
    InstanceRenderOptionsSemiCommon();
    if (ms > 0.0) {
        m_glow->m_alphaTarget = alpha;
        m_glow->m_alphaMs = ms;
    } else {
        m_glow->m_alpha = alpha;
        m_glow->m_alphaTarget = alpha;
        m_glow->m_alphaMs = 0.0f;
        m_glow->m_dirty = true;
    }
}

void EMeshEntity::SetGlare(float scale, float ms) // 0x00444ba0
{
    InstanceRenderOptionsSemiCommon();
    if (ms > 0.0) {
        m_glow->m_glowTarget = scale;
        m_glow->m_glowMs = ms;
    } else {
        m_glow->m_glow = scale;
        m_glow->m_dirty = true;
    }
}

void EMeshEntity::SetAuraColor(const Color &color) // 0x00444c30
{
    m_auraColor = color;
}

void EMeshEntity::SetShadowCamera(ECamera *camera) // 0x00445260
{
    InstanceRenderOptionsRare();
    m_render->m_camera = camera;
    m_render->m_dirty = true;
}

void EMeshEntity::SetShadowTexture(int texture) // 0x004452d0
{
    InstanceRenderOptionsRare();
    m_render->m_texture = texture;
    m_render->m_dirty = true;
}

void EMeshEntity::SetSolidColor(const Color &color) // 0x00444da0
{
    InstanceRenderOptionsRare();
    m_render->m_solidColor = color;
    m_render->m_dirty = true;
}

void EMeshEntity::SetSolidColorIntensity(float intensity, float secs) // 0x00444e40
{
    InstanceRenderOptionsRare();
    if (secs > 0.0) {
        m_render->m_solidColorTarget = intensity;
        m_render->m_solidColorMs = secs * kSolidColorMsPerSec;
    } else {
        m_render->m_solidColorIntensity = intensity;
        m_render->m_dirty = true;
    }
}

void EMeshEntity::SetCameraAlphaRadius(float radius) // 0x00445050
{
    InstanceRenderOptionsRare();
    m_render->m_cameraAlphaRadius = radius;
    m_render->m_dirty = true;
}

void EMeshEntity::SetTexCoordTransVel(const EVec2 &vel) // 0x004451e0
{
    InstanceRenderOptionsRare();
    m_render->m_texCoordVel = vel;
    m_render->m_dirty = true;
}

EVec2 EMeshEntity::GetTexCoordVel() // 0x00445230
{
    return m_render->m_texCoordVel;
}

void EMeshEntity::SetDistortionScale(float scale) // 0x00445450
{
    InstanceRenderOptionsRare();
    m_render->m_distortionScale = scale;
    m_render->m_dirty = true;
}

void EMeshEntity::SetDistortionColor(const EVec3 &color) // 0x004454c0
{
    InstanceRenderOptionsRare();
    m_render->m_distortionColor = color;
    m_render->m_dirty = true;
}

void EMeshEntity::SetLightRigScale(const EVec3 &scale) // 0x00445550
{
    InstanceRenderOptionsRare();
    m_render->m_lightRigScale = scale;
    m_render->m_dirty = true;
}

// The rest of the names in this file are provisional.
void EMeshEntity::SetColor(const EVec3 &color, float ms) // 0x00444940
{
    InstanceRenderOptionsSemiCommon();
    if (ms > 0.0) {
        m_glow->m_colorTarget = color;
        m_glow->m_colorMs = ms;
    } else {
        m_glow->m_color = color;
        m_glow->m_dirty = true;
    }
}

EVec3 EMeshEntity::GetColor() // 0x004449d0
{
    return m_glow->m_color;
}

EVec3 EMeshEntity::GetAmbientLight() // 0x00444b10
{
    return m_render->m_ambientLight;
}

void EMeshEntity::SetCombinedIrradiance(const EVec3 &v) // 0x00444b40
{
    m_ec = v;
}

EVec3 EMeshEntity::Get_ec() // 0x00444b70
{
    return m_ec;
}

float EMeshEntity::GetGlare() // 0x00444c10
{
    return m_glow->m_glow;
}

Color EMeshEntity::GetAuraColor() // 0x00444c60
{
    return Color(m_auraColor.r, m_auraColor.g, m_auraColor.b, m_auraColor.a * m_render->m_aura);
}

void EMeshEntity::FadeInAura(float secs) // 0x00444ce0
{
    InstanceRenderOptionsRare();
    m_render->m_auraTarget = 1.0f;
    m_render->m_auraMs = secs * kSolidColorMsPerSec;
    m_render->m_dirty = true;
}

void EMeshEntity::FadeOutAura(float secs) // 0x00444d40
{
    InstanceRenderOptionsRare();
    m_render->m_auraTarget = 0.0f;
    m_render->m_auraMs = secs * kSolidColorMsPerSec;
    m_render->m_dirty = true;
}

Color EMeshEntity::GetSolidColor() // 0x00444e00
{
    return m_render->m_solidColor;
}

float EMeshEntity::GetSolidColorIntensity() // 0x00444ec0
{
    return m_render->m_solidColorIntensity;
}

void EMeshEntity::SetIdealInvisibility(float amount) // 0x00444ee0
{
    InstanceRenderOptionsRare();
    m_render->m_invisibility = amount;
    m_render->m_dirty = true;
}

float EMeshEntity::GetIdealInvisibility() // 0x00444f30
{
    return m_render->m_invisibility;
}

float EMeshEntity::GetCurInvisibility() // 0x00444f50
{
    return m_render->m_currentInvisibility;
}

// Entities with flag 0x400 stay visible, and everything does in the view of the channel.
float EMeshEntity::GetCurInvisibilityForRendering() // 0x00444f70
{
    GameApp *game = g_game;
    ERenderChannel *ch = game->GetChannel(0);
    if (ch->IsDeeLite() || HasFlag(0x400))
        return 0.0f;
    return m_render->m_currentInvisibility;
}

void EMeshEntity::SetIdealCameraAlpha(float value) // 0x00444fd0
{
    if (m_render->m_14 == value)
        return;
    InstanceRenderOptionsRare();
    m_render->m_14 = value;
    m_render->m_dirty = true;
}

float EMeshEntity::GetCurCameraAlpha() // 0x00445030
{
    return m_render->m_18;
}

float EMeshEntity::GetCameraAlphaRadius() // 0x004450d0
{
    return m_render->m_cameraAlphaRadius;
}

float EMeshEntity::GetDetailCullingAlpha() // 0x00445110
{
    return m_visibility;
}

float EMeshEntity::GetCompoundAlpha() // 0x00445130
{
    float shown = 1.0f - GetCurInvisibilityForRendering() * (1.0f - kInvisibleAlpha);
    return GetAlpha() * GetCurCameraAlpha() * GetDetailCullingAlpha() * shown;
}

float EMeshEntity::GetShadowAlpha() // 0x00445190
{
    float shown = 1.0f - GetCurInvisibilityForRendering() * (1.0f - kInvisibleAlpha);
    return GetAlpha() * GetCurCameraAlpha() * shown;
}

ECamera *EMeshEntity::GetShadowCamera() // 0x004452b0
{
    return m_render->m_camera;
}

int EMeshEntity::GetShadowTexture() // 0x00445320
{
    return m_render->m_texture;
}

void EMeshEntity::SetStaticLightBlock(ECollisionMesh *mesh) // 0x00445340
{
    m_collisionMesh = mesh;
}

ECollisionMesh *EMeshEntity::GetStaticLightBlock() // 0x00445360
{
    return m_collisionMesh;
}

void EMeshEntity::SetDynamicLightBlock(ECollisionMesh *mesh) // 0x00445380
{
    m_collisionMesh2 = mesh;
}

ECollisionMesh *EMeshEntity::GetDynamicLightBlock() // 0x004453a0
{
    return m_collisionMesh2;
}

void EMeshEntity::SetTexGenMatrix(const EMat4 &matrix) // 0x004453c0
{
    InstanceRenderOptionsRare();
    m_render->m_80 = matrix;
    m_render->m_dirty = true;
}

EMat4 EMeshEntity::GetRenderMatrix() // 0x00445420
{
    return m_render->m_80;
}

float EMeshEntity::GetDistortionScale() // 0x004454a0
{
    return m_render->m_distortionScale;
}

EVec3 EMeshEntity::GetDistortionColor() // 0x00445520
{
    return m_render->m_distortionColor;
}

EVec3 EMeshEntity::GetLightRigScale() // 0x004455b0
{
    return m_render->m_lightRigScale;
}

EVec3 EMeshEntity::GetLookTargetOffset() // 0x004455e0
{
    return TransformVector(m_mesh->GetInclusiveTrans(), m_lookOffset);
}

bool ERenderChannel::IsDeeLite() // 0x00517cf0
{
    return m_deeLiteTexture && !g_game->m_levelChangePending;
}
