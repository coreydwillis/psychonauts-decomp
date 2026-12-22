// Volumes that tell scripts when something enters or leaves them.
#include <stdio.h>
#include "engine.h"
#include "classes.h"
#include "font.h"
#include "debug_draw.h"
#include "handle_array.h"
#include "line_query.h"
#include "mem_stack.h"
#include "mesh_manager.h"
#include "scene.h"
#include "sprites.h"
#include "tri_cache.h"
#include "trigger_volume.h"

void SendScriptMessage(EScriptObject *to, const char *msg, EScriptObject *from, int delay, const char *fmt, ...);

extern const char *g_enteredMessage;    // 0x0077eeb0, "EnteredTriggerVolume"
extern const char *g_exitedMessage;     // 0x0077eeb4, "ExitedTriggerVolume"

static THandleArray<ETriggerBase *> s_triggers(0x15);   // 0x00786bc8

ETriggerBase *LookupTrigger(unsigned int handle) // 0x00485300
{
    if (s_triggers.IsUsed(handle))
        return s_triggers.GetValue(handle);
    else
        return 0;
}

void DeleteMeshTriggers() // 0x00485340
{
    for (THandleArrayIterator<ETriggerBase *> it(s_triggers); it.IsValid(); ++it) {
        if (it.Get()->GetType() == ETriggerBase::MESH) {
            delete it.Get();
            it.Get() = 0;
        }
    }
}

void DeleteTriggers() // 0x00485400
{
    for (THandleArrayIterator<ETriggerBase *> it(s_triggers); it.IsValid(); ++it) {
        if (!it.Get())
            continue;
        delete it.Get();
        it.Get() = 0;
    }
    s_triggers.RemoveAll();
}

void RemoveDeletedFromTriggers() // 0x004854e0
{
    for (THandleArrayIterator<ETriggerBase *> it(s_triggers); it.IsValid(); ++it)
        it.Get()->RemoveDeleted();
}

ETriggerBase::ETriggerBase() // 0x00485550
    : m_owner(0), m_nextOfOwner(0), m_sceneIndex(0xffff), m_off(1), m_listeners(0x15, false), m_type(0), m_handle(-1), m_scene(0)
{
    unsigned int handle;
    new (s_triggers, &handle) THandleSlot<ETriggerBase *>;
    m_handle = handle;
    ETriggerBase **value = &s_triggers.GetValue(m_handle);
    *value = this;
}

void ETriggerBase::RemoveAllEntities() // 0x00485610
{
}

void ETriggerBase::UpdateEntities(const EBox &box) // 0x00485620
{
}

ETriggerBase::~ETriggerBase() // 0x00485660
{
    if (m_owner) {
        EPhysics *body = m_owner->m_physics;
        ETriggerBase **place;
        for (place = &body->m_triggers; *place; place = &(*place)->m_nextOfOwner) {
            if (*place == this)
                break;
        }
        *place = m_nextOfOwner;
        m_nextOfOwner = 0;
    }
    s_triggers.Free(m_handle);
    SetScene(0);
}

void ETriggerBase::SetSceneOf(const ETriggerBase *other) // 0x00485700
{
    SetScene(other->m_scene);
}

