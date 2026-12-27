#include <string.h>

// =========================================================================
// 1. GameApp::ShowDebugItemCounts(DisplayTextHelper&) (0x004ed180, 924 B)
// =========================================================================

struct EDebugTextHelper {
    virtual void Printf(const char *fmt, ...); // +0x00 (__cdecl varargs)
    virtual void Vf04();
    virtual void NewLine(int count);           // +0x08
    int m_04;
    int m_08;
    int m_x;                                   // +0x0c
    int m_y;                                   // +0x10
};

struct ECollisionTreeDbg {
    static void DrawDebugText(EDebugTextHelper &helper); // 0x00413ee0
};

struct EDbgPoolInfo {
    char pad0[0xc];
    int m_max;   // +0x0c
    int m_count; // +0x10
    int GetMax() { return m_max; }
    int GetCount() { return m_count; }
};

struct EDbgFragMgr {
    EDbgPoolInfo *m_pool; // +0x00
    int GetCount() {
        EDbgFragMgr *self = this;
        int c = self->m_pool->m_count;
        return c;
    }
};

struct EDbgRenderer {
    EDbgPoolInfo *m_textures; // +0x00
    EDbgPoolInfo *m_palettes; // +0x04
    EDbgPoolInfo *m_vbs;      // +0x08
    EDbgPoolInfo *m_ibs;      // +0x0c
    EDbgPoolInfo *m_vpools;   // +0x10
    char pad14[0x50 - 0x14];
    int m_vertsAlloc;         // +0x50
    int m_vertsUsed;          // +0x54
    char pad58[0x110 - 0x58];
    int m_dynVerts[4];        // +0x110

    int GetNumTextures() {
        EDbgRenderer *self = this;
        int c = self->m_textures->m_count;
        return c;
    }
    int GetMaxTextures() {
        EDbgRenderer *self = this;
        int m = self->m_textures->m_max;
        return m;
    }
    int GetVertsAlloc() { return m_vertsAlloc; }
    int GetVertsUsed() { return m_vertsUsed; }
    int GetDynVerts(int idx) { return m_dynVerts[idx]; }
};

struct EDbgLightList {
    int m_count;
    int GetCount() { return m_count; }
};

struct EDbgLightMgr {
    EDbgLightList m_list; // +0x00
    char pad4[0x18 - 0x04];
    int m_dyn;            // +0x18

    int GetTotal() { return m_list.GetCount(); }
    int GetDyn() { return m_dyn; }
    int GetStatic() { return GetTotal() - GetDyn(); }
};

extern int g_dbgModelCount; // 0x00783a34
extern int g_dbgMeshCount;  // 0x007832c0

struct GameApp {
    char pad0[0x194];
    EDbgRenderer *m_renderer;     // +0x194
    char pad198[0x1ac - 0x198];
    EDbgPoolInfo *m_modelFrags;   // +0x1ac
    EDbgFragMgr *m_meshFrags;     // +0x1b0
    char pad1b4[4];
    EDbgLightMgr *m_lightMgr;     // +0x1b8
    char pad1bc[0x8f9c - 0x1bc];
    EDbgPoolInfo *m_cameraPaths;  // +0x8f9c

    void ShowDebugItemCounts(EDebugTextHelper &helper); // 0x004ed180
};

void GameApp::ShowDebugItemCounts(EDebugTextHelper &helper)
{
    helper.m_x = 50;
    helper.m_y = 45;
    helper.Printf("Item Count Info");
    helper.NewLine(1);
    ECollisionTreeDbg::DrawDebugText(helper);
    helper.Printf("Models = %i (class size %i)", g_dbgModelCount, 0xb0);
    helper.Printf("Meshes = %i (class size %i)", g_dbgMeshCount, 0x210);
    helper.Printf("Model fragments = %i/%i (class size %i)", m_modelFrags->GetCount(), 0x8cc, 0xac);
    helper.Printf("Mesh fragments = %i/%i (class size %i)", m_meshFrags->GetCount(), 0xccc, 0x74);
    helper.NewLine(1);
    helper.Printf("Vertex buffers = %i/%i", m_renderer->m_vbs->GetCount(), m_renderer->m_vbs->GetMax());
    helper.Printf("Vertex pools = %i/%i", m_renderer->m_vpools->GetCount(), m_renderer->m_vpools->GetMax());
    helper.Printf("Index buffers = %i/%i", m_renderer->m_ibs->GetCount(), m_renderer->m_ibs->GetMax());
    helper.Printf("Renderer textures = %i/%i", m_renderer->GetNumTextures(), m_renderer->GetMaxTextures());
    helper.Printf("Renderer palettes = %i/%i", m_renderer->m_palettes->GetCount(), m_renderer->m_palettes->GetMax());
    helper.NewLine(1);
    helper.Printf("Verts alloc = %iK", m_renderer->GetVertsAlloc() / 1024);
    helper.Printf("Verts used = %iK", m_renderer->GetVertsUsed() / 1024);
    helper.Printf("Dynamic verts used = %i", m_renderer->GetDynVerts(3));
    helper.NewLine(1);
    helper.Printf("Scene lights = %i (%i stc/%i dyn)", m_lightMgr->GetTotal(), m_lightMgr->GetStatic(), m_lightMgr->GetDyn());
    helper.Printf("Camera paths = %i", m_cameraPaths->m_count);
}

