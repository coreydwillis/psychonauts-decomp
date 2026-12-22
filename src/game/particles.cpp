// Small EParticleEmitter accessors.
#include "engine.h"
#include "classes.h"
#include "texture_entry.h"

bool EParticleEmitter::IsActive()
{
    if (m_flags & 1)
        return true;
    else
        return false;
}

void EParticleEmitter::GetScale(float *x, float *y)
{
    *x = m_scaleX;
    *y = m_scaleY;
}

void ERenderer::GetViewport(unsigned int *width, unsigned int *height)
{
    *width = m_viewportWidth;
    *height = m_viewportHeight;
}

void ELight::Update()
{
    m_flags &= ~0x20000;
}


int EScriptManager::GetMemoryUsage()
{
    return lua_getgccount(m_L) << 10;
}

bool EClassInfo::IsDerivedFrom(EClassInfo *base)
{
    for (EClassInfo *c = this; c; c = c->m_parent)
        if (c == base)
            return true;
    return false;
}

void EParticleEmitter::SetMaxStartOffset(float offset)
{
    m_maxStartOffset = offset;
    if (offset != 0.0)
        m_flags |= 0x40;
    else
        m_flags &= ~0x40;
}

void EParticleEmitter::SetParticleSize(float start, float end)
{
    m_sizeStart = start;
    m_sizeEnd = Max(end, start);
    m_flags &= ~0x400;
}

void EParticleEmitter::SetScale(float x, float y)
{
    if (x >= 0.0 && y >= 0.0) {
        m_scaleX = x;
        m_scaleY = y;
    } else {
        m_scaleX = 0.0f;
        m_scaleY = 0.0f;
    }
}

void EParticleEmitter::InjectParticles(int count) // 0x004a7400, Prespawn shares this body
{
    SetPaused(true);
    m_pendingParticles += count;
}

void EParticleEmitter::UpdateLifetime() // 0x004a8410
{
    m_numActive = 0;
    m_firstActive = 0;
    m_pendingParticles = 0.0f;
}

void EParticleEmitter::SetTexAnimInfo(int a, int b, int c, float rate, bool flag) // 0x004a6500
{
    SetTexAnimInfo2D(a, 1, b, c, rate, flag);
}

void EParticleEmitter::SetSpawning(bool on) // 0x0049c0e0
{
    m_meshBits0 = on;
    if (m_meshLoaded) {
        m_meshLoaded = false;
        SetMaxParticles(m_wantedMaxParticles);
    }
    ((EEntity *)this)->SetFlag(0x80000, false);
}

// 0x004a8590
void EParticleEmitter::SetActive(bool on)
{
    if (on) {
        SetSpawning(true);
        m_flags |= 1;
        m_activatedPosition = GetPosition();
    } else {
        m_flags &= ~1;
    }
}

// 0x004a6450, not matching yet: the original frame keeps 12 bytes for the
// inlined SetCount call where this build keeps 0x54. New stages start
// zeroed; the active stage is clamped.
void EParticleEmitter::SetNumStages(int count)
{
    unsigned int oldCount = m_stages.m_count;
    m_stages.SetCount(count, true);
    if (oldCount < m_stages.m_count) {
        unsigned int newCount = m_stages.m_count;
        memset(&((EParticleStage *)m_stages.m_data)[oldCount], 0, (newCount - oldCount) * sizeof(EParticleStage));
    }
    if (count >= m_activeStage)
        m_activeStage = count - 1;
}

// 0x004a8360. The last stage takes whatever the others leave of 1.0.
void EParticleEmitter::SetStageDuration(float secs)
{
    ((EParticleStage *)m_stages.m_data)[m_activeStage].m_duration = secs;
    float total = 0.0f;
    for (unsigned int i = 1; i < m_stages.m_count - 1; i++)
        total += ((EParticleStage *)m_stages.m_data)[i].m_duration;
    ((EParticleStage *)m_stages.m_data)[GetLastStage()].m_duration = 1.0f - total;
}

// 0x004b3e80. Ignores itself and children already attached.
void EParticleEmitter::AttachChild(EParticleEmitter *child)
{
    if (child == this)
        return;
    for (unsigned int i = 0; i < m_children.m_count; i++) {
        if (((EParticleEmitter **)m_children.m_data)[i] == child)
            return;
    }
    m_children.Add(child);
    child->m_parent = this;
}

// Puts an affector in a slot, or takes the one that is there out and moves the others
// down.
// OB-012: does not move an empty slot down. OB-014: the check for a negative index never
// refuses one. See docs/original-bugs.md.
void EParticleEmitter::SetAffector(unsigned int index, EParticleAffectorEntity *aff) // 0x00531920
{
    if (index < 0)
        return;
    if (!aff) {
        if (index < m_affectors.GetCount() && m_affectors[index]) {
            while (index < m_affectors.GetCount() - 1) {
                if (m_affectors[index + 1])
                    m_affectors[index] = m_affectors[index + 1];
                index++;
            }
            m_affectors.SetCount(m_affectors.GetCount() - 1, false);
        }
    } else {
        if (index >= m_affectors.GetCount())
            m_affectors.SetCount(index + 1, false);
        m_affectors[index] = aff;
    }
}

// 0x00531a40. Reuses the first empty slot; returns the affector's index.
int EParticleEmitter::AddAffector(EParticleAffectorEntity *aff)
{
    unsigned int i = 0;
    while (i < m_affectors.m_count) {
        if (((EParticleAffectorEntity **)m_affectors.m_data)[i] == 0) {
            ((EParticleAffectorEntity **)m_affectors.m_data)[i] = aff;
            return i;
        } else {
            i++;
        }
    }
    return m_affectors.Add(aff);
}

// 0x004b4200. Pulls every live particle's texture frame back below frame.
void EParticleEmitter::RestartTexAnim(int frame)
{
    if (frame < 1 || (m_flags & 0x20) == 0)
        return;
    int i;
    int index;
    for (i = 0, index = m_firstActive; i < m_numActive; i++, index++) {
        if (index >= m_maxParticles)
            index -= m_maxParticles;
        EParticle *particle = &m_particles[index];
        EParticleTexAnim *anim = &m_texAnims[index];
        if (anim->m_frame >= frame)
            anim->m_frame = frame - 1;
    }
}

// render targets report the viewport size
void ERenderer::GetTextureSize(void *texture, int *width, int *height) // 0x006859b0
{
    if (IsRenderTargetTexture(texture)) {
        *width = m_viewportWidth;
        *height = m_viewportHeight;
    } else {
        ETexture *info = m_textures->ElementGet((unsigned int)texture);
        *width = info->m_width;
        *height = info->m_height;
    }
}

static const float HALF_TURN = 3.14159265f;

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

void EParticleEmitter::SetConeAngle(float a, float b) // 0x004a8440
{
    m_coneAngle1 = MAX(MIN(a, HALF_TURN), 0.0f);
    m_coneAngle2 = MAX(MIN(b, HALF_TURN), m_coneAngle1);
}
