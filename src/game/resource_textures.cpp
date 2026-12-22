// The textures of a resource. An animated one has several frames.
#include "engine.h"

// Returns the frame that anim is on, or the resource's own frame without it.
void *EResourceManager::GetTexture(void *handle, EAnimTexture *anim) // 0x00481b60
{
    if (!handle)
        return 0;
    EResource *resource = m_resources->ElementGet((unsigned int)handle);
    if (!resource)
        return 0;
    int frame = 0;
    if (resource->m_anim) {
        if (anim)
            frame = (int)anim->m_frame;
        else
            frame = (int)resource->m_anim->m_frame;
        frame = Clamp(frame, 0, resource->m_anim->m_frameCount - 1);
    }
    return resource->m_data[frame];
}
