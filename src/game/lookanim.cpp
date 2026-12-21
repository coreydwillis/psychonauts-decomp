// Skeletal animation queries on look triggers, reconstructed from the supported Steam PE32.
// Joint and animation field names are provisional.
#include "engine.h"
#include "classes.h"

static const double kSkelAnimFramesPerSec = 30.0;

bool ELookTrigger::IsSkelAnimDone() // 0x00440f90
{
    EJoint *bone = m_mesh->m_joints[0];
    if (bone->HasNoSkelAnim())
        return true;
    ESkelAnimInstance *inst = bone->GetSkelAnims()->m_last;
    if (inst->m_numFrames == inst->m_frame)
        return true;
    return false;
}

float ELookTrigger::GetLastSkelAnimLenSecs() // 0x00441000
{
    EJoint *bone = m_mesh->m_joints[0];
    if (bone->HasNoSkelAnim())
        return 0.0f;
    ESkelAnimInstance *inst = bone->GetSkelAnims()->m_last;
    return inst->m_numFrames / kSkelAnimFramesPerSec / m_mesh->GetAnimSpeedScale();
}
