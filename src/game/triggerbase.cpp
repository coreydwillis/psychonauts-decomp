// EMeshEntity render and glow setters reconstructed from the supported Steam PE32.
// The setters copy the shared default settings on first change; field names are provisional.
#include "engine.h"
#include "classes.h"
#include "line_query.h"

extern const Vector3 g_unitY;           // 0x007952e0

static const float kSolidColorMsPerSec = 1000.0f;
static const float kInvisibleAlpha = 0.2f;     // what is left of an invisible entity

// Moves a part of the way, but not slower than a speed.
Vector3 Approach(const Vector3 &from, const Vector3 &to, float time, float rate, float minSpeed) // 0x004441f0
{
    Vector3 offset = to - from;
    float factor = Min(1.0f, time * rate);
    Vector3 step = offset * factor;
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
        Vector3 up = GetPhysics() ? GetPhysics()->m_up : g_unitY;
        ELineQuery query(0);
        query.SetLine(GetPosition() + up * 5.0f, GetPosition() + up * -1000.0f);
        query.m_radius = 1.0f;
        query.m_flags |= ELineQuery::NO_CHARACTERS | ELineQuery::NO_CLASS_6;
        query.m_ignore = this;
        EDomain *domain = (EDomain *)g_game->m_levels->GetLevel()->GetMeshAnims();
        if (!domain->TestLine(&query)) {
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
void EMeshEntity::MakeGlowUnique() // 0x00444610
{
    if (m_glow == &g_defaultGlowProps)
        m_glow = new EGlowProps;
}

void EMeshEntity::MakeRenderPropsUnique() // 0x00444700
{
    if (m_render == &g_defaultRenderProps)
        m_render = new ERenderProps;
}

float EMeshEntity::GetAlpha() // 0x00444a90
{
    return m_glow->m_alpha;
}

void EMeshEntity::SetAmbientLight(const Vector3 &color) // 0x00444ab0
{
    MakeRenderPropsUnique();
    m_render->m_ambientLight = color;
    m_render->m_dirty = true;
}

void EMeshEntity::SetAlpha(float alpha, float ms) // 0x00444a00
{
    MakeGlowUnique();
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

void EMeshEntity::SetGlow(float scale, float ms) // 0x00444ba0
{
    MakeGlowUnique();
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

void EMeshEntity::SetRenderCamera(ECamera *camera) // 0x00445260
{
    MakeRenderPropsUnique();
    m_render->m_camera = camera;
    m_render->m_dirty = true;
}

void EMeshEntity::SetRenderTexture(int texture) // 0x004452d0
{
    MakeRenderPropsUnique();
    m_render->m_texture = texture;
    m_render->m_dirty = true;
}

void EMeshEntity::SetSolidColor(const Color &color) // 0x00444da0
{
    MakeRenderPropsUnique();
    m_render->m_solidColor = color;
    m_render->m_dirty = true;
}

void EMeshEntity::SetSolidColorIntensity(float intensity, float secs) // 0x00444e40
{
    MakeRenderPropsUnique();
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
    MakeRenderPropsUnique();
    m_render->m_cameraAlphaRadius = radius;
    m_render->m_dirty = true;
}

void EMeshEntity::SetTexCoordVel(const Vector2 &vel) // 0x004451e0
{
    MakeRenderPropsUnique();
    m_render->m_texCoordVel = vel;
    m_render->m_dirty = true;
}

Vector2 EMeshEntity::GetTexCoordVel() // 0x00445230
{
    return m_render->m_texCoordVel;
}

void EMeshEntity::SetDistortionScale(float scale) // 0x00445450
{
    MakeRenderPropsUnique();
    m_render->m_distortionScale = scale;
    m_render->m_dirty = true;
}

void EMeshEntity::SetDistortionColor(const Vector3 &color) // 0x004454c0
{
    MakeRenderPropsUnique();
    m_render->m_distortionColor = color;
    m_render->m_dirty = true;
}

void EMeshEntity::SetLightRigScale(const Vector3 &scale) // 0x00445550
{
    MakeRenderPropsUnique();
    m_render->m_lightRigScale = scale;
    m_render->m_dirty = true;
}

// The rest of the names in this file are provisional.
void EMeshEntity::SetColor(const Vector3 &color, float ms) // 0x00444940
{
    MakeGlowUnique();
    if (ms > 0.0) {
        m_glow->m_colorTarget = color;
        m_glow->m_colorMs = ms;
    } else {
        m_glow->m_color = color;
        m_glow->m_dirty = true;
    }
}

Vector3 EMeshEntity::GetColor() // 0x004449d0
{
    return m_glow->m_color;
}

Vector3 EMeshEntity::GetAmbientLight() // 0x00444b10
{
    return m_render->m_ambientLight;
}

void EMeshEntity::Set_ec(const Vector3 &v) // 0x00444b40
{
    m_ec = v;
}

Vector3 EMeshEntity::Get_ec() // 0x00444b70
{
    return m_ec;
}

float EMeshEntity::GetGlow() // 0x00444c10
{
    return m_glow->m_glow;
}

Color EMeshEntity::GetAuraColor() // 0x00444c60
{
    return Color(m_auraColor.r, m_auraColor.g, m_auraColor.b, m_auraColor.a * m_render->m_aura);
}

void EMeshEntity::ShowAura(float secs) // 0x00444ce0
{
    MakeRenderPropsUnique();
    m_render->m_auraTarget = 1.0f;
    m_render->m_auraMs = secs * kSolidColorMsPerSec;
    m_render->m_dirty = true;
}

void EMeshEntity::HideAura(float secs) // 0x00444d40
{
    MakeRenderPropsUnique();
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

void EMeshEntity::SetInvisibility(float amount) // 0x00444ee0
{
    MakeRenderPropsUnique();
    m_render->m_invisibility = amount;
    m_render->m_dirty = true;
}

float EMeshEntity::GetWantedInvisibility() // 0x00444f30
{
    return m_render->m_invisibility;
}

float EMeshEntity::GetInvisibility() // 0x00444f50
{
    return m_render->m_currentInvisibility;
}

// Entities with flag 0x400 stay visible, and everything does in the view of the channel.
float EMeshEntity::GetVisibleInvisibility() // 0x00444f70
{
    GameApp *game = g_game;
    ERenderChannel *ch = game->GetChannel(0);
    if (ch->IsDeeLite() || HasFlag(0x400))
        return 0.0f;
    return m_render->m_currentInvisibility;
}

void EMeshEntity::SetRender14(float value) // 0x00444fd0
{
    if (m_render->m_14 == value)
        return;
    MakeRenderPropsUnique();
    m_render->m_14 = value;
    m_render->m_dirty = true;
}

float EMeshEntity::GetRender18() // 0x00445030
{
    return m_render->m_18;
}

float EMeshEntity::GetCameraAlphaRadius() // 0x004450d0
{
    return m_render->m_cameraAlphaRadius;
}

float EMeshEntity::GetVisibility() // 0x00445110
{
    return m_visibility;
}

float EMeshEntity::GetDrawAlpha() // 0x00445130
{
    float shown = 1.0f - GetVisibleInvisibility() * (1.0f - kInvisibleAlpha);
    return GetAlpha() * GetRender18() * GetVisibility() * shown;
}

float EMeshEntity::GetDrawAlphaNoVisibility() // 0x00445190
{
    float shown = 1.0f - GetVisibleInvisibility() * (1.0f - kInvisibleAlpha);
    return GetAlpha() * GetRender18() * shown;
}

ECamera *EMeshEntity::GetRenderCamera() // 0x004452b0
{
    return m_render->m_camera;
}

int EMeshEntity::GetRenderTexture() // 0x00445320
{
    return m_render->m_texture;
}

void EMeshEntity::SetCollisionMesh(ECollisionMesh *mesh) // 0x00445340
{
    m_collisionMesh = mesh;
}

ECollisionMesh *EMeshEntity::GetCollisionMesh() // 0x00445360
{
    return m_collisionMesh;
}

void EMeshEntity::SetCollisionMesh2(ECollisionMesh *mesh) // 0x00445380
{
    m_collisionMesh2 = mesh;
}

ECollisionMesh *EMeshEntity::GetCollisionMesh2() // 0x004453a0
{
    return m_collisionMesh2;
}

void EMeshEntity::SetRenderMatrix(const EMatrix &matrix) // 0x004453c0
{
    MakeRenderPropsUnique();
    m_render->m_80 = matrix;
    m_render->m_dirty = true;
}

EMatrix EMeshEntity::GetRenderMatrix() // 0x00445420
{
    return m_render->m_80;
}

float EMeshEntity::GetDistortionScale() // 0x004454a0
{
    return m_render->m_distortionScale;
}

Vector3 EMeshEntity::GetDistortionColor() // 0x00445520
{
    return m_render->m_distortionColor;
}

Vector3 EMeshEntity::GetLightRigScale() // 0x004455b0
{
    return m_render->m_lightRigScale;
}

Vector3 EMeshEntity::GetWorldLookOffset() // 0x004455e0
{
    return TransformVector(m_mesh->GetWorldMatrix(), m_lookOffset);
}

bool ERenderChannel::IsDeeLite() // 0x00517cf0
{
    return m_deeLiteTexture && !g_game->m_levelChangePending;
}
