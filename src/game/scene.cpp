// Finding what is near a place in a domain. Names are provisional.
#include <stdlib.h>
#include "engine.h"
#include "scene.h"
#include "tri_cache.h"
#include "line_query.h"

// The scenes are static objects, so what is not set here is 0.
EScene::EScene(bool disabled) // 0x0040bcf0
    : m_items(13), m_links(13), m_numCells(disabled ? 0 : NUM_CELLS), m_stamp(0), m_disabled(disabled)
{
    if (disabled)
        return;
    m_links.Expect(m_numCells);
    for (int i = 0; i < m_numCells; i++) {
        int place;
        ESceneLink *added = new (m_links, &place) ESceneLink;
        added->m_item = NO_SCENE_INDEX;
        added->m_nextOfItem = NO_SCENE_INDEX;
        added->m_previousInCell = i;
        added->m_nextInCell = i;
    }
}

void EScene::EmptyTriggers() // 0x0040be00
{
    for (int i = 0; i < (int)m_items.GetCount(); i++) {
        ESceneItem &item = m_items[i];
        if (item.m_type == ESceneItem::TRIGGER)
            item.m_trigger->RemoveAllEntities();
    }
}

void EScene::LinkTriggers() // 0x0040be70
{
    for (int i = 0; i < (int)m_items.GetCount(); i++) {
        ESceneItem &item = m_items[i];
        if (item.m_type == ESceneItem::TRIGGER)
            item.m_trigger->UpdateEntities((const EBox &)item.m_trigger->GetBox());
    }
}

void EScene::SetDomain(EDomain *domain) // 0x0040bef0
{
    m_domain = domain;
    UpdateLevelMesh(domain);
}

void EScene::UpdateLevelMesh(EDomain *domain) // 0x0040bf20
{
    ETriggerA8 *mesh = m_domain->GetLevelMesh();
    if (mesh != m_mesh) {
        if (m_mesh)
            EmptyTriCaches(m_mesh);
        m_mesh = mesh;
    }
}

void EScene::Close(int unknown) // 0x0040bf70
{
    m_domain = 0;
    m_mesh = 0;
}

void EScene::Add(EEntity *entity) // 0x0040bf90
{
    if (m_disabled)
        return;
    if (entity->m_sceneIndex != NO_SCENE_INDEX)
        return;
    int type = (entity->m_splineCollision != 0) + 1;
    int place;
    ESceneItem *added = new (m_items, &place) ESceneItem(type, entity);
    added->m_stamp = m_stamp;
    entity->m_sceneIndex = place;
    UpdateEntity(entity);
}

void EScene::Remove(EEntity *entity) // 0x0040c060
{
    if (m_disabled)
        return;
    if (entity->m_sceneIndex == NO_SCENE_INDEX)
        return;
    Unlink(entity->m_sceneIndex);
    m_items.Remove(entity->m_sceneIndex);
    entity->m_sceneIndex = NO_SCENE_INDEX;
}

void EScene::Add(ETriggerBase *trigger) // 0x0040c0c0
{
    if (m_disabled)
        return;
    if (trigger->m_sceneIndex != NO_SCENE_INDEX)
        return;
    int place;
    ESceneItem *added = new (m_items, &place) ESceneItem(ESceneItem::TRIGGER, trigger);
    added->m_stamp = m_stamp;
    trigger->m_sceneIndex = place;
    UpdateTrigger(trigger);
}

void EScene::Remove(ETriggerBase *trigger, int unknown) // 0x0040c180
{
    if (m_disabled)
        return;
    if (trigger->m_sceneIndex == NO_SCENE_INDEX)
        return;
    Unlink(trigger->m_sceneIndex);
    m_items.Remove(trigger->m_sceneIndex);
    trigger->m_sceneIndex = NO_SCENE_INDEX;
}