void ETriggerBase::RemoveDeleted() // 0x00485720
{
    for (TArrayIterator<EScriptObject *> it(m_listeners); it.IsValid(); it.Next()) {
        if (it.Get()->IsPendingKill()) {
            it.Remove();
            it.Previous();
        }
    }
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

void ETriggerBase::GetDescription(char *text, int size) // 0x004857a0
{
    _snprintf(text, size, "generic trigger");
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
    if (!m_listeners.GetCount())
        m_scene->UpdateTrigger(this);
    m_listeners.Add(listener);
    return true;
}

// Takes the trigger out of its scene, or puts it back.
void ETriggerBase::SetOff(bool off) // 0x00485a40
{
    if (off == (m_off != 0)) {
        return;
    } else {
        m_off = off;
        if (!m_scene)
            return;
        if (m_off)
            m_scene->Remove(this, -1);
        else
            m_scene->Add(this);
    }
}

void ETriggerBase::SetScene(EScene *scene) // 0x004859f0
{
    if (m_scene == scene)
        return;
    bool off = m_off != 0;
    SetOff(true);
    m_scene = scene;
    SetOff(off);
}

// Writes the names of the listeners below the text.
void ETriggerBase::DrawListeners(const char *text, const Vector3 &position) // 0x00485ab0
{
    EFont *face = (EFont *)g_game->m_fonts.GetFromBack(2)->GetData();
    float lineHeight = 20.0f;
    float total = m_listeners.GetCount();
    Vector2 offset(0.0f, lineHeight * -total * 0.5);
    face->DrawTextAt(position, text, 0.5f, 4000.0f, g_white, offset, 1);
    int numLines = 1;
    for (TArrayIterator<EScriptObject *> it(m_listeners); it.IsValid(); it.Next()) {
        Vector2 place = offset;
        place.y += numLines * lineHeight;
        if (!it.Get()->IsPendingKill())
            face->DrawTextAt(position, it.Get()->GetName(), 0.5f, 4000.0f, g_white, place, 1);
        numLines++;
    }
}

ETriggerWithContents::ETriggerWithContents() : m_entities(0x15, false) // 0x00485c20
{
}

bool ETriggerWithContents::AddListener(EScriptObject *listener) // 0x00485cc0
{
    bool added = ETriggerBase::AddListener(listener);
    if (added) {
        for (TArrayIterator<EEntity *> it(m_entities); it.IsValid(); it.Next())
            NotifyOne(listener, g_enteredMessage, it.Get());
    }
    return added;
}

const char *ETriggerWithContents::GetName() // 0x00485c70
{
    return 0;
}

bool ETriggerWithContents::ContainsEntity(EEntity *entity) // 0x00485d50
{
    for (TArrayIterator<EEntity *> it(m_entities); it.IsValid(); it.Next()) {
        if (entity == it.Get())
            return true;
    }
    return false;
}

void ETriggerWithContents::RemoveEntity(EEntity *ent) // 0x00485c50
{
    RemoveEntity(ent, 0);
}

void ETriggerWithContents::RemoveAllEntities() // 0x00485db0
{
    while (m_entities.GetCount())
        RemoveEntity(m_entities[0], 0);
}

void ETriggerWithContents::AddEntity(EEntity *ent, Vector3 *position) // 0x00486200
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

void ETriggerWithContents::RemoveDeleted() // 0x00486170
{
    ETriggerBase::RemoveDeleted();
    for (TArrayIterator<EEntity *> it(m_entities); it.IsValid(); it.Next()) {
        if (it.Get()->IsDeleted()) {
            it.Remove();
            it.Previous();
        }
    }
}

void ETriggerWithContents::RemoveEntity(EEntity *ent, Vector3 *position) // 0x004862d0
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
void ETriggerWithContents::Notify(const char *message, EEntity *ent, Vector3 *position) // 0x00486360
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

// Compares the entities in the box with those that were inside.
void ETriggerWithContents::UpdateEntities(const EBox &box) // 0x00485df0
{
    ESceneIterator it(GetScene(), box, ESceneItem::ENTITY, GetThreadMemStack(), -1, false);
    TStackArray<EEntity *> inside(GetThreadMemStack());
    for (; it.IsValid(); it.Next()) {
        EEntity *ent = it.GetItem().m_entity;
        if (!ent->GetPhysics()->TestPhysFlag(0x80))
            continue;
        if (ContainsNow(ent))
            inside.Add(ent);
    }
    for (TArrayIterator<EEntity *> each(m_entities); each.IsValid(); each.Next()) {
        bool still = false;
        for (TStackArrayIterator<EEntity *> now(inside); now.IsValid(); now.Next()) {
            if (each.Get() == now.Get()) {
                now.Get() = 0;
                still = true;
                break;
            }
        }
        if (!still) {
            Notify(g_exitedMessage, each.Get(), 0);
            each.Remove();
            each.Previous();
        }
    }
    for (TStackArrayIterator<EEntity *> added(inside); added.IsValid(); added.Next()) {
        if (added.Get()) {
            m_entities[m_entities.AddNew()] = added.Get();
            Notify(g_enteredMessage, added.Get(), 0);
        }
    }
}

void ETriggerWithContents::NotifyOne(EScriptObject *listener, const char *message, EEntity *entity) // 0x004864c0
{
    const char *name = GetName();
    const char *format = "SH";
    if (!name) {
        name = (const char *)m_handle;
        format = "HH";
    }
    EScriptObject *sender = entity ? entity->GetScriptObject() : 0;
    SendScriptMessage(listener, message, sender, 0, format, name, GetHandle());
}

EOBBShape::EOBBShape() : m_name(0), m_isPlane(0) // 0x00486550
{
}

EOBBShape::~EOBBShape() // 0x004865b0
{
    SetName(0);
}

void EOBBShape::SetName(const char *name) // 0x004865d0
{
    if (m_name) {
        FreeFileName(m_name, 0x15, 1);
        m_name = 0;
    }
    if (name)
        m_name = (char *)CopyFileName(name, 0x15);
}

EOBBShape &EOBBShape::operator=(const EOBBShape &other) // 0x00486620
{
    SetName(other.GetName());
    m_plane = other.m_plane;
    m_isPlane = other.m_isPlane;
    m_box = other.m_box;
    return *this;
}

ETriggerOBB::ETriggerOBB() : m_mesh(0) // 0x004866c0
{
    m_worldToLocal = g_identityMatrix;
    m_pointCheck = false;
    m_ownsShape = false;
    m_type = OBB;
}

ETriggerOBB::~ETriggerOBB() // 0x004867b0
{
    if (m_ownsShape)
        delete m_shape;
}

void ETriggerOBB::OnOwnerMove(EPhysics *physics) // 0x00486740
{
}

const char *ETriggerOBB::GetName() // 0x00486750
{
    return m_shape->GetName();
}

void ETriggerOBB::Copy(ETriggerA8 *mesh, const ETriggerOBB *other) // 0x00486830
{
    m_mesh = mesh;
    m_worldToLocal = other->m_worldToLocal;
    if (other->m_ownsShape) {
        m_ownsShape = true;
        m_shape = new EOBBShape;
        *m_shape = *other->m_shape;
    } else {
        m_shape = other->m_shape;
    }
    m_pointCheck = other->m_pointCheck;
    SetSceneOf(other);
}

void ETriggerOBB::SetName(const char *name) // 0x00486d40
{
    m_shape->SetName(name);
}

const char *ETriggerOBB::GetOwnerName() // 0x00486d60
{
    if (!m_mesh)
        return "None";
    EMeshEntity *entity = m_mesh->GetRoot()->m_entity;
    if (entity)
        return entity->GetName();
    return m_mesh->GetDomain()->GetName();
}

EAABB ETriggerOBB::GetBox() // 0x00486de0
{
    return ((const EAABB *)&m_shape->m_box)->Transform(GetLocalToWorld());
}

EMatrix ETriggerOBB::GetLocalToWorld() // 0x00486e20
{
    if (m_mesh)
        return Combine(m_mesh->GetWorldMatrix(), m_worldToLocal.RigidInverse());
    else
        return m_worldToLocal.RigidInverse();
}

bool ETriggerOBB::ContainsNow(EEntity *entity) // 0x00486ec0
{
    ESphere sphere = GetEntitySphere(entity);
    if (m_shape->m_isPlane)
        return false;
    Vector3 center = GetWorldToLocal().TransformPoint(sphere.center);
    float radius = sphere.radius;
    ESphere local(center, radius);
    if (m_pointCheck)
        local.radius = 0.0f;
    return SphereTouchesBox(local, *(const EAABB *)&m_shape->m_box);
}

inline bool LineHitsBox(const ELineSegment &line, const EBox &box, float &t)
{
    Vector3 dir = line.to - line.from;
    float leave;
    return ClipLineToBox(line.from, dir, 1.0f, box, t, leave);
}

// The move is tested in the space of the box.
void ETriggerOBB::TestMove(ETriggerQuery *query, bool atEnd) // 0x00487000
{
    if (!m_listeners.GetCount())
        return;
    EMatrix toLocal = GetWorldToLocal();
    if (m_shape->m_isPlane) {
        if (atEnd)
            return;
        Vector3 feet(0.0f, -query->m_radius, 0.0f);
        ELineSegment line(TransformPoint(toLocal, query->m_start + feet), TransformPoint(toLocal, query->m_start + feet + query->m_dir));
        float distance;
        bool forward;
        IntersectPlane((const EBox &)line, m_shape->m_plane, distance, forward);
        if (distance < 0.0 || distance >= query->m_length)
            return;
        Vector3 point = line.GetPoint(distance);
        if (!BoxContains(point, m_shape->m_box))
            return;
        NotifyCrossed(query->m_entity, forward, query->m_start + query->m_dir * distance);
    } else if (atEnd) {
        float radius = m_pointCheck ? 0.0f : query->m_radius;
        Vector3 end = TransformPoint(toLocal, query->m_start + query->m_dir * query->m_length);
        bool inside;
        if (radius != 0.0)
            inside = SphereTouchesBox(ESphere(end, radius), *(const EAABB *)&m_shape->m_box);
        else
            inside = BoxContains(end, m_shape->m_box);
        if (inside)
            AddEntity(query->m_entity, 0);
        else
            RemoveEntity(query->m_entity, 0);
    } else {
        float radius = m_pointCheck ? 0.0f : query->m_radius;
        ELineSegment line(TransformPoint(toLocal, query->m_start + query->m_dir), TransformPoint(toLocal, query->m_start));
        float t = 1.0f;
        bool hit;
        if (radius > 0.0)
            hit = SweptSphereHitsBox((const EBox &)line, radius, m_shape->m_box, t);
        else
            hit = LineHitsBox(line, m_shape->m_box, t);
        bool inside = hit;
        bool staysInside = t == 0.0 ? true : false;
        if (inside)
            AddEntity(query->m_entity, 0);
        if (!staysInside)
            RemoveEntity(query->m_entity, 0);
    }
}

void ETriggerOBB::GetDescription(char *text, int size) // 0x004875e0
{
    _snprintf(text, size, "%s/%s", GetName(), GetOwnerName());
}

// Not matched yet: one pair of instructions is in another order.
void ETriggerOBB::Draw() // 0x00487620
{
    EMatrix toWorld = GetLocalToWorld();
    if (m_shape->m_isPlane) {
        Color color(1.0f, 1.0f, 0.0f, 1.0f);
        Vector3 center = ((const EAABB &)m_shape->m_box).GetCenter();
        Vector3 extent = ((const EAABB &)m_shape->m_box).GetExtent();
        extent -= Dot(extent, m_shape->m_plane.normal) * m_shape->m_plane.normal;
        EBox box(center + extent, center - extent);
        Vector3 end = TransformPoint(toWorld, center + m_shape->m_plane.normal * 100.0f);
        Vector3 start = TransformPoint(toWorld, center);
        g_game->m_debugDraw->DrawEdge(start, end, color, 0);
        g_game->m_debugDraw->DrawBox(box, &toWorld, &color, 0);
    } else {
        Color color(0.3f, 1.0f, 0.0f, 1.0f);
        if (!m_pointCheck)
            color.b = 0.7f;
        g_game->m_debugDraw->DrawBox(m_shape->m_box, &toWorld, &color, 0);
    }
    DrawListeners(GetName(), TransformPoint(toWorld, m_shape->m_box.min));
}

void ETriggerOBB::SetBox(const EBox &box) // 0x004879a0
{
    if (!m_ownsShape) {
        EOBBShape *shared = m_shape;
        m_shape = new EOBBShape;
        *m_shape = *shared;
        m_ownsShape = true;
    }
    m_shape->m_box = box;
    GetScene()->UpdateTrigger(this);
}

// Tells the listeners that an entity went through a trigger that is a plane.
void ETriggerOBB::NotifyCrossed(EEntity *entity, bool forward, const Vector3 &position) // 0x00487a70
{
    EScriptObject *sender = entity ? entity->GetScriptObject() : 0;
    for (TArrayIterator<EScriptObject *> it(m_listeners); it.IsValid(); it.Next()) {
        EScriptObject *listener = it.Get();
        SendScriptMessage(listener, "CrossedTriggerPlane", sender, 0, "SiHfff", m_shape->GetName(), forward, GetHandle(),
                          position.x, position.y, position.z);
    }
}

ETriggerSphere::ETriggerSphere(const ESphere &sphere, EEntity *owner) : m_center(0.0f, 0.0f, 0.0f) // 0x00487b60
{
    m_owner = owner;
    m_center = sphere.center;
    if (m_owner) {
        EPhysics *physics = m_owner->m_physics;
        Vector3 world = physics->m_matrix.TransformPoint(m_center);
        m_world.center = world;
        m_nextOfOwner = physics->m_triggers;
        physics->m_triggers = this;
    } else {
        m_world.center = m_center;
    }
    m_world.radius = sphere.radius;
    m_type = SPHERE;
    SetScene(&g_noScene);
    SetOff(false);
}

// The center is kept relative to the owner, with a world copy.
void ETriggerSphere::SetSphere(const ESphere &sphere) // 0x00487cd0
{
    m_center = sphere.center;
    if (m_owner) {
        Vector3 world = m_owner->GetPhysics()->m_matrix.TransformPoint(m_center);
        m_world.center = world;
    } else {
        m_world.center = m_center;
    }
    m_world.radius = sphere.radius;
    GetScene()->UpdateTrigger(this);
}

void ETriggerSphere::OnOwnerMove(EPhysics *physics) // 0x00487d80
{
    Vector3 world = physics->m_matrix.TransformPoint(m_center);
    m_world.center = world;
    GetScene()->UpdateTrigger(this);
}

void ETriggerSphere::Draw() // 0x00487de0
{
    static Color color = Color(238.0f, 172.0f, 123.0f, 255.0f) * (1.0f / 255.0f);
    g_debugDraw->DrawSphere(m_world, color);
    EFont *font = (EFont *)g_game->m_fonts.GetFromBack(2)->GetData();
    char buffer[40];
    GetDescription(buffer, sizeof(buffer));
    font->DrawTextAt(m_world.center, buffer, 0.3f, 2000.0f, color, g_origin, 1);
}

void ETriggerSphere::GetDescription(char *text, int size) // 0x00487ec0
{
    _snprintf(text, size, "TS:%s", m_listeners.GetCount() ? m_listeners[0]->GetName() : 0);
}

bool ETriggerSphere::ContainsNow(EEntity *entity) // 0x00487f20
{
    ESphere sphere = GetEntitySphere(entity);
    return (sphere.center - m_world.center).LengthSq() < Square(sphere.radius + m_world.radius);
}

void ETriggerSphere::TestMove(ETriggerQuery *query, bool unknown) // 0x00487f90
{
    if (!m_listeners.GetCount())
        return;
    ESphere end(query->m_start + query->m_dir * query->m_length, query->m_radius);
    bool inside = (end.center - m_world.center).LengthSq() < Square(end.radius + m_world.radius) ? true : false;
    if (inside)
        AddEntity(query->m_entity, 0);
    else
        RemoveEntity(query->m_entity, 0);
}

EAABB ETriggerSphere::GetBox() // 0x00488080
{
    return EAABB(m_world);
}

ETriggerMesh::ETriggerMesh(const char *name, const EMatrix *matrix) // 0x00488140
{
    Load(name, matrix);
}

ETriggerMesh::ETriggerMesh(const char *name, EEntity *owner) // 0x004881b0
{
    m_owner = owner;
    EPhysics *physics = m_owner->m_physics;
    m_nextOfOwner = physics->m_triggers;
    physics->m_triggers = this;
    Load(name, &m_owner->GetPhysics()->GetMatrix());
}

void ETriggerMesh::Load(const char *name, const EMatrix *matrix) // 0x00488230
{
    m_mesh = GetMeshManager()->LoadMesh(name, 4);
    if (!m_mesh)
        return;
    if (!m_mesh->m_model->m_collide) {
        GetMeshManager()->Destroy(m_mesh);
        m_mesh = 0;
        return;
    }
    m_mesh->SetAnimMatrix(*matrix);
    m_mesh->SetOffset(*(const Vector3 *)matrix->m[3]);
    m_type = MESH;
    SetScene(&g_noScene);
    SetOff(false);
}

ETriggerMesh::~ETriggerMesh() // 0x00488300
{
    if (m_mesh)
        GetMeshManager()->Destroy(m_mesh);
    m_mesh = (ETriggerA8 *)0xdeadbeef;
}

void ETriggerMesh::SetPosition(const Vector3 &position) // 0x00488360
{
    m_mesh->SetOffset(position);
    GetScene()->UpdateTrigger(this);
}

void ETriggerMesh::SetRotation(const EMatrix &matrix) // 0x004883a0
{
    m_mesh->SetAnimMatrix(matrix);
    GetScene()->UpdateTrigger(this);
}

void ETriggerMesh::OnOwnerMove(EPhysics *physics) // 0x004883e0
{
    const EMatrix &matrix = physics->m_matrix;
    m_mesh->SetOffset(*(const Vector3 *)matrix.m[3]);
    m_mesh->SetAnimMatrix(matrix);
    GetScene()->UpdateTrigger(this);
}

EAABB ETriggerMesh::GetBox() // 0x00488430
{
    return m_mesh->GetCollisionBox();
}

bool ETriggerMesh::ContainsNow(EEntity *entity) // 0x00488450
{
    ESphere sphere = GetEntitySphere(entity);
    Vector3 point = sphere.center + entity->GetPhysics()->m_up * -sphere.radius;
    return m_mesh->ContainsPoint(point, true);
}

void ETriggerMesh::GetDescription(char *text, int size) // 0x004887b0
{
    _snprintf(text, size, "Mesh Trig %s", m_mesh->GetModel()->GetName());
}

// Not matched yet: the original uses 16 bytes less of the stack.
void ETriggerMesh::TestMove(ETriggerQuery *query, bool unknown) // 0x004884c0
{
    Vector3 target = query->m_start + query->m_dir * query->m_length;
    Vector3 toFeet = query->m_entity->GetPhysics()->m_up * -query->m_radius;
    bool inside = m_mesh->ContainsPoint(target + toFeet, true);
    bool previously = false;
    for (TArrayIterator<EEntity *> it(m_entities); it.IsValid(); it.Next()) {
        if (it.Get() == query->m_entity) {
            previously = true;
            break;
        }
    }
    if (previously == inside)
        return;
    ELineQuery line(0);
    if (inside)
        line.SetLine(query->m_start + toFeet, target + toFeet);
    else
        line.SetLine(target + toFeet, query->m_start + toFeet);
    ELineHit result;
    Vector3 place;
    place.Zero();
    if (m_mesh->FindHit(&line, &result))
        place = query->m_start + query->m_dir * result.m_distance + toFeet;
    else
        place = target + toFeet;
    if (inside)
        AddEntity(query->m_entity, &place);
    else
        RemoveEntity(query->m_entity, &place);
}

void ETriggerMesh::Draw() // 0x004887f0
{
    static Color faces(1.0f, 1.0f, 1.0f, 0.3f);
    static Color lines(1.0f, 1.0f, 1.0f, 1.0f);
    int flags = 1;
    const EMatrix &toWorld = m_mesh->GetWorldMatrix();
    ECollideMesh *shape = m_mesh->m_model->m_collide;
    shape->Draw(toWorld, 0, faces, 0);
    shape->Draw(toWorld, 3, lines, 0);
    DrawListeners("Mesh Trig", *(const Vector3 *)toWorld.m[3]);
}
