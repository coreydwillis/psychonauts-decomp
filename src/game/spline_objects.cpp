// The objects every entity can have for its spline path and spline collision. The unnamed
// members are only known by their first value.
#include "engine.h"
#include "classes.h"

// Lets go of entities that are being deleted.
void ESplineController::RemoveDeleted() // 0x005e2290
{
    if (m_splineEntity && m_splineEntity->IsDeleted())
        m_splineEntity = 0;
    if (m_controller && m_controller->IsDeleted()) {
        m_controller = 0;
        m_follow = false;
    }
}

// Makes the controller the first time.
ESplineController *EEntity::getSplineController() // 0x00420ff0
{
    if (!m_splineController) {
        m_splineController = new ESplineController;
        m_splineController->SetPathManager(g_game->GetPathManager());
    }
    return m_splineController;
}

ESplineCollision::ESplineCollision(EEntity *owner) // 0x004301c0
    : m_owner(owner), m_radius(0.0f), m_20(EMatrix::IDENTITY), m_60(EMatrix::IDENTITY), m_color(1.0f, 1.0f, 1.0f, 0.7f),
      m_b0(0, false), m_bc(0, false), m_c8(0, false), m_d4(0, false), m_e0(0, false)
{
    m_ec = 0;
    m_f0 = false;
    rebuild(false);
}

#ifdef _M_IX86

#include <malloc.h>

struct EVec3_b45 {
    float x, y, z;
    EVec3_b45() {}
    EVec3_b45(float a, float b, float c) { x = a; y = b; z = c; }
};
struct __declspec(align(16)) EMat4_b45 {
    float m[16];
    EMat4_b45() {}
    EMat4_b45 operator*(const EMat4_b45 &o) const;
};

// 0x005dd940 (72 B): ESaylineManager::IsLineDone
struct ESayline_5dd940 {
    unsigned char pad0[0x18];
    bool m_18;
    inline bool IsDone() { return m_18; }
};
class ESaylineMgr_5dd940 {
public:
    unsigned char pad0[0x3c];
    ESayline_5dd940 *m_lines[2];
    bool IsLineDone(unsigned short idx);
};
bool ESaylineMgr_5dd940::IsLineDone(unsigned short idx) {
    if ((int)idx < 0 || (int)idx > 1) return true;
    ESayline_5dd940 *l = m_lines[idx];
    if (!l) return true;
    return l->IsDone();
}

// 0x006ee390 (76 B): InitInvScale
extern EVec3_b45 g_scale_6ee390;
extern EVec3_b45 g_invScale_6ee390;
void InitInvScale_6ee390() {
    EVec3_b45 tmp;
    tmp.x = 1.0f / g_scale_6ee390.x;
    tmp.y = 1.0f / g_scale_6ee390.y;
    tmp.z = 1.0f / g_scale_6ee390.z;
    g_invScale_6ee390.x = tmp.x;
    g_invScale_6ee390.y = tmp.y;
    g_invScale_6ee390.z = tmp.z;
}

// 0x004b64e0 (121 B): Derived ctor with EVec3 members
struct EVec3Init_4b64e0 {
    float x, y, z;
    inline void Set(float a, float b, float c) { x = a; y = b; z = c; }
};
class EBase_4b64e0 {
public:
    int m_4, m_8, m_c;
    EBase_4b64e0();
    virtual ~EBase_4b64e0();
};
class EDerived_4b64e0 : public EBase_4b64e0 {
public:
    int m_10;
    EVec3Init_4b64e0 m_14;
    EVec3Init_4b64e0 m_20;
    EDerived_4b64e0();
};
EDerived_4b64e0::EDerived_4b64e0() {
    m_10 = 0;
    m_14.Set(0.0f, 0.0f, 0.0f);
    m_20.Set(50.0f, 0.0f, 0.0f);
    m_8 = 3;
}

