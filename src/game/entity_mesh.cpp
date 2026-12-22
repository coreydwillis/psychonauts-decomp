// The base class of the entities with a mesh. The class name comes from the game's type
// information; most of the method names are provisional.
#include "engine.h"
#include "classes.h"
#include "angles.h"
#include "mesh_fragments.h"
#include "mesh_manager.h"
#include "scene.h"

void SendScriptMessage(EScriptObject *to, const char *msg, EScriptObject *from, int delay, const char *fmt, ...);

static const float MOVE_EPSILON = 0.00001f;

extern Color g_defaultAuraColor;            // 0x0078346c, provisional name

extern EClassInfo g_baseEntityClass;        // 0x00783208

// "EntityType_Mesh", the parent of most entity classes
EClassInfo EMeshEntity::s_class("EntityType_Mesh", 1, &EMeshEntity::Create, &g_baseEntityClass);  // 0x007834b4

EMeshEntity::EMeshEntity(EDomain *domain, const char *name) : EEntity(domain, name) // 0x0043c2e0
{
    m_lookMatrix = 0;
    m_lookRot.Set(0.0f, 0.0f, 0.0f, 1.0f);
    m_lookAt = 0;
    m_88.Zero();
    m_viewCone = 0.0f;
    m_9c = 1.0f;
    m_a0 = 1.0f;
    m_a4 = 0.0f;
    m_mesh = 0;
    m_actionTable = 0;
    m_currentAction = -1;
    m_previousAction = -1;
    m_c4.Zero();
    m_d4 = -1;
    m_animMovementScale = 1.0f;
    m_auraColor = g_defaultAuraColor;
    m_ec.Set(1.0f, 1.0f, 1.0f);
    m_visibility = 1.0f;
    m_collisionMesh = 0;
    m_collisionMesh2 = 0;
    m_glow = &g_defaultGlowProps;
    m_render = &g_defaultRenderProps;
    m_meshBackwards = false;
    m_10c_1 = false;
    m_10c_2 = false;
    m_10c_3 = false;
    m_actionCursor = new EActionCursor(0);
}

EMeshEntity::~EMeshEntity() // 0x0043c5d0
{
    if (m_render != &g_defaultRenderProps)
        delete m_render;
    if (m_glow != &g_defaultGlowProps)
        delete m_glow;
    delete m_actionCursor;
    delete m_collisionMesh;
    m_collisionMesh = 0;
    delete m_collisionMesh2;
    m_collisionMesh2 = 0;
    SetMesh(0, false);
    m_mesh = (ETriggerA8 *)0xdeadbeef;
    delete m_actionTable;
    m_actionTable = (EActionTable *)0xdeadbeef;
}

void EMeshEntity::Init(EDomain *domain) // 0x0043c550
{
    SetMesh((ETriggerA8 *)1, false);
    EEntity::Init(domain);
    m_headConstraint[0] = 15;
    m_headConstraint[1] = 30;
    m_headConstraint[2] = 10;
    m_viewCone = 75.0f;
    m_88.Set(0.0f, 0.0f, 0.0f);
}

void EMeshEntity::UpdateSleeping() // 0x0043c890
{
    EEntity::UpdateSleeping();
    EScriptObject *self = m_scriptObject;
    if (self)
        SendScriptMessage(self, "DomainSleep", self, 1, "i", m_sleeping);
    GetMesh()->SetSleeping(m_sleeping);
}

void EMeshEntity::OnDomainChange(EDomain *from) // 0x0043c900
{
    EEntity::OnDomainChange(from);
    EScriptObject *self = m_scriptObject;
    if (self)
        SendScriptMessage(self, "DomainSleep", self, 0, "i", m_sleeping);
    GetMesh()->OnDomainChange(from, m_domain);
}

bool EMeshEntity::HasMesh() // 0x00445f30
{
    return true;
}

// Forgets the other entity it holds on to when that is being deleted.
void EMeshEntity::Update() // 0x0043c7f0
{
    if (m_lookAt && m_lookAt->IsDeleted()) {
        SetFlag(0x80, false);
        SetFlag(0x100, false);
        m_lookAt = 0;
    }
    if (m_mesh && m_mesh->m_34)
        m_mesh->m_34->RemoveDeleted();
    EEntity::Update();
}

bool EMeshEntity::ReplaceAnim(const char *name, TArray<char> *file, float *speed) // 0x00445ea0
{
    return false;
}

bool EMeshEntity::OnActionEvent(EActionCursor *cursor) // 0x00445eb0
{
    return false;
}

void EMeshEntity::GetMatrix(EMatrix *out) // 0x00445ec0
{
    const EMatrix &matrix = m_physics->m_matrix;
    *out = matrix;
}

EAABB EMeshEntity::GetLookBox() // 0x00445ef0
{
    return GetMesh()->GetBox();
}

