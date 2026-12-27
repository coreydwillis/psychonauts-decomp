// Dialogue line queue queries reconstructed from the supported Steam PE32.
// Class layout names are provisional.
#include "engine.h"

bool ESayLineDisplayManager::IsDialogDone(EScriptObject *speaker) // 0x005dd990
{
    for (int i = 0; i < 1; i++) {
        ESayline *line = m_lines[i];
        if (!line)
            continue;
        if (line->GetSpeaker() == speaker)
            return line->IsDone();
    }
    return true;
}

EScriptObject *ESayLineDisplayManager::GetCurrentSaylineScriptObject() // 0x005dcf40
{
    if (m_lines[0] && m_lines[0]->GetSpeaker() && !m_lines[0]->GetSpeaker()->IsPendingKill())
        return m_lines[0]->GetSpeaker();
    return 0;
}

// 0x005dbff0. Without all, only lines still playing are removed.
bool ESayLineDisplayManager::DeleteAllDialog(bool all)
{
    bool removed = false;
    if (m_lines[0] && (all || !m_lines[0]->IsFinished())) {
        removed = true;
        Remove(m_lines[0]->GetSpeaker());
    }
    if (m_lines[1] && (all || !m_lines[1]->IsFinished())) {
        Remove(m_lines[1]->GetSpeaker());
        removed = true;
    }
    return removed;
}

#ifdef _M_IX86

#include <string.h>
#include <malloc.h>

// 0x004c37b0 (200 B): Rail/path state reset
struct ECurve_4c37b0 {
    unsigned char pad[0x14];
    void SetRamp(float a, float b);
};
class ERail_4c37b0 {
public:
    int m_0, m_4;
    unsigned char pad8[0x14];
    int m_1c;
    unsigned char pad20[8];
    int m_28;
    float m_2c;
    unsigned char pad30[0xc];
    float m_3c, m_40, m_44, m_48, m_4c;
    ECurve_4c37b0 m_50;
    ECurve_4c37b0 m_64;
    float m_78, m_7c;
    int m_80, m_84;
    unsigned char m_88;
    void Reset();
};
void ERail_4c37b0::Reset() {
    m_2c = 0.0f;
    m_4c = 0.0f;
    if (m_88) {
        int n = m_4;
        m_1c = n;
    }
    m_28 = 2;
    m_3c = 0.0f;
    m_44 = 1.0f;
    m_48 = 1.0f;
    m_40 = 100.0f;
    m_78 = 1.0f;
    m_7c = 0.0f;
    m_64.SetRamp(0.0f, 0.0f);
    m_50.SetRamp(0.0f, 0.0f);
    m_80 = 0;
    m_84 = m_1c - 1;
}

// 0x0062b4c0 (196 B): EJournal::OnDeactivateTab
class EJournalTab_62b4c0 {
public:
    virtual void V0();
    virtual void V1();
    virtual void V2();
    virtual void V3();
    virtual void V4();
};
class EInGamePage_62b4c0 {
public:
    unsigned char pad0[0x100];
    EJournalTab_62b4c0 *m_100;
    unsigned char pad104[0x184 - 0x104];
    EJournalTab_62b4c0 *m_184, *m_188, *m_18c, *m_190;
    unsigned char pad194[8];
    int m_19c;
    void DecrementMenuSelectionRow();
};
void EInGamePage_62b4c0::DecrementMenuSelectionRow() {
    if (m_100 == (EJournalTab_62b4c0 *)this) {
        switch (m_19c) {
        case 0: m_18c->V2(); break;
        case 1: break;
        case 2: break;
        case 3: m_184->V2(); break;
        case 4: m_188->V2(); break;
        case 5: m_190->V2(); break;
        }
    } else {
        m_100->V4();
    }
}

// 0x00546b10 (123 B): CheckProfileOverride
struct EProfCreate_546b10 {
    unsigned char pad0[0x238];
    unsigned char m_238;
    void Open();
};
struct EProfMgr_546b10 {
    unsigned char pad0[0x47c8];
    int m_47c8;
};
struct EGameApp_546b10 {
    unsigned char pad0[0x82b0];
    unsigned char m_82b0, m_82b1;
    unsigned char pad82b2[0x88c4 - 0x82b2];
    EProfCreate_546b10 *m_88c4;
    unsigned char pad88c8[0x8c80 - 0x88c8];
    EProfMgr_546b10 *m_8c80;
};
extern EGameApp_546b10 *g_app_546b10;
extern "C" __declspec(dllimport) void __stdcall PostQuitMessage_546b10(int code);
bool CheckProfileOverride_546b10() {
    if (g_app_546b10->m_82b0) {
        g_app_546b10->m_88c4->Open();
        EProfMgr_546b10 *pm = g_app_546b10->m_8c80;
        pm->m_47c8 = 0;
        g_app_546b10->m_88c4->m_238 = 1;
        return true;
    } else if (g_app_546b10->m_82b1) {
        PostQuitMessage_546b10(0);
        return true;
    }
    return false;
}

