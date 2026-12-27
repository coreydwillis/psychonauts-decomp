// Volumes that tell scripts when something enters or leaves them. Function names are
// provisional.
#include <stdio.h>
#include "engine.h"
#include "classes.h"
#include "geometry.h"
#include "scene.h"
#include "mesh_manager.h"
#include "debug_draw.h"
#include "font.h"
#include "resource_cache.h"
#include "trigger_volume.h"

void SendScriptMessage(EScriptObject *to, const char *msg, EScriptObject *from, int delay, const char *fmt, ...);

extern const char *g_enteredMessage;    // 0x0077eeb0, "EnteredTriggerVolume"
extern const char *g_exitedMessage;     // 0x0077eeb4, "ExitedTriggerVolume"
extern EMatrix g_identityMatrix;        // 0x007933e0

void ETriggerBase::SetOwnerScene(EEntity *ent) // 0x00485700
{
    SetScene(ent->m_domain->m_scene);
}

void ETriggerBase::FormatDefaultName(char *buf, int cap) // 0x004857a0
{
    _snprintf(buf, cap, "TriggerVolume");
}

void ETriggerBase::RemoveDeletedListeners() // 0x00485720
{
    for (TArrayIterator<EScriptObject *> it(m_listeners); it.IsValid(); it.Next()) {
        if (it.Get()->IsPendingKill()) {
            it.Remove();
            it.Previous();
        }
    }
}

bool ETriggerBase::AddListener(EScriptObject *listener) // 0x004858a0
{
    if (!listener)
        return false;
    for (TArrayIterator<EScriptObject *> it(m_listeners); it.IsValid(); it.Next()) {
        if (it.Get() == listener) {
            listener->GetName();
            return false;
        }
    }
    if (m_listeners.GetCount() == 0)
        m_set->Update((ETriggerVolume *)this);
    m_listeners.Add(listener);
    return true;
}

bool ETriggerBase::RemoveListener(EScriptObject *listener) // 0x00485980
{
    if (!listener)
        return false;
    for (TArrayIterator<EScriptObject *> it(m_listeners); it.IsValid(); it.Next()) {
        if (it.Get() == listener) {
            it.Remove();
            return true;
        }
    }
    return false;
}

void ETriggerVolume::RemoveEntity(EEntity *ent) // 0x00485c50
{
    RemoveEntity(ent, 0);
}

const char *ETriggerVolume::GetName() // 0x00485c70
{
    return 0;
}

bool ETriggerVolume::AddListener(EScriptObject *listener) // 0x00485cc0
{
    bool added = ETriggerBase::AddListener(listener);
    if (added) {
        for (TArrayIterator<EEntity *> it(m_entities); it.IsValid(); it.Next()) {
            NotifyOne(listener, g_enteredMessage, it.Get());
        }
    }
    return added;
}

bool ETriggerVolume::ContainsEntity(EEntity *ent) // 0x00485d50
{
    for (TArrayIterator<EEntity *> it(m_entities); it.IsValid(); it.Next()) {
        if (ent == it.Get())
            return true;
    }
    return false;
}

void ETriggerVolume::RemoveAllEntities() // 0x00485db0
{
    while (m_entities.GetCount())
        RemoveEntity(m_entities[0], 0);
}

void ETriggerVolume::AddEntity(EEntity *ent, Vector3 *position) // 0x00486200
{
    bool found = false;
    for (TArrayIterator<EEntity *> it(m_entities); it.IsValid(); it.Next()) {
        if (it.Get() == ent) {
            found = true;
            break;
        }
    }
    if (!found) {
        m_entities.Add(ent);
        Notify(g_enteredMessage, ent, position);
    }
}

void ETriggerVolume::RemoveDeleted() // 0x00486170
{
    RemoveDeletedListeners();
    for (TArrayIterator<EEntity *> it(m_entities); it.IsValid(); it.Next()) {
        if (it.Get()->IsDeleted()) {
            it.Remove();
            it.Previous();
        }
    }
}

