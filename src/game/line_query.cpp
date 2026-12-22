// Preparing a question to the level about what a line hits. Names are provisional.
#include "engine.h"
#include "classes.h"
#include "line_query.h"
#include "scene.h"
#include "tri_cache.h"

ELineQuery::ELineQuery(EEntity *entity) // 0x004156d0
    : m_entity(entity), m_ignore(0), m_from(0.0f, 0.0f, 0.0f), m_to(0.0f, 0.0f, 0.0f),
      m_direction(0.0f, 0.0f, 0.0f), m_fraction(1.0f), m_flags(1), m_triCache(0), m_shape(SPHERE), m_radius(0.0f),
      m_numSpheres(0), m_7c(0), m_sphereHit(0), m_triangle(0), m_mesh(0), m_90(0.0f, 0.0f, 0.0f), m_hit(0), m_ac(0)
{
    if (m_entity)
        SetEntity(m_entity, 0);
}

// Copies the shape of an entity. The matrix, if there is one, replaces the one of the entity.
ELineQuery *ELineQuery::SetEntity(EEntity *entity, const EMatrix *matrix) // 0x004119a0
{
    m_entity = entity;
    if (!m_entity)
        return this;
    EPhysics *physics = entity->m_physics;
    if (physics->TestPhysFlag(0x1000000))
        m_flags |= 0x10000000;
    if (physics->TestPhysFlag(0x2000000))
        m_flags |= 0x20000000;
    if (physics->TestPhysFlag(0x4000000))
        m_flags |= 0x40000000;
    if (physics->TestPhysFlag(0x8000000))
        m_flags |= 0x80000000;
    m_shape = physics->m_collideType;
    switch (m_shape) {
    case SPHERE:
        m_numSpheres = 0;
        m_radius = physics->GetCollideSphere(0).m_radius;
        break;
    case SPHERES: {
        m_numSpheres = physics->GetNumSpheres();
        int i = 0;
        for (i = 0; i < m_numSpheres; i++)
            m_spheres[i].Set(physics->m_spheres[i]);
        if (i == 0) {
            m_shape = SPHERE;
            m_radius = 0.0f;
        }
        break;
    }
    case ROTATED_SPHERES: {
        const EMatrix *source = matrix ? matrix : &entity->GetPhysics()->GetMatrix();
        const EMatrix &world = *source;
        m_shape = SPHERES;
        m_numSpheres = physics->GetNumSpheres();
        int n = 0;
        for (n = 0; n < m_numSpheres; n++) {
            m_spheres[n].Set(physics->m_spheres[n]);
            Vector3 center = world.TransformVector(m_spheres[n].m_center);
            m_spheres[n].m_center = center;
        }
        if (n == 0) {
            m_shape = SPHERE;
            m_radius = 0.0f;
        }
        break;
    }
    }
    m_ignore = physics->m_ignoreEntity;
    return this;
}

// The box around the shape in all places that it passes.
EBox ELineQuery::GetBox() // 0x00412440
{
    switch (m_shape) {
    case SPHERE: {
        EBox box(&m_from, 1);
        box.Include(m_to);
        return box.Expanded(m_radius);
    }
    case SPHERES: {
        EBox box(*(ESphere *)&m_spheres[0]);
        for (int i = 1; i < m_numSpheres; i++)
            box.Include(*(ESphere *)&m_spheres[i]);
        box.min += m_from.Min(m_to);
        box.max += m_from.Max(m_to);
        return box;
    }
    default:
        return EBox();
    }
}