// Takes an item out of all its cells and returns how many there were.
int EScene::Unlink(unsigned short index) // 0x0040c1e0
{
    ESceneItem &item = m_items[index];
    int num = 0;
    while (item.m_firstLink != NO_SCENE_INDEX) {
        num++;
        unsigned short first = item.m_firstLink;
        ESceneLink &link = m_links[first];
        item.m_firstLink = link.m_nextOfItem;
        m_links[link.m_nextInCell].m_previousInCell = link.m_previousInCell;
        m_links[link.m_previousInCell].m_nextInCell = link.m_nextInCell;
        m_links.Remove(first);
    }
    return num;
}

// Puts an item into each cell that its box touches.
void EScene::Link(unsigned short index, const EBox &box) // 0x0040c2b0
{
    ESceneItem &item = m_items[index];
    ECellArray cells(GetThreadMemStack());
    GetCells(box, &cells);
    for (unsigned int i = 0; i < cells.GetCount(); i++) {
        int id;
        ESceneLink *created = new (m_links, &id) ESceneLink;
        ESceneLink &entry = *created;
        entry.m_item = index;
        entry.m_nextOfItem = item.m_firstLink;
        item.m_firstLink = id;
        unsigned short where = cells[i];
        ESceneLink &first = m_links[where];
        entry.m_nextInCell = first.m_nextInCell;
        entry.m_previousInCell = where;
        m_links[entry.m_nextInCell].m_previousInCell = id;
        first.m_nextInCell = id;
    }
}

// Call this after an entity moved.
void EScene::UpdateEntity(EEntity *entity) // 0x0040c410
{
    if (m_disabled || entity->m_sceneIndex == NO_SCENE_INDEX)
        return;
    if (!entity->GetPhysics())
        return;
    EPhysics *body = entity->m_physics;
    int removed = Unlink(entity->m_sceneIndex);
    const bool was = removed != 0;
    bool now = body->TestPhysFlag(1);
    if (!now && was && body->GetMode() == 4)
        EmptyTriCaches((EMeshEntity *)entity);
    if (!now)
        return;
    if (entity->IsSleeping())
        return;
    EAABB box = body->GetBox(0);
    Link(entity->m_sceneIndex, (const EBox &)box);
    if (now && !was && body->GetMode() == 4)
        AddToTriCaches((EMeshEntity *)entity, &box);
}

void EScene::UpdateTrigger(ETriggerBase *trigger) // 0x0040c530
{
    if (m_disabled || trigger->m_sceneIndex == NO_SCENE_INDEX)
        return;
    Unlink(trigger->m_sceneIndex);
    EAABB box = trigger->GetBox();
    Link(trigger->m_sceneIndex, (const EBox &)box);
    trigger->UpdateEntities((const EBox &)box);
}

// for qsort
static int CompareCells(const void *a, const void *b) // 0x0040c5a0
{
    if (*(const unsigned short *)a > *(const unsigned short *)b)
        return 1;
    else if (*(const unsigned short *)a < *(const unsigned short *)b)
        return -1;
    else
        return 0;
}

extern bool g_sortCells;                    // 0x00783010, provisional name

static bool GetCellsOfBox(const EBox &box, ECellArray *cells, unsigned int limit);

void EScene::GetCells(EEntity *entity, ECellArray *cells) // 0x0040c5e0
{
    if (!entity->GetPhysics() || !entity->GetPhysics()->TestPhysFlag(1))
        return;
    GetCells((const EBox &)entity->GetPhysics()->GetBox(0), cells);
}

// An item in too many cells goes into cell 0 instead, which each search looks at.
void EScene::GetCells(const EBox &box, ECellArray *cells) // 0x0040c650
{
    if (!GetCellsOfBox(box, cells, 50))
        cells->Add(0);
}

extern Vector3 g_cellOffset;                // 0x00782fe8, provisional names
extern Vector3 g_cellScale;                 // 0x00783000