void ETriggerVolume::RemoveEntity(EEntity *ent, Vector3 *position) // 0x004862d0
{
    bool found = false;
    for (TArrayIterator<EEntity *> it(m_entities); it.IsValid(); it.Next()) {
        if (it.Get() == ent) {
            it.Remove();
            found = true;
            break;
        }
    }
    if (found)
        Notify(g_exitedMessage, ent, position);
}

// Sends the message to every listener, with the name or the number of this volume.
void ETriggerVolume::Notify(const char *message, EEntity *ent, Vector3 *position) // 0x00486360
{
    const char *name = GetName();
    const char *format = position ? "SHfff" : "SH";
    if (!name) {
        name = (const char *)m_handle;
        format = position ? "HHfff" : "HH";
    }
    EScriptObject *sender = ent ? ent->GetScriptObject() : 0;
    for (TArrayIterator<EScriptObject *> it(m_listeners); it.IsValid(); it.Next()) {
        EScriptObject *listener = it.Get();
        if (position)
            SendScriptMessage(listener, message, sender, 0, format, name, GetHandle(), position->x, position->y, position->z);
        else
            SendScriptMessage(listener, message, sender, 0, format, name, GetHandle());
    }
}

void ETriggerVolume::NotifyOne(EScriptObject *listener, const char *message, EEntity *ent) // 0x004864c0
{
    const char *name = GetName();
    const char *format = "SH";
    if (!name) {
        name = (const char *)m_handle;
        format = "HH";
    }
    EScriptObject *sender = ent ? ent->GetScriptObject() : 0;
    SendScriptMessage(listener, message, sender, 0, format, name, GetHandle());
}

struct ETriggerOBBData {
    ETriggerOBBData();                                  // 0x00486550
    ~ETriggerOBBData();                                 // 0x004865b0
    void SetName(const char *name);                     // 0x004865d0
    ETriggerOBBData &operator=(const ETriggerOBBData &other); // 0x00486620
    const char *GetName() const { return m_name; }

    char *m_name;                   // 0x00
    EAABB m_box;                    // 0x04
    Vector3 m_vec;                  // 0x1c
    float m_28;                     // 0x28
    unsigned int m_flag0 : 1;       // 0x2c
};

ETriggerOBBData::ETriggerOBBData() // 0x00486550
{
    m_name = 0;
    m_vec.Set(0.0f, 0.0f, 0.0f);
    m_flag0 = 0;
}

ETriggerOBBData::~ETriggerOBBData() // 0x004865b0
{
    SetName(0);
}

void ETriggerOBBData::SetName(const char *name) // 0x004865d0
{
    if (m_name) {
        FreeFileName(m_name, 0x15, 1);
        m_name = 0;
    }
    if (name) {
        m_name = CopyFileName(name, 0x15);
    }
}

ETriggerOBBData &ETriggerOBBData::operator=(const ETriggerOBBData &other) // 0x00486620
{
    SetName(other.GetName());
    m_vec = other.m_vec;
    m_28 = other.m_28;
    m_flag0 = other.m_flag0;
    m_box = other.m_box;
    return *this;
}

class ETriggerOBB : public ETriggerVolume {
public:
    ETriggerOBB();                                      // 0x004866c0
    virtual void Vf34(int a);                           // 0x00486740
    virtual const char *GetName();                      // 0x00486750

    void SetName(const char *name);                     // 0x00486d40
    const char *GetOwnerName();                         // 0x00486d60
    EAABB GetWorldBox();                                // 0x00486de0
    EMatrix GetWorldMatrix();                           // 0x00486e20

    ETriggerA8 *m_mesh;             // 0x34
    ETriggerOBBData *m_data;        // 0x38
    int m_3c;                       // 0x3c
    EMatrix m_matrix;               // 0x40
    unsigned int m_flag0 : 1;       // 0x80
    unsigned int m_flag1 : 1;
};

ETriggerOBB::ETriggerOBB() // 0x004866c0
{
    m_mesh = 0;
    m_matrix = g_identityMatrix;
    m_flag0 = 0;
    m_flag1 = 0;
    m_type = 1;
}

void ETriggerOBB::Vf34(int a) // 0x00486740
{
}

