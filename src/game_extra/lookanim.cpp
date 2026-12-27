// Skeletal animation queries on look triggers, reconstructed from the supported Steam PE32.
// Joint and animation field names are provisional.
#include "engine.h"
#include "classes.h"

static const double kSkelAnimFramesPerSec = 30.0;

bool EMeshEntity::IsLastSkelAnimDone() // 0x00440f90
{
    EJoint *bone = m_mesh->m_joints[0];
    if (bone->HasNoSkelAnim())
        return true;
    ESkelAnim_4954c0 *inst = bone->GetNewestSkelAnim();
    if (inst->m_numFrames == inst->m_frame)
        return true;
    return false;
}

float EMeshEntity::GetLastSkelAnimLenSecs() // 0x00441000
{
    EJoint *bone = m_mesh->m_joints[0];
    if (bone->HasNoSkelAnim())
        return 0.0f;
    ESkelAnim_4954c0 *inst = bone->GetNewestSkelAnim();
    return inst->m_numFrames / kSkelAnimFramesPerSec / m_mesh->GetAnimSpeedScale();
}