// The part of space that a box is in, in whole cells.
struct ECellBox {
    ECellBox(const EBox &box) // 0x0040c860
    {
        m_min[0] = RoundToInt(g_cellScale.x * (g_cellOffset.x + box.min.x));
        m_max[0] = RoundToInt(g_cellScale.x * (g_cellOffset.x + box.max.x));
        m_min[1] = RoundToInt(g_cellScale.y * (g_cellOffset.y + box.min.y));
        m_max[1] = RoundToInt(g_cellScale.y * (g_cellOffset.y + box.max.y));
        m_min[2] = RoundToInt(g_cellScale.z * (g_cellOffset.z + box.min.z));
        m_max[2] = RoundToInt(g_cellScale.z * (g_cellOffset.z + box.max.z));
    }

    int m_min[3];                   // 0x00
    int m_max[3];                   // 0x0c
};

inline unsigned short HashCell(int x, int y, int z)
{
    unsigned int hash = (unsigned int)((z << 16) + x + y * 809) % (EScene::NUM_CELLS - 1);
    return (unsigned short)hash;
}

// Each cell of the array stands for many places. False if there are more than the limit.
static bool GetCellsOfBox(const EBox &box, ECellArray *cells, unsigned int limit) // 0x0040c690
{
    ECellBox range(box);
    unsigned int total = 1;
    for (int axis = 0; axis < 3; axis++) {
        total *= range.m_max[axis] - range.m_min[axis] + 1;
        if (total > limit)
            return false;
    }
    unsigned short *found = cells->AddMany(total);
    unsigned int count = 0;
    for (int x = range.m_min[0]; x <= range.m_max[0]; x++) {
        for (int y = range.m_min[1]; y <= range.m_max[1]; y++) {
            for (int z = range.m_min[2]; z <= range.m_max[2]; z++) {
                found[count] = HashCell(x, y, z) + 1;
                count++;
            }
        }
    }
    // Nothing in the original sets this switch. The array would keep its old length.
    if (g_sortCells) {
        qsort(found, total, sizeof(unsigned short), CompareCells);
        int last = 0;
        for (count = 0; count < total; count++) {
            if (found[last] != found[count]) {
                last++;
                found[last] = found[count];
            }
        }
        last++;
    }
    return true;
}

void EScene::GetSearchCells(ELineQuery *query, ECellArray *cells) // 0x0040c980
{
    GetSearchCells(query->GetBox(), cells);
}

// A box that is too large searches all cells.
void EScene::GetSearchCells(const EBox &box, ECellArray *cells) // 0x0040c9b0
{
    if (!GetCellsOfBox(box, cells, 1000)) {
        cells->AddMany(NUM_CELLS - 1);
        for (unsigned int i = 0; i < NUM_CELLS - 1; i++)
            (*cells)[i] = i + 1;
    }
    cells->Add(0);
}

void EScene::SetTrigger(ETriggerBase *trigger) // 0x0040ca50
{
    m_items[trigger->m_sceneIndex].m_trigger = trigger;
}

ESceneIterator::ESceneIterator(EScene *scene, const EBox &box, int type, EMemStack *stack, int stamp, bool keepStamps) // 0x0040ca80
    : m_scene(scene), m_cells(stack), m_type(type), m_keepStamps(keepStamps), m_item(NO_SCENE_INDEX)
{
    m_scene->GetSearchCells(box, &m_cells);
    Start(stamp);
}

ESceneIterator::~ESceneIterator() // 0x0040cb10
{
}

void ESceneIterator::Skip() // 0x0040cb30
{
    m_scene->m_items[m_item].m_stamp = m_stamp;
}

// Leaves an entity out of the rest of the search.
void ESceneIterator::Skip(EEntity *entity) // 0x0040cb60
{
    if (entity->GetPhysics()->GetScene() != m_scene)
        return;
    if (entity->m_sceneIndex == NO_SCENE_INDEX)
        return;
    unsigned short index = entity->m_sceneIndex;
    m_scene->m_items[index].m_stamp = m_stamp;
    if (m_item == index)
        Next();
}

