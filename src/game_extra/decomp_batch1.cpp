#include <malloc.h>
#include <math.h>
#include <string.h>

// =========================================================================
// 1. ESkelAnim::ESkelAnim(const ESkelAnimShared*, EJoint*) (0x004948a0, 680 B)
// =========================================================================

struct ESAVec3 {
    float x, y, z;
    ESAVec3() {
        z = 0.0f;
        y = 0.0f;
        x = 0.0f;
    }
};

struct ESAQuat {
    float x, y, z, w;
    ESAQuat() {
        x = 0.0f;
        y = 0.0f;
        z = 0.0f;
        w = 1.0f;
    }
    ESAQuat &operator=(const ESAQuat &q) {
        x = q.x;
        y = q.y;
        z = q.z;
        w = q.w;
        return *this;
    }
};

extern ESAVec3 g_saZeroVec;     // 0x007952b8
extern ESAQuat g_saIdentityQ;   // 0x00795318
extern int g_saAnimCount;       // 0x00782f44
extern int g_saCacheBytes;      // 0x00782f48

struct ESkelAnimShared {
    char pad0[0x14];
    unsigned int m_flags;          // +0x14
    char pad18[0x26 - 0x18];
    unsigned short m_26;           // +0x26

    unsigned char GetNumJoints() const;       // 0x004964f0
    unsigned char GetNumLoadedJoints() const; // 0x00496510
    unsigned int GetFlags() const { return m_flags; }
    unsigned short GetDefaultLoop() const { return m_26; }
};

struct ESAJoint {
    char pad0[0xa8];
    void *m_a8;          // +0xa8
    unsigned char m_ac;  // +0xac

    unsigned char GetNumJoints() const { return m_ac; }
};

struct ESAJointCache {
    void *operator new[](size_t size) { return _aligned_malloc(size, 16); }
    short data[3]; // 6 bytes
};

class ESkelAnim {
public:
    float m_00;                  // +0x00
    const ESkelAnimShared *m_04; // +0x04
    float m_08;                  // +0x08
    unsigned char m_0c;          // +0x0c
    unsigned char m_0d;          // +0x0d
    unsigned char m_0e;          // +0x0e
    unsigned char m_0f_0 : 1;    // +0x0f bit 0
    unsigned char m_0f_1 : 1;    // +0x0f bit 1
    unsigned char m_0f_2 : 2;    // +0x0f bits 2..3
    char pad10[4];
    ESAVec3 m_14;                // +0x14
    ESAQuat m_20;                // +0x20
    void *m_30;                  // +0x30
    ESAJoint *m_34;              // +0x34
    int m_38;                    // +0x38
    int m_3c;                    // +0x3c
    unsigned int m_40;           // +0x40
    int m_44;                    // +0x44
    unsigned char m_48_0 : 1;    // +0x48 bit 0
    unsigned char m_48_1 : 1;    // +0x48 bit 1
    unsigned char m_48_2 : 1;    // +0x48 bit 2
    unsigned char m_48_3 : 1;    // +0x48 bit 3
    unsigned char m_48_4 : 1;    // +0x48 bit 4
    unsigned char m_48_5 : 1;    // +0x48 bit 5
    unsigned char m_48_6 : 1;    // +0x48 bit 6
    unsigned char m_48_7 : 1;    // +0x48 bit 7
    char pad49[3];
    float m_4c;                  // +0x4c
    float m_50;                  // +0x50
    float m_54;                  // +0x54
    float m_58;                  // +0x58
    int m_5c;                    // +0x5c
    ESAJointCache *m_60;         // +0x60

    const ESkelAnimShared *GetShared() const { return m_04; }
    void SetFlags(unsigned int flags); // 0x00495320
    ESkelAnim(const ESkelAnimShared *shared, ESAJoint *joint); // 0x004948a0
};