// 0x0052d290 (120 B): WaitForThread
struct EThreadMgr_52d290 {
    unsigned char pad0[0x4c];
    void *m_4c;
    unsigned char m_50;
    unsigned char pad51[0xd4 - 0x51];
    float m_d4;
    void Cleanup();
};
extern EThreadMgr_52d290 *g_tmgr_52d290;
extern bool g_tflag_52d290;
extern "C" __declspec(dllimport) int __stdcall GetExitCodeThread_52d290(void *h, unsigned long *code);
void WaitForThread_52d290() {
    if (!g_tmgr_52d290)
        return;
    if (!g_tflag_52d290)
        return;
    g_tmgr_52d290->m_50 = 1;
    unsigned long code = 0x103;
    while (g_tmgr_52d290->m_d4 > 0.0 && (!GetExitCodeThread_52d290(g_tmgr_52d290->m_4c, &code) || code == 0x103)) {
    }
    g_tmgr_52d290->Cleanup();
}

// 0x004283f0 (118 B): EPool::GetHandle
struct EPoolItem_4283f0 {
    unsigned short m_flags;
    unsigned char pad[0x34 - 2];
};
class EPool_4283f0 {
public:
    unsigned int m_type : 5;
    unsigned int m_count : 27;
    int m_4;
    EPoolItem_4283f0 *m_base;
    unsigned short GetHandle(EPoolItem_4283f0 *item);
};
unsigned short EPool_4283f0::GetHandle(EPoolItem_4283f0 *item) {
    if (item->m_flags & 1)
        return 0xffff;
    unsigned short idx = (unsigned short)(item - m_base);
    if (idx >= m_count)
        return 0xffff;
    return (unsigned short)(((unsigned short)(((unsigned short)((item->m_flags >> 1) & 0)) & 0))
                          | ((unsigned short)(idx & 0x7fff)));
}

// 0x00536b20 (108 B) & 0x00536ab0 (108 B): Steam callback register
extern "C" {
__declspec(dllimport) void __cdecl SteamUnreg_536b20(void *cb);
__declspec(dllimport) void __cdecl SteamReg_536b20(void *cb, int id);
}
class ESteamCB_536b20 {
public:
    int m_0;
    unsigned char m_flags;
    unsigned char pad5[7];
    void *m_c;
    void *m_10;
    void RegisterA(void *fn, void *ctx);
    void RegisterB(void *fn, void *ctx);
};
void ESteamCB_536b20::RegisterA(void *fn, void *ctx) {
    if (!fn || !ctx) return;
    if (m_flags & 1) SteamUnreg_536b20(this);
    if (0) m_flags |= 2;
    m_c = fn;
    m_10 = ctx;
    SteamReg_536b20(this, 0x44e);
}
void ESteamCB_536b20::RegisterB(void *fn, void *ctx) {
    if (!fn || !ctx) return;
    if (m_flags & 1) SteamUnreg_536b20(this);
    if (0) m_flags |= 2;
    m_c = fn;
    m_10 = ctx;
    SteamReg_536b20(this, 0x44d);
}

// 0x004ce500 (105 B) & 0x004ce490 (102 B): SetMat bit 3 / bit 2
struct EMat4_4ce500 {
    float m[16];
    inline EMat4_4ce500 &operator=(const EMat4_4ce500 &o) {
        memcpy(this, &o, sizeof(*this));
        return *this;
    }
};
class ECamera_4ce500 {
public:
    unsigned char pad0[0x50];
    EMat4_4ce500 m_50;
    unsigned char pad90[0x40];
    EMat4_4ce500 m_d0;
    unsigned char pad110[0x530 - 0x110];
    unsigned char m_b0 : 2;
    unsigned char m_b2 : 1;
    unsigned char m_b3 : 1;

    void Update(int a, float b);
    void SetFixedProjectionMatrix(bool enable, EMat4_4ce500 *mat, bool update);
    void SetFixedViewMatrix(bool enable, EMat4_4ce500 *mat, bool update);
};
void ECamera_4ce500::SetFixedProjectionMatrix(bool enable, EMat4_4ce500 *mat, bool update) {
    m_b3 = enable;
    if (mat) m_d0 = *mat;
    if (update) Update(0, 0.0f);
}
void ECamera_4ce500::SetFixedViewMatrix(bool enable, EMat4_4ce500 *mat, bool update) {
    m_b2 = enable;
    if (mat) m_50 = *mat;
    if (update) Update(0, 0.0f);
}

