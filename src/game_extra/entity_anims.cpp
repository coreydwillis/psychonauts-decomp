// Animations of mesh entities: finding and starting them, and the steps of an action.
// Function names are provisional.
#include <string.h>
#include "engine.h"
#include "classes.h"
#include "anim_manager.h"

void EMeshEntity::PreloadAnim(const char *name, float priority, bool unknown) // 0x0043cea0
{
    g_animManager->PreloadAnim(name, priority, !unknown);
}

void EMeshEntity::SetNewestAnimBlendState(int state) // 0x0043cf10
{
    if (m_mesh && m_mesh->m_joints.m_count) {
        EJoint *joint = m_mesh->m_joints[0];
        if (joint) {
            ESkelAnimInstance *anim = joint->HasNoSkelAnim() ? 0 : (ESkelAnimInstance *)joint->m_skelAnims.GetFirst()->m_data;
            if (anim)
                anim->SetBlendState(state, false);
        }
    }
}

void EMeshEntity::FinishAnimBlends() // 0x0043cfb0
{
    if (!m_mesh)
        return;
    for (unsigned int i = 0; i < m_mesh->m_joints.m_count; i++) {
        EJoint *joint = m_mesh->m_joints[i];
        TList<ESkelAnimInstance> &jointAnims = joint->m_skelAnims;
        ResourceListNode *entry;
        for (entry = jointAnims.Begin(false); jointAnims.IsValid(entry); jointAnims.StepBack(entry)) {
            ESkelAnimInstance *anim = jointAnims.Get(entry);
            if (!anim)
                continue;
            if (anim->m_blendState)
                anim->m_blendState = 3;
        }
    }
}

// Plays an animation. One that already plays the same way goes on and only changes its place.
ESkelAnimInstance *EMeshEntity::PlayAnim(const char *name, float blend, bool looping, EAnimPlayParams *params) // 0x0043cd20
{
    ESkelAnimInstance *anim = 0;
    if (params->m_reused)
        *params->m_reused = false;
    if (params->m_position >= 0) {
        const char *file = GetFileName(name);
        anim = FindSkelAnim(file);
        if (anim && anim->m_looping == looping && anim->m_channel == params->m_channel) {
            anim->SetPosition(params->m_position);
            if (params->m_reused)
                *params->m_reused = true;
            anim->SetStopping(false);
            anim->SetBit5(false);
            anim->m_48_2 = false;
        } else {
            anim = m_mesh->PlayAnim(name, blend, looping, params);
        }
    } else {
        anim = m_mesh->PlayAnim(name, blend, looping, params);
    }
    if (anim) {
        m_10c_2 = false;
        anim->m_48_2 = params->m_d;
    }
    return anim;
}

// The first animation whose file name starts with this name, on any joint.
ESkelAnimInstance *EMeshEntity::FindSkelAnim(const char *name) // 0x0043d0c0
{
    int len = strlen(name);
    for (unsigned int i = 0; i < GetMesh()->m_joints.m_count; i++) {
        EJoint *joint = GetMesh()->m_joints[i];
        if (!joint)
            continue;
        TList<ESkelAnimInstance> &jointAnims = joint->m_skelAnims;
        ResourceListNode *entry;
        for (entry = jointAnims.Begin(true); jointAnims.IsValid(entry); jointAnims.StepForward(entry)) {
            ESkelAnimInstance *anim = jointAnims.Get(entry);
            if (!anim)
                continue;
            const char *animName = anim->GetName();
            if (!_strnicmp(animName, name, len))
                return anim;
        }
    }
    return 0;
}

bool EMeshEntity::HasSkelAnim(ESkelAnimInstance *anim) // 0x0043d210
{
    for (unsigned int i = 0; i < GetMesh()->m_joints.m_count; i++) {
        EJoint *joint = GetMesh()->m_joints[i];
        TList<ESkelAnimInstance> &jointAnims = joint->m_skelAnims;
        ResourceListNode *entry;
        for (entry = jointAnims.Begin(true); jointAnims.IsValid(entry); jointAnims.StepForward(entry)) {
            if (jointAnims.Get(entry) == anim)
                return true;
        }
    }
    return false;
}

void ESkelAnimInstance::Changed() // 0x00494c10
{
}

const char *GetFileName(const char *path) // 0x00495460
{
    const char *name = path;
    const char *slash = strrchr(path, '\\');
    if (slash)
        name = slash + 1;
    slash = strrchr(path, '/');
    if (slash)
        name = slash + 1;
    return name;
}

const char *ESkelAnimInstance::GetName() // 0x004954c0
{
    return GetFileName(GetPath());
}

const char *ESkelAnimInstance::GetPath() // 0x004954e0
{
    const char *path = m_anim->GetName();
    return path;
}

bool ESkelAnimInstance::HasReached(float fraction) // 0x00495500
{
    float reached = m_frame / m_numFrames;
    return reached >= fraction;
}

void ESkelAnimInstance::FinishBlend() // 0x00495540
{
    if (m_blendState == 1 || m_blendState == 2)
        m_blendState = 3;
}

void ESkelAnimInstance::SetBlendState(unsigned int state, bool all) // 0x00495590
{
    state &= 3;
    if (m_blendState == state)
        return;
    m_blendState = state;
    if (all)
        m_anim->SetFormat(state);
}

void ESkelAnimInstance::SetRotation(const EQuat &q) // 0x00445f40
{
    Changed();
    m_rotation = q;
    m_hasRootOffset = true;
}