ESkelAnim::ESkelAnim(const ESkelAnimShared *shared, ESAJoint *joint)
    : m_04(shared),
      m_0c(0)
{
    m_30 = joint->m_a8;
    m_34 = joint;
    m_38 = 0;
    m_3c = 0;
    m_44 = 0;
    m_0f_2 = 0;
    m_40 = 0;
    m_08 = 0.0f;
    m_00 = 0.0f;
    m_4c = 1.0f;
    m_50 = 1.0f;
    m_54 = 10000.0f;
    m_58 = 0.0f;
    m_0f_0 = 1;
    m_48_1 = 0;
    m_48_4 = 0;
    m_48_5 = 0;
    m_48_3 = 0;
    m_48_6 = 0;
    m_48_2 = 0;
    m_48_0 = 0;
    m_48_7 = 0;
    m_0f_1 = 0;
    m_20 = g_saIdentityQ;
    m_14 = g_saZeroVec;
    m_5c = 0;
    m_0c = joint->GetNumJoints();
    m_0d = m_04->GetNumJoints();
    m_0e = m_04->GetNumLoadedJoints();
    m_60 = new ESAJointCache[m_0d];
    g_saCacheBytes += m_0d * 6;
    SetFlags(GetShared()->m_flags);
    m_40 = shared->GetDefaultLoop();
    g_saAnimCount++;
    const ESkelAnimShared *v6 = m_04;
    (void)v6;
}

// =========================================================================
// 2. GameApp::ShowDebugPhysics(DisplayTextHelper&) (0x004f06e0, 1220 B)
// =========================================================================

struct EDPListNode {
    EDPListNode *next;
    EDPListNode *prev;
    void *data;
};

struct EDPList {
    char pad0[0x10];
    EDPListNode *FindIndex(unsigned int idx) const; // 0x006a5620
};

struct EDPControlHandler {
    virtual void Vf00();
    virtual void Vf04();
    virtual void Vf08();
    virtual void Vf0c();
    virtual void Vf10();
    virtual void Vf14();
    virtual void Vf18();
    virtual void Vf1c();
    virtual const char *GetName(); // +0x20
};

struct EDPArray {
    unsigned int m_bits;
    unsigned int Num() const { return (m_bits >> 5) & 0x7ffffff; }
};

struct EDPTriCache {
    char pad0[0xb4];
    EDPArray m_spheres; // +0xb4
};

struct EDPPhysics {
    EDPTriCache *GetTriCache(bool create); // 0x00466a40
};

struct EDPPlayer {
    char pad0[0x10];
    EDPPhysics *m_physics; // +0x10
    const char *GetActionName(int idx) const; // 0x00440ac0
    EDPPhysics *GetPhysics() { return m_physics; }
};

struct EDPCamera {
    char pad0[0x510];
    int m_510; // +0x510
    int GetTestCount() const { return m_510; }
};

struct EDPProfileZone {
    double GetHierTime() const; // 0x006a75a0
};

extern EDPProfileZone g_dpZoneCollision; // 0x0078300d
extern EDPProfileZone g_dpZoneTune;      // 0x0078300e
extern int g_dpEntsEr;                   // 0x0078bc14
extern int g_dpEntsEe;                   // 0x0078bc10
extern int g_dpVsEntRej;                 // 0x00782f6c
extern int g_dpVsEntPass;                // 0x00782f70
extern int g_dpVsWorld;                  // 0x00782f74
extern int g_dpCapSph;                   // 0x00782f4c
extern int g_dpLineTri;                  // 0x00782f58
extern int g_dpCapTri;                   // 0x00782f54
extern int g_dpCacheHit;                 // 0x00782f64
extern int g_dpCacheMiss;                // 0x00782f68
extern int g_dpCacheTriTotal;            // 0x00782f5c
extern int g_dpCacheTriPass;             // 0x00782f60

struct GameApp;