// 0x00534e50 (121 B): Derived EGameApp dtor with 2 Steam callbacks
extern "C" __declspec(dllimport) void __cdecl SteamUnreg_534e50(void *cb);
struct ESteamCBA_534e50 {
    unsigned char m_flags;
    unsigned char pad[0xf];
    virtual void V0();
    inline ~ESteamCBA_534e50() { if (m_flags & 1) SteamUnreg_534e50(this); }
};
struct ESteamCBB_534e50 {
    unsigned char m_flags;
    unsigned char pad[0xf];
    virtual void V0();
    inline ~ESteamCBB_534e50() { if (m_flags & 1) SteamUnreg_534e50(this); }
};
class EAppBase_534e50 {
public:
    unsigned char pad4[0x9e04];
    virtual ~EAppBase_534e50();
};
class EAppSub_534e50 : public EAppBase_534e50 {
public:
    ESteamCBA_534e50 m_9e08;
    ESteamCBB_534e50 m_9e1c;
    virtual ~EAppSub_534e50();
};
EAppSub_534e50::~EAppSub_534e50() {}

// 0x00636f20 (137 B): Recursive tree node counter
struct EDataArray_636f20;
struct EPoolElem_636f20 {
    int m_0;
    EDataArray_636f20 *m_child;
    int m_8;
    int m_ids[1];
};
struct EDataArray_636f20 {
    unsigned char pad0[0xc];
    int m_count;
    int m_total;
    EPoolElem_636f20 *ElementTryToGet(int id);
};
void CountNodes_636f20(EDataArray_636f20 *arr, int *ids, int *total) {
    *total += arr->m_total;
    int count = arr->m_count;
    for (int i = 0; i < count; ++i) {
        EPoolElem_636f20 *elem = arr->ElementTryToGet(ids[i]);
        if (elem && elem->m_child && elem->m_child->m_total > 0) {
            CountNodes_636f20(elem->m_child, elem->m_ids, total);
        }
    }
}

// 0x004c5870 (88 B): FindIndex
class EIdxFinder_4c5870 {
public:
    unsigned char pad0[0x24c];
    int m_24c;
    int FindIndex(int target);
};
int EIdxFinder_4c5870::FindIndex(int target) {
    int k = 0;
    int unused = 0;
    for (int i = 0; i < m_24c; ++i) {
        if (target == i) return k;
        k++;
    }
    return -1;
}

// 0x00674ad0 (45 B): ELoadMenu::LoadBg
struct EResMgr_674ad0 {
    void *LoadTexture(const char *path, int a, int b);
};
struct EGameApp_674ad0 {
    unsigned char pad0[0x19c];
    EResMgr_674ad0 *m_resMgr;
};
extern EGameApp_674ad0 *g_app_674ad0;
class ELoadMenu_674ad0 {
public:
    unsigned char pad0[0xf4];
    void *m_f4;
    void LoadBg();
};
void ELoadMenu_674ad0::LoadBg() {
    m_f4 = g_app_674ad0->m_resMgr->LoadTexture("Workresource\\Textures\\MenuUi\\Load_Save\\LoadGameBackground.tga", 1, 0);
}

// 0x0051caa0 (43 B): Delete m_0
struct EAligned_51caa0 {
    static void operator delete(void *p) { _aligned_free(p); }
};
class EPtrClear_51caa0 {
public:
    EAligned_51caa0 *m_0;
    void Clear();
};
void EPtrClear_51caa0::Clear() {
    delete m_0;
    m_0 = 0;
}

// 0x00542110 (32 B): EControlHandler::Reset + zero m_230
class ECtrlResetBase_542110 {
public:
    void Reset();
};
class ECtrlResetSub_542110 : public ECtrlResetBase_542110 {
public:
    unsigned char pad0[0x230];
    int m_230;
    void Reset();
};
void ECtrlResetSub_542110::Reset() {
    ECtrlResetBase_542110::Reset();
    m_230 = 0;
}

// 0x004a8540 (32 B): UpdateLifetime + zero m_120
class EEmitterB_4a8540 {
public:
    unsigned char pad0[0x120];
    int m_120;
    void UpdateLifetime();
    void ClearState();
};
void EEmitterB_4a8540::ClearState() {
    UpdateLifetime();
    m_120 = 0;
}

