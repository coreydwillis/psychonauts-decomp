// Volumes that tell scripts when something enters or leaves them. The class names are original,
// the names of their functions and members are provisional.
#ifndef PSY_TRIGGER_VOLUME_H
#define PSY_TRIGGER_VOLUME_H

#include "engine.h"
#include "classes.h"
#include "geometry.h"

// a, then b
inline EMatrix Combine(const EMatrix &a, const EMatrix &b)
{
    EMatrix result = a * b;
    return result;
}

// Asks triggers if an entity is inside them.
struct ETriggerQuery {
    ETriggerQuery() // 0x0040d000
    {
        m_start.Zero();
        m_dir.Zero();
    }

    EEntity *m_entity;              // 0x00
    int m_4;                        // 0x04, not set
    int m_8;                        // 0x08, not set
    Vector3 m_start;                // 0x0c
    Vector3 m_dir;                  // 0x18
    float m_length;                 // 0x24
    float m_radius;                 // 0x28
};

class ETriggerBase {
public:
    enum EType { OBB = 1, SPHERE = 2, MESH = 4 };

    ETriggerBase();                                     // 0x00485550
    virtual ~ETriggerBase();                            // 0x00, 0x00485660
    virtual bool AddListener(EScriptObject *listener);  // 0x04, 0x004858a0
    virtual bool ContainsNow(EEntity *entity) = 0;      // 0x08
    virtual void OnOwnerMove(EPhysics *physics) = 0;    // 0x0c
    virtual void RemoveDeleted();                       // 0x10, 0x00485720
    virtual EAABB GetBox() = 0;                         // 0x14
    virtual void TestMove(ETriggerQuery *query, bool unknown) = 0;  // 0x18
    virtual void RemoveEntity(EEntity *entity) = 0;     // 0x1c
    virtual void RemoveAllEntities();                   // 0x20, 0x00485610
    virtual void UpdateEntities(const EBox &box);       // 0x24, 0x00485620
    virtual void GetDescription(char *text, int size);  // 0x28, 0x004857a0
    virtual void Draw() = 0;                            // 0x2c
    POOL_ELEMENT_NEW
    POOL_ELEMENT_DELETE

    bool RemoveListener(EScriptObject *listener);       // 0x00485980
    void SetScene(struct EScene *scene);                // 0x004859f0
    void SetSceneOf(const ETriggerBase *other);         // 0x00485700
    void SetOff(bool off);                              // 0x00485a40
    void DrawListeners(const char *text, const Vector3 &position);  // 0x00485ab0
    int GetType() { return m_type; }
    int GetHandle() { return m_handle; }
    EScene *GetScene() { return m_scene; }

    EEntity *m_owner;               // 0x04
    ETriggerBase *m_nextOfOwner;    // 0x08
    unsigned short m_sceneIndex;    // 0x0c, 0xffff while it is in no scene
    unsigned short m_off;           // 0x0e
    TArray<EScriptObject *> m_listeners;    // 0x10
    int m_type;                     // 0x1c
    unsigned int m_handle;          // 0x20
    EScene *m_scene;                // 0x24
};

// Keeps the entities that are inside.
class ETriggerWithContents : public ETriggerBase {
public:
    ETriggerWithContents();                             // 0x00485c20
    virtual bool AddListener(EScriptObject *listener);  // 0x00485cc0
    virtual void RemoveDeleted();                       // 0x00486170
    virtual void RemoveEntity(EEntity *entity);         // 0x00485c50
    virtual void RemoveAllEntities();                   // 0x00485db0
    virtual void UpdateEntities(const EBox &box);       // 0x00485df0
    virtual const char *GetName();                      // 0x30, 0x00485c70

    bool ContainsEntity(EEntity *entity);               // 0x00485d50
    void AddEntity(EEntity *entity, Vector3 *position); // 0x00486200
    void RemoveEntity(EEntity *entity, Vector3 *position);  // 0x004862d0
    void Notify(const char *message, EEntity *entity, Vector3 *position);       // 0x00486360
    void NotifyOne(EScriptObject *listener, const char *message, EEntity *entity);  // 0x004864c0

    TArray<EEntity *> m_entities;   // 0x28
};

