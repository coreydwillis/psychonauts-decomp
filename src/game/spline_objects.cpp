// The objects every entity can have for its spline path and spline collision. The unnamed
// members are only known by their first value.
#include "engine.h"
#include "classes.h"

// Lets go of entities that are being deleted.
void ESplineController::RemoveDeleted() // 0x005e2290
{
    if (m_splineEntity && m_splineEntity->IsDeleted())
        m_splineEntity = 0;
    if (m_controller && m_controller->IsDeleted()) {
        m_controller = 0;
        m_follow = false;
    }
}

// Makes the controller the first time.
ESplineController *EEntity::getSplineController() // 0x00420ff0
{
    if (!m_splineController) {
        m_splineController = new ESplineController;
        m_splineController->SetPathManager(g_game->GetPathManager());
    }
    return m_splineController;
}

ESplineCollision::ESplineCollision(EEntity *owner) // 0x004301c0
    : m_owner(owner), m_radius(0.0f), m_20(EMatrix::IDENTITY), m_60(EMatrix::IDENTITY), m_color(1.0f, 1.0f, 1.0f, 0.7f),
      m_b0(0, false), m_bc(0, false), m_c8(0, false), m_d4(0, false), m_e0(0, false)
{
    m_ec = 0;
    m_f0 = false;
    rebuild(false);
}
