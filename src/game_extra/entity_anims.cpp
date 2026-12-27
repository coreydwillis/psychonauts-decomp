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

void EMeshEntity::SetLastSkelAnimTransMode(int state) // 0x0043cf10
{
    if (m_mesh && m_mesh->m_joints.m_count) {
        EJoint *joint = m_mesh->m_joints[0];
        if (joint) {
            ESkelAnim_4954c0 *anim = joint->HasNoSkelAnim() ? 0 : (ESkelAnim_4954c0 *)joint->m_skelAnims.GetFirst()->m_data;
            if (anim)
                anim->ConvertTransMode(state, false);
        }
    }
}

void EMeshEntity::DisableAllDeltaTransAnims() // 0x0043cfb0
{
    if (!m_mesh)
        return;
    for (unsigned int i = 0; i < m_mesh->m_joints.m_count; i++) {
        EJoint *joint = m_mesh->m_joints[i];
        TList<ESkelAnim_4954c0> &jointAnims = joint->m_skelAnims;
        ResourceListNode *entry;
        for (entry = jointAnims.Begin(false); jointAnims.IsValid(entry); jointAnims.StepBack(entry)) {
            ESkelAnim_4954c0 *anim = jointAnims.Get(entry);
            if (!anim)
                continue;
            if (anim->m_blendState)
                anim->m_blendState = 3;
        }
    }
}

// Plays an animation. One that already plays the same way goes on and only changes its place.
ESkelAnim_4954c0 *EMeshEntity::LoadAnim(const char *name, float blend, bool looping, EAnimPlayParams *params) // 0x0043cd20
{
    ESkelAnim_4954c0 *anim = 0;
    if (params->m_reused)
        *params->m_reused = false;
    if (params->m_position >= 0) {
        const char *file = GetFileName(name);
        anim = IsPlayingAnim(file);
        if (anim && anim->m_looping == looping && anim->m_channel == params->m_channel) {
            anim->SetStackPosition(params->m_position);
            if (params->m_reused)
                *params->m_reused = true;
            anim->SetStopping(false);
            anim->SetBit5(false);
            anim->m_48_2 = false;
        } else {
            anim = m_mesh->ReadSkelAnim(name, blend, looping, params);
        }
    } else {
        anim = m_mesh->ReadSkelAnim(name, blend, looping, params);
    }
    if (anim) {
        m_10c_2 = false;
        anim->m_48_2 = params->m_d;
    }
    return anim;
}

// The first animation whose file name starts with this name, on any joint.
ESkelAnim_4954c0 *EMeshEntity::IsPlayingAnim(const char *name) // 0x0043d0c0
{
    int len = strlen(name);
    for (unsigned int i = 0; i < GetMesh()->m_joints.m_count; i++) {
        EJoint *joint = GetMesh()->m_joints[i];
        if (!joint)
            continue;
        TList<ESkelAnim_4954c0> &jointAnims = joint->m_skelAnims;
        ResourceListNode *entry;
        for (entry = jointAnims.Begin(true); jointAnims.IsValid(entry); jointAnims.StepForward(entry)) {
            ESkelAnim_4954c0 *anim = jointAnims.Get(entry);
            if (!anim)
                continue;
            const char *animName = anim->GetName();
            if (!_strnicmp(animName, name, len))
                return anim;
        }
    }
    return 0;
}

bool EMeshEntity::IsPlayingAnim(ESkelAnim_4954c0 *anim) // 0x0043d210
{
    for (unsigned int i = 0; i < GetMesh()->m_joints.m_count; i++) {
        EJoint *joint = GetMesh()->m_joints[i];
        TList<ESkelAnim_4954c0> &jointAnims = joint->m_skelAnims;
        ResourceListNode *entry;
        for (entry = jointAnims.Begin(true); jointAnims.IsValid(entry); jointAnims.StepForward(entry)) {
            if (jointAnims.Get(entry) == anim)
                return true;
        }
    }
    return false;
}

void ESkelAnim_4954c0::Changed() // 0x00494c10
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

const char *ESkelAnim_4954c0::GetName() // 0x004954c0
{
    return GetFileName(GetFullName());
}

const char *ESkelAnim_4954c0::GetFullName() // 0x004954e0
{
    const char *path = m_anim->GetName();
    return path;
}

bool ESkelAnim_4954c0::IsInterruptible(float fraction) // 0x00495500
{
    float reached = m_frame / m_numFrames;
    return reached >= fraction;
}

void ESkelAnim_4954c0::DisableTrans() // 0x00495540
{
    if (m_blendState == 1 || m_blendState == 2)
        m_blendState = 3;
}

void ESkelAnim_4954c0::ConvertTransMode(unsigned int state, bool all) // 0x00495590
{
    state &= 3;
    if (m_blendState == state)
        return;
    m_blendState = state;
    if (all)
        m_anim->SetFormat(state);
}

void ESkelAnim_4954c0::SetRotation(const EQuat &q) // 0x00445f40
{
    Changed();
    m_rotation = q;
    m_hasRootOffset = true;
}
