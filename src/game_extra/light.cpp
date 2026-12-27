// Lights: where they are in the world, and their color. Names are provisional.
#include "engine.h"
#include "classes.h"
#include "geometry.h"
#include "angles.h"
#include "normal_maps.h"

static const float NEAR_PLANE = 1.0f;       // 0x00703cb0
static const float FAR_AWAY = 100000.0f;    // 0x00703cd0

// Works out the place of a light that is attached to a mesh. Only after something moved.
void ELight::UpdateCachedData() // 0x0042af60
{
    if (m_flags & 0x20000)
        return;
    EMat4 unused(EMat4::IDENTITY);
    if (m_mesh) {
        EMat4 world = m_mesh->GetInclusiveTrans();
        EMat4 inverse = m_mesh->GetInvInclusiveTrans();
        EMat4 normals = inverse.Transposed();
        m_worldPosition = world.TransformPoint(m_position);
        m_worldDirection = normals.TransformPoint(m_direction);
        m_worldUp = normals.TransformPoint(m_up);
    } else {
        m_worldPosition = m_position;
        m_worldDirection = m_direction;
        m_worldUp = m_up;
    }
    if (m_type == 5)
        m_shadow->m_frustum.Set(m_shadow->m_fov, m_shadow->m_width, m_shadow->m_height, NEAR_PLANE, m_shadow->m_attenEnd,
            m_worldPosition, m_worldDirection, m_worldUp);
    if (m_type == 5)
        m_box = m_shadow->m_frustum.m_box;
    else
        m_box = ESphereBox(ESphere(m_worldPosition, m_radius));
    m_flags |= 0x20000;
}

// A light rig turns with the camera, around the main bone of the entity.
EVec3 ELight::GetPosition(const EVec3 *viewer, EMeshEntity *entity) // 0x0042b2a0
{
    UpdateCachedData();
    if (m_type == 3 && viewer)
        return *viewer - GetDirection() * FAR_AWAY;
    if ((m_flags & 0x100) && entity) {
        EVec3 center = entity->GetPhysics()->GetPosition();
        EBone *mainBone = 0;
        if (entity->GetMesh()) {
            mainBone = entity->GetMesh()->FindJoint("rootJ_1");
            if (!mainBone)
                mainBone = entity->GetMesh()->GetJointFromID(0);
        }
        if (mainBone)
            center = entity->GetMesh()->GetBonePosition(mainBone);
        EVec3 view = g_game->GetRenderCamera()->ToSpherical(center - g_game->GetRenderCamera()->GetPosition());
        EVec3 offset = m_worldPosition.Scale(entity->GetLightRigScale());
        EVec3 angles = offset.ToSpherical();
        angles.y = NormalizeAngle(angles.y + view.y);
        return center + g_game->GetRenderCamera()->FromSpherical(angles);
    }
    return m_worldPosition;
}

EFrustum *ELight::GetShadowFrustum() // 0x0042b500
{
    UpdateCachedData();
    return &m_shadow->m_frustum;
}

EVec3 ELight::GetInclusivePosition(EMeshEntity *entity) // 0x0042b520
{
    EScene *curLevel = g_game->m_levels->GetLevel();
    EVec3 color = m_color * m_brightness;
    if (!(m_flags & 0x101) && curLevel->m_staticLightIntensity < 1.0)
        color *= curLevel->m_staticLightIntensity;
    if ((m_flags & 1) && curLevel->m_dynamicLightIntensity < 1.0)
        color *= curLevel->m_dynamicLightIntensity;
    if (m_flags & 0x100) {
        color += curLevel->m_a0;
        if (curLevel->m_lightRigIntensity < 1.0)
            color *= curLevel->m_lightRigIntensity;
    }
    return color;
}
