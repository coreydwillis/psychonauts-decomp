// The state of an animated mesh.
#ifndef MESH_ANIM_STATE_H
#define MESH_ANIM_STATE_H

#include "blend_shapes.h"

class EMeshAnimState {
public:
    void *operator new(size_t size) { return _aligned_malloc(size, 16); }
    EMeshAnimState();
    ~EMeshAnimState();
    POOL_ELEMENT_DELETE
    void RemoveFinishedShapes();    // provisional name
    void StopBlendAnim(const char *name, float blend);   // 0x0048e010
    void StopBlendAnimNow(const char *name);             // 0x0048e2c0
    void SetBlendShapes(EBlendShapeManager *manager);
    void SetSkeleton(void *skeleton) { m_skeleton = skeleton; }

    TFixedList<EBlendShapeState> m_shapes;   // 0x00, provisional name
    EBlendShapeManager *m_blendShapes; // 0x18
    int m_1c;                       // 0x1c
    void *m_skeleton;               // 0x20
    char pad24[0x124 - 0x24];
    float m_weights[64];            // 0x124, provisional name
};

#endif
