// EMeshEntity render and glow setters reconstructed from the supported Steam PE32.
// The setters copy the shared default settings on first change; field names are provisional.
#include "engine.h"

static const float kSolidColorMsPerSec = 1000.0f;

// MakeGlowUnique (0x00444610) and MakeRenderPropsUnique (0x00444700) replace the shared
// default with a new copy; their stack layouts are not reproduced yet.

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
