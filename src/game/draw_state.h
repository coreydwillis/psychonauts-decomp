// Two blocks of drawing settings. The structures are named by the address of the
// function that sets their defaults, and what most members mean is not known.
#ifndef DRAW_STATE_H
#define DRAW_STATE_H

struct EDrawState_402100 {
    EDrawState_402100();

    bool m_0;                       // 0x00
    int m_4, m_8, m_c;              // 0x04
    int m_10, m_14, m_18, m_1c;     // 0x10
    int m_20, m_24, m_28, m_2c;     // 0x20
    float m_30;                     // 0x30
    int m_34;                       // 0x34
    bool m_38, m_39;                // 0x38
    int m_3c;                       // 0x3c
    bool m_40;                      // 0x40
};

struct EDrawState_4021c0 {
    void SetDefaults();

    bool m_0;                       // 0x00
    int m_4, m_8;                   // 0x04
    bool m_c;                       // 0x0c
    int m_10, m_14, m_18;           // 0x10
    bool m_1c, m_1d;                // 0x1c
    int m_20;                       // 0x20
    bool m_24, m_25;                // 0x24
    int m_28;                       // 0x28
    bool m_2c, m_2d;                // 0x2c
    float m_30, m_34, m_38, m_3c, m_40; // 0x30
    bool m_44, m_45;                // 0x44
    int m_48;                       // 0x48
    float m_4c;                     // 0x4c
    bool m_50;                      // 0x50
};

#endif
