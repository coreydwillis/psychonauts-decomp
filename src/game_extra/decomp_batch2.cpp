// Matched extra game functions — batch 2.
// Compiled by tools/build.sh into build/game_extra/decomp_batch2.obj.

// =========================================================================
// 1. GameApp::renderClairvoyanceCloud() (0x00510e50, 1105 B)
// =========================================================================

struct ECCVec3 {
    float x, y, z;
    ECCVec3() {
        z = 0.0f;
        y = 0.0f;
        x = 0.0f;
    }
    ECCVec3(float ax, float ay, float az) {
        x = ax;
        y = ay;
        z = az;
    }
    ECCVec3 operator-() const { return ECCVec3(-x, -y, -z); }
    ECCVec3 operator*(float s) const;              // 0x00401e80
    ECCVec3 operator+(const ECCVec3 &rhs) const;   // 0x00401dc0
    ECCVec3 Cross(const ECCVec3 &rhs) const;       // 0x00418a10
    float Normalize();                             // 0x00413310
};

struct ECCVec4 {
    float r, g, b, a;
    ECCVec4(float ar, float ag, float ab, float aa) {
        r = ar;
        g = ag;
        b = ab;
        a = aa;
    }
    ECCVec4(const ECCVec3 &v, float aw) {
        r = v.x;
        g = v.y;
        b = v.z;
        a = aw;
    }
    float Dot(const ECCVec4 &rhs) const; // 0x00528ff0
};

struct __declspec(align(16)) ECCMat4 {
    float m[4][4];
    ECCMat4();
    void SetAxes(const ECCVec3 &x, const ECCVec3 &y, const ECCVec3 &z); // 0x0046dd20
    ECCVec3 TransformPoint(const ECCVec3 &v) const;                     // 0x004136d0
    ECCMat4 Transposed() const;                                         // 0x0042e2a0
};

extern ECCMat4 g_ccIdentityMat; // 0x007933e0
extern ECCVec4 g_ccProfileColor; // 0x0078be70
extern ECCVec4 g_vfWhiteColor; // 0x00791508
extern float SafeDivide(float a, float b); // 0x00401640

inline ECCMat4::ECCMat4() {
    *this = g_ccIdentityMat;
}

struct ECCProfileZone {
    ECCProfileZone(const char *name, const ECCVec4 &color); // 0x00680f80
    ~ECCProfileZone();                                      // 0x00680f90
};

struct ECCPhysics {
    void SetRelPosition(const ECCVec3 &pos, bool flag); // 0x0046f520
    void SetRelRotation(const ECCMat4 &rot, bool flag); // 0x0046f5c0
};

struct ECCCloudEntity {
    virtual void Vf00(); virtual void Vf04(); virtual void Vf08(); virtual void Vf0c();
    virtual void Vf10(); virtual void Vf14(); virtual void Vf18(); virtual void Vf1c();
    virtual void Vf20(); virtual void Vf24(); virtual void Vf28(); virtual void Vf2c();
    virtual void Vf30(); virtual void Vf34(); virtual void Vf38(); virtual void Vf3c();
    virtual void Vf40(); virtual void Vf44(); virtual void Vf48(); virtual void Vf4c();
    virtual void Vf50(); virtual void Vf54(); virtual void Vf58(); virtual void Vf5c();
    virtual void Vf60(); virtual void Vf64(); virtual void Vf68(); virtual void Vf6c();
    virtual void Vf70(); // +0x70

    char pad4[0x10 - 4];
    ECCPhysics *m_physics; // +0x10
    ECCPhysics *GetPhysics() { return m_physics; }
    void SetRelPosition(const ECCVec3 &pos, bool flag) {
        GetPhysics()->SetRelPosition(pos, flag);
    }
    void DrawCloud(const ECCMat4 &mat, float w, float h, const ECCVec4 &color, float a, float b, float c, float d, float e, float f); // 0x0049d8f0
};