class ETriggerSphere : public ETriggerWithContents {
public:
    ETriggerSphere(const ESphere &sphere, EEntity *owner);      // 0x00487b60
    virtual bool ContainsNow(EEntity *entity);          // 0x00487f20
    virtual void OnOwnerMove(EPhysics *physics);        // 0x00487d80
    virtual EAABB GetBox();                             // 0x00488080
    virtual void TestMove(ETriggerQuery *query, bool unknown);  // 0x00487f90
    virtual void GetDescription(char *text, int size);  // 0x00487ec0
    virtual void Draw();                                // 0x00487de0

    void SetSphere(const ESphere &sphere);              // 0x00487cd0
    float GetRadius() { return m_world.radius; }

    Vector3 m_center;               // 0x34, relative to the owner
    ESphere m_world;                // 0x40
};

// The shape of a box trigger. Triggers of the same mesh file share it until one changes it.
struct EOBBShape {
    EOBBShape();                                        // 0x00486550
    ~EOBBShape();                                       // 0x004865b0
    POOL_ELEMENT_NEW
    POOL_ELEMENT_DELETE
    void SetName(const char *name);                     // 0x004865d0
    EOBBShape &operator=(const EOBBShape &other);       // 0x00486620
    const char *GetName() const { return m_name; }

    char *m_name;                   // 0x00
    EBox m_box;                     // 0x04
    EPlane m_plane;                 // 0x1c
    int m_isPlane : 1;              // 0x2c
};

class ETriggerOBB : public ETriggerWithContents {
public:
    ETriggerOBB();                                      // 0x004866c0
    virtual ~ETriggerOBB();                             // 0x004867b0
    virtual bool ContainsNow(EEntity *entity);          // 0x00486ec0
    virtual void OnOwnerMove(EPhysics *physics);        // 0x00486740
    virtual EAABB GetBox();                             // 0x00486de0
    virtual void TestMove(ETriggerQuery *query, bool unknown);  // 0x00487000
    virtual void GetDescription(char *text, int size);  // 0x004875e0
    virtual void Draw();                                // 0x00487620
    virtual const char *GetName();                      // 0x00486750

    void Copy(class ETriggerA8 *mesh, const ETriggerOBB *other);    // 0x00486830
    void SetName(const char *name);                     // 0x00486d40
    void SetBox(const EBox &box);                       // 0x004879a0
    const char *GetOwnerName();                         // 0x00486d60
    EMatrix GetLocalToWorld();                          // 0x00486e20
    EMatrix GetWorldToLocal()
    {
        if (m_mesh)
            return Combine(m_worldToLocal, m_mesh->GetInverseWorldMatrix());
        else
            return m_worldToLocal;
    }
    void NotifyCrossed(EEntity *entity, bool forward, const Vector3 &position);   // 0x00487a70

    ETriggerA8 *m_mesh;             // 0x34
    EOBBShape *m_shape;             // 0x38
    char pad3c[0x40 - 0x3c];
    EMatrix m_worldToLocal;         // 0x40, or from the mesh
    int m_pointCheck : 1;           // 0x80, tests only the center of an entity
    int m_ownsShape : 1;
    char pad84[0x90 - 0x84];
};

class ETriggerMesh : public ETriggerWithContents {
public:
    ETriggerMesh(const char *name, const EMatrix *matrix);      // 0x00488140
    ETriggerMesh(const char *name, EEntity *owner);     // 0x004881b0
    virtual ~ETriggerMesh();                            // 0x00488300
    virtual bool ContainsNow(EEntity *entity);          // 0x00488450
    virtual void OnOwnerMove(EPhysics *physics);        // 0x004883e0
    virtual EAABB GetBox();                             // 0x00488430
    virtual void TestMove(ETriggerQuery *query, bool unknown);  // 0x004884c0
    virtual void GetDescription(char *text, int size);  // 0x004887b0
    virtual void Draw();                                // 0x004887f0

    void Load(const char *name, const EMatrix *matrix); // 0x00488230
    void SetPosition(const Vector3 &position);          // 0x00488360
    void SetRotation(const EMatrix &matrix);            // 0x004883a0

    ETriggerA8 *m_mesh;             // 0x34
};

ETriggerBase *LookupTrigger(unsigned int handle);       // 0x00485300

// Looks for the volume by name.
ETriggerWithContents *FindTriggerVolume(const char *name, class ETriggerA8 *mesh, EScriptObject *so, bool unknown);  // 0x005a1640, provisional name

#endif
