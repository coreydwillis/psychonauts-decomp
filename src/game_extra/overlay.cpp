// 2D overlay sprite updates reconstructed from the supported Steam PE32.
// Sprite field names are provisional.
#include "engine.h"
#include "classes.h"

void EScriptSpriteManager::SetSpriteEnableFadeForHUD(void *sprite, bool in, int frames) // 0x005591a0
{
    EListNode *node = GetSprites();
    while (node) {
        EOverlaySprite *s = (EOverlaySprite *)ListNext(node);
        if (s->m_handle == sprite) {
            s->m_fadeIn = in;
            s->m_fadeFrames = frames;
        }
    }
}

void EScriptSpriteManager::ColorSprite(void *sprite, Color color) // 0x00559200
{
    EListNode *node = GetSprites();
    while (node) {
        EOverlaySprite *s = (EOverlaySprite *)ListNext(node);
        if (s->m_handle == sprite) {
            s->m_color = color;
            break;
        }
    }
}

#ifdef _M_IX86

#include <string.h>

// ---------------------------------------------------------------------------
// 0x00506cb0 (231 B): Cheat-code button combo handler
// ---------------------------------------------------------------------------
extern float g_cheatLastTime_506cb0;

struct EInputState_506cb0 {
    unsigned char pad0[0x16];
    unsigned char m_16;
    unsigned char m_17;
    unsigned char pad18[4];
    unsigned char m_1c[12];
};

class GameApp_506cb0 {
public:
    unsigned char pad0[0x158];
    double m_158;
    unsigned char pad160[0x9579 - 0x160];
    unsigned char m_9579;
    unsigned char pad957a[0x9df4 - 0x957a];
    unsigned char m_9df4[8];
    int m_9dfc;

    inline double GetTimeMs() { return m_158 * 1000.0; }
    void RecordButton(int btn);
    void UpdateCheatCodes(EInputState_506cb0 *input);
};

void GameApp_506cb0::UpdateCheatCodes(EInputState_506cb0 *input) {
    if (m_9579)
        return;
    if (m_9dfc) {
        if (GetTimeMs() - g_cheatLastTime_506cb0 > 500.0) {
            memset(m_9df4, 0, 8);
            m_9dfc = 0;
        }
    }
    if (input->m_16 && input->m_17) {
        for (unsigned char i = 0; i < 12; ++i) {
            if (i == 6 || i == 7)
                continue;
            if (input->m_1c[i]) {
                RecordButton(i);
                g_cheatLastTime_506cb0 = (float)(m_158 * 1000.0);
                break;
            }
        }
    }
}

// ---------------------------------------------------------------------------
// 0x004a1300 (218 B): Derived EAnimCtrl ctor
// ---------------------------------------------------------------------------
struct EMat4_4a1300 {
    float m[16];
    inline EMat4_4a1300 &operator=(const EMat4_4a1300 &o) {
        memcpy(this, &o, sizeof(*this));
        return *this;
    }
};
extern EMat4_4a1300 g_identityMat_4a1300;

class EAnimCtrlBase_4a1300 {
public:
    unsigned char pad0[0x19c];
    EAnimCtrlBase_4a1300(void *a, void *b);
    virtual ~EAnimCtrlBase_4a1300();
};

class ESoftLineParticleEntity_4a1300 : public EAnimCtrlBase_4a1300 {
public:
    float m_1a0;
    float m_1a4;
    int m_1a8;
    float m_1ac;
    float m_1b0;
    unsigned char pad1b4[0x1d1 - 0x1b4];
    unsigned char m_1d1;
    unsigned char pad1d2[0x1e0 - 0x1d2];
    EMat4_4a1300 m_1e0;
    int m_220;
    int m_224;
    int m_228;
    int m_22c;
    unsigned char pad230[0x10];
    int m_240;
    unsigned char m_244;

    ESoftLineParticleEntity_4a1300(void *a, void *b);
};

ESoftLineParticleEntity_4a1300::ESoftLineParticleEntity_4a1300(void *a, void *b)
    : EAnimCtrlBase_4a1300(a, b) {
    m_1e0 = g_identityMat_4a1300;
    m_22c = 0;
    m_244 = 0;
    m_1d1 = 0;
    m_220 = 0;
    m_224 = 0;
    m_228 = 0;
    m_240 = 0;
    m_1a0 = 0.2f;
    m_1a4 = 0.2f;
    m_1ac = 5.0f;
    m_1b0 = 0.3f;
}