// Goes on in the middle of the loops, where the last call returned.
void ESceneIterator::Next() // 0x0040cc40
{
    switch (m_state) {
    case FIRST:
        for (m_cellIndex = 0; m_cellIndex < m_cells.GetCount(); m_cellIndex++) {
            m_cell = m_cells[m_cellIndex];
            m_link = m_scene->m_links[m_cell].m_nextInCell;
            while (m_link != m_cell) {
                m_item = m_scene->m_links[m_link].m_item;
                {
                    ESceneItem &item = m_scene->m_items[m_item];
                    if (item.m_type == m_type && item.m_stamp != m_stamp) {
                        if (!m_keepStamps)
                            item.m_stamp = m_stamp;
                        m_state = INSIDE;
                        return;
                    }
                }
    case INSIDE:
                m_link = m_scene->m_links[m_link].m_nextInCell;
            }
        }
        m_state = DONE;
    case DONE:
        return;
    }
}

// Tells the triggers near an entity that it came or went.
void EScene::UpdateTriggers(EPhysics *physics, bool inside) // 0x0040cd90
{
    if (m_disabled)
        return;
    EEntity *entity = physics->m_entity;
    EAABB box = physics->GetBox(0);
    if (inside) {
        const ESphere &extent = GetEntitySphere(entity);
        ETriggerQuery query;
        query.m_entity = entity;
        query.m_start = extent.center;
        query.m_dir = Vector3(0.0f, 0.0f, 0.0f);
        query.m_length = 1.0f;
        query.m_radius = extent.radius;
        for (ESceneIterator it(this, (const EBox &)box, ESceneItem::TRIGGER, GetThreadMemStack(), -1, false); it.IsValid(); it.Next())
            it.GetItem().m_trigger->TestMove(&query, true);
    } else {
        for (ESceneIterator it(this, (const EBox &)box, ESceneItem::TRIGGER, GetThreadMemStack(), -1, false); it.IsValid(); it.Next())
            it.GetItem().m_trigger->RemoveEntity(entity);
    }
}

// The sphere that stands for an entity. For the player it is the third one of three.
ESphere GetEntitySphere(EEntity *entity) // 0x004857d0
{
    EPhysics *physics = entity->m_physics;
    if (physics->GetMode() == 2 || physics->GetMode() == 3 || physics->GetMode() == 1) {
        int i = physics->GetNumSpheres() == 3 && entity == g_game->GetPlayerControl() ? 2 : 0;
        return physics->GetWorldSphere(i);
    } else
        return ESphere(physics->GetMatrix().GetPosition(), 0.0f);
}

ESphere EPhysics::GetWorldSphere(int i) // 0x0046a200
{
    switch (m_collideType) {
    case 1:
    case 2:
    case 3: {
        const ECollideSphere &shape = m_spheres[i];
        Vector3 pos = shape.m_center;
        if (m_collideType == 3) {
            Vector3 turned = m_matrix.TransformVector(pos);
            pos = turned;
        }
        return ESphere(m_matrix.GetPosition() + pos, shape.m_radius);
    }
    default:
        return ESphere(m_matrix.GetPosition(), 0.1f);
    }
}

// The navigation data of the first mesh that has triangles to hit, or the one of the level.
EMeshNode80 *ELevel::GetNavigation() // 0x0047c3f0
{
    if (GetMeshAnims()->HasNoChildren())
        return m_navigation;
    EMeshAnimManager *manager = (EMeshAnimManager *)ListData(GetMeshAnims()->GetChildren());
    EListNode *node = manager->GetMeshes();
    ETriggerA8 *found = 0;
    while (node) {
        ETriggerA8 *mesh = (ETriggerA8 *)ListNext(node);
        if (mesh->m_94_0 && mesh->m_model->m_collide)
            return mesh->m_34;
    }
    return m_navigation;
}
