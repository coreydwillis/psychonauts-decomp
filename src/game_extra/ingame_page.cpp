#include <string.h>

struct EIGVec2 {
    float x, y;
    EIGVec2() {}
    EIGVec2(float ax, float ay) { x = ax; y = ay; }
    void Set(float ax, float ay) {
        x = ax;
        y = ay;
    }
};

struct EIGVec3 {
    float x, y, z;
    void Zero() {
        z = 0.0f;
        y = 0.0f;
        x = 0.0f;
    }
    EIGVec3() {
        Zero();
    }
    EIGVec3(float ax, float ay, float az) {
        x = ax;
        y = ay;
        z = az;
    }
    void Set(float ax, float ay, float az) {
        x = ax;
        y = ay;
        z = az;
    }
};

struct EIGColor {
    float r, g, b, a;
    EIGColor(float ar, float ag, float ab, float aa) {
        r = ar;
        g = ag;
        b = ab;
        a = aa;
    }
    EIGColor &operator/=(float s) { // 0x005061a0
        float inv = 1.0f / s;
        r *= inv;
        g *= inv;
        b *= inv;
        a *= inv;
        return *this;
    }
};

struct EIGArray {
    EIGArray(int a, bool b); // 0x00484550
    char data[0xc];
};

struct EIGMenuPageBase {
    EIGMenuPageBase(); // 0x00655fd0
    virtual void Vf00();
    char pad4[0xf0 - 4];
    int m_0f0;          // 0x0f0
    int m_0f4;          // 0x0f4
    bool m_0f8;         // 0x0f8
    bool m_0f9;         // 0x0f9
    bool m_0fa;         // 0x0fa
    char padfb[0x130 - 0xfb];
};

struct EIGSoundMgr {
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
    virtual void PlaySound(int handle, int a, int b); // +0x2c
    virtual void StopSound(int handle, int a, int b); // +0x30
    virtual bool IsPlaying(int handle);               // +0x34
};

struct EIGVec3Pod {
    float x, y, z;
};

struct EIGCamera {
    EIGVec3Pod WorldToScreen(const EIGVec3Pod &pos, bool scaled); // 0x004cfe20
};

struct EIGMesh {
    EIGVec3Pod GetBonePosition(const char *name); // 0x00438e00
};

struct EIGPlayer {
    char pad0[0xa8];
    EIGMesh *m_mesh; // +0xa8
};

struct EIG2DLines {
    void DrawCurve(EIGVec3 *pts, int count, int segs, float width, const EIGColor &color, unsigned int flags, const int *a, const float *b); // 0x005555d0
};

struct EIGJournalState {
    char m_00;
    char m_01;
    bool m_02;
    bool m_03;
    int m_04;
    int m_08;
    int m_0c;
    int m_10;
};

struct EIGGameApp {
    EIGCamera *GetCurrentCamera(); // 0x004fa5a0
    char pad0[0x198];
    EIGSoundMgr *m_sound;          // 0x198
    char pad19c[0x818c - 0x19c];
    EIGPlayer *m_player;           // 0x818c
    char pad8190[0x844c - 0x8190];
    int m_snd1;                    // 0x844c
    int m_snd2;                    // 0x8450
    int m_snd3;                    // 0x8454
    char pad8458[0x8c84 - 0x8458];
    EIG2DLines *m_lines2d;         // 0x8c84
    EIG2DLines *Get2DLinesManager() { return m_lines2d; }
    char pad8c88[0x9574 - 0x8c88];
    EIGJournalState m_journal;     // 0x9574
};

extern EIGGameApp *g_igApp; // 0x0078bc20

class EInGamePage : public EIGMenuPageBase {
public:
    EInGamePage();     // 0x0062ad10
    void InitHideJournal(); // 0x0062bd30
    float GetScale() { return m_154; }
    void DrawCurvedUnderline(EIGVec2 pos, float width, unsigned int flags, EIGColor *color); // 0x006303e0

    int m_130;         // 0x130
    int m_134;         // 0x134
    int m_138;         // 0x138
    float m_13c;       // 0x13c
    float m_140;       // 0x140
    float m_144;       // 0x144
    bool m_148;        // 0x148
    char pad149[0x154 - 0x149];
    float m_154;       // 0x154
    int m_158;         // 0x158
    int m_15c;         // 0x15c
    int m_160;         // 0x160
    int m_164;         // 0x164
    char pad168[0x170 - 0x168];
    int m_170;         // 0x170
    bool m_174;        // 0x174
    bool m_175;        // 0x175
    char pad176[2];
    EIGArray m_178;    // 0x178
    int m_184;         // 0x184
    int m_188;         // 0x188
    int m_18c;         // 0x18c
    int m_190;         // 0x190
    bool m_194;        // 0x194
    bool m_195;        // 0x195
    bool m_196;        // 0x196
    char pad197[1];
    float m_198;       // 0x198
    int m_19c;         // 0x19c
    bool m_1a0;        // 0x1a0
    char pad1a1[3];
    float m_1a4;       // 0x1a4
    float m_1a8;       // 0x1a8
    int m_1ac;         // 0x1ac
    float m_1b0;       // 0x1b0
    float m_1b4;       // 0x1b4
    float m_1b8;       // 0x1b8
    EIGVec2 m_1bc;     // 0x1bc
    EIGVec2 m_1c4;     // 0x1c4
    EIGVec2 m_1cc;     // 0x1cc
    EIGVec2 m_1d4;     // 0x1d4
    bool m_1dc;        // 0x1dc
    char pad1dd[0x204 - 0x1dd];
    bool m_204;        // 0x204
    char pad205[3];
    int m_208;         // 0x208
    char m_20c[6];     // 0x20c
    char pad212[2];
    EIGArray m_214;    // 0x214
};