// 0x0067f210 (280 B) & 0x0067f110 (253 B): Shadow projection matrices
extern EMat4_b45 ScaleMatrix_b45(float x, float y, float z);
extern EMat4_b45 TranslationMatrix_b45(float x, float y, float z);
extern EMat4_b45 LookAtMatrix_b45(const EVec3_b45 &eye, const EVec3_b45 &at, const EVec3_b45 &up);
extern EMat4_b45 OrthoMatrix_b45(float w, float h, float zn, float zf);
extern EMat4_b45 PerspectiveMatrix_b45(float fov, float aspect, float zn, float zf);

EMat4_b45 MakeOrthoShadowMatrix_67f210(const EVec3_b45 &eye, const EVec3_b45 &at, const EVec3_b45 &up,
                                       float w, float h, float zn, float zf) {
    EMat4_b45 bias = TranslationMatrix_b45(0.5f, 0.5f, 0.0f) * ScaleMatrix_b45(0.5f, 0.5f, 1.0f);
    EMat4_b45 view = LookAtMatrix_b45(eye, at, up);
    EMat4_b45 proj = OrthoMatrix_b45(w, h, zn, zf);
    EMat4_b45 r = bias * proj * view;
    r.m[2] = 0.0f;
    r.m[6] = 0.0f;
    r.m[10] = 0.0f;
    r.m[14] = 1.0f;
    return r;
}

EMat4_b45 MakePerspShadowMatrix_67f110(const EVec3_b45 &eye, const EVec3_b45 &at, const EVec3_b45 &up,
                                       float fov, float aspect, float zn, float zf) {
    EMat4_b45 bias = TranslationMatrix_b45(0.5f, 0.5f, 0.0f) * ScaleMatrix_b45(0.5f, 0.5f, 1.0f);
    EMat4_b45 view = LookAtMatrix_b45(eye, at, up);
    EMat4_b45 proj = PerspectiveMatrix_b45(fov, aspect, zn, zf);
    EMat4_b45 r = bias * proj * view;
    return r;
}

// 0x00650dc0 (176 B): PollSkipInput
struct EGameApp_650dc0 {
    unsigned char pad0[0x8294 - 4];
    unsigned char m_8294[0x82b0 - 0x8294];
    unsigned char m_82b0;
    unsigned char m_82b1;
    unsigned char pad82b2[9];
    unsigned char m_82bb;
    unsigned char pad82bc[0x8314 - 0x82bc];
    unsigned char m_8314[0x9035 - 0x8314];
    unsigned char m_9035 : 1;

    virtual void V0();  virtual void V1();  virtual void V2();  virtual void V3();
    virtual void V4();  virtual void V5();  virtual void V6();  virtual void V7();
    virtual void V8();  virtual void V9();  virtual void V10(); virtual void V11();
    virtual void V12(void *a, void *b);
};
extern EGameApp_650dc0 *g_app_650dc0;
extern float g_idle_650dc0;
bool PollSkipInput_650dc0() {
    g_app_650dc0->V12(g_app_650dc0->m_8294, g_app_650dc0->m_8314);
    if (g_app_650dc0->m_82b0 || g_app_650dc0->m_82bb || g_app_650dc0->m_82b1) {
        g_app_650dc0->m_82b0 = 0;
        g_app_650dc0->m_82bb = 0;
        g_app_650dc0->m_82b1 = 0;
        g_idle_650dc0 = 0.0f;
        g_app_650dc0->m_9035 = 1;
        return true;
    }
    return false;
}

// 0x00431a00 (165 B): GetWorldBox
struct EBox_431a00 {
    float b[6];
    void Transform(const EMat4_b45 &m);
};
struct EPhys_431a00 {
    unsigned char pad0[0x10];
    EMat4_b45 m_10;
};
struct EEnt_431a00 {
    unsigned char pad0[0x10];
    EPhys_431a00 *m_10;
};
class ECollBox_431a00 {
public:
    EEnt_431a00 *m_0;
    int m_4;
    EBox_431a00 m_8;
    unsigned char pad20[0x40];
    EMat4_b45 m_60;
    EBox_431a00 GetWorldBox();
};
EBox_431a00 ECollBox_431a00::GetWorldBox() {
    EBox_431a00 box = m_8;
    EPhys_431a00 *phys = m_0->m_10;
    EMat4_b45 m = phys->m_10 * m_60;
    box.Transform(m);
    return box;
}

#endif