// True for the entities that this question is not about.
bool ELineQuery::ShouldSkip(EEntity *entity) // 0x00411ea0
{
    EPhysics *physics = entity->m_physics;
    if (!physics->TestPhysFlag(1) || physics->TestPhysFlag(0x2000))
        return true;
    if (!entity->HasFlag(1))
        return true;
    if (entity->IsSleeping())
        return true;
    if (!(m_flags & LEVEL) && physics->m_collideType == 4)
        return true;
    if ((m_flags & TOUCHED_CACHED) && physics->m_collideType == 4 && !physics->TestPhysFlag(0x400))
        return true;
    if ((m_flags & NO_CHARACTERS) && (physics->m_collideType == SPHERES || physics->m_collideType == ROTATED_SPHERES || physics->m_collideType == SPHERE))
        return true;
    if ((m_flags & NO_ENTITY_FLAG_2) && entity->HasFlag(2))
        return true;
    if ((m_flags & NO_CLASS_6) && entity->IsType(6, true))
        return true;
    if (entity == m_ignore || entity == m_entity)
        return true;
    if (m_entity && physics->GetGroundEntity() == m_entity)
        return true;
    if (entity->GetPhysics()->GetPhysFlags() & (m_flags & 0xf0000000))
        return true;
    if (m_entity) {
        // Parts of the same object do not hit each other.
        EPhysics *mine = m_entity->m_physics;
        EPhysics *parent;
        while ((parent = mine->GetParent()) != 0)
            mine = parent;
        EPhysics *theirs = physics;
        while ((parent = theirs->GetParent()) != 0)
            theirs = parent;
        if (mine == theirs)
            return true;
        if (entity->GetPhysics()->GetIgnoreEntity() == m_entity)
            return true;
        // The shift goes the wrong way, so this is never true (OB-026).
        unsigned int groups = entity->GetPhysics()->GetPhysFlags() & 0xf000000;
        unsigned int skipped = (m_entity->GetPhysics()->GetPhysFlags() & 0xf0000000) << 4;
        if (groups & skipped)
            return true;
    }
    return false;
}

// True if the line hits something. The query then says what and where.
bool EScene::TestLine(ELineQuery *query) // 0x0040db70
{
    if (m_disabled)
        return false;
    if (!query->m_triCache && query->m_entity)
        query->m_triCache = query->m_entity->GetPhysics()->GetTriCache(false);
    if (query->m_from == query->m_to && !(query->m_flags & ELineQuery::EVEN_WITHOUT_LENGTH))
        return false;

    int level;
    int cached = 0;
    int entities;
    switch (query->m_shape) {
    case ELineQuery::SPHERES: {
        unsigned int flags = query->m_flags;
        if (query->m_triCache) {
            bool touched;
            cached = TestSpheresCached(query, query->m_triCache, &touched);
            if (touched)
                query->m_flags |= ELineQuery::TOUCHED_CACHED;
        }
        level = TestSpheresLevel(query);
        entities = TestSpheresEntities(query);
        query->m_flags = flags;
        return cached == ELineQuery::HIT || level == ELineQuery::HIT || entities == ELineQuery::HIT;
    }
    case ELineQuery::SPHERE: {
        unsigned int flags = query->m_flags;
        if (query->m_triCache) {
            bool touched;
            cached = TestSphereCached(query, query->m_triCache, &touched);
            if (touched)
                query->m_flags |= ELineQuery::TOUCHED_CACHED;
        }
        level = TestSphereLevel(query);
        entities = TestSphereEntities(query);
        query->m_flags = flags;
        return cached == ELineQuery::HIT || level == ELineQuery::HIT || entities == ELineQuery::HIT;
    }
    default:
        break;
    }

    // An entity without a shape stops moving. Both tests look at the same flag, as in the original.
    if (query->m_entity) {
        if (query->m_entity->GetPhysics()->TestPhysFlag(2))
            query->m_entity->GetPhysics()->SetMode(2, false);
        if (query->m_entity->GetPhysics()->TestPhysFlag(2))
            query->m_entity->GetPhysics()->SetMode(8, false);
    }
    return false;
}

bool EScene::TestSphere(const Vector3 &from, const Vector3 &to, ELineQuery *query, EEntity *entity, float radius) // 0x0040da10
{
    query->m_entity = entity;
    query->m_radius = radius;
    query->m_shape = ELineQuery::SPHERE;
    query->SetLine(from, to);
    return TestLine(query);
}

bool EDomain::TestLine(ELineQuery *query) // 0x0041fe50
{
    return m_scene->TestLine(query);
}

bool EDomain::TestSphere(const Vector3 &from, const Vector3 &to, ELineQuery *query, EEntity *entity, float radius) // 0x0041fe70
{
    return m_scene->TestSphere(from, to, query, entity, radius);
}

static int g_numEntitiesSkipped;            // 0x00782f6c, provisional names
static int g_numEntitiesTested;             // 0x00782f70

int EScene::TestSphereEntities(ELineQuery *query) // 0x0040e5d0
{
    if (query->m_flags & ELineQuery::NO_ENTITIES)
        return ELineQuery::NOT_TESTED;
    if (!(query->m_flags & ELineQuery::LEVEL) && (query->m_flags & ELineQuery::NO_CHARACTERS))
        return ELineQuery::NOT_TESTED;
    int result = ELineQuery::MISSED;
    EBox bounds = query->GetBox();
    ESceneIterator it(this, bounds, ESceneItem::ENTITY, GetThreadMemStack(), -1, false);
    for (; it.IsValid(); it.Next()) {
        if (query->ShouldSkip(it.GetItem().GetEntity()))
            g_numEntitiesSkipped++;
        else {
            g_numEntitiesTested++;
            if (it.GetItem().m_entity->TestLine(query))
                result = ELineQuery::HIT;
        }
    }
    return result;
}

