#include <string.h>

namespace {

struct EVec3 {
    float x, y, z;
    EVec3() { x = y = z = 0.0f; }
    EVec3(float _x, float _y, float _z) { x = _x; y = _y; z = _z; }
    EVec3 operator+(const EVec3 &o) const;
    EVec3 operator-(const EVec3 &o) const;
    EVec3 operator*(float s) const;
    EVec3 Cross(const EVec3 &o) const;
    float Normalize();
};

struct EVec4 {
    float x, y, z, w;
    EVec4(float _x, float _y, float _z, float _w) { x = _x; y = _y; z = _z; w = _w; }
};

struct __declspec(align(16)) EMatrix {
    float m[4][4];
    static EMatrix IDENTITY;
    EMatrix() { memcpy(this, &IDENTITY, sizeof(EMatrix)); }
    EMatrix &operator=(const EMatrix &o) {
        memcpy(this, &o, sizeof(EMatrix));
        return *this;
    }
    void SetTranslation(const EVec3 &v) {
        m[3][0] = v.x;
        m[3][1] = v.y;
        m[3][2] = v.z;
    }
    void Scale(float x, float y, float z);
    void Scale(const EVec3 &v) { Scale(v.x, v.y, v.z); }
    void Translate(float x, float y, float z);
    void Translate(const EVec3 &v) { Translate(v.x, v.y, v.z); }
    EMatrix operator*(const EMatrix &o) const;
};

struct ECamera {
    char pad0[0x08];
    EVec3 m_pos;
    char pad1[0x54 - 0x14];
    float m_54;
    float m_58;
    char pad2[0x64 - 0x5c];
    float m_64;
    float m_68;
    char pad3[0x74 - 0x6c];
    float m_74;
    float m_78;
    char pad4[0x190 - 0x7c];
    EMatrix m_mat190;
    char pad5[0x908 - 0x1d0];
    int m_mode;

    EVec3 WorldCoordsToScreen(const EVec3 &v);
    const EVec3 &GetPos() const { return m_pos; }
    EVec3 GetForward() const { return EVec3(-m_58, -m_68, -m_78); }
    EVec3 GetUp() const { return EVec3(m_54, m_64, m_74); }
    float GetFieldOfView();
    bool IsMode3() const { return m_mode == 3; }
};

struct EThoughtCloud {
    virtual void v00(); virtual void v04(); virtual void v08(); virtual void v0c();
    virtual void v10(); virtual void v14(); virtual void v18(); virtual void v1c();
    virtual void v20(); virtual void v24(); virtual void v28(); virtual void v2c();
    virtual void v30(); virtual void v34(); virtual void v38(); virtual void v3c();
    virtual void v40(); virtual void v44(); virtual void v48(); virtual void v4c();
    virtual void v50(); virtual void v54(); virtual void v58(); virtual void v5c();
    virtual void v60(); virtual void v64(); virtual void v68(); virtual void v6c();
    virtual void v70(); virtual void v74(); virtual void v78(); virtual void v7c();
    virtual void v80(); virtual void v84(); virtual void v88(); virtual void v8c();
    virtual void v90(); virtual void v94();
    virtual void v98(const EMatrix &m, float r, const EVec4 &color);

    void RenderMain(const EMatrix &m, float x, float y, const EVec4 &color,
                    float a, float b, float c, float d, float e, float f);
};

struct GameApp {
    ECamera *GetCurrentCamera();
    ECamera *GetRenderCamera();
};

extern GameApp *g_gsApp;
extern float g_b1x, g_b1y, g_b2x, g_b2y, g_b3x, g_b3y;

} // anonymous namespace

struct EThoughtBubbleEntity {
    char pad0[0x114];
    EThoughtCloud *m_cloud;
    EThoughtCloud *m_bubble1;
    EThoughtCloud *m_bubble2;
    EThoughtCloud *m_bubble3;

    void RenderScreenThoughtCloud();
};

void EThoughtBubbleEntity::RenderScreenThoughtCloud()
{
    EVec4 color(1.0f, 1.0f, 1.0f, 0.25f);
    EVec3 screenPos(320.0f, 200.0f, 0.0f);
    EVec3 worldPos;
    ECamera *cam = g_gsApp->GetCurrentCamera();
    worldPos = cam->WorldCoordsToScreen(screenPos);
    EVec3 camPos = cam->GetPos();
    EVec3 camFwd = cam->GetForward();
    EVec3 camUp = cam->GetUp();
    EVec3 camRight = camUp.Cross(camFwd);
    camRight.Normalize();
    camFwd = worldPos - camPos;
    camFwd.Normalize();
    float fov = cam->GetFieldOfView();
    float scale = (float)(fov / 150.0);
    scale = 1.0f + (1.0f - scale);
    float t = (float)(scale - 1.0);
    float dist = (float)(t * 1100.0 + 350.0);
    EVec3 pos;
    EVec3 offset = camFwd * dist;
    pos = camPos + offset;
    EVec3 posCopy = pos;
    (void)posCopy;

    ECamera *cam2 = g_gsApp->GetCurrentCamera();
    EMatrix camMat = cam2->m_mat190;
    EMatrix mat;
    mat = EMatrix::IDENTITY;
    mat.SetTranslation(pos);
    mat = mat;
    mat.Scale(EVec3(scale, scale, scale));
    mat = mat * camMat;

    m_cloud->v70();
    m_cloud->RenderMain(mat, -325.0f, -200.0f, color, 0.25f, 0.9f, 0.95f, 5.0f, 5.0f, 0.0f);

    ECamera *renderCam = g_gsApp->GetRenderCamera();
    if (!renderCam->IsMode3()) {
        dist = (float)(dist - 90.0);

        EVec3 w1 = cam->WorldCoordsToScreen(EVec3(g_b1x, g_b1y, 0.0f));
        camFwd = w1 - camPos;
        camFwd.Normalize();
        w1 = camPos + camFwd * dist;
        mat = EMatrix::IDENTITY;
        mat.SetTranslation(w1);
        mat.Scale(EVec3(scale, scale, scale));
        mat = mat * camMat;
        m_bubble1->v98(mat, 20.0f, color);

        w1 = cam->WorldCoordsToScreen(EVec3(g_b2x, g_b2y, 0.0f));
        camFwd = w1 - camPos;
        camFwd.Normalize();
        w1 = camPos + camFwd * dist;
        mat = EMatrix::IDENTITY;
        mat.Translate(w1);
        mat = mat * camMat;
        m_bubble2->v98(mat, 15.0f, color);

        w1 = cam->WorldCoordsToScreen(EVec3(g_b3x, g_b3y, 0.0f));
        camFwd = w1 - camPos;
        camFwd.Normalize();
        w1 = camPos + camFwd * dist;
        mat = EMatrix::IDENTITY;
        mat.Translate(w1);
        mat = mat * camMat;
        m_bubble3->v98(mat, 10.0f, color);
    } else {
        m_bubble1->v70();
        m_bubble2->v70();
        m_bubble3->v70();
    }
}