// ---------------------------------------------------------------------------
// 0x0062b3e0 (196 B): EJournal tab activate switch
// ---------------------------------------------------------------------------
class EJournalTab_62b3e0 {
public:
    virtual void V0();
    virtual void V1();
    virtual void V2();
    virtual void V3();
};

class EInGamePage_62b3e0 {
public:
    unsigned char pad0[0x100];
    EJournalTab_62b3e0 *m_100;
    unsigned char pad104[0x184 - 0x104];
    EJournalTab_62b3e0 *m_184;
    EJournalTab_62b3e0 *m_188;
    EJournalTab_62b3e0 *m_18c;
    EJournalTab_62b3e0 *m_190;
    unsigned char pad194[8];
    int m_19c;

    void IncrementMenuSelectionRow();
};

void EInGamePage_62b3e0::IncrementMenuSelectionRow() {
    if (m_100 == (EJournalTab_62b3e0 *)this) {
        switch (m_19c) {
        case 0:
            m_18c->V1();
            break;
        case 1:
            break;
        case 2:
            break;
        case 3:
            m_184->V1();
            break;
        case 4:
            m_188->V1();
            break;
        case 5:
            m_190->V1();
            break;
        }
    } else {
        m_100->V3();
    }
}

// ---------------------------------------------------------------------------
// 0x00689150 (185 B): D3DFORMAT -> ETextureFormat
// ---------------------------------------------------------------------------
int D3DFormatToETextureFormat_689150(int fmt) {
    switch (fmt) {
    case 0x15: return 0;
    case 0x16: return 1;
    case 0x1a: return 2;
    case 0x19: return 3;
    case 0x18: return 4;
    case 0x17: return 5;
    case 0x1c: return 6;
    case 0x32: return 7;
    case 0x31545844: return 9;
    case 0x33545844: return 10;
    case 0x35545844: return 11;
    case 0x3c: return 12;
    case 0x40: return 13;
    case 0x29: return 14;
    default: return 0;
    }
}

// ---------------------------------------------------------------------------
// 0x004f2fb0 (171 B): EFigmentViewer::Close
// ---------------------------------------------------------------------------
struct EResMgr_4f2fb0 {
    void ReleaseTexture(void *tex, int flag);
};
struct ERenderer_4f2fb0 {
    void ReleaseTexture(void *tex, int flag);
};
struct EGameApp_4f2fb0 {
    unsigned char pad0[0x194];
    ERenderer_4f2fb0 *m_renderer;
    int m_198;
    EResMgr_4f2fb0 *m_resMgr;
};
extern EGameApp_4f2fb0 *g_app_4f2fb0;

class EFigmentControlHandler_4f2fb0 {
public:
    unsigned char pad0[0x230];
    unsigned char m_230;
    unsigned char m_231;
    unsigned char m_232;
    unsigned char pad233[0x290 - 0x233];
    void *m_290;
    void *m_294[4];

    void Shutdown();
};

void EFigmentControlHandler_4f2fb0::Shutdown() {
    for (int i = 0; i < 4; ++i) {
        if (m_294[i])
            g_app_4f2fb0->m_resMgr->ReleaseTexture(m_294[i], 1);
    }
    if (m_290)
        g_app_4f2fb0->m_renderer->ReleaseTexture(m_290, 1);
    m_290 = 0;
    m_230 = 0;
    m_231 = 0;
    m_232 = 0;
}

// ---------------------------------------------------------------------------
// 0x0061bbf0 (163 B): Container ctor
// ---------------------------------------------------------------------------
struct ESubArrA_61bbf0 {
    int a, b, c;
    ESubArrA_61bbf0(int x, int y);
};
struct ESubArrB_61bbf0 {
    int a, b, c;
    ESubArrB_61bbf0(int x, int y);
};
class EUserInterfaceManager_61bbf0 {
public:
    int m_0;
    int m_4;
    int m_8;
    int m_c;
    int m_10;
    int m_14;
    int m_18;
    int m_1c;
    int m_20;
    int m_24;
    int m_28;
    int m_2c;
    int m_30;
    int m_34;
    ESubArrA_61bbf0 m_38;
    ESubArrB_61bbf0 m_44;

    EUserInterfaceManager_61bbf0();
};

