// The triangle caches. All caches are in one list. Names are provisional.
#include "engine.h"
#include "scene.h"
#include "tri_cache.h"
#include "collide_mesh.h"

ETriCache *ETriCache::s_first;          // 0x00782f7c
EScene g_noScene(false);                // 0x00782f80, stands in for a missing scene
static EScene s_noDomain(true);         // 0x00782fb4, the scene without a domain

void EmptyTriCaches(EMeshEntity *entity) // 0x0040edd0
{
    EmptyTriCaches(entity->GetMesh());
}

// Adds a mesh to each cache that it has come near to.
void AddToTriCaches(EMeshEntity *entity, EAABB *box) // 0x0040edf0
{
    bool onlySome = entity->GetPhysics()->TestPhysFlag(0x400);
    ETriggerA8 *mesh = entity->m_mesh;
    for (ETriCache *cache = ETriCache::s_first; cache; cache = cache->m_next) {
        if (cache->m_sphere.radius == 0.0)
            continue;
        if (onlySome && !cache->m_allEntities)
            continue;
        if (SphereTouchesBox(cache->m_sphere, *box))
            cache->AddMesh(mesh);
    }
}

void EmptyTriCaches(ETriggerA8 *mesh) // 0x0040eea0
{
    if (!mesh->HasCollideGeometry())
        return;
    for (ETriCache *cache = ETriCache::s_first; cache; cache = cache->m_next) {
        if (cache->HasMesh(mesh))
            cache->SetSphere(ESphere(Vector3(0.0f, 0.0f, 0.0f), 0.0f));
    }
}

void EmptyTriCaches() // 0x0040ef20
{
    for (ETriCache *cache = ETriCache::s_first; cache; cache = cache->m_next)
        cache->SetSphere(ESphere(Vector3(0.0f, 0.0f, 0.0f), 0.0f));
}

ETriCache::ETriCache(float maxRadius, unsigned int triangleFlags, const char *name, EScene *scene) // 0x0040ef80
    : m_name(name), m_triangleFlags(triangleFlags), m_allEntities(false), m_maxRadius(maxRadius),
      m_sphere(Vector3(0.0f, 0.0f, 0.0f), 0.0f), m_scene(scene), m_triangles(13, false), m_sources(13, false)
{
    if (!m_scene)
        m_scene = &g_noScene;
    m_next = s_first;
    s_first = this;
}

ETriCache::~ETriCache() // 0x0040f060
{
    ETriCache **link = &s_first;
    while (*link && *link != this)
        link = &(*link)->m_next;
    *link = (*link)->m_next;
}

void ETriCache::OnDomainChange(EDomain *from, EDomain *to) // 0x0040f0d0
{
    EScene *oldScene = from ? from->m_scene : &s_noDomain;
    EScene *toScene = to ? to->m_scene : &s_noDomain;
    if (oldScene != toScene) {
        SetSphere(ESphere(Vector3(0.0f, 0.0f, 0.0f), 0.0f));
        m_scene = toScene;
    }
}

bool ETriCache::HasMesh(ETriggerA8 *mesh) // 0x0040ed30
{
    ETriggerA8 *last = 0;
    for (TArrayIterator<ETriCacheSource> it(m_sources); it.IsValid(); it.Next()) {
        if (it.Get().m_mesh != last) {
            last = it.Get().m_mesh;
            if (last->GetRoot() == mesh)
                return true;
        }
    }
    return false;
}

ETriCache *EPhysics::GetTriCache(bool create) // 0x00466a40
{
    if (create && !m_triCache)
        m_triCache = new ETriCache(300.0f, 0x400, "player", GetEntity()->GetDomain()->m_scene);
    return m_triCache;
}

// Fills the cache with the triangles in a sphere.
void ETriCache::SetSphere(const ESphere &sphere) // 0x0040ffc0
{
    if (!g_game->m_useTriCaches)
        return;
    ETriCache *self = this;
    m_sphere = sphere;
    m_triangles.SetCount(0, false);
    m_sources.SetCount(0, false);
    if (sphere.radius == 0.0)
        return;
    AddMesh(m_scene->m_domain->GetLevelMesh());
    EMemStackMark mark(GetThreadMemStack());
    ESceneIterator entities(m_scene, (const EBox &)EAABB(sphere), ESceneItem::ENTITY, GetThreadMemStack(), -1, false);
    for (; entities.IsValid(); entities.Next()) {
        EPhysics *physics = entities.GetItem().GetEntity()->m_physics;
        if (physics->m_collideType == 4 && (m_allEntities || !physics->TestPhysFlag(0x400)))
            AddMesh(((EMeshEntity *)entities.GetItem().GetEntity())->GetMesh());
    }
}

void ETriCache::AddMesh(ETriggerA8 *mesh) // 0x0040fb00
{
    if (!mesh)
        return;
    ECollideMesh *tmpCollide = mesh->m_model->m_collide;
    if (!tmpCollide)
        return;
    EMemStackMark mark(GetThreadMemStack());
    EMatrix *srcMatrix = 0;
    ESphere local;
    if (mesh->WorldMatrixIsIdentity())
        local = m_sphere;
    else {
        srcMatrix = (EMatrix *)&mesh->GetWorldMatrix();
        local.center = TransformPoint((EMatrix &)mesh->GetInverseWorldMatrix(), m_sphere.center);
        local.radius = m_sphere.radius / mesh->GetScaleCopy().x;
    }
    int *theTriangles;
    int uCount;
    tmpCollide->FindTriangles(local, GetThreadMemStack(), m_triangleFlags, &theTriangles, &uCount);
    for (int i = 0; i < uCount; i++) {
        int uNearIndex = theTriangles[i];
        ECollideTriangle *theData = &tmpCollide->m_triangles[uNearIndex];
        ETriangle newTriangle = tmpCollide->GetTriangle(uNearIndex);
        if (srcMatrix)
            newTriangle = ETriangle(TransformPoint(*srcMatrix, newTriangle.v[0]), TransformPoint(*srcMatrix, newTriangle.v[1]), TransformPoint(*srcMatrix, newTriangle.v[2]));
        ETriCacheSource *pSource = &m_sources[m_sources.AddNew()];
        pSource->m_mesh = mesh;
        pSource->m_triangle = uNearIndex;
        Vector3 newCenter = newTriangle.GetCircumcenter();
        m_triangles.Add(ESphere(newCenter + newTriangle.v[0], newCenter.Length()));
    }
    mesh = (ETriggerA8 *)0xdeadf00f;
    srcMatrix = (EMatrix *)0xdeadf00f;
}

inline float AbsCopy(float x)
{
    MakeAbs(x);
    return x;
}

// Moves the sphere to where the last positions suggest it will be needed. Nothing calls this. In
// the original, the empty branch has a jump that the compiler leaves out here.
void ETriCache::Unused40f550() // 0x0040f550
{
    EZeroVector3 rCenter;
    float half = m_maxRadius * 0.5;
    const int span = 1;
    EMatrix3 covariance = m_history.GetCovariance(span);
    float radius = Sqrt(AbsCopy(covariance.m[0]) + AbsCopy(covariance.m[4]) + AbsCopy(covariance.m[8])) * 1.5;
    (Vector3 &)rCenter = m_history.GetMean(span);
    if (radius < m_sphere.radius) {
    }
    float theDistance = (m_sphere.center - rCenter).Length();
    if (theDistance < m_sphere.radius - radius)
        return;
    if (radius < half)
        radius = half;
    else if (radius > m_maxRadius)
        radius = m_maxRadius;
    SetSphere(ESphere(rCenter, radius + 10.0));
}
