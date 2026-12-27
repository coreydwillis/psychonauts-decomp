// Volumes that tell scripts when something enters or leaves them.
#ifndef PSY_TRIGGER_VOLUME_H
#define PSY_TRIGGER_VOLUME_H

#include "engine.h"

class ETriggerBase {
public:
    ETriggerBase();                                     // 0x00485550
    virtual ~ETriggerBase();                            // 0x00, 0x00485660
    virtual bool HasInContents(EScriptObject *listener);  // 0x04, 0x004858a0
    virtual bool Contains(EEntity *ent);             // 0x08
    virtual void ParentMoved(EPhysics *phys);           // 0x0c
    virtual void Vf10();
    virtual EAABB GetCollisionBoundingBox();                            // 0x14
    virtual void ProcessIntersection(const struct ESweepHitQuery &query, bool flag); // 0x18
    virtual void Vf1c();
    virtual void Vf20();
    virtual void Vf24();
    virtual void FormatName(char *buf, int cap);        // 0x28
    virtual void RequestRender();                       // 0x2c
    virtual const char *GetName();                      // 0x30

    void SetCollisionManager(class ECollisionManager *scene);                 // 0x004859f0
    void SetSleeping(bool sleeping);                    // 0x00485a40
    void RequestRenderListenerNames(const char *label, const EVec3 &pos); // 0x00485ab0
    void Init(EEntity *ent);                   // 0x00485700
    void FormatDefaultName(char *buf, int cap);         // 0x004857a0
    bool UnregisterListener(EScriptObject *listener);
    void CleanupReferences();                      // 0x00485720
    int GetType() { return m_type; }
    int GetHandle() { return m_handle; }
    struct ETriggerSet *GetSet() { return m_set; }

    void operator delete(void *p) { _aligned_free(p); }

    EEntity *m_owner;               // 0x04
    ETriggerBase *m_next;           // 0x08
    unsigned short m_0c;            // 0x0c
    unsigned short m_0e;            // 0x0e
    TArray<EScriptObject *> m_listeners;    // 0x10
    int m_type;                     // 0x1c
    int m_handle;                   // 0x20
    struct ETriggerSet *m_set;      // 0x24, provisional
};

class ETriggerWithContents : public ETriggerBase {
public:
    ETriggerWithContents();                                   // 0x00485c20
    virtual bool HasInContents(EScriptObject *listener);  // 0x04, 0x00485cc0
    virtual const char *GetName();                      // 0x30, 0x00485c70

    bool ContainsEntity(EEntity *ent);                  // 0x00485d50
    void CleanupReferences();                               // 0x00486170
    void AddEntity(EEntity *ent, EVec3 *position);    // 0x00486200
    void RemoveEntity(EEntity *ent, EVec3 *position); // 0x004862d0
    void RemoveEntity(EEntity *ent);                    // 0x00485c50, provisional name
    void Reset();                           // 0x00485db0
    void BroadcastEnterExit(const char *message, EEntity *ent, EVec3 *position);  // 0x00486360
    void SendOneEnterExit(EScriptObject *listener, const char *message, EEntity *ent); // 0x004864c0

    TArray<EEntity *> m_entities;   // 0x28, what is inside; provisional name
};

// whatever keeps the trigger volumes sorted for queries; name provisional
struct ETriggerSet {
    void Update(ETriggerWithContents *volume);    // 0x0040c530
};

// Looks for the volume by name.
ETriggerWithContents *FindTriggerVolume(const char *name, class EMesh *mesh, EScriptObject *so, bool unknown);  // 0x005a1640, provisional name

#endif