bool EMeshEntity::Vf7c(int unknown) // 0x00445f20
{
    return true;
}

void EMeshEntity::SetVisibility(float alpha) // 0x004450f0
{
    m_visibility = alpha;
}

void EMeshEntity::Vf50(const Vector3 &delta, int unknown) // 0x00445620
{
    m_physics->MoveByDelta(delta * m_animMovementScale, unknown);
    m_4c = delta;
    if (delta.LengthSq() > Square(MOVE_EPSILON))
        GetMesh()->UpdateCollision();
}

// Only the rotation is applied, as in the original; EEntity's also leaves out the position.
Vector3 EMeshEntity::GetLookOffsetPos() // 0x004455e0
{
    const EMatrix &matrix = m_mesh->GetWorldMatrix();
    return matrix.TransformVector(m_lookOffset);
}

// Makes the head follow another entity, or stops that when there is none.
void EMeshEntity::LookAt(EEntity *target, bool on, bool smooth) // 0x00442300
{
    if (!HasFlag(0x40) || !target) {
        m_lookAt = 0;
        SetFlag(0x80, false);
        SetFlag(0x100, false);
    } else {
        m_lookAt = target;
        SetFlag(0x80, on);
        SetFlag(0x100, on && !smooth);
    }
}

EDomain *ETriggerA8::GetDomain() // 0x00437bd0
{
    EMeshEntity *entity = GetRoot()->m_entity;
    if (entity)
        return entity->GetDomain();
    else
        return m_domain;
}

void ETriggerA8::SetSleeping(bool sleeping) // 0x00437060
{
    SetVisible(!sleeping);
    if (m_model->m_numTriggers) {
        EScene *scene = GetDomain()->m_scene;   // the original does not use it either
        for (unsigned int i = 0; i < m_model->m_numTriggers; i++)
            m_triggers[i].SetOff(sleeping);
    }
}

// Where the mesh is in the world. It is worked out again only after something moved.
const EMatrix &ETriggerA8::GetWorldMatrix() // 0x00438390
{
    if (!m_matrixValid) {
        if (m_followsEntity) {
            EMeshEntity *unset;             // the original copies a variable that was never set
            EMeshEntity *entity = unset;
            ETriggerA8 *mesh = this;
            while (mesh->m_parent)
                mesh = mesh->m_parent;
            entity = mesh->m_entity;
            entity->GetMatrix(&m_worldMatrix);
        } else {
            m_worldMatrix = TranslationMatrix(m_offset) * m_animMatrix;
            m_worldMatrix.ScaleAxes(m_scale);
        }
        if (m_parent)
            m_worldMatrix = m_parent->GetWorldMatrix() * m_worldMatrix;
        m_matrixValid = true;
        m_worldMatrixIsIdentity = g_identityMatrix == m_worldMatrix;
    }
    return m_worldMatrix;
}

EAABB ETriggerA8::GetBox() // 0x00438900
{
    if (!m_worldBoxValid) {
        m_worldBox = m_box.Transform(GetWorldMatrix());
        m_worldBoxValid = true;
    }
    return m_worldBox;
}

// Shows or hides the mesh's effects and those of the meshes attached to it.
void ETriggerA8::SetVisible(bool visible) // 0x00439fd0
{
    EListNode *node = GetEffects();
    while (node) {
        EMeshEffect *effect = (EMeshEffect *)ListNext(node);
        effect->SetVisible(visible);
    }
    for (unsigned int i = 0; i < m_children.m_count; i++)
        m_children[i]->SetVisible(visible);
}

void ETriggerA8::SetOffset(const Vector3 &offset) // 0x00439bb0
{
    if (!IsNear(m_offset, offset, 1e-5f))
        OnMatrixChange();
    m_offset = offset;
}

// The offset is kept apart from the matrix.
void ETriggerA8::SetAnimMatrix(const EMatrix &matrix) // 0x00439c10
{
    if (m_animMatrix != matrix)
        OnMatrixChange();
    m_animMatrix = matrix;
    m_animMatrix.SetTranslation(Vector3(0.0f, 0.0f, 0.0f));
}

// The matrices are computed again when they are needed.
void ETriggerA8::InvalidateMatrices() // 0x00439da0
{
    m_matrixValid = false;
    m_inverseMatrixValid = false;
    m_95_1 = false;
    m_worldBoxValid = false;
    if ((ECollisionMesh *)m_1f4)
        ((ECollisionMesh *)m_1f4)->Clear();
    for (EListNode *node = GetEffects(); node;) {
        ELight *light = (ELight *)ListAdvance(node)->m_data;
        light->Update();
    }
    for (unsigned int i = 0; i < m_parts.m_count; i++)
        m_parts[i]->Invalidate40();
    for (unsigned int j = 0; j < m_joints.m_count; j++)
        m_joints[j]->m_pose.m_changed = true;
    for (unsigned int k = 0; k < m_children.m_count; k++)
        m_children[k]->InvalidateMatrices();
}