int EScene::TestSpheresEntities(ELineQuery *query) // 0x0040e160
{
    if (query->m_flags & ELineQuery::NO_ENTITIES)
        return ELineQuery::NOT_TESTED;
    if (!(query->m_flags & ELineQuery::LEVEL) && (query->m_flags & ELineQuery::NO_CHARACTERS))
        return ELineQuery::NOT_TESTED;
    EBox box = query->GetBox();
    ESceneIterator it(this, box, ESceneItem::ENTITY, GetThreadMemStack(), -1, false);
    TStackArray<EEntity *> entities(GetThreadMemStack());
    for (; it.IsValid(); it.Next()) {
        if (query->ShouldSkip(it.GetItem().GetEntity()))
            g_numEntitiesSkipped++;
        else {
            g_numEntitiesTested++;
            entities.Add(it.GetItem().m_entity);
        }
    }
    ELineQuery copy = *query;
    int hit = -1;
    for (int i = 0; i < copy.m_numSpheres; i++) {
        copy.UseSphere(i);
        int result = ELineQuery::MISSED;
        for (TStackArrayIterator<EEntity *> entity(entities); entity.IsValid(); entity.Next()) {
            if (entity.Get()->TestLine(&copy))
                result = ELineQuery::HIT;
        }
        if (result == ELineQuery::HIT)
            hit = i;
        copy.DropSphere(i);
    }
    if (hit == -1)
        return ELineQuery::MISSED;
    else {
        copy.m_shape = query->m_shape;
        *query = copy;
        query->m_sphereHit = hit;
        return ELineQuery::HIT;
    }
}

int EScene::TestSpheresLevel(ELineQuery *query) // 0x0040e720
{
    if (!(query->m_flags & 7))
        return ELineQuery::NOT_TESTED;
    if (query->m_flags & ELineQuery::TOUCHED_CACHED)
        return ELineQuery::NOT_TESTED;
    ELineQuery copy = *query;
    int hit = -1;
    for (int i = 0; i < copy.m_numSpheres; i++) {
        copy.UseSphere(i);
        int result = TestSphereLevel(&copy);
        if (result == ELineQuery::HIT)
            hit = i;
        else if (result == ELineQuery::NOT_TESTED)
            return ELineQuery::NOT_TESTED;
        copy.DropSphere(i);
    }
    if (hit == -1)
        return ELineQuery::MISSED;
    else {
        copy.m_shape = query->m_shape;
        *query = copy;
        query->m_sphereHit = hit;
        return ELineQuery::HIT;
    }
}

int g_numLevelTests;                        // 0x00782f74, provisional name

int EScene::TestSphereLevel(ELineQuery *query) // 0x0040e840
{
    if (!(query->m_flags & 7))
        return ELineQuery::NOT_TESTED;
    if (query->m_flags & ELineQuery::TOUCHED_CACHED)
        return ELineQuery::NOT_TESTED;
    int result = ELineQuery::MISSED;
    g_numLevelTests++;
    if (m_mesh && m_mesh->TestLine(query)) {
        query->m_hit = g_game->GetGameScript();
        result = ELineQuery::HIT;
    }
    return result;
}

// Adds what the line hits in the level to a list that is sorted by distance.
ELineHit *EScene::AddLevelHit(ELineQuery *query, ELineHit *hits) // 0x0040ec80
{
    if (m_mesh) {
        ELineHit *hit = m_mesh->FindHit(query, 0);
        if (hit) {
            if (!hit->m_hit)
                hit->m_hit = g_game->GetGameScript();
            ELineHit **link = &hits;
            while (true) {
                if (!*link || (*link)->m_distance > hit->m_distance) {
                    hit->m_next = *link;
                    *link = hit;
                    break;
                } else
                    link = &(*link)->m_next;
            }
        }
    }
    return hits;
}

