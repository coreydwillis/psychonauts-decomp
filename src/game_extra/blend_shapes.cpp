// The blend shape animations of meshes. Function names are provisional.
#include "engine.h"
#include "mesh_anim_state.h"

void EBlendAnim::Stop() // 0x00495400
{
    m_38 = 0;
}

EBlendShapeState::~EBlendShapeState() // 0x0048d0d0
{
    if (m_ownsData)
        delete (EBlendAnimShared_48bc10 *)m_data;
    if (m_buffer)
        delete[] (EMemStorage *)m_buffer;
}

void EBlendShapeState::Stop() // 0x0048d260
{
    if (m_anim)
        m_anim->Stop();
}

bool EBlendAnimManager::releaseBlendAnim(EBlendShapeState *state) // 0x0048f660
{
    m_states.Remove(state);
    state->Stop();
    if (!state->m_ownsData)
        state->m_data->RemoveUser();
    delete state;
    return true;
}

EBlendAnimController::~EBlendAnimController() // 0x0048da00
{
    TFixedListIterator<EBlendShapeState> start = m_shapes.Begin();
    TFixedListIterator<EBlendShapeState> it = start;
    while (!it.IsDone()) {
        EBlendShapeState *state = it.Get();
        m_blendShapes->releaseBlendAnim(state);
        it.Next();
    }
    m_shapes.Clear();
}

// Lets go of the blend shapes that have stopped and faded out.
void EBlendAnimController::houseclean() // 0x0048e870
{
    TFixedListIterator<EBlendShapeState> start = m_shapes.Begin();
    TFixedListIterator<EBlendShapeState> it = start;
    while (!it.IsDone()) {
        EBlendShapeState *state = it.Get();
        if (!state->IsPlaying() && state->GetWeight() == 0.0) {
            m_blendShapes->releaseBlendAnim(state);
            m_shapes.Remove(state);
        }
        it.Next();
    }
}
