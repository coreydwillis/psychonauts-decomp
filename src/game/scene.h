// The first member of a domain. It finds the entities and triggers that are near a place: space is
// divided into cells, and each cell has a list of what is in it. Names are provisional.
#ifndef PSY_SCENE_H
#define PSY_SCENE_H

#include "engine.h"
#include "trigger_volume.h"
#include "classes.h"
#include "geometry.h"
#include "free_array.h"
#include "mem_stack.h"

typedef TStackArray<unsigned short> ECellArray;

enum { NO_SCENE_INDEX = 0xffff };

// An entity or a trigger.
struct ESceneItem {
    enum EType { ENTITY = 1, SPLINE_ENTITY = 2, TRIGGER = 3 };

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
        ETriggerBase *m_trigger;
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

struct EScene {
    enum { NUM_CELLS = 0x800 };

    EScene(bool disabled);              // 0x0040bcf0
    void EmptyTriggers();                // 0x0040be00
    void LinkTriggers();                // 0x0040be70
    void SetDomain(EDomain *domain);    // 0x0040bef0
    void UpdateLevelMesh(EDomain *domain);  // 0x0040bf20
    void Close(int unknown);            // 0x0040bf70
    void Add(EEntity *entity);          // 0x0040bf90
    void Remove(EEntity *entity);       // 0x0040c060
    void Add(ETriggerBase *trigger);        // 0x0040c0c0
    void Remove(ETriggerBase *trigger, int unknown);    // 0x0040c180
    int Unlink(unsigned short index);   // 0x0040c1e0
    void Link(unsigned short index, const EBox &box);   // 0x0040c2b0
    void UpdateEntity(EEntity *entity); // 0x0040c410
    void UpdateTrigger(ETriggerBase *trigger);    // 0x0040c530
    void GetCells(EEntity *entity, ECellArray *cells);      // 0x0040c5e0
    void GetCells(const EBox &box, ECellArray *cells);      // 0x0040c650
    void GetSearchCells(class ELineQuery *query, ECellArray *cells);    // 0x0040c980
    void GetSearchCells(const EBox &box, ECellArray *cells);            // 0x0040c9b0
    void SetTrigger(ETriggerBase *trigger);   // 0x0040ca50
    void UpdateTriggers(EPhysics *physics, bool inside);    // 0x0040cd90
    bool TestLine(class ELineQuery *query);                 // 0x0040db70
    bool TestSphere(const Vector3 &from, const Vector3 &to, class ELineQuery *query, EEntity *entity, float radius);    // 0x0040da10
    // Each says what the shape hits in one part of the level.
    int TestSpheresEntities(class ELineQuery *query);       // 0x0040e160
    int TestSphereEntities(class ELineQuery *query);        // 0x0040e5d0
    int TestSpheresLevel(class ELineQuery *query);          // 0x0040e720
    int TestSphereLevel(class ELineQuery *query);           // 0x0040e840
    struct ELineHit *AddLevelHit(class ELineQuery *query, struct ELineHit *hits);   // 0x0040ec80
    int TestSpheresCached(class ELineQuery *query, struct ETriCache *cache, bool *complete); // 0x00410200
    int TestSphereCached(class ELineQuery *query, struct ETriCache *cache, bool *complete);  // 0x00410390

    EDomain *m_domain;                  // 0x00
    ETriggerA8 *m_mesh;                 // 0x04, the level itself
    TFreeArray<ESceneItem> m_items;     // 0x08
    TFreeArray<ESceneLink> m_links;     // 0x18
    unsigned short m_numCells;          // 0x28
    int m_stamp;                        // 0x2c, of the last search
    bool m_disabled;                    // 0x30
};

ESphere GetEntitySphere(EEntity *entity);   // 0x004857d0

// Goes through the items of one type that may be in a box. Each item is found once.
class ESceneIterator {
public:
    ESceneIterator(EScene *scene, const EBox &box, int type, EMemStack *stack, int stamp, bool keepStamps); // 0x0040ca80
    ~ESceneIterator();                  // 0x0040cb10
    void Skip();                        // 0x0040cb30
    void Skip(EEntity *entity);         // 0x0040cb60
    void Start(int stamp);              // 0x0040cbe0
    void Next();                        // 0x0040cc40
    bool IsValid() { return m_state != DONE; }
    ESceneItem &GetItem() { return m_scene->m_items[m_item]; }

    enum EState { DONE = -1, FIRST = 0, INSIDE = 1 };

    EScene *m_scene;                // 0x00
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

extern EScene g_noScene;            // 0x00782f80, stands in for a missing scene

#endif