// The same as TestSpheresLevel, but with the triangles near the entity. "complete" says whether
// these were enough.
int EScene::TestSpheresCached(ELineQuery *query, ETriCache *cache, bool *complete) // 0x00410200
{
    *complete = false;
    if (!g_game->m_useTriCaches)
        return ELineQuery::NOT_TESTED;
    if (!(query->m_flags & ELineQuery::LEVEL))
        return ELineQuery::NOT_TESTED;
    if (cache->m_sphere.radius == 0.0)
        return ELineQuery::NOT_TESTED;
    ELineQuery copy = *query;
    int hit = -1;
    *complete = true;
    for (int i = 0; i < query->m_numSpheres; i++) {
        copy.UseSphere(i);
        bool one;
        int result = TestSphereCached(&copy, cache, &one);
        *complete = *complete && one;
        if (result == ELineQuery::HIT)
            hit = i;
        else if (result == ELineQuery::NOT_TESTED)
            return ELineQuery::NOT_TESTED;
        copy.DropSphere(i);
    }
    if (hit == -1)
        return ELineQuery::MISSED;
    else {
        copy.m_shape = query->m_shape;
        *query = copy;
        query->m_sphereHit = hit;
        return ELineQuery::HIT;
    }
}

void ELineQuery::Transform(const EMatrix &matrix, bool withHit) // 0x00411d10
{
    m_from = ((EMatrix &)matrix).TransformPoint(m_from);
    m_to = ((EMatrix &)matrix).TransformPoint(m_to);
    m_direction = m_to - m_from;
    m_length = m_direction.Normalize();
    if (withHit) {
        m_90 = matrix.TransformVector(m_90).Normalized();
        (Vector3 &)m_9c = matrix.TransformVector(m_9c).Normalized();
        *(EPlane *)&m_normal = matrix.TransformPlane(*(EPlane *)&m_normal);
    }
}

ETriggerA8 *ELineQuery::GetMesh() // 0x00412210
{
    return m_mesh;
}

// The triangle that was hit, in the world.
ETriangle ELineQuery::GetTriangle() // 0x00412270
{
    ETriggerA8 *mesh = GetMesh();
    if (mesh->WorldMatrixIsIdentity())
        return mesh->m_model->m_collide->GetTriangle(m_triangle);
    else {
        EMatrix &matrix = (EMatrix &)mesh->GetWorldMatrix();
        ETriangle triangle = mesh->m_model->m_collide->GetTriangle(m_triangle);
        return ETriangle(TransformPoint(matrix, triangle.v[0]), TransformPoint(matrix, triangle.v[1]), TransformPoint(matrix, triangle.v[2]));
    }
}

void ELineHit::Transform(const EMatrix &matrix) // 0x00411960
{
    (Vector3 &)m_18 = TransformVector(matrix, m_18);
}

inline void *operator new(size_t size, EMemStack *stack, unsigned int align) { return stack->Alloc(size, align); }

// Moves the line into the space of the mesh and tests it. Makes a hit if there is none to fill in.
ELineHit *ETriggerA8::FindHit(ELineQuery *query, ELineHit *hit) // 0x004391d0
{
    if (!m_model->m_collide)
        return 0;
    Vector3 to = query->m_to;
    float fLength = query->m_length;
    ELineQuery local(0);
    ELineQuery *myTest = query;
    bool myIsMoved = false;
    if (!WorldMatrixIsIdentity()) {
        local = *query;
        myTest = &local;
        myTest->Transform(GetInverseWorldMatrix(), false);
        myIsMoved = true;
    }
    if (myTest->m_from == myTest->m_to && !(myTest->m_flags & ELineQuery::EVEN_WITHOUT_LENGTH))
        return 0;
    switch (query->m_shape) {
    case ELineQuery::SPHERE:
        if (m_model->m_collide->TestLine(myTest))
            goto found;
        else
            return 0;
    case ELineQuery::SPHERES: {
        Vector3 oldFrom = query->m_from;
        Vector3 oldTo = query->m_to;
        for (int i = 0; i < query->m_numSpheres; i++) {
            query->UseSphere(i);        // the original does not give the sphere to "test" if that is the copy
            if (query->m_length == 0.0 && !(myTest->m_flags & ELineQuery::EVEN_WITHOUT_LENGTH))
                continue;
            bool isHit = m_model->m_collide->TestLine(myTest);
            query->m_from = oldFrom;
            query->m_to = oldTo;
            query->m_shape = ELineQuery::SPHERES;
            if (isHit) {
                query->m_sphereHit = i;
                goto found;
            }
        }
        return 0;
    }
    default:
        return 0;
    }
found:
    if (!hit)
        hit = new (GetThreadMemStack(), 0) ELineHit;
    hit->Set(myTest, fLength);
    if (myIsMoved)
        hit->Transform(GetWorldMatrix());
    else {
        query->m_to = to;
        query->m_length = fLength;
    }
    return hit;
}