struct EDPTextHelper {
    virtual void Printf(const char *fmt, ...);               // 0x004f2420
    virtual void Printf_table(int x, const char *fmt, ...);  // 0x004f2470
    GameApp *m_app;     // +0x04
    unsigned int m_font;// +0x08
    int m_x;            // +0x0c
    int m_y;            // +0x10
    int m_step;         // +0x14
    void *m_fontPtr;    // +0x18

    inline EDPTextHelper(GameApp *app, unsigned int font, int x, int y, int step = 15);
    void NewLine(int n) { m_y += n * m_step; }
};

struct GameApp {
    char pad0[0x150];
    double m_gameTime;                // +0x150
    double m_gameTime2;               // +0x158
    char pad160[0x20c - 0x160];
    EDPList m_fonts;                  // +0x20c
    char pad21c[0x818c - 0x21c];
    EDPPlayer *m_player;              // +0x818c
    char pad8190[0x8238 - 0x8190];
    EDPControlHandler *m_ctrlHandler; // +0x8238
    char pad823c[0x83b4 - 0x823c];
    unsigned int m_debugFont;         // +0x83b4

    EDPCamera *GetCurrentCamera();    // 0x004fa5a0
    EDPPlayer *GetPlayer() { return m_player; }
    EDPControlHandler *GetControlHandler() { return m_ctrlHandler; }
    int GetRealElapsedTimeMS() const { return (int)(m_gameTime2 * 1000.0); }
    void ShowDebugPhysics(EDPTextHelper &outHelper); // 0x004f06e0
};

inline EDPTextHelper::EDPTextHelper(GameApp *app, unsigned int font, int x, int y, int step)
{
    m_app = app;
    m_font = font;
    m_x = x;
    m_y = y;
    m_step = step;
    EDPListNode *node = app->m_fonts.FindIndex(font - 1);
    m_fontPtr = node->data;
}

extern GameApp *g_dpApp; // 0x0078bc20

void GameApp::ShowDebugPhysics(EDPTextHelper &outHelper)
{
    EDPTextHelper v6(this, m_debugFont, 50, 45);
    v6.m_step = 18;
    v6.Printf("Physics/Collision debug");
    int v1 = 0;
    int v3 = 0;
    int v14 = (int)m_gameTime;
    v3 = v14 / 60;
    v14 %= 60;
    v1 = v3 / 60;
    v3 %= 60;
    v6.Printf("Game time: %02d:%02d:%02d.%03d", v1, v3, v14, GetRealElapsedTimeMS() % 1000);
    EDPControlHandler *v16 = g_dpApp->m_ctrlHandler;
    v6.Printf("Action: %s / %s", m_player->GetActionName(-1), v16->GetName());
    int v15 = 200;
    v6.NewLine(1);
    double v18 = g_dpZoneCollision.GetHierTime() * 1000.0;
    v6.Printf_table(0, "Collision time:");
    v6.Printf_table(200, "%.2f", v18);
    v6.NewLine(1);
    v6.Printf_table(0, "# ents ('er/'ee):");
    v6.Printf_table(200, "%d/%d", g_dpEntsEr, g_dpEntsEe);
    v6.NewLine(1);
    v6.Printf_table(0, "Camera tests:");
    v6.Printf_table(200, "%d", GetCurrentCamera()->GetTestCount());
    v6.NewLine(1);
    v6.Printf_table(0, "vs ent (rej/pass):");
    v6.Printf_table(200, "%d/%d", g_dpVsEntRej, g_dpVsEntPass);
    v6.NewLine(1);
    v6.Printf_table(0, "vs world:");
    v6.Printf_table(200, "%d", g_dpVsWorld);
    v6.NewLine(2);
    v6.Printf("cap>sph:\t%d", g_dpCapSph);
    v6.Printf("line>tri:\t%d", g_dpLineTri);
    v6.Printf("cap>tri:\t%d", g_dpCapTri);
    v6.NewLine(1);
    v6.Printf_table(0, "cache sizes");
    v6.Printf_table(200, "%d (player)",
        g_dpApp->GetPlayer()->GetPhysics()->GetTriCache(false)
            ? g_dpApp->GetPlayer()->GetPhysics()->GetTriCache(false)->m_spheres.Num()
            : 0);
    v6.NewLine(1);
    float v10 = (float)((float)g_dpZoneTune.GetHierTime() * 1000.0);
    v6.Printf_table(0, "tune overhead:");
    v6.Printf_table(200, "%.2f ms", v10);
    v6.NewLine(1);
    v6.Printf_table(0, "cache miss:");
    v6.Printf_table(200, "%d/%d", g_dpCacheMiss, g_dpCacheHit + g_dpCacheMiss);
    v6.NewLine(1);
    v6.Printf_table(0, "vs cache tri (r/p):");
    v6.Printf_table(200, "%d/%d", g_dpCacheTriTotal - g_dpCacheTriPass, g_dpCacheTriPass);
    v6.NewLine(1);
    outHelper.m_y = v6.m_y;
}

