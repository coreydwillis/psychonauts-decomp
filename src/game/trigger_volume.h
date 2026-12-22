// Volumes that tell scripts when something enters or leaves them.
#ifndef PSY_TRIGGER_VOLUME_H
#define PSY_TRIGGER_VOLUME_H

#include "engine.h"

class ETriggerVolume {
public:
    virtual ~ETriggerVolume();                          // 0x00
    virtual bool AddListener(EScriptObject *listener);  // 0x04
    virtual void Vf08();
    virtual void Vf0c();
    virtual void Vf10();
    virtual void GetAABB(EAABB *box);                   // 0x14
    virtual void Vf18();
    virtual void Vf1c();
    virtual void Vf20();
    virtual void Vf24();
    virtual void Vf28();
    virtual void Vf2c();
    virtual const char *GetName();                      // 0x30

    bool ContainsEntity(EEntity *ent);
    bool RemoveListener(EScriptObject *listener);
    void RemoveDeletedListeners();                      // 0x00485720, provisional name
    void RemoveDeleted();                               // 0x00486170, provisional name
    void AddEntity(EEntity *ent, Vector3 *position);    // 0x00486200, provisional name
    void RemoveEntity(EEntity *ent, Vector3 *position); // 0x004862d0, provisional name
    void RemoveEntity(EEntity *ent);                    // 0x00485c50, provisional name
    void RemoveAllEntities();                           // 0x00485db0, provisional name
    void Notify(const char *message, EEntity *ent, Vector3 *position);  // 0x00486360, provisional name
    int GetType() { return m_type; }
    int GetHandle() { return m_handle; }

    struct ETriggerSet *GetSet() { return m_set; }

    EEntity *m_owner;               // 0x04
    char pad8[0x10 - 8];
    TArray<EScriptObject *> m_listeners;    // 0x10
    int m_type;                     // 0x1c
    int m_handle;                   // 0x20
    struct ETriggerSet *m_set;      // 0x24, provisional
    TArray<EEntity *> m_entities;   // 0x28, what is inside; provisional name
};

// whatever keeps the trigger volumes sorted for queries; name provisional
struct ETriggerSet {
    void Update(ETriggerVolume *volume);    // 0x0040c530, provisional name
};

// Looks for the volume by name.
ETriggerVolume *FindTriggerVolume(const char *name, class ETriggerA8 *mesh, EScriptObject *so, bool unknown);  // 0x005a1640, provisional name

#endif
