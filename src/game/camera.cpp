// Out-of-line ECamera helpers and the camera globals they touch.
#include "engine.h"
#include "classes.h"

extern ECamera *g_pvsCamera;          // 0x00788cb0, camera used for visibility culling
extern float g_cameraPhysicsRadius[];       // 0x00788db0, per camera physics slot
extern float g_cameraPhysicsAltitude[];     // 0x00788cc0

void SetPVSCamera(ECamera *cam)
{
    g_pvsCamera = cam;
}

float ECamera::GetFieldOfView()
{
    return m_fieldOfView;
}

void ECamera::SetPhysicsRadius(unsigned int index, float radius)
{
    g_cameraPhysicsRadius[index] = radius;
}

void ECamera::SetPhysicsAltitude(unsigned int index, float altitude)
{
    g_cameraPhysicsAltitude[index] = altitude;
}

void ECamera::ClearPath()
{
    m_path = 0;
}

bool ECamera::IsPathRunning()
{
    return m_path != 0;
}

void ECamera::SetTertiaryTarget(EMeshEntity *ent)
{
    if ((EEntity *)ent == m_tertiaryTarget)
        return;
    m_tertiaryTarget = (EEntity *)ent;
}


void ECamera::SetFloatingTarget(const Vector3 &pos)
{
    m_hasFloatingTarget = true;
    m_floatingTarget = pos;
}
