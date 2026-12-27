// The small displays of the HUD, such as the arrowhead and card counters. Class names
// come from the game's type information; member names are provisional.
#ifndef PSY_HUD_ITEMS_H
#define PSY_HUD_ITEMS_H

#include "engine.h"
#include "widgets.h"

class EUserItems : public EDataElement {
public:
    enum { STATE_HIDDEN = 1, STATE_LEAVING = 2 };

    // One item that flies to the counter.
    struct EFlyingItem {
        char pad0[0x8];
        EVec3 m_position;         // 0x08
        EVec2 m_screenPosition;   // 0x14
        int m_state;                // 0x1c
        bool m_flying;              // 0x20
        bool m_ready;               // 0x21
        float m_time;               // 0x24
        int m_28;                   // 0x28
        EMeshEntity *m_entity;      // 0x2c
        int m_30;                   // 0x30
    };

    virtual void Draw();                        // 0x00, 0x00618330, empty here
    virtual void Vf04();
    virtual void UnloadLevel();                       // 0x08, 0x00618340
    virtual void frameMove();                      // 0x0c, 0x00618520
    virtual void Vf10();

    void showCollectible();                   // 0x006179f0

    char pad8[0xc - 0x8];
    int m_count;                    // 0x0c
    int m_change;                   // 0x10, below zero while the count goes down
    char pad14[0x19 - 0x14];
    bool m_pulsing;                 // 0x19
    bool m_1a;                      // 0x1a
    float m_visible;                // 0x1c
    bool m_forceVisible;            // 0x20
    char pad21[0x58 - 0x21];
    float m_moveTime;               // 0x58
    char pad5c[0x68 - 0x5c];
    float m_scale;                  // 0x68
    float m_countTime;              // 0x6c
    float m_pulseTime;              // 0x70
    float m_showTime;               // 0x74, milliseconds
    char pad78[0xe4 - 0x78];
    EFlyingItem m_items[5];         // 0xe4
    unsigned int m_state;           // 0x1e8
};

#endif