struct ECCCamera {
    char pad0[8];
    ECCVec3 m_pos;           // +0x08
    char pad14[0x50 - 0x14];
    ECCMat4 m_mat;           // +0x50
    char pad90[0x150 - 0x90];
    ECCMat4 m_worldToView;   // +0x150
    float GetFieldOfView();  // 0x004cdf20
    ECCVec3 GetPosition() const { return m_pos; }
    const ECCMat4 &GetWorldToView() const { return m_worldToView; }
    ECCVec3 GetViewVector() const {
        return ECCVec3(-m_mat.m[0][2], -m_mat.m[1][2], -m_mat.m[2][2]);
    }
    ECCVec3 GetUpVector() const {
        return ECCVec3(m_mat.m[0][1], m_mat.m[1][1], m_mat.m[2][1]);
    }
};

struct EVFSphere {
    ECCVec3 center;
    float radius;
};

struct EVFScene;
struct EVFSceneManager {
    EVFScene *m_currentScene;
    EVFScene *GetCurrentScene() { return m_currentScene; }
};

struct EVFRenderer {
    void SetVertexShader(unsigned int vs);                                     // 0x0067ec20
    void SetPixelShader(unsigned int ps);                                      // 0x0067ed00
    void SetVertexShaderConstant(int reg, const ECCVec4 *data, int count);     // 0x0067ee30
    void SetTextureStages(void *stages, unsigned int count);                   // 0x00685430
};

struct EVFShaderPass {
    unsigned int m_volFogVS;
    char pad4[0x14b8 - 4];
};

struct GameApp {
    char pad0[0x194];
    EVFRenderer *m_renderer;         // +0x194
    char pad198[0x1cc - 0x198];
    EVFSceneManager *m_sceneMgr;     // +0x1cc
    char pad1d0[0x238 - 0x1d0];
    int m_shaderPass;                // +0x238
    char pad23c[0x240 - 0x23c];
    ECCMat4 m_worldMat;              // +0x240
    ECCMat4 m_invWorldMat;           // +0x280
    char pad2c0[0xf90 - 0x2c0];
    EVFShaderPass m_passes[5];       // +0xf90 (0x14b8 * 5 = 0x6798 -> 0x7728)
    char pad7728[0x7fb0 - 0x7728];
    unsigned int m_volFogPS;         // +0x7fb0
    char pad7fb4[0x9d20 - 0x7fb4];
    ECCCloudEntity *m_cloud;         // +0x9d20

    EVFSceneManager *GetSceneManager() { return m_sceneMgr; }
    ECCCamera *GetCurrentCamera();   // 0x004fa5a0
    ECCCamera *GetRenderCamera();    // 0x0050e570
    void SetMaterialVertexConstants(const ECCVec4 &color); // 0x0051d050
    void SetProjectionVertexConstants();                   // 0x0051d080
    void renderClairvoyanceCloud();                        // 0x00510e50
    void SetShaderVolumeFog(const EVFSphere &sphere);      // 0x00522aa0
};

extern GameApp *g_ccApp; // 0x0078bc20

void GameApp::renderClairvoyanceCloud()
{
    ECCProfileZone zone("Clairvoyance Cloud", g_ccProfileColor);
    ECCVec3 pos(0.0f, 244.236f, 0.0f);
    ECCVec4 color(1.0f, 1.0f, 1.0f, 0.25f);
    ECCVec3 offset;
    ECCVec3 fwd = g_ccApp->GetCurrentCamera()->GetViewVector();
    ECCCamera *cam = g_ccApp->GetCurrentCamera();
    ECCVec3 camPos = cam->m_pos;
    offset = fwd * 200.0f;
    pos = camPos + offset;

    ECCMat4 rot;
    ECCVec3 back = -g_ccApp->GetCurrentCamera()->GetViewVector();
    ECCVec3 up = g_ccApp->GetCurrentCamera()->GetUpVector();
    ECCVec3 right = up.Cross(back);
    right.Normalize();
    ECCMat4 axes;
    axes.SetAxes(right, up, back);

    float w = (float)(cam->GetFieldOfView() * 1.2f);
    float h = (float)(w * 0.75);
    m_cloud->SetRelPosition(pos, true);
    m_cloud->GetPhysics()->SetRelRotation(axes, false);
    m_cloud->Vf70();
    m_cloud->DrawCloud(rot, w, h, color, 0.25f, 0.9f, 0.95f, 5.0f, 5.0f, 0.0f);
}