EUserInterfaceManager_61bbf0::EUserInterfaceManager_61bbf0()
    : m_38(0, 0), m_44(0, 0) {
    m_4 = 0;
    m_8 = 0;
    m_c = 0;
    m_0 = 0;
    m_10 = 0;
    m_14 = 0;
    m_1c = 0;
    m_20 = 0;
    m_24 = 0;
    m_18 = 0;
    m_28 = 0;
    m_2c = 0;
}

// ---------------------------------------------------------------------------
// 0x0048cf70 (162 B): Blend rate setter
// ---------------------------------------------------------------------------
extern const float kEps_48cf70;

class EBlendAnim_48cf70 {
public:
    unsigned char pad0[0x10f];
    bool m_10f;
    float m_110;
    float m_114;
    float m_118;

    void Reset();
    void SetAutoBlend(bool enable, float duration);
};

void EBlendAnim_48cf70::SetAutoBlend(bool enable, float duration) {
    Reset();
    m_10f = enable;
    if (enable) {
        if (duration > kEps_48cf70) {
            m_114 = 1.0f / duration;
            m_118 = 0.0f;
        } else if (duration < -kEps_48cf70) {
            m_114 = 1.0f / -duration;
        } else {
            m_10f = false;
            m_114 = 0.0f;
        }
    } else {
        m_114 = 0.0f;
    }
}

// ---------------------------------------------------------------------------
// 0x00403b80 (157 B): DirectInput mouse acquire/unacquire
// ---------------------------------------------------------------------------
struct IDIDev_403b80 {
    virtual int __stdcall V0() = 0;
    virtual int __stdcall V1() = 0;
    virtual int __stdcall V2() = 0;
    virtual int __stdcall V3() = 0;
    virtual int __stdcall V4() = 0;
    virtual int __stdcall V5() = 0;
    virtual int __stdcall V6() = 0;
    virtual int __stdcall Acquire() = 0;
    virtual int __stdcall Unacquire() = 0;
};
extern IDIDev_403b80 *g_mouseDev_403b80;
extern bool g_mouseAcq_403b80;
extern "C" {
__declspec(dllimport) void *__stdcall SetCursor_403b80(void *h);
__declspec(dllimport) void *__stdcall LoadCursorA_403b80(void *hInst, const char *name);
}

void AcquireMouse_403b80(bool acquire) {
    if (!g_mouseDev_403b80)
        return;
    if (acquire && g_mouseAcq_403b80)
        return;
    if (acquire) {
        int hr = g_mouseDev_403b80->Acquire();
        if (hr == 0) {
            g_mouseAcq_403b80 = true;
            SetCursor_403b80(0);
        } else if (hr == 1) {
            g_mouseAcq_403b80 = true;
        }
    } else {
        g_mouseDev_403b80->Unacquire();
        g_mouseAcq_403b80 = false;
        SetCursor_403b80(LoadCursorA_403b80(0, (const char *)0x7f00));
    }
}

// ---------------------------------------------------------------------------
// 0x00402960 (148 B): DirectInput keyboard init
// ---------------------------------------------------------------------------
struct IDIDevKbd_402960 {
    virtual int __stdcall V0() = 0;
    virtual int __stdcall V1() = 0;
    virtual int __stdcall V2() = 0;
    virtual int __stdcall V3() = 0;
    virtual int __stdcall V4() = 0;
    virtual int __stdcall V5() = 0;
    virtual int __stdcall V6() = 0;
    virtual int __stdcall V7() = 0;
    virtual int __stdcall V8() = 0;
    virtual int __stdcall V9() = 0;
    virtual int __stdcall V10() = 0;
    virtual int __stdcall SetDataFormat(const void *fmt) = 0;
    virtual int __stdcall V12() = 0;
    virtual int __stdcall SetCooperativeLevel(void *hwnd, unsigned int flags) = 0;
};
struct IDI_402960 {
    virtual int __stdcall V0() = 0;
    virtual int __stdcall V1() = 0;
    virtual int __stdcall V2() = 0;
    virtual int __stdcall CreateDevice(const void *guid, IDIDevKbd_402960 **out, void *unk) = 0;
};
extern IDI_402960 *g_di_402960;
extern IDIDevKbd_402960 *g_kbdDev_402960;
extern const char g_guidSysKbd_402960[];
extern const char g_dfDIKbd_402960[];