// =========================================================================
// 2. ETrapezeEntity::InitTrapeze() (0x00614870, 616 B)
// =========================================================================

struct ETrapEuler;

struct ETrapVec3 {
    float x, y, z;
    ETrapVec3() {}
    ETrapVec3(const ETrapVec3 &v) {
        x = v.x;
        y = v.y;
        z = v.z;
    }
    ETrapVec3(const ETrapEuler &e);
};

struct ETrapEuler {
    float x, y, z;
    ETrapEuler() {}
    ETrapEuler(const ETrapVec3 &v) {
        x = v.x;
        y = v.y;
        z = v.z;
    }
};

inline ETrapVec3::ETrapVec3(const ETrapEuler &e) {
    x = e.x;
    y = e.y;
    z = e.z;
}

struct __declspec(align(16)) ETrapMat4Pod {
    float m[4][4];
    ETrapEuler ToEuler() const; // 0x00692890
    ETrapMat4Pod &operator=(const ETrapMat4Pod &rhs) {
        memcpy(this, &rhs, sizeof(*this));
        return *this;
    }
};

ETrapMat4Pod MatrixRotateEuler_trap(const ETrapEuler &euler); // 0x00692300

static inline void TrapMakeAbs(float &v) {
    *(unsigned int *)&v &= 0x7fffffff;
}

static inline float TrapAbs(float v) {
    TrapMakeAbs(v);
    return v;
}

template <class T>
static inline T TrapMin(T a, T b) {
    return (a < b) ? a : b;
}

template <class T>
static inline T TrapMax(T a, T b) {
    return (a > b) ? a : b;
}

struct ETrapBox3 {
    ETrapVec3 min; // +0x00
    ETrapVec3 max; // +0x0c
};

struct ETrapColTree {
    char pad0[0x20];
    ETrapBox3 m_box; // +0x20
    ETrapBox3 &GetBoundingBox() { return m_box; }
};

struct ETrapMeshData {
    char pad0[0x80];
    ETrapColTree *m_colTree; // +0x80
};

struct ETrapMesh {
    char pad0[0x18];
    ETrapMeshData *m_data; // +0x18
    char pad1c[0xb0 - 0x1c];
    ETrapMat4Pod m_world;  // +0xb0
    ETrapVec3 GetRotation() const { return ETrapVec3(m_world.ToEuler()); }
};

struct ETrapPhysics {
    char pad0[0x180];
    ETrapMat4Pod m_baseMat; // +0x180
    float m_radius;         // +0x1c0
};

class ETrapezeEntity {
public:
    char pad0[0x10];
    ETrapPhysics *m_physics; // +0x10
    char pad14[0xa8 - 0x14];
    ETrapMesh *m_mesh;       // +0xa8
    char padac[0x110 - 0xac];
    float m_minZ;            // +0x110
    float m_maxZ;            // +0x114
    bool m_initialized;      // +0x118

    ETrapMesh *GetMesh() const { return m_mesh; }
    ETrapVec3 GetMeshRotation() const { return GetMesh()->GetRotation(); }
    ETrapPhysics *GetPhysics() { return m_physics; }
    bool InitTrapeze();      // 0x00614870
};

bool ETrapezeEntity::InitTrapeze()
{
    if (m_initialized)
        return true;
    if (!GetMesh()->m_data->m_colTree)
        return false;
    ETrapBox3 &box = GetMesh()->m_data->m_colTree->GetBoundingBox();
    GetPhysics()->m_radius = TrapMax(50.0f, TrapMin(TrapAbs(box.min.y), TrapAbs(box.max.y)));
    m_minZ = box.min.z;
    m_maxZ = box.max.z;
    GetPhysics()->m_baseMat = MatrixRotateEuler_trap(ETrapEuler(GetMeshRotation()));
    m_initialized = true;
    return true;
}

// =========================================================================
// 3. EBubbleControlHandler::DenyPower(int) (0x004c5db0, 589 B)
// =========================================================================

extern bool g_bubbleHasPower[8]; // 0x0077f240

struct EBubbleHud {
    char pad0[0x20];
    int m_20;
    char pad24[4];
    bool m_28;
    char pad29[0x34 - 0x29];
    int m_34;
    char pad38[4];
    bool m_3c;
    char pad3d[0x48 - 0x3d];
    int m_48;
    char pad4c[4];
    bool m_50;