// 0x00421170 (90 B): SetBit5 + virtual notify
class EEntity_421170 {
public:
    unsigned char pad0[0x60];
    unsigned int m_b0 : 5;
    unsigned int m_b5 : 1;
    virtual void V0();
    virtual void V1();
    virtual void V2();
    void SetDomainIsSleeping(bool v);
};
void EEntity_421170::SetDomainIsSleeping(bool v) {
    if ((unsigned int)v != m_b5) {
        unsigned char old = (unsigned char)m_b5;
        m_b5 = v;
        V2();
    }
}

// 0x00489f10 (79 B): Deleting dtor with refcount > 1 check
struct EAlignedBuf_489f10 {
    static void operator delete(void *p) { _aligned_free(p); }
};
class ERefBuf_489f10 {
public:
    EAlignedBuf_489f10 *m_4;
    int m_8;
    unsigned int m_c;
    static void operator delete(void *p) { _aligned_free(p); }
    virtual ~ERefBuf_489f10() {
        if (m_c > 1)
            delete m_4;
    }
    ERefBuf_489f10();
};
ERefBuf_489f10::ERefBuf_489f10() {}

// 0x004c3760 (68 B): Deleting dtor with ContextListBase member
class EListBase_4c3760 {
public:
    int a, b, c;
    void Clear();
    ~EListBase_4c3760();
};
class EListOwner_4c3760 {
public:
    EListBase_4c3760 m_4;
    static void operator delete(void *p) { _aligned_free(p); }
    virtual ~EListOwner_4c3760() {
        m_4.Clear();
    }
    EListOwner_4c3760();
};
EListOwner_4c3760::EListOwner_4c3760() {}

// 0x00558b30 (67 B): Pop & delete list + zero m_18
struct EAlignedItem_558b30 {
    static void operator delete(void *p) { _aligned_free(p); }
};
class EScriptSpriteManager_558b30 {
public:
    int m_0;
    unsigned char pad4[0x14];
    int m_18;
    inline bool IsEmpty() { return m_0 == 0; }
    EAlignedItem_558b30 *PopFront();
    void PurgeSprites();
};
void EScriptSpriteManager_558b30::PurgeSprites() {
    while (!IsEmpty()) {
        EAlignedItem_558b30 *p = PopFront();
        _aligned_free(p);
    }
    m_18 = 0;
}

// 0x005eb9e0 (66 B): Aligned new EKnapsackEntity
class EKnapsack_5eb9e0 {
public:
    unsigned char pad[0x9c];
    static void *operator new(size_t sz) { return _aligned_malloc(sz, 16); }
    EKnapsack_5eb9e0(void *a, void *b);
};
EKnapsack_5eb9e0 *CreateKnapsack_5eb9e0(void *a, void *b) {
    return new EKnapsack_5eb9e0(a, b);
}

// 0x00676700 (63 B): Delete m_238
class ESaveGamePage {
public:
    unsigned char pad0[0x238];
    EAlignedItem_558b30 *m_238;
    void cleanupSaveGameTabs();
};
void ESaveGamePage::cleanupSaveGameTabs() {
    if (m_238) {
        delete m_238;
        m_238 = 0;
    }
}

// 0x004b53e0 (62 B), 0x004b53b0, 0x004b5f70 (61 B), 0x004b5f40: Derived virtual dtors
class EBaseDtor_4b53e0 {
public:
    static void operator delete(void *p) { _aligned_free(p); }
    virtual ~EBaseDtor_4b53e0();
};
class ESplineDistribution_4b53e0 : public EBaseDtor_4b53e0 {
public:
    unsigned char pad4[0x3c];
    EAlignedItem_558b30 *m_40;
    virtual ~ESplineDistribution_4b53e0();
};
ESplineDistribution_4b53e0::~ESplineDistribution_4b53e0() {
    delete m_40;
    m_40 = 0;
}
class ETextDistribution : public EBaseDtor_4b53e0 {
public:
    unsigned char pad4[0x10];
    EAlignedItem_558b30 *m_14;
    virtual ~ETextDistribution();
};
ETextDistribution::~ETextDistribution() {
    if (m_14)
        delete m_14;
}

// 0x004b3e40 (59 B): Empty float compare
class EParticleEmitterEntity_4b3e40 {
public:
    unsigned char pad0[0xa4];
    int m_a4;
    unsigned char pad_a8[0xfc - 0xa8];
    float m_fc;
    float m_100;
    float m_104;
    void BufferSizeSanityCheck();
};
void EParticleEmitterEntity_4b3e40::BufferSizeSanityCheck() {
    int n = (int)(m_104 * m_fc);
    if (n < m_a4 * 0.9f) {
    }
}

#endif

