// The first member of a domain. It finds the entities and lights that are near a place: space is
// divided into cells, and each cell has a list of what is in it. Names are provisional.
#ifndef PSY_SCENE_H
#define PSY_SCENE_H

#include "engine.h"
#include "classes.h"
#include "geometry.h"
#include "free_array.h"
#include "mem_stack.h"

typedef TStackArray<unsigned short> ECellArray;

enum { NO_SCENE_INDEX = 0xffff };

// An entity or a light.
struct ESceneItem {
    enum EType { ENTITY = 1, SPLINE_ENTITY = 2, LIGHT = 3 };

    ESceneItem(int type, void *object)
    {
        m_type = type;
        m_firstLink = NO_SCENE_INDEX;
        m_object = object;
        m_stamp = 0;
    }
    ~ESceneItem() { m_type = NO_SCENE_INDEX; }
    EEntity *&GetEntity() { return m_entity; }
    POOL_ELEMENT_DELETE

    unsigned short m_type;          // 0x00
    unsigned short m_firstLink;     // 0x02
    union {
        void *m_object;             // 0x04
        EEntity *m_entity;
        EMeshLight *m_light;
    };
    union {
        int m_stamp;                // 0x08, of the last search that found it
        int m_nextFree;
    };
};

// One item in one cell. The first links are the cells themselves; they have no item.
struct ESceneLink {
    unsigned short m_item;          // 0x00
    unsigned short m_nextOfItem;    // 0x02
    union {
        struct {
            unsigned short m_previousInCell;    // 0x04
            unsigned short m_nextInCell;        // 0x06
        };
        int m_nextFree;
    };
};

struct ECollisionManager {
    enum { NUM_CELLS = 0x800 };

    ECollisionManager(bool disabled);              // 0x0040bcf0
    void ResetAllTriggers();                // 0x0040be00
    void HACK_UpdateAllTriggers();                  // 0x0040be70
    void SetDomain(EDomain *domain);    // 0x0040bef0
    void UpdateLevelMesh(EDomain *domain);  // 0x0040bf20
    void Close(int unknown);            // 0x0040bf70
    void Register(EEntity *entity);          // 0x0040bf90
    void Unregister(EEntity *entity);       // 0x0040c060
    void Register(EMeshLight *light);        // 0x0040c0c0
    void Unregister(EMeshLight *light, int unknown);    // 0x0040c180
    int RemoveFragments(unsigned short index);   // 0x0040c1e0
    void AddFragments(unsigned short index, const EBox &box);   // 0x0040c2b0
    void Update(EEntity *entity); // 0x0040c410
    void Update(EMeshLight *light);    // 0x0040c530
    void GetBucketsForInsert(EEntity *entity, ECellArray *cells);      // 0x0040c5e0
    void GetBucketsForInsert(const EBox &box, ECellArray *cells);      // 0x0040c650
    void GetBucketsForQuery(class ELineQuery *query, ECellArray *cells);    // 0x0040c980
    void GetBucketsForQuery(const EBox &box, ECellArray *cells);            // 0x0040c9b0
    void SetLight(EMeshLight *light);   // 0x0040ca50
    void RefreshTriggersFor(EPhysics *physics, bool inside);    // 0x0040cd90
    bool CheckCollision(class ELineQuery *query);                 // 0x0040db70
    bool LineCheck(const EVec3 &from, const EVec3 &to, class ELineQuery *query, EEntity *entity, float radius);    // 0x0040da10
    // Each says what the shape hits in one part of the level.
    int Collide_Spheres_Entities(class ELineQuery *query);       // 0x0040e160
    int TestSphereEntities(class ELineQuery *query);        // 0x0040e5d0
    int TestSpheresLevel(class ELineQuery *query);          // 0x0040e720
    int TestSphereLevel(class ELineQuery *query);           // 0x0040e840
    struct EHitResult *MultiCollide_Domain(class ELineQuery *query, struct EHitResult *hits);   // 0x0040ec80
    int Collide_Spheres_Cache(class ELineQuery *query, struct ETriCache *cache, bool *complete); // 0x00410200
    int Collide_OneSphere_Cache(class ELineQuery *query, struct ETriCache *cache, bool *complete);  // 0x00410390

    EDomain *m_domain;                  // 0x00
    EMesh *m_mesh;                 // 0x04, the level itself
    TFreeArray<ESceneItem> m_items;     // 0x08
    TFreeArray<ESceneLink> m_links;     // 0x18
    unsigned short m_numCells;          // 0x28
    int m_stamp;                        // 0x2c, of the last search
    bool m_disabled;                    // 0x30
};

// Asks the lights for the light on an entity.
struct ELightQuery {
    ELightQuery() // 0x0040d000
    {
        m_center.Zero();
        m_18.Zero();
    }

    EEntity *m_entity;              // 0x00
    int m_4;                        // 0x04, not set
    int m_8;                        // 0x08, not set
    EVec3 m_center;               // 0x0c
    EVec3 m_18;                   // 0x18
    float m_24;                     // 0x24
    float m_radius;                 // 0x28
};

ESphere GetEntitySphere(EEntity *entity);   // 0x004857d0

// Goes through the items of one type that may be in a box. Each item is found once.
class ESceneIterator {
public:
    ESceneIterator(ECollisionManager *scene, const EBox &box, int type, EMemStack *stack, int stamp, bool keepStamps); // 0x0040ca80
    ~ESceneIterator();                  // 0x0040cb10
    void Skip();                        // 0x0040cb30
    void Skip(EEntity *entity);         // 0x0040cb60
    void Start(int stamp);              // 0x0040cbe0
    void Next();                        // 0x0040cc40
    bool IsValid() { return m_state != DONE; }
    ESceneItem &GetItem() { return m_scene->m_items[m_item]; }

    enum EState { DONE = -1, FIRST = 0, INSIDE = 1 };

    ECollisionManager *m_scene;                // 0x00
    int m_stamp;                    // 0x04
    ECellArray m_cells;             // 0x08
    int m_type;                     // 0x1c
    bool m_keepStamps;              // 0x20
    int m_state;                    // 0x24, where Next goes on
    unsigned int m_cellIndex;       // 0x28
    unsigned int m_cell;            // 0x2c
    unsigned int m_link;            // 0x30
    unsigned int m_item;            // 0x34
};

// A stamp of -1 takes a new one.
inline void ESceneIterator::Start(int stamp) // 0x0040cbe0
{
    m_cellIndex = 0;
    m_state = FIRST;
    m_stamp = stamp == -1 ? ++m_scene->m_stamp : stamp;
    Next();
}

#endif