void ETriggerA8::OnMatrixChange() // 0x00439fb0
{
    InvalidateMatrices();
    UpdateCollision();
}

EAABB ETriggerA8::GetCollisionBox() // 0x0043a360
{
    if (!m_model->m_collide)
        return EAABB(Vector3(0.0f, 0.0f, 0.0f), Vector3(0.0f, 0.0f, 0.0f));
    if (WorldMatrixIsIdentity())
        return m_model->m_collide->m_box;
    else
        return m_model->m_collide->GetBox().Transform(GetWorldMatrix());
}

bool ETriggerA8::ContainsPoint(const Vector3 &point, bool unknown) // 0x00439170
{
    if (!m_model->m_collide)
        return false;
    Vector3 local = TransformPoint(GetInverseWorldMatrix(), point);
    return m_model->m_collide->ContainsPoint(local, unknown);
}

// The mesh moved or changed shape.
void ETriggerA8::UpdateCollision() // 0x00439f10
{
    if (m_entity)
        m_entity->UpdateCollisionMesh();
    for (unsigned int i = 0; i < m_parts.m_count; i++)
        m_parts[i]->Invalidate();
    for (unsigned int i = 0; i < m_children.m_count; i++)
        m_children[i]->UpdateCollision();
}

const EMatrix &ETriggerA8::GetInverseWorldMatrix() // 0x004385e0
{
    if (!m_inverseMatrixValid) {
        m_inverseWorldMatrix = GetWorldMatrix().Inverse();
        m_inverseMatrixValid = true;
    }
    return m_inverseWorldMatrix;
}

bool ETriggerA8::WorldMatrixIsIdentity() // 0x004387f0
{
    if (!m_matrixValid)
        GetWorldMatrix();
    return m_worldMatrixIsIdentity;
}

void ETriggerA8::SetRotation(const Vector3 &degrees) // 0x00439cc0
{
    Vector3 angles = degrees;
    angles.NormalizeAngles();
    SetAnimMatrix(EulerToMatrix(angles));
}

void ETriggerA8::SetRotationRadians(const Vector3 &angles) // 0x00439d10
{
    SetRotation(angles.ToDegrees());
}

// With the meshes that are attached to the entity.
EAABB ETriggerA8::GetFullBox() // 0x00438830
{
    if (!m_entity)
        return GetBox();
    EAABB box = GetBox();
    for (EPhysics *child = m_entity->GetPhysics()->m_firstChild; child; child = child->m_nextSibling) {
        EMeshEntity *entity = child->GetMeshEntity();
        if (entity)
            ((EBox &)box).Include((const EBox &)entity->GetMesh()->GetFullBox());
    }
    return box;
}

// The bone that turns when the entity looks at something.
bool EMeshEntity::SetHeadJoint(const char *joint) // 0x0043cc00
{
    m_lookMatrix = (EMatrix *)GetMesh()->FindBone(joint);
    if (!m_lookMatrix)
        return false;
    if (this == g_game->GetPlayerControl()) {
        EQuat rot(0.463829f, 0.48467f, 0.53479f, 0.513767f);
        m_lookRot = rot;
    } else {
        EQuat rot(((ESkelBone *)GetLookMatrix())->GetInfo()->GetMatrix());
        m_lookRot = rot.Conjugate();
    }
    return true;
}

inline EMatrix Multiply(const EMatrix &a, const EMatrix &b) { return a * b; }

EMatrix EMeshEntity::GetHeadMatrix() // 0x00443410
{
    if (!m_mesh)
        return g_identityMatrix;
    if (!m_lookMatrix)
        return m_mesh->GetWorldMatrix();
    EMatrix bone = Multiply(m_mesh->GetWorldMatrix(), *GetLookMatrix());
    return Multiply(bone, m_lookRot.Conjugate().ToMatrix());
}

// The distance is to the camera that draws, whichever camera is passed.
unsigned char ETriggerA8::GetLODLevel(ECamera *camera) // 0x00437a70
{
    unsigned int slot = camera - g_game->m_cameras;
    if (slot < 0 || slot >= 9)
        return m_model->m_lowestLOD;
    if (m_lodLocked)
        return m_lockedLOD;
    float distance = DistanceToBox(g_game->GetRenderCamera()->GetPosition(), (const EBox &)GetBox());
    if (g_game->GetLODBias()) {
        float bias = g_game->GetLODBias()->m_distance;
        distance += bias;
    }
    unsigned char level;
    for (level = 1; level < m_model->m_lowestLOD; level++) {
        if (distance < m_model->m_lodDistances[level - 1])
            break;
    }
    return level;
}