// =========================================================================
// 3. EWaterManager::MoveWater() (0x0048b190, 964 B)
// =========================================================================

struct EWVec3 {
    float x, y, z;
    EWVec3(float ax, float ay, float az) {
        x = ax;
        y = ay;
        z = az;
    }
};

struct __declspec(align(16)) EWMat4 {
    float m[4][4];
    EWMat4();
    EWMat4 Mul(const EWMat4 &rhs) const; // 0x00433e50
    EWMat4 &operator=(const EWMat4 &rhs) {
        memcpy(this, &rhs, sizeof(*this));
        return *this;
    }
};

extern EWMat4 g_waterIdentityMat; // 0x007933e0

inline EWMat4::EWMat4() {
    *this = g_waterIdentityMat;
}

EWMat4 ScaleMatrix_w(float x, float y, float z); // 0x00691eb0
EWMat4 RotationZMatrix_w(float angle);           // 0x00692220

static const float kWaterPi = 3.1415927410125732f;

static inline float WaterAtan2(float y, float x) {
    float r = (float)atan2((double)y, (double)x);
    return r;
}

struct EWLevel {
    char pad0[0xc4];
    float m_c4;
    float m_c8;
    float m_cc;
};

struct EWSceneManager {
    EWLevel *m_level;
    EWLevel *GetCurrentScene() { return m_level; }
};

struct EWCamera {
    char pad0[0x50];
    EWMat4 m_mat; // +0x50
    EWVec3 GetViewVector() {
        return EWVec3(-m_mat.m[0][2], -m_mat.m[1][2], -m_mat.m[2][2]);
    }
};

struct EWGameApp {
    char pad0[0x1cc];
    EWSceneManager *m_sceneMgr; // +0x1cc
    EWSceneManager *GetSceneManager() { return m_sceneMgr; }
    EWCamera *GetCurrentCamera(); // 0x004fa5a0
};

extern EWGameApp *g_waterApp; // 0x0078bc20

struct EWaterManager {
    char pad0[0x10];
    EWMat4 m_10; // +0x10
    EWMat4 m_50; // +0x50
    EWMat4 m_90; // +0x90
    EWMat4 m_d0; // +0xd0

    int MoveWater(); // 0x0048b190
};

int EWaterManager::MoveWater()
{
    EWMat4 v6, v14, v3, v1;
    EWLevel *level = g_waterApp->GetSceneManager()->GetCurrentScene();
    v6 = ScaleMatrix_w(level->m_c4, level->m_c4, level->m_c4);
    v14 = ScaleMatrix_w(level->m_c8, level->m_c8, level->m_c8);
    v1 = ScaleMatrix_w(level->m_cc, level->m_cc, level->m_cc);
    EWVec3 fwd = g_waterApp->GetCurrentCamera()->GetViewVector();
    float angle = WaterAtan2(fwd.z, fwd.x);
    v3 = RotationZMatrix_w((float)(angle - kWaterPi / 2.0));
    m_50 = v3.Mul(v6);
    m_50 = m_10.Mul(m_50);
    m_90 = v3.Mul(v14);
    m_d0 = v3.Mul(v1);
    return 0;
}