const char *ETriggerOBB::GetName() // 0x00486750
{
    return m_data->GetName();
}

void ETriggerOBB::SetName(const char *name) // 0x00486d40
{
    m_data->SetName(name);
}

const char *ETriggerOBB::GetOwnerName() // 0x00486d60
{
    if (!m_mesh)
        return "";
    ETriggerA8 *root = m_mesh->GetRoot();
    EMeshEntity *ent = root->m_entity;
    if (ent)
        return ent->GetName();
    return m_mesh->GetDomain()->GetName();
}

EAABB ETriggerOBB::GetWorldBox() // 0x00486de0
{
    return m_data->m_box.Transform(GetWorldMatrix());
}

EMatrix ETriggerOBB::GetWorldMatrix() // 0x00486e20
{
    if (m_mesh)
        return m_mesh->GetWorldMatrix() * m_matrix.RigidInverse();
    return m_matrix.RigidInverse();
}

extern EScene g_mainScene;              // 0x00782f80
extern EDebugDraw *g_debugDraw;         // 0x0078bc1c
extern Vector2 g_debugTextOffset;       // 0x007952b0

struct ESweepHitQuery {
    EEntity *m_entity;                  // 0x00
    char pad4[0x0c - 0x04];
    Vector3 m_start;                    // 0x0c
    Vector3 m_dir;                      // 0x18
    float m_t;                          // 0x24
    float m_radius;                     // 0x28
};

struct ETriggerColor {
    float r, g, b, a;
    ETriggerColor() {}
    ETriggerColor(float r_, float g_, float b_, float a_) : r(r_), g(g_), b(b_), a(a_) {}
    Color operator*(float s) const;     // 0x00418b70
};

struct EZeroVec3XYZ : public Vector3 {
    __forceinline EZeroVec3XYZ() { x = 0.0f; y = 0.0f; z = 0.0f; }
};

inline float TriggerSqr(float x) { return x * x; }

__forceinline bool SphereIntersects(const ESphere &a, const ESphere &b)
{
    float r = a.radius + b.radius;
    return (b.center - a.center).LengthSq() < TriggerSqr(r);
}

class ETriggerSphere : public ETriggerVolume {
public:
    ETriggerSphere(const ESphere &sphere, EEntity *owner);  // 0x00487b60
    virtual bool CheckEntity(EEntity *ent);                 // 0x00487f20
    virtual void ParentMoved(EPhysics *phys);               // 0x00487d80
    virtual EAABB GetAABB();                                // 0x00488080
    virtual void ProcessIntersection(const ESweepHitQuery &query, bool flag); // 0x00487f90
    virtual void FormatName(char *buf, int cap);            // 0x00487ec0
    virtual void RequestRender();                           // 0x00487de0

    EZeroVec3XYZ m_center;              // 0x34
    ESphere m_sphere;                   // 0x40
};

ETriggerSphere::ETriggerSphere(const ESphere &sphere, EEntity *owner) // 0x00487b60
{
    m_owner = owner;
    (Vector3 &)m_center = sphere.center;
    if (m_owner) {
        EPhysics *a = m_owner->GetPhysics();
        Vector3 z = a->m_matrix.TransformPoint(m_center);
        m_sphere.center = z;
        m_next = (ETriggerBase *)a->m_firstWatcher;
        a->m_firstWatcher = (EPhysicsWatcher *)this;
    } else {
        m_sphere.center = m_center;
    }
    m_sphere.radius = sphere.radius;
    m_type = 2;
    SetScene(&g_mainScene);
    SetSleeping(false);
}

void ETriggerSphere::ParentMoved(EPhysics *phys) // 0x00487d80
{
    Vector3 world = phys->m_matrix.TransformPoint(m_center);
    m_sphere.center = world;
    GetSet()->Update(this);
}

void ETriggerSphere::FormatName(char *buf, int cap) // 0x00487ec0
{
    _snprintf(buf, cap, "TS:%s", m_listeners.GetCount() ? m_listeners[0]->GetName() : 0);
}

