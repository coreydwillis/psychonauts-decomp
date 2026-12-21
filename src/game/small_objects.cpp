// Small methods of entities, the game app, timers and an unidentified page class.
// Classes named by an address are not identified yet; names are provisional.
#include "classes.h"

// An entity as the delete queue sees it.
class EQueuedEntity {
public:
    virtual void Vf00();
    virtual void Vf04();
    virtual void Vf08();
    virtual void Vf0c();
    virtual void Vf10();
    virtual void Vf14();
    virtual void Vf18();
    virtual void Vf1c();
    virtual void Vf20();
    virtual void Vf24();
    virtual void Vf28();
    virtual void Vf2c();
    virtual void Vf30();
    virtual void Vf34();
    virtual void OnDelete();        // 0x38, called when the entity is queued
    bool IsDeleted() { return (m_flags & 3) != 0; }

    char pad4[0x64 - 0x4];
    unsigned int m_flags;           // 0x64
    char pad68[0x110 - 0x68];
};

struct EDeleteQueue {
    void Delete(EQueuedEntity *ent);
    char pad0[0x9588];
    TArray<EQueuedEntity *> m_deleted;  // 0x9588
};

class EEntity_5eee50 : public EQueuedEntity {
public:
    virtual void OnDelete();
    EQueuedEntity *m_110;
    EQueuedEntity *m_114;
    EQueuedEntity *m_118;
    char pad11c[0x128 - 0x11c];
    EQueuedEntity *m_128;
};

void EEntity_5eee50::OnDelete() // 0x005eee50
{
    EQueuedEntity::OnDelete();
    ((EDeleteQueue *)g_game)->Delete(m_110);
    ((EDeleteQueue *)g_game)->Delete(m_114);
    ((EDeleteQueue *)g_game)->Delete(m_118);
    ((EDeleteQueue *)g_game)->Delete(m_128);
}

class EEntity_5f9560 : public EQueuedEntity {
public:
    virtual void OnDelete();
    char pad110[0x118 - 0x110];
    EQueuedEntity *m_118;
    char pad11c[0x120 - 0x11c];
    EQueuedEntity *m_120;
    EQueuedEntity *m_124;
    EQueuedEntity *m_128;
};

void EEntity_5f9560::OnDelete() // 0x005f9560
{
    EQueuedEntity::OnDelete();
    ((EDeleteQueue *)g_game)->Delete(m_128);
    ((EDeleteQueue *)g_game)->Delete(m_120);
    ((EDeleteQueue *)g_game)->Delete(m_124);
    ((EDeleteQueue *)g_game)->Delete(m_118);
}

class EPage_655ba0 {
public:
    virtual void Vf00();
    virtual void Vf04();
    virtual void Vf08();
    virtual void Vf0c();
    virtual void Vf10();
    virtual void Vf14();
    virtual void Vf18();
    virtual void Vf1c();
    virtual void Vf20();
};

// passes each input to one of three pages, depending on the mode
class EPages_655ba0 {
public:
    bool IsOpen() { return (bool)m_mode; }
    void ResetIdle();
    void Forward0c();
    void Forward10();
    void Forward14();
    void Forward1c();
    void Forward18();
    void Forward20();

    int m_mode;                     // 0x00
    char pad4[0x1ac - 0x4];
    float m_idleMs;                 // 0x1ac
    char pad1b0[0x1c8 - 0x1b0];
    EPage_655ba0 *m_1c8;            // 0x1c8, modes above 1
    EPage_655ba0 *m_1cc;            // 0x1cc, mode 0
    EPage_655ba0 *m_1d0;            // 0x1d0, mode 1
};

void EPages_655ba0::ResetIdle() // 0x00653c80
{
    m_idleMs = 0.0f;
}

void EPages_655ba0::Forward0c() // 0x00655ba0
{
    if (IsOpen() == true) {
        if (m_mode == 1)
            m_1d0->Vf0c();
        else
            m_1c8->Vf0c();
    } else {
        m_1cc->Vf0c();
    }
    ResetIdle();
}

void EPages_655ba0::Forward10() // 0x00655c20
{
    if (IsOpen() == true) {
        if (m_mode == 1)
            m_1d0->Vf10();
        else
            m_1c8->Vf10();
    } else {
        m_1cc->Vf10();
    }
    ResetIdle();
}

void EPages_655ba0::Forward14() // 0x00655ca0
{
    if (IsOpen() == true) {
        if (m_mode == 1)
            m_1d0->Vf14();
        else
            m_1c8->Vf14();
    } else {
        m_1cc->Vf14();
    }
    ResetIdle();
}

void EPages_655ba0::Forward1c() // 0x00655d20
{
    if (IsOpen() == true) {
        if (m_mode == 1)
            m_1d0->Vf1c();
        else
            m_1c8->Vf1c();
    } else {
        m_1cc->Vf1c();
    }
    ResetIdle();
}

void EPages_655ba0::Forward18() // 0x00655da0
{
    if (IsOpen() == true) {
        if (m_mode == 1)
            m_1d0->Vf18();
        else
            m_1c8->Vf18();
    } else {
        m_1cc->Vf18();
    }
    ResetIdle();
}

void EPages_655ba0::Forward20() // 0x00655e20
{
    if (IsOpen() == true) {
        if (m_mode == 1)
            m_1d0->Vf20();
        else
            m_1c8->Vf20();
    } else {
        m_1cc->Vf20();
    }
    ResetIdle();
}

class ETimer_6aebe0 {
public:
    __int64 GetTotal();
    __int64 GetCurrent();           // 0x006aed80, provisional name
    char pad0[8];
    __int64 m_total;                // 0x08
};

__int64 ETimer_6aebe0::GetTotal() // 0x006aebe0
{
    return m_total;
}

class ETimers_6aea90 {
public:
    ETimer_6aebe0 *Find(const char *name);  // 0x006ae7c0, provisional name
    float GetCurrentTime(const char *name);
    float GetTotalTime(const char *name);
    char pad0[8];
    double m_scale;                 // 0x08, ticks to time
};

float ETimers_6aea90::GetCurrentTime(const char *name) // 0x006aea90
{
    ETimer_6aebe0 *timer = Find(name);
    if (timer)
        return timer->GetCurrent() * m_scale;
    return 0.0f;
}

float ETimers_6aea90::GetTotalTime(const char *name) // 0x006aeae0
{
    ETimer_6aebe0 *timer = Find(name);
    if (timer)
        return timer->GetTotal() * m_scale;
    return 0.0f;
}