    void ClearSlot(int slot) {
        if (slot == 0) {
            m_3c = false;
            m_34 = 0;
        } else if (slot == 1) {
            m_28 = false;
            m_20 = 0;
        } else if (slot == 2) {
            m_50 = false;
            m_48 = 0;
        }
    }
};

struct EBubbleGameApp {
    char pad0[0x8930];
    EBubbleHud *m_hud; // +0x8930
    int GetControlHandlerType(); // 0x005022c0
};

extern EBubbleGameApp *g_bubbleApp; // 0x0078bc20

struct EBubbleLayout {
    char pad0[0x1c];
    int m_1c; // +0x1c
    int m_20; // +0x20
    int m_24; // +0x24
};

class EBubbleControlHandler {
public:
    virtual void Vf00();
    virtual void Vf04();
    virtual void Vf08();
    virtual void Vf0c();
    virtual void Vf10();
    virtual void Vf14();
    virtual void Vf18();
    virtual int GetType(); // +0x1c

    char pad4[0x260 - 4];
    EBubbleLayout *m_layout; // +0x260
    char pad264[0x2e4 - 0x264];
    int m_slot0;             // +0x2e4
    char pad2e8[0x358 - 0x2e8];
    int m_slot1;             // +0x358
    char pad35c[0x3cc - 0x35c];
    int m_slot2;             // +0x3cc

    void LoadPowersIntoLayout(bool a, int b); // 0x004c5c30
    void DenyPower(int power);                // 0x004c5db0
};

void EBubbleControlHandler::DenyPower(int power)
{
    if (power < 8) {
        bool v6 = g_bubbleHasPower[power];
        g_bubbleHasPower[power] = false;
        if (m_slot0 == power) {
            m_slot0 = -1;
            g_bubbleApp->m_hud->ClearSlot(0);
        }
        if (m_slot1 == power) {
            m_slot1 = -1;
            g_bubbleApp->m_hud->ClearSlot(1);
        }
        if (m_slot2 == power) {
            m_slot2 = -1;
            g_bubbleApp->m_hud->ClearSlot(2);
        }
        m_layout->m_24 = -1;
        if (v6 && g_bubbleApp->GetControlHandlerType() == GetType()) {
            LoadPowersIntoLayout(true, power);
            m_layout->m_20--;
            if (m_layout->m_20 < 0) {
                if (m_layout->m_1c > 0)
                    m_layout->m_20 = m_layout->m_1c - 1;
                else
                    m_layout->m_20 = -1;
            }
        }
    }
}

// =========================================================================
// 4. Create2DMatrix(EMat4*, float, float, float) (0x005e0180, 540 B)
// =========================================================================

struct E2DVec3 {
    float x, y, z;
    E2DVec3() {}
    E2DVec3(float ax, float ay, float az) {
        x = ax;
        y = ay;
        z = az;
    }
    E2DVec3 Cross(const E2DVec3 &rhs) const; // 0x00418a10
};

struct __declspec(align(16)) E2DMat4 {
    float m[4][4];
    E2DMat4();
    E2DMat4 operator*(const E2DMat4 &rhs) const; // 0x00433e50
    E2DMat4 &operator=(const E2DMat4 &rhs) {
        memcpy(this, &rhs, sizeof(*this));
        return *this;
    }
};

extern E2DMat4 g_2dIdentityMat; // 0x007933e0

inline E2DMat4::E2DMat4() {
    *this = g_2dIdentityMat;
}

struct E2DCamera {
    char pad0[8];
    E2DVec3 m_pos;           // +0x08
    char pad14[0x50 - 0x14];
    E2DMat4 m_mat;           // +0x50
    char pad90[0x190 - 0x90];
    E2DMat4 m_view;          // +0x190
};

struct E2DGameApp {
    E2DCamera *GetCurrentCamera(); // 0x004fa5a0
};

extern E2DGameApp *g_2dApp; // 0x0078bc20

void Create2DMatrix(E2DMat4 *out, float x, float y, float z)
{
    E2DCamera *cam = g_2dApp->GetCurrentCamera();
    E2DMat4 view = cam->m_view;
    E2DVec3 pos = cam->m_pos;
    E2DVec3 fwd(-cam->m_mat.m[0][2], -cam->m_mat.m[1][2], -cam->m_mat.m[2][2]);
    E2DVec3 right(cam->m_mat.m[0][0], cam->m_mat.m[1][0], cam->m_mat.m[2][0]);
    E2DVec3 up = fwd.Cross(right);

    E2DMat4 m;
    m = g_2dIdentityMat;
    m.m[3][0] = pos.x + fwd.x * x + right.x * y + up.x * z;
    m.m[3][1] = pos.y + fwd.y * x + right.y * y + up.y * z;
    m.m[3][2] = pos.z + fwd.z * x + right.z * y + up.z * z;

    *out = m * view;
}
