// The blend shape animations of meshes. Names are provisional, except for the manager's.
#ifndef BLEND_SHAPES_H
#define BLEND_SHAPES_H

#include "buffer_owners.h"
#include "fixed_list.h"

class EBlendAnim {
public:
    void Stop();
    char pad0[0x38];
    int m_38;                       // 0x38
};

struct EBlendShapeData : public EBlendAnimShared_48bc10 {
    void RemoveUser() { m_users--; }
};

class EBlendShapeState {
public:
    ~EBlendShapeState();
    POOL_ELEMENT_DELETE
    void Stop();
    bool IsPlaying() { return m_playing; }
    float GetWeight() { return m_weight; }

    EBlendShapeData *m_data;        // 0x00
    char pad4[0x10c - 4];
    bool m_playing;                 // 0x10c
    char pad10d[0x110 - 0x10d];
    bool m_ownsData;                // 0x110
    char pad111[0x118 - 0x111];
    float m_weight;                 // 0x118
    EBlendAnim *m_anim;             // 0x11c
    void *m_buffer;                 // 0x120, owned
};

class EBlendAnimManager {
public:
    void AbortAsyncRequest(EBlendAnimShared_48bc10 *owner);  // 0x0048f7e0
    bool releaseBlendAnim(EBlendShapeState *state);
    void DumpInfo();
    void GetMemUsage();

    TFixedList<EBlendShapeState> m_states;  // 0x00
};

#endif