EInGamePage::EInGamePage()
    : m_178(0, false),
      m_214(0, false)
{
    EIGMenuPageBase();
    m_15c = 0;
    m_0f0 = 0;
    m_194 = false;
    m_160 = 0;
    m_164 = 0;
    m_195 = false;
    m_19c = 0;
    m_184 = 0;
    m_188 = 0;
    m_196 = false;
    m_1a8 = 0.0f;
    m_190 = 0;
    m_1dc = false;
    m_13c = 0.0f;
    m_130 = 0;
    m_134 = 0;
    m_138 = 0;
    m_154 = 0.0f;
    m_204 = true;
    m_0f8 = true;
    m_0f9 = false;
    m_0fa = true;
    m_1a4 = 0.0f;
    m_1a0 = true;
    m_140 = 0.0f;
    m_144 = 0.0f;
    m_1a4 = 300.0f;
    m_148 = false;
    m_198 = 0.0f;
    memset(m_20c, 0, 6);
    m_174 = false;
    m_208 = 0;
    m_170 = 0;
    m_175 = false;
}

void EInGamePage::InitHideJournal()
{
    if (!m_204)
        return;
    EIGJournalState v14 = g_igApp->m_journal;
    if (!v14.m_02 && !v14.m_03 && !m_196)
        return;

    EIGPlayer *v1 = g_igApp->m_player;
    EIGMesh *v15 = v1->m_mesh;
    EIGVec3Pod v6 = v15->GetBonePosition("armJEndLf_1");
    EIGVec3Pod v3 = g_igApp->GetCurrentCamera()->WorldToScreen(v6, false);

    m_1c4.Set(m_1bc.x, m_1bc.y);
    m_1bc.Set(0.0f, 0.0f);
    m_1b0 = 0.0f;
    m_1cc.Set(v3.x, v3.y);
    m_1d4.Set(m_1b4 - 5.0, 200.0f);

    g_igApp->m_sound->PlaySound(m_134, 0, 0);
    m_204 = false;

    if (g_igApp->m_sound->IsPlaying(g_igApp->m_snd1))
        g_igApp->m_sound->StopSound(g_igApp->m_snd1, 0, 0);
    if (g_igApp->m_sound->IsPlaying(g_igApp->m_snd2))
        g_igApp->m_sound->StopSound(g_igApp->m_snd2, 0, 0);
    if (g_igApp->m_sound->IsPlaying(g_igApp->m_snd3))
        g_igApp->m_sound->StopSound(g_igApp->m_snd3, 0, 0);
}

void EInGamePage::DrawCurvedUnderline(EIGVec2 pos, float width, unsigned int flags, EIGColor *color)
{
    float v3 = GetScale();
    width *= v3;
    width += v3 * 25.0f;
    int v15 = 10;
    EIGVec3 v14[10];
    pos.x -= v3 * 25.0f;
    pos.y += 2.0f * v3;
    width += 25.0f;
    v14[0].Set(pos.x - v3 * 40.0f, pos.y, 0.0f);
    v14[1].Set(pos.x - v3 * 39.0f, pos.y, 0.0f);
    v14[2] = EIGVec3(pos.x + width * 0.15f, pos.y - v3 * 8.0f, 0.0f);
    v14[3] = EIGVec3(pos.x + width * 0.3f, pos.y - v3 * 10.0f, 0.0f);
    v14[4] = EIGVec3(pos.x + width * 0.45f, pos.y - v3 * 11.0f, 0.0f);
    v14[5] = EIGVec3(pos.x + width * 0.6f, pos.y - v3 * 12.0f, 0.0f);
    v14[6] = EIGVec3(pos.x + width * 0.75f, pos.y - v3 * 11.0f, 0.0f);
    v14[7] = EIGVec3(pos.x + width * 0.9f, pos.y - v3 * 10.0f, 0.0f);
    v14[8] = EIGVec3(pos.x + width, pos.y - v3 * 8.0f, 0.0f);
    v14[9] = EIGVec3(pos.x + width + 2.0f * v3, pos.y - v3 * 8.0f, 0.0f);

    float v1 = 0.35f;
    EIGColor v6(0.0f, 88.0f, 40.0f, 255.0f);
    v6 /= 255.0f;
    if (!color)
        color = &v6;
    g_igApp->m_lines2d->DrawCurve(v14, 10, 20, (float)(v1 * v3), *color, flags, 0, 0);
}
