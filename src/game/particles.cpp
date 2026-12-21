// Small EParticleEmitter accessors.
#include "engine.h"
#include "classes.h"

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