// =========================================================================
// 2. ECantileverControlHandler::HC_Integrate() (0x004d95e0, 1210 B)
// =========================================================================

struct EHCVec2 {
    float x, y;
    EHCVec2() {
        x = 0.0f;
        y = 0.0f;
    }
    EHCVec2(float ax, float ay) {
        x = ax;
        y = ay;
    }
    EHCVec2 &operator+=(const EHCVec2 &rhs) {
        x += rhs.x;
        y += rhs.y;
        return *this;
    }
};

inline EHCVec2 operator+(const EHCVec2 &a, const EHCVec2 &b) {
    return EHCVec2(a.x + b.x, a.y + b.y);
}

inline EHCVec2 operator*(float s, const EHCVec2 &v) {
    return EHCVec2(v.x * s, v.y * s);
}

struct EHCGameApp {
    char pad0[0x148];
    float m_dt; // +0x148
    float GetSimDeltaTime() const { return m_dt; }
};

extern EHCGameApp *g_hcApp; // 0x0078bc20
extern EHCVec2 HC_Deriv(const EHCVec2 &state); // 0x004d9aa0
extern float NormalizeAngle(float angle); // 0x0042e090

struct ECantileverControlHandler {
    char pad0[0x360];
    float m_prevAngle; // +0x360
    EHCVec2 m_state;   // +0x364

    void HC_Integrate(); // 0x004d95e0
};

static inline void HC_ReserveSlot() {
    int _unused;
}

void ECantileverControlHandler::HC_Integrate()
{
    m_prevAngle = m_state.x;
    float v15 = g_hcApp->GetSimDeltaTime();
    EHCVec2 v1, v3, v14, v6;

    v1 = v15 * HC_Deriv(m_state);
    v3 = v15 * HC_Deriv(m_state + 0.5f * v1);
    v14 = v15 * HC_Deriv(m_state + 0.5f * v3);
    v6 = v15 * HC_Deriv(m_state + v14);

    m_state += (1.0f / 6.0f) * (v1 + 2.0f * v3 + 2.0f * v14 + v6);
    m_state.x = NormalizeAngle(m_state.x);
    HC_ReserveSlot();
}

// =========================================================================
// 3. EThoughtBubbleEntity::GetMeshTrans(EMat4&) (0x0060f340, 516 B)
// =========================================================================

struct ETBVec3 {
    float x, y, z;
    ETBVec3() {}
    ETBVec3 operator*(float s) const;              // 0x00401e80
    ETBVec3 operator+(const ETBVec3 &rhs) const;   // 0x00401dc0
};

struct ETBMat3 {
    float m[3][3];
    ETBMat3() {}
    ETBMat3 operator*(float s) const;              // 0x00433c40
};

extern ETBMat3 OuterProduct3(const ETBVec3 &a, const ETBVec3 &b); // 0x0069c750

struct __declspec(align(16)) ETBMat4 {
    float m[4][4];
    ETBMat4(const ETBMat3 &m3);                    // 0x0060f590
    ETBMat4 operator*(const ETBMat4 &rhs) const;   // 0x00433e50
    void SetTranslation(const ETBVec3 &v) {
        m[3][0] = v.x;
        m[3][1] = v.y;
        m[3][2] = v.z;
    }
};

struct ETBPhysics {
    char pad0[0x10];
    char m_worldMatRaw[0x30]; // +0x10
    ETBVec3 m_pos;            // +0x40
    char pad4c[0x118 - 0x4c];
    ETBVec3 m_up;             // +0x118

