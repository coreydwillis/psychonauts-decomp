// Out-of-line ECamera helpers and the camera globals they touch.
#include "engine.h"
#include "classes.h"
#include "geometry.h"

extern ECamera *g_pvsCamera;          // 0x00788cb0, camera used for visibility culling
extern float g_cameraPhysicsRadius[];       // 0x00788db0, per camera physics slot
extern float g_cameraPhysicsAltitude[];     // 0x00788cc0

void SetPVSCamera(ECamera *cam)
{
    g_pvsCamera = cam;
}

ECamera::~ECamera() // 0x004cad80
{
    if (this == g_pvsCamera)
        g_pvsCamera = 0;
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

static const float kShakeMsPerSec = 1000.0f;

void ECamera::StartShake(const Vector3 &amount, float secs, float period, float phase) // 0x004cdff0
{
    m_shakeTime = secs * kShakeMsPerSec;
    m_shakePeriod = period * kShakeMsPerSec;
    m_shakePhase = phase * kShakeMsPerSec;
    m_shakeElapsed = 0.0f;
    m_shakeAmount = amount;
}

void ECamera::StartShakePeriodic(const Vector3 &amount, float period, float secs, float a, float b) // 0x004ce060
{
    m_periodicShakeTime = secs * kShakeMsPerSec;
    m_periodicShakeA = a * kShakeMsPerSec;
    m_periodicShakeB = b * kShakeMsPerSec;
    m_periodicShakeElapsed = 0.0f;
    m_periodicShakeAmount = amount;
    m_periodicShakePeriod = period;
}

static const float kTargetDistance = 800.0f;

Vector3 ECamera::GetTargetPosition() // 0x004cfb20
{
    Vector3 view = GetView();
    Vector3 position = m_position;
    return position + view * kTargetDistance;
}

static const float kDefaultTargetHeight = 190.0f;

float ECamera::GetTargetHeight() // 0x004cdfc0
{
    if (m_defaultTargetHeight)
        return kDefaultTargetHeight;
    return m_targetHeight;
}

void ECamera::SetTargetHeight(float height) // 0x004cdf80
{
    m_targetOffset.y = GetTargetHeight() - height + m_targetOffset.y;
    m_targetHeight = height;
}

void ECamera::SetRailPaths(void *a, void *b) // 0x00548e40
{
    m_railPathA = a;
    m_railPathB = b;
    m_railLength = ComputeRailLength();
}

void ECamera::SetRadius(float radius) // 0x004e3940
{
    float old = GetRadius();
    m_radius = radius;
    m_radiusOffset = 0.0f;
    m_radiusOffset = old - GetRadius();
}

static const float kMaxAltitude = 60.0f;

void ECamera::SetAltitude(float altitude) // 0x004e3a20
{
    if (altitude < -kMaxAltitude || altitude > kMaxAltitude)
        return;
    float old = GetAltitude();
    m_altitude = altitude;
    m_altitudeOffset = 0.0f;
    m_altitudeOffset = old - GetAltitude();
}

void ECamera::StopShake() // 0x004ce320
{
    m_shakeTime = 0.0f;
    m_periodicShakeTime = 0.0f;
    m_shakeOffset.Set(0.0f, 0.0f, 0.0f);
    m_periodicShakeOffset.Set(0.0f, 0.0f, 0.0f);
    m_shakeOffsetPrev.Set(0.0f, 0.0f, 0.0f);
    m_periodicShakeOffsetPrev.Set(0.0f, 0.0f, 0.0f);
}

static const float kFovMsPerSec = 1000.0f;

// a and b are the ease-in and ease-out times, in seconds.
void ECamera::SetFieldOfView(float fov, float secs, float a, float b) // 0x004cde80
{
    if (secs > 0.0) {
        m_fovBlendTime = secs * kFovMsPerSec;
        m_fovBlendElapsed = 0.0f;
        m_fovStart = m_fieldOfView;
        m_fovTarget = fov;
        m_fovCurve.Init(a / secs, b / secs);
    } else {
        m_fieldOfView = fov;
        m_fovBlendTime = 0.0f;
    }
}

// Mode 0 is only valid when clearing the target. With snap, the change in
// target point is folded into the target offset so the view does not jump.
void ECamera::SetSecondaryTarget(void *ent, unsigned int mode, bool snap) // 0x004cf720
{
    if ((EEntity *)ent == m_secondaryTarget && mode == m_secondaryMode)
        return;
    if (ent && !mode)
        return;
    Vector3 before = GetTargetPoint(true);
    m_secondaryTarget = (EEntity *)ent;
    m_secondaryMode = mode;
    if (snap)
        m_targetOffset += AdjustTargetOffset(before - GetTargetPoint(true));
    else
        MoveToIdeal();
}

// Once attached to an entity with physics the camera is moved to the attach
// point at once.
void ECamera::AttachTo(EMeshEntity *ent, const Vector3 &offset, const EQuat &rot, bool snap) // 0x004ce3d0
{
    m_attachEntity = ent;
    m_attachOffset = offset;
    m_attachRotation = rot;
    m_attachSnap = snap;
    if (ent && ent->GetPhysics()) {
        Vector3 pos = GetAttachedPosition();
        PlaceAt(pos, pos);
    }
}

// With snap the camera keeps its current place as an offset from the new
// fixed position; otherwise it moves there.
void ECamera::SetFixedPosition(const Vector3 &pos, bool snap, bool keepTarget, bool freePosition) // 0x004e3450
{
    m_fixedPosition = pos;
    m_keepTarget = keepTarget;
    m_free = freePosition;
    m_positionMode = 3;
    if (snap) {
        m_fixedOffset = m_position - m_fixedPosition;
        m_fixedOffsetVel.Set(0.0f, 0.0f, 0.0f);
    } else {
        MoveToIdeal();
    }
}

Vector3 ECamera::WorldToScreen(const Vector3 &pos, bool scaled) // 0x004cfe20
{
    EVector4 myFrom;
    myFrom.x = pos.x;
    myFrom.y = pos.y;
    myFrom.z = pos.z;
    myFrom.w = 1.0f;
    EVector4 result = m_viewProjection.Transform(myFrom);
    Vector3 at(SafeDivide(result.x, result.w), SafeDivide(result.y, result.w), result.z);
    unsigned int halfWidth = m_width / 2;
    unsigned int halfH = m_height / 2;
    at.x = halfWidth + halfWidth * at.x;
    at.y = halfH - halfH * at.y;
    if (scaled) {
        at.x *= 640.0f / m_width;
        at.y *= 480.0f / m_height;
    }
    return at;
}

bool BoxTouchesFrustum(const EBox &box, const EFrustum &frustum);

// With relative set the box is given from the position of the camera.
bool ECamera::IsBoxVisible(EBox box, bool relative) // 0x004cdb70
{
    if (!m_cullsBoxes)
        return true;
    if (g_pvsCamera && this == g_game->GetCamera() && this != g_pvsCamera)
        return g_pvsCamera->IsBoxVisible(box, relative);
    if (relative) {
        box.min += GetPosition();
        box.max += GetPosition();
    }
    return BoxTouchesFrustum(box, m_frustum);
}

struct EVisibilityTree {
    bool IsVisible(const EBox &box, unsigned int mask, const ESphere &viewer);     // 0x00489a60
};

void EVisibilityCache::Add(unsigned int mask, bool visible) // 0x00489bb0
{
    m_masks[m_next] = mask;
    m_visible[m_next] = visible;
    m_next++;
    if (m_next >= 4)
        m_next = 0;
}

bool EVisibilityCache::Find(unsigned int mask, bool *visible) // 0x00489c00
{
    for (unsigned int i = 0; i < 4; i++) {
        if (mask == m_masks[i]) {
            *visible = m_visible[i];
            return true;
        }
    }
    return false;
}

// Tests the precomputed visibility of the level first, then the view of the camera.
bool ECamera::IsBoxInView(EBox box, EVisibilityCache *cache, bool relative) // 0x004cdc60
{
    if (!m_cullsBoxes)
        return true;
    if (g_pvsCamera && this == g_game->GetCamera() && this != g_pvsCamera)
        return g_pvsCamera->IsBoxInView(box, cache, relative);
    if (relative) {
        box.min += GetPosition();
        box.max += GetPosition();
    }
    if (m_visibilityMask != 0xffffffff && m_usesVisibility && g_game->m_visibilitySets) {
        ELevel *level = g_game->GetLevels()->GetLevel();
        if (cache) {
            bool visible;
            if (!cache->Find(m_visibilityMask, &visible)) {
                visible = level->m_visibility->IsVisible(box, m_visibilityMask, m_visibilitySphere);
                cache->Add(m_visibilityMask, visible);
            }
            if (!visible)
                return false;
        } else if (!level->m_visibility->IsVisible(box, m_visibilityMask, m_visibilitySphere))
            return false;
    }
    if (!IsBoxVisible(box, false))
        return false;
    return true;
}

// The two parts are fractions of the time spent speeding up and slowing down.
void EEaseCurve::Init(float accel, float decel) // 0x006a12d0
{
    m_accel = accel;
    m_decel = decel;
    float steady = 1.0f - (m_accel + m_decel);
    m_peakRate = 1.0f / ((m_accel + m_decel) * 0.5 + steady);
    m_accelArea = m_accel * m_peakRate * 0.5;
    m_decelArea = m_decel * m_peakRate * 0.5;
}