class ETriggerMesh : public ETriggerVolume {
public:
    ETriggerMesh(const char *name, const EMatrix &mat);     // 0x00488140
    ETriggerMesh(const char *name, EEntity *owner);         // 0x004881b0
    virtual ~ETriggerMesh();                                // 0x00488300
    virtual bool CheckEntity(EEntity *ent);                 // 0x00488450
    virtual void ParentMoved(EPhysics *phys);               // 0x004883e0
    virtual EAABB GetAABB();                                // 0x00488430
    virtual void FormatName(char *buf, int cap);            // 0x004887b0
    virtual void RequestRender();                           // 0x004887f0

    void Init(const char *name, const EMatrix &mat);        // 0x00488230
    void SetPosition(const Vector3 &pos);                   // 0x00488360
    void SetRotation(const EMatrix &mat);                   // 0x004883a0

    ETriggerA8 *m_mesh;                 // 0x34
};

ETriggerMesh::ETriggerMesh(const char *name, const EMatrix &mat) // 0x00488140
{
    Init(name, mat);
}

ETriggerMesh::ETriggerMesh(const char *name, EEntity *owner) // 0x004881b0
{
    m_owner = owner;
    EPhysics *phys = m_owner->GetPhysics();
    m_next = (ETriggerBase *)phys->m_firstWatcher;
    phys->m_firstWatcher = (EPhysicsWatcher *)this;
    Init(name, m_owner->GetPhysics()->m_matrix);
}

void ETriggerMesh::Init(const char *name, const EMatrix &mat) // 0x00488230
{
    m_mesh = GetMeshManager()->LoadMesh(name, 4);
    if (!m_mesh)
        return;
    if (!m_mesh->m_model->m_collide) {
        if (!g_meshManager)
            CreateMeshManager();
        g_meshManager->Destroy(m_mesh);
        m_mesh = 0;
        return;
    }
    m_mesh->SetRotation(mat);
    m_mesh->SetPosition(*(const Vector3 *)mat.m[3]);
    m_type = 4;
    SetScene(&g_mainScene);
    SetSleeping(false);
}

ETriggerMesh::~ETriggerMesh() // 0x00488300
{
    if (m_mesh) {
        if (!g_meshManager)
            CreateMeshManager();
        g_meshManager->Destroy(m_mesh);
    }
    m_mesh = (ETriggerA8 *)0xdeadbeef;
}

void ETriggerMesh::SetPosition(const Vector3 &pos) // 0x00488360
{
    m_mesh->SetPosition(pos);
    GetSet()->Update(this);
}

void ETriggerMesh::SetRotation(const EMatrix &mat) // 0x004883a0
{
    m_mesh->SetRotation(mat);
    GetSet()->Update(this);
}

void ETriggerMesh::ParentMoved(EPhysics *phys) // 0x004883e0
{
    const EMatrix &mat = phys->m_matrix;
    m_mesh->SetPosition(*(const Vector3 *)mat.m[3]);
    m_mesh->SetRotation(mat);
    GetSet()->Update(this);
}

EAABB ETriggerMesh::GetAABB() // 0x00488430
{
    return m_mesh->GetBounds();
}

bool ETriggerMesh::CheckEntity(EEntity *ent) // 0x00488450
{
    ESphere s = GetEntitySphere(ent);
    Vector3 pt = s.center + ent->GetPhysics()->m_up * (-s.radius);
    return m_mesh->Contains(&pt, 1);
}

void ETriggerMesh::FormatName(char *buf, int cap) // 0x004887b0
{
    _snprintf(buf, cap, "Mesh Trig %s", m_mesh->GetModel()->GetName());
}

void ETriggerMesh::RequestRender() // 0x004887f0
{
    static Color cFace(1.0f, 1.0f, 1.0f, 0.3f);
    static Color cEdge(1.0f, 1.0f, 1.0f, 1.0f);
    int a = 1;
    const EMatrix &mat = m_mesh->GetWorldMatrix();
    ECollideMesh *z = m_mesh->m_model->m_collide;
    z->DebugDraw(mat, 0, cFace, 0);
    z->DebugDraw(mat, 3, cEdge, 0);
    DrawDebugLabel("Mesh Trig", *(const Vector3 *)mat.m[3]);
}