// =========================================================================
// 4. EGoalSheet::DrawLineToSummary(EVec3) (0x00635260, 1008 B)
// =========================================================================

struct EGSVec2 {
    float x, y;
    EGSVec2() {}
    EGSVec2(float ax, float ay) {
        x = ax;
        y = ay;
    }
};

struct EGSVec3 {
    float x, y, z;
    void Zero() {
        z = 0.0f;
        y = 0.0f;
        x = 0.0f;
    }
    EGSVec3() { Zero(); }
    EGSVec3(float ax, float ay, float az) {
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

struct Color {
    float r, g, b, a;
    Color(float ar, float ag, float ab, float aa) {
        r = ar;
        g = ag;
        b = ab;
        a = aa;
    }
    Color &operator/=(float s) { // 0x005061a0
        float inv = 1.0f / s;
        r *= inv;
        g *= inv;
        b *= inv;
        a *= inv;
        return *this;
    }
};

struct EGS2DLines {
    void DrawCurve(EGSVec3 *pts, int count, int segs, float width, const Color &color, unsigned int flags, const int *a, const float *b); // 0x005555d0
    void DrawLine(EGSVec2 a, EGSVec2 b, float width, const Color &color, unsigned int flags); // 0x00555fa0
};

struct EGSGameApp {
    char pad0[0x8c84];
    EGS2DLines *m_lines2d; // +0x8c84
};

extern EGSGameApp *g_gsApp; // 0x0078bc20

struct EGSInGamePage {
    char pad0[0x154];
    float m_scale;   // +0x154
    char pad158[0x1bc - 0x158];
    EGSVec2 m_pos;   // +0x1bc
    EGSVec2 GetPos() const { return m_pos; }
    float GetScale() const { return m_scale; }
};

struct EGoalSheet {
    char pad0[0xc];
    EGSInGamePage *m_page; // +0x0c
    void DrawLineToSummary(EGSVec3 pos);                // 0x00635260
    void DrawArrowLine(EGSVec3 start, EGSVec3 end);     // 0x00635650
};

void EGoalSheet::DrawLineToSummary(EGSVec3 pos)
{
    float v16;
    EGSVec2 v2 = m_page->GetPos();
    float v18 = m_page->GetScale();
    int v13 = 5;
    EGSVec3 v15[5];
    Color v14(254.0f, 85.0f, 1.0f, 255.0f);
    v14 /= 255.0f;

    pos.x -= v18 * 15.0;
    pos.y -= v18 * 23.0;
    float v1 = 287.0f;
    float v4;
    float v10 = v1 * v18 + v2.y;
    float v3 = (float)(v18 * 110.0);
    (void)v3;
    float v6 = (float)((v10 - pos.y) / 198.0);
    float v17 = (float)((v10 - pos.y) / 2.0);
    v4 = (float)((1.0 - v6) * 3.0 + 11.0);
    v4 *= v18;

    v15[0].Set(pos.x + v18 * 70.0, pos.y - v18 * 5.0, 0.0f);
    v15[1] = pos;
    v15[2] = EGSVec3(pos.x - v4, pos.y + v17, 0.0f);
    v15[3] = EGSVec3(pos.x, v10, 0.0f);
    v15[4] = EGSVec3(pos.x + v18 * 10.0, v10, 0.0f);

    v16 = 0.3f;
    g_gsApp->m_lines2d->DrawCurve(v15, 5, 20, (float)(v16 * v18), v14, 0x33, 0, 0);
    g_gsApp->m_lines2d->DrawLine(
        EGSVec2(v15[4].x + v18 * 3.0, v15[4].y - v18 * 15.0),
        EGSVec2(v15[4].x + 2.0 * v18, v15[4].y + v18 * 10.0),
        (float)(v16 * v18), v14, 0x33);
    g_gsApp->m_lines2d->DrawLine(
        EGSVec2(v15[4].x - v18 * 10.0, v15[4].y - v18 * 4.0),
        EGSVec2(v15[4].x + v18 * 4.0, v15[3].y + v18 * 10.0),
        (float)(v16 * v18), v14, 0x33);
}

void EGoalSheet::DrawArrowLine(EGSVec3 start, EGSVec3 end)
{
    float v2;
    float v4 = 140.0f;
    float v3 = 400.0f;
    (void)v3;
    if (start.y < v4) {
        start.y = v4;
    }

    v2 = m_page->GetScale();
    int v5 = 7;
    (void)v5;
    EGSVec3 v10[7];
    Color v14(13.0f, 220.0f, 57.0f, 255.0f);
    v14 /= 255.0f;

    start.x -= v2 * 18.0;
    start.y -= v2 * 13.0;
    end.x = (float)(end.x - 15.0);
    end.y = (float)(end.y - 9.0);

    float v18 = end.y - start.y;
    if (v18 < 25.0) {
        v18 = 25.0f;
        end.y = start.y + v18;
    }

    float v15 = (float)(v18 / 100.0);
    float v13 = v18 * v2 + start.y;
    float v6 = (float)((v13 - start.y) / 198.0);
    (void)v6;
    float v11 = (float)((v13 - start.y) / 2.0);
    (void)v11;
    float v9 = end.x - start.x;
    v9 *= v2;
    float v1 = (float)(v15 * 30.0);

    v10[0].Set(start.x + v2 * 10.0, start.y - v2 * 5.0, 0.0f);
    v10[1] = start;
    v10[2] = EGSVec3(start.x - v1 * (double)0.55f, start.y + v18 * 0.25, 0.0f);
    v10[3] = EGSVec3(start.x - v1 * (double)0.7f, start.y + v18 * 0.5, 0.0f);
    v10[4] = EGSVec3(start.x - v1 * (double)0.4f, start.y + v18 * 0.75, 0.0f);
    v10[5] = EGSVec3(end.x, v13, 0.0f);
    v10[6] = EGSVec3(end.x + v2 * 10.0, v13, 0.0f);

    float v17 = 0.3f;
    g_gsApp->m_lines2d->DrawCurve(v10, 7, 20, (float)(v17 * v2), v14, 0x38, 0, 0);

    if (v15 < 0.5) {
        v17 = 0.28f;
        g_gsApp->m_lines2d->DrawLine(
            EGSVec2(v10[6].x - 2.0 * v2, v10[6].y - v2 * 3.0),
            EGSVec2(v10[6].x + 2.0 * v2, v10[6].y + v2 * 12.0),
            (float)(v17 * v2), v14, 0x38);
        g_gsApp->m_lines2d->DrawLine(
            EGSVec2(v10[6].x - v2 * 12.0, v10[6].y + v2 * 18.0),
            EGSVec2(v10[6].x + v2 * 4.0, v10[6].y + v2 * 12.0),
            (float)(v17 * v2), v14, 0x38);
    } else {
        g_gsApp->m_lines2d->DrawLine(
            EGSVec2(v10[6].x - v2 * 4.0, v10[6].y - v2 * 10.0),
            EGSVec2(v10[6].x + 2.0 * v2, v10[6].y + v2 * 12.0),
            (float)(v17 * v2), v14, 0x38);
        g_gsApp->m_lines2d->DrawLine(
            EGSVec2(v10[6].x - v2 * 15.0, v10[6].y + v2 * 9.0),
            EGSVec2(v10[6].x + v2 * 4.0, v10[6].y + v2 * 12.0),
            (float)(v17 * v2), v14, 0x38);
    }
}