    ETBVec3 GetUp() const { return m_up; }
    ETBVec3 GetPosition() const { return m_pos; }
    const ETBMat4 &GetWorldMatrix() const { return *(const ETBMat4 *)m_worldMatRaw; }
};

struct ETBPlayer {
    char pad0[0x10];
    ETBPhysics *m_physics; // +0x10
    ETBPhysics *GetPhysics() { return m_physics; }
};

struct ETBGameApp {
    char pad0[0x818c];
    ETBPlayer *m_player; // +0x818c
    ETBPlayer *GetPlayer() { return m_player; }
};

extern ETBGameApp *g_tbApp; // 0x0078bc20

struct EThoughtBubbleEntity {
    char pad0[0x10];
    ETBPhysics *m_physics; // +0x10
    char pad14[0x154 - 0x14];
    float m_scale;         // +0x154
    float m_stretch;       // +0x158

    ETBPhysics *GetPhysics() { return m_physics; }
    void GetMeshTrans(ETBMat4 &out); // 0x0060f340
};

void EThoughtBubbleEntity::GetMeshTrans(ETBMat4 &out)
{
    ETBPhysics *phys = GetPhysics();
    ETBVec3 up = g_tbApp->GetPlayer()->GetPhysics()->GetUp();
    ETBMat4 mat(OuterProduct3(up, up) * (float)((m_stretch - 1.0) * m_scale));
    mat.m[0][0] += m_scale;
    mat.m[1][1] += m_scale;
    mat.m[2][2] += m_scale;
    ETBMat4 res = mat * phys->GetWorldMatrix();
    out = res;
    static const float kBubbleRadius = 50.0f;
    ETBVec3 offset = up * (float)(kBubbleRadius * m_scale * (m_stretch - 1.0));
    out.SetTranslation(phys->GetPosition() + offset);
}

// =========================================================================
// 4. GameApp::SetShaderVolumeFog(ESphere const&) (0x00522aa0, 975 B)
// =========================================================================

static inline float VFMax(float a, float b) {
    return (b > a) ? b : a;
}

void GameApp::SetShaderVolumeFog(const EVFSphere &sphere)
{
    EVFScene *scene = g_ccApp->GetSceneManager()->GetCurrentScene();
    (void)scene;
    ECCMat4 camMat = g_ccApp->GetRenderCamera()->GetWorldToView();
    ECCVec4 spherePos(sphere.center, 1.0f);
    ECCVec4 viewZ(camMat.m[0][3], camMat.m[1][3], camMat.m[2][3], camMat.m[3][3]);
    float depth = spherePos.Dot(viewZ);
    float nearDist = VFMax(depth - sphere.radius, 0.0f);
    float fogStart = nearDist;
    float fogEnd = sphere.radius * 2.0f + nearDist;

    int pass = m_shaderPass;
    m_renderer->SetVertexShader(m_passes[pass].m_volFogVS);
    SetMaterialVertexConstants(g_vfWhiteColor);
    SetProjectionVertexConstants();

    float invRange = SafeDivide(1.0f, fogEnd - fogStart);
    ECCVec4 fogConst(-invRange, fogEnd * invRange, 0.0f, 1.0f);
    m_renderer->SetVertexShaderConstant(4, &fogConst, 1);

    ECCVec3 camPos = GetRenderCamera()->GetPosition();
    ECCMat4 invWorld = m_invWorldMat;
    ECCVec4 localCam(invWorld.TransformPoint(camPos), 1.0f);
    m_renderer->SetVertexShaderConstant(0x33, &localCam, 1);

    ECCMat4 world = m_worldMat;
    ECCMat4 worldT = world.Transposed();
    ECCVec4 row1(worldT.m[1][0], worldT.m[1][1], worldT.m[1][2], worldT.m[1][3]);
    m_renderer->SetVertexShaderConstant(0x34, &row1, 1);

    m_renderer->SetPixelShader(m_volFogPS);
    g_ccApp->m_renderer->SetTextureStages(0, 0);
}
