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