int InitKeyboard_402960(void *hwnd) {
    if (!g_di_402960)
        return (int)0x80004005;
    int hr = g_di_402960->CreateDevice(g_guidSysKbd_402960, &g_kbdDev_402960, 0);
    if (hr < 0)
        return hr;
    hr = g_kbdDev_402960->SetDataFormat(g_dfDIKbd_402960);
    if (hr < 0)
        return hr;
    hr = g_kbdDev_402960->SetCooperativeLevel(hwnd, 6);
    if (hr < 0)
        return hr;
    return 0;
}

// ---------------------------------------------------------------------------
// 0x00488ca0 (130 B) & 0x00428080 (127 B): Bitfield ctors
// ---------------------------------------------------------------------------
class EBitObjA_488ca0 {
public:
    unsigned int m_type : 5;
    unsigned int m_unused0 : 27;
    unsigned int m_flag : 1;
    unsigned int m_unused1 : 31;
    int m_8;
    short m_c;
    short m_e;
    short m_10;

    inline void SetFlag(int v) { m_flag = v; }
    EBitObjA_488ca0(unsigned int t);
};

EBitObjA_488ca0::EBitObjA_488ca0(unsigned int t) {
    m_type = t;
    m_unused0 = 0;
    SetFlag(0);
    m_unused1 = 0;
    m_8 = 0;
    m_c = 0;
    m_e = 0x7fff;
    m_10 = 0x4000;
}

class EBitObjB_428080 {
public:
    unsigned int m_type : 5;
    unsigned int m_unused0 : 27;
    unsigned int m_flag : 1;
    unsigned int m_unused1 : 31;
    int m_8;
    short m_c;
    short m_e;
    short m_10;

    inline void SetFlag(int v) { m_flag = v; }
    EBitObjB_428080(unsigned int t);
};

EBitObjB_428080::EBitObjB_428080(unsigned int t) {
    m_type = t;
    m_unused0 = 0;
    SetFlag(0);
    m_unused1 = 0;
    m_8 = 0;
    m_c = 0;
    m_e = 0x7fff;
    m_10 = 0;
}

// ---------------------------------------------------------------------------
// 0x00549720 (125 B): Derived EControlHandler::CleanupReferences
// ---------------------------------------------------------------------------
struct EEntity_549720 {
    unsigned char pad0[0x64];
    unsigned int m_64;
    inline bool IsDeleted() { return (m_64 & 3) != 0; }
};
class ECtrlBase_549720 {
public:
    void Update();
};
class RailControlHandler_549720 : public ECtrlBase_549720 {
public:
    unsigned char pad0[0x230];
    EEntity_549720 *m_230;
    unsigned char pad234[0x2a0 - 0x234];
    EEntity_549720 *m_2a0;

    void CleanupReferences();
};

void RailControlHandler_549720::CleanupReferences() {
    ECtrlBase_549720::Update();
    if (m_230 && m_230->IsDeleted())
        m_230 = 0;
    if (m_2a0 && m_2a0->IsDeleted())
        m_2a0 = 0;
}

// ---------------------------------------------------------------------------
// 0x0049b7a0 (123 B): Polyline draw loop
// ---------------------------------------------------------------------------
struct EVec3_49b7a0 {
    float x, y, z;
};
class ELineParticleEntity_49b7a0 {
public:
    unsigned char pad0[0xd4];
    float m_d8;
    unsigned char pad_dc[0x124 - 0xdc];
    unsigned char m_124 : 1;

    virtual void V0();  virtual void V1();  virtual void V2();  virtual void V3();
    virtual void V4();  virtual void V5();  virtual void V6();  virtual void V7();
    virtual void V8();  virtual void V9();  virtual void V10(); virtual void V11();
    virtual void V12(); virtual void V13(); virtual void V14(); virtual void V15();
    virtual void V16(); virtual void V17(); virtual void V18(); virtual void V19();
    virtual void V20(); virtual void V21(); virtual void V22(); virtual void V23();
    virtual void V24(); virtual void V25(); virtual void V26(); virtual void V27();
    virtual void V28(); virtual void V29(); virtual void V30(); virtual void V31();
    virtual void V32(); virtual void V33(); virtual void V34();
    virtual void V35(EVec3_49b7a0 *a, EVec3_49b7a0 *b, float w, int c);

    void DrawLine(EVec3_49b7a0 *pts, int count, int arg3);
};

void ELineParticleEntity_49b7a0::DrawLine(EVec3_49b7a0 *pts, int count, int arg3) {
    for (int i = 0; i < count - 1; ++i) {
        V35(&pts[i], &pts[i + 1], m_d8, arg3);
    }
    m_124 = 1;
}

#endif

