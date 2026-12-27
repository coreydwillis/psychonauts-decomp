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
class EUIMenu {
public:
    bool IsOpen() { return (bool)m_mode; }
    void ResetAttractModeTimer();
    void IncrementMenuSelectionRow();
    void DecrementMenuSelectionRow();
    void IncrementTabSelectionColumn();
    void IncrementMenuSelectionColumn();
    void DecrementTabSelectionColumn();
    void DecrementMenuSelectionColumn();

    int m_mode;                     // 0x00
    char pad4[0x1ac - 0x4];
    float m_idleMs;                 // 0x1ac
    char pad1b0[0x1c8 - 0x1b0];
    EPage_655ba0 *m_1c8;            // 0x1c8, modes above 1
    EPage_655ba0 *m_1cc;            // 0x1cc, mode 0
    EPage_655ba0 *m_1d0;            // 0x1d0, mode 1
};

void EUIMenu::ResetAttractModeTimer() // 0x00653c80
{
    m_idleMs = 0.0f;
}

void EUIMenu::IncrementMenuSelectionRow() // 0x00655ba0
{
    if (IsOpen() == true) {
        if (m_mode == 1)
            m_1d0->Vf0c();
        else
            m_1c8->Vf0c();
    } else {
        m_1cc->Vf0c();
    }
    ResetAttractModeTimer();
}

void EUIMenu::DecrementMenuSelectionRow() // 0x00655c20
{
    if (IsOpen() == true) {
        if (m_mode == 1)
            m_1d0->Vf10();
        else
            m_1c8->Vf10();
    } else {
        m_1cc->Vf10();
    }
    ResetAttractModeTimer();
}

void EUIMenu::IncrementTabSelectionColumn() // 0x00655ca0
{
    if (IsOpen() == true) {
        if (m_mode == 1)
            m_1d0->Vf14();
        else
            m_1c8->Vf14();
    } else {
        m_1cc->Vf14();
    }
    ResetAttractModeTimer();
}

void EUIMenu::IncrementMenuSelectionColumn() // 0x00655d20
{
    if (IsOpen() == true) {
        if (m_mode == 1)
            m_1d0->Vf1c();
        else
            m_1c8->Vf1c();
    } else {
        m_1cc->Vf1c();
    }
    ResetAttractModeTimer();
}

void EUIMenu::DecrementTabSelectionColumn() // 0x00655da0
{
    if (IsOpen() == true) {
        if (m_mode == 1)
            m_1d0->Vf18();
        else
            m_1c8->Vf18();
    } else {
        m_1cc->Vf18();
    }
    ResetAttractModeTimer();
}

void EUIMenu::DecrementMenuSelectionColumn() // 0x00655e20
{
    if (IsOpen() == true) {
        if (m_mode == 1)
            m_1d0->Vf20();
        else
            m_1c8->Vf20();
    } else {
        m_1cc->Vf20();
    }
    ResetAttractModeTimer();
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

class ETiming {
public:
    ETimer_6aebe0 *FindTimer(const char *name);  // 0x006ae7c0
    float LatchSubTimer(const char *name);
    float GetMSTime(const char *name);
    char pad0[8];
    double m_scale;                 // 0x08, ticks to time
};

float ETiming::LatchSubTimer(const char *name) // 0x006aea90
{
    ETimer_6aebe0 *timer = FindTimer(name);
    if (timer)
        return timer->GetCurrent() * m_scale;
    return 0.0f;
}

float ETiming::GetMSTime(const char *name) // 0x006aeae0
{
    ETimer_6aebe0 *timer = FindTimer(name);
    if (timer)
        return timer->GetTotal() * m_scale;
    return 0.0f;
}
