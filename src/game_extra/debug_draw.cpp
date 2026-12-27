// Shapes and text for debugging, and the decal manager's constructor. Names are provisional.
#include "engine.h"
#include "classes.h"
#include "geometry.h"
#include "debug_draw.h"

void EDebugDraw::DrawLine(const EVec3 &from, const EVec3 &to, const Color &color, int unknown) // 0x00418c80
{
}

void EDebugDraw::DrawEdge(const EVec3 &from, const EVec3 &to, const Color &color, int unknown) // 0x00418c90
{
}

void EDebugDraw::DrawBox(const EBox &box, const void *unknown1, const void *unknown2, int unknown3) // 0x00418ca0
{
}

void EDebugDraw::DrawSphere(const ESphere &sphere, const Color &color) // 0x00418cb0
{
}

void EDebugDraw::DrawPoint(const EVec3 &point, float size, const Color &color) // 0x00418cc0
{
}

void ESphereList::Add(const ESphere &sphere) // 0x00418cd0
{
    for (TArrayIterator<ESphere> it(m_spheres); it.IsValid(); it.Next()) {
        if (it.Get().center == sphere.center && it.Get().radius == sphere.radius)
            return;
    }
    new (m_spheres, 0) ESphere(sphere);
}

void EDebugDraw::DrawCircle(const EMat4 &matrix, float radius, const Color &color, int unknown) // 0x00418df0
{
}

void EDebugDraw::DrawCylinder(const EMat4 &matrix, float radius, float top, float bottom, const Color &color, int unknown) // 0x00418e00
{
}

void EDebugDraw::DrawFrustum(const EFrustum &frustum, int unknown1, int unknown2) // 0x00418e10
{
}

void EDebugDraw::EndFrame() // 0x00418e20
{
}

void EDebugDraw::Close() // 0x00418e30
{
}

EDebugText::EDebugText() // 0x00418e40
    : m_0(0)
{
}

EDebugText::~EDebugText() // 0x00418e60
{
}

void EDebugText::Draw(const void *unknown1, const void *unknown2, int unknown3) // 0x00418e70
{
}

void EDebugText::EndFrame() // 0x00418e80
{
}

void EDebugText::Close() // 0x00418e90
{
}

EDecalManager::EDecalManager() // 0x00418ee0
    : m_4(0), m_8(0), m_c(0)
{
    m_decals = new EDataArray<EDecal>("Decals", 4, 1, 0x17);
}

#ifdef _M_IX86
#include <string.h>
#include <stdlib.h>
// =========================================================================
// Batch 41: Mega-function byte surge (+9,067 B across 10 functions)
// =========================================================================

// --- 0x004eb720 (3,065 B): GameApp_4eb720::ShowDebugNone ---
struct EDebugScreen_4eb720 {
    virtual void __cdecl Printf(const char *fmt, ...);
    virtual void __cdecl PrintCol(int col, const char *fmt, ...);
    virtual void NewLine(int n);
    int m_4;
    int m_8;
    int m_c;
    int m_10;
};

struct EColDebug_4eb720 {
    int m_0;
    int m_4;
    bool IsOff() { return m_4 == 0 || m_4 == 3; }
};

extern const char *GetFlagName_4f23d0(unsigned int flags);

struct GameApp_4eb720 {
    unsigned char m_pad0[0x2c];
    EColDebug_4eb720 m_2c;
    unsigned char m_pad34[0x8];
    unsigned char m_3c;
    unsigned char m_pad3d[0x4];
    unsigned char m_41;
    unsigned char m_42;
    unsigned char m_pad43[0x2];
    unsigned char m_45;
    unsigned char m_46;
    unsigned char m_47;
    unsigned char m_pad48[0x1];
    unsigned char m_49;
    unsigned char m_4a;
    unsigned char m_4b;
    unsigned char m_4c;
    unsigned char m_4d;
    unsigned char m_4e;
    unsigned char m_4f;
    unsigned char m_50;
    unsigned char m_51;
    unsigned char m_52;
    unsigned char m_53;
    unsigned char m_pad54[0x5];
    unsigned char m_59;
    unsigned char m_5a;
    unsigned char m_5b;
    unsigned char m_5c;
    unsigned char m_5d;
    unsigned char m_pad5e[0x1];
    unsigned char m_5f;
    unsigned char m_60;
    unsigned char m_61;
    unsigned char m_62;
    unsigned char m_63;
    unsigned char m_64;
    unsigned char m_pad65[0x2];
    unsigned char m_67;
    unsigned char m_68;
    unsigned char m_pad69[0x1];
    unsigned char m_6a;
    unsigned char m_pad6b[0x1];
    unsigned char m_6c;
    unsigned char m_6d;
    unsigned char m_6e;
    unsigned char m_6f;
    unsigned char m_70;
    unsigned char m_71;
    unsigned char m_pad72[0x1];
    unsigned char m_73;
    unsigned char m_74;
    unsigned char m_75;
    unsigned char m_76;
    unsigned char m_77;
    unsigned char m_78;
    unsigned char m_79;
    unsigned char m_7a;
    unsigned char m_pad7b[0x1];
    unsigned char m_7c;
    unsigned char m_7d;
    unsigned char m_7e;
    unsigned char m_7f;
    unsigned char m_80;
    unsigned char m_81;
    unsigned char m_82;
    unsigned char m_83;
    unsigned char m_84;
    unsigned char m_85;
    unsigned char m_86;
    unsigned char m_pad87[0x2];
    unsigned char m_89;
    unsigned char m_8a;
    unsigned char m_8b;
    unsigned char m_8c;
    unsigned char m_8d;
    unsigned char m_8e;
    unsigned char m_8f;
    unsigned char m_90;
    unsigned char m_91;
    unsigned char m_92;
    unsigned char m_93;
    unsigned char m_94;
    unsigned char m_95;
    unsigned char m_96;
    unsigned char m_pad97[0x1];
    unsigned char m_98;
    unsigned char m_pad99[0x1];
    unsigned char m_9a;
    unsigned char m_pad9b[0x2];
    unsigned char m_9d;
    unsigned char m_pad9e[0x4];
    unsigned char m_a2;
    unsigned char m_a3;
    unsigned char m_a4;
    unsigned char m_padA5[0x3b];
    unsigned char m_e0;
    unsigned char m_padE1[0x2];
    unsigned char m_e3;
    unsigned char m_padE4[0xc];
    unsigned int m_f0;
    int m_f4;
    int m_f8;
    unsigned char m_fc;

    void ShowDebugNone(EDebugScreen_4eb720 *scr);
};

void GameApp_4eb720::ShowDebugNone(EDebugScreen_4eb720 *scr) {
    if (!m_2c.IsOff()) {
        if (m_2c.m_4 == 1) {
            scr->m_10 = 0x23;
            scr->Printf("Hilighted: %s", GetFlagName_4f23d0(m_f0));
            if (m_f0 & 0x0f000000) {
                if (m_f4 == 0) {
                    scr->Printf("Show any non-default material");
                } else {
                    scr->Printf("Show material %d", m_f4);
                }
            } else if (m_f0 & 0xf0000000) {
                if (m_f8 == 0) {
                    scr->Printf("Show any surface trigger");
                } else {
                    scr->Printf("Show trigger %d", m_f8);
                }
            }
        }
        if (m_2c.m_4 == 2) {
            scr->Printf("Show Camera Geometry");
            scr->Printf("Blue = front, Red = back, Green = double, Yellow = lso");
        }
        if (m_3c) {
            scr->Printf("Show Collision Tree");
        }
    }
    if (m_59) {
        scr->Printf("Show Focus Node");
        scr->Printf("Red = Animation-based focus node");
        scr->Printf("White = Spring-based camera target");
    }
    if (m_8f) {
        scr->Printf("Debug Influences");
        scr->Printf("Green = 1, Yellow = 2, Red = 3 influences/vert");
        scr->Printf("Text = Joints/fragment");
    }
    if (m_e3) scr->Printf("Lock sim pos");
    if (m_e0) scr->Printf("Player Only");
    if (m_41) scr->Printf("Show Wireframe");
    if (m_42) scr->Printf("Show Collision Wireframe");
    if (m_45) scr->Printf("Show Normals");
    if (m_46) scr->Printf("Show Bases");
    if (m_47) scr->Printf("Show Light Vectors");
    if (m_64) scr->Printf("Show Visibility Tree");
    if (!m_49) scr->Printf("No Scene");
    if (!m_4a) scr->Printf("No Lights");
    if (!m_4b) scr->Printf("No Ambient Light");
    if (!m_4c) scr->Printf("No Diffuse Light");
    if (!m_4d) scr->Printf("No Specular Light");
    if (!m_4e) scr->Printf("No Dynamic Lights");
    if (!m_4f) scr->Printf("No Reflections");
    if (!m_50) scr->Printf("No Lightmaps");
    if (!m_51) scr->Printf("No Bumpmaps");
    if (!m_52) scr->Printf("No Glossmaps");
    if (!m_53) scr->Printf("No Particles");
    if (!m_5b) scr->Printf("No Halos");
    if (!m_5c) scr->Printf("No Glare");
    if (!m_5d) scr->Printf("No Auroras");
    if (!m_5f) scr->Printf("No Fresnel Reflections");
    if (!m_60) scr->Printf("No Decals");
    if (!m_61) scr->Printf("No Dynamic Decals");
    if (!m_62) scr->Printf("No Binary Alpha");
    if (!m_63) scr->Printf("No Monitors");
    if (!m_67) scr->Printf("No Detail Maps");
    if (!m_68) scr->Printf("No Render Splines");
    if (!m_6a) scr->Printf("No Characters");
    if (!m_6c) scr->Printf("No Distortion");
    if (!m_6d) scr->Printf("No Transparent Geometry");
    if (!m_6e) scr->Printf("No Blend Shapes");
    if (!m_6f) scr->Printf("No Per Pixel Lighting");
    if (!m_70) scr->Printf("No Render Patches");
    if (!m_71) scr->Printf("No Distant Geometry");
    if (!m_a2) scr->Printf("No Precomputed Lighting");
    if (!m_a3) scr->Printf("No Light Caching");
    if (!m_a4) scr->Printf("No Light Distance Culling");
    if (m_73) scr->Printf("Debug Lights");
    if (m_74) scr->Printf("Debug Dynamic Lights");
    if (m_75) scr->Printf("Debug Base Textures");
    if (m_76) scr->Printf("Debug Layer Textures");
    if (m_77) scr->Printf("Debug Blend Textures");
    if (m_78) scr->Printf("Debug Bumpmaps");
    if (m_79) scr->Printf("Debug Glossmaps");
    if (m_7a) scr->Printf("Debug Glare");
    if (m_7c) scr->Printf("Debug Decals");
    if (m_7d) scr->Printf("Debug Shadows");
    if (m_7e) scr->Printf("Debug Shadow Receivers");
    if (m_7f) scr->Printf("Debug Blend Shapes");
    if (m_80) scr->Printf("Debug Switch Light");
    if (m_81) scr->Printf("Debug Reflections");
    if (m_82) scr->Printf("Debug Fresnel Reflections");
    if (m_83) scr->Printf("Debug Mesh Fragments");
    if (m_84) scr->Printf("Debug Mesh Textures");
    if (m_85) scr->Printf("Debug Tristrips");
    if (m_86) scr->Printf("Debug Duplicates");
    if (m_89) scr->Printf("Debug Detail Maps");
    if (m_8a) scr->Printf("Debug Texture Density");
    if (m_8b) scr->Printf("Debug Surface Gradient");
    if (m_8c) scr->Printf("Debug Distortion");
    if (m_8d) scr->Printf("Debug Camera Alpha");
    if (m_8e) scr->Printf("Debug Light Range");
    if (m_90) scr->Printf("Debug Detail Culling");
    if (m_91) scr->Printf("Debug Light Visibility");
    if (m_92) scr->Printf("Debug Light Blocks");
    if (m_93) scr->Printf("Debug Alpha Blend");
    if (m_94) scr->Printf("Debug Additive Blend");
    if (m_95) scr->Printf("Debug Edge Alpha");
    if (m_96) scr->Printf("Debug Auras");
    if (m_98) scr->Printf("Debug Normals");
    if (m_9a) scr->Printf("Debug Bases");
    if (m_9d) scr->Printf("Debug Distant Geometry");
    if (m_5a) scr->Printf("Show Camera Paths");
    if (m_fc) scr->Printf("LOD Override level %i", (int)m_fc);
}

// --- 0x004f0e90 (2,531 B): GameApp_4f0e90::ShowDebugSound ---
struct ESoundDbg_4f0e90 {
    virtual void V0();
    virtual void V1();
    virtual void V2();
    virtual void V3();
    virtual void V4();
    virtual void V5();
    virtual void V6();
    virtual void V7();
    virtual void V8();
    virtual void V9();
    virtual void V10();
    virtual void V11();
    virtual void V12();
    virtual void V13();
    virtual void V14();
    virtual void V15();
    virtual void V16();
    virtual void V17();
    virtual void V18();
    virtual void V19();
    virtual void V20();
    virtual void V21();
    virtual void V22();
    virtual void V23();
    virtual void V24();
    virtual void V25();
    virtual void V26();
    virtual void V27();
    virtual void V28();
    virtual void V29();
    virtual void V30();
    virtual void V31();
    virtual void V32();
    virtual void V33();
    virtual void V34();
    virtual void V35();
    virtual void V36();
    virtual void V37();
    virtual void V38();
    virtual void V39();
    virtual void V40();
    virtual void V41();
    virtual void V42();
    virtual void V43();
    virtual float GetDesired(int ch);
    virtual float GetCurrent(int ch);
    virtual float GetAdjustment(int ch);
    virtual int GetXACT(int ch);
};

struct GameApp_4f0e90 {
    unsigned char m_pad0[0x14c];
    float m_14c;
    unsigned char m_pad150[0x48];
    ESoundDbg_4f0e90 *m_198;

    void ShowDebugSound(EDebugScreen_4eb720 *scr);
};

extern GameApp_4f0e90 *g_pApp_4f0e90;

void GameApp_4f0e90::ShowDebugSound(EDebugScreen_4eb720 *scr) {
    scr->m_c = 0x14a;
    scr->m_10 = 0x2d;
    float dt = m_14c;
    scr->Printf("FPS = %.1f", 1.0f / dt);
    scr->m_c = 0x2d;
    scr->m_10 = 0x2d;
    scr->Printf("Sound Info");
    scr->NewLine(1);
    int col = 0x82;
    scr->PrintCol(col, "Desired");
    scr->PrintCol(col + 100, "Current");
    scr->PrintCol(col + 200, "XACT");
    scr->PrintCol(col + 300, "Adjustment");
    scr->NewLine(1);

    scr->PrintCol(0, "Music:");
    scr->PrintCol(col, "%.3f", g_pApp_4f0e90->m_198->GetDesired(0));
    scr->PrintCol(col + 100, "%.3f", g_pApp_4f0e90->m_198->GetCurrent(0));
    scr->PrintCol(col + 200, "%5d mB", g_pApp_4f0e90->m_198->GetXACT(0));
    scr->PrintCol(col + 300, "%6.2f dB", g_pApp_4f0e90->m_198->GetAdjustment(0));
    scr->NewLine(1);

    scr->PrintCol(0, "Voice:");
    scr->PrintCol(col, "%.3f", g_pApp_4f0e90->m_198->GetDesired(4));
    scr->PrintCol(col + 100, "%.3f", g_pApp_4f0e90->m_198->GetCurrent(4));
    scr->PrintCol(col + 200, "%5d mB", g_pApp_4f0e90->m_198->GetXACT(4));
    scr->PrintCol(col + 300, "%6.2f dB", g_pApp_4f0e90->m_198->GetAdjustment(4));
    scr->NewLine(1);

    scr->PrintCol(0, "FX:");
    scr->PrintCol(col, "%.3f", g_pApp_4f0e90->m_198->GetDesired(5));
    scr->PrintCol(col + 100, "%.3f", g_pApp_4f0e90->m_198->GetCurrent(5));
    scr->PrintCol(col + 200, "%5d mB", g_pApp_4f0e90->m_198->GetXACT(5));
    scr->PrintCol(col + 300, "%6.2f dB", g_pApp_4f0e90->m_198->GetAdjustment(5));
    scr->NewLine(1);

    scr->PrintCol(0, "AmbFX:");
    scr->PrintCol(col, "%.3f", g_pApp_4f0e90->m_198->GetDesired(6));
    scr->PrintCol(col + 100, "%.3f", g_pApp_4f0e90->m_198->GetCurrent(6));
    scr->PrintCol(col + 200, "%5d mB", g_pApp_4f0e90->m_198->GetXACT(6));
    scr->PrintCol(col + 300, "%6.2f dB", g_pApp_4f0e90->m_198->GetAdjustment(6));
    scr->NewLine(1);

    scr->PrintCol(0, "CutsceneFX:");
    scr->PrintCol(col, "%.3f", g_pApp_4f0e90->m_198->GetDesired(9));
    scr->PrintCol(col + 100, "%.3f", g_pApp_4f0e90->m_198->GetCurrent(9));
    scr->PrintCol(col + 200, "%5d mB", g_pApp_4f0e90->m_198->GetXACT(9));
    scr->PrintCol(col + 300, "%6.2f dB", g_pApp_4f0e90->m_198->GetAdjustment(9));
    scr->NewLine(1);

    scr->PrintCol(0, "GIOFX:");
    scr->PrintCol(col, "%.3f", g_pApp_4f0e90->m_198->GetDesired(8));
    scr->PrintCol(col + 100, "%.3f", g_pApp_4f0e90->m_198->GetCurrent(8));
    scr->PrintCol(col + 200, "%5d mB", g_pApp_4f0e90->m_198->GetXACT(8));
    scr->PrintCol(col + 300, "%6.2f dB", g_pApp_4f0e90->m_198->GetAdjustment(8));
    scr->NewLine(1);

    scr->PrintCol(0, "Master:");
    scr->PrintCol(col, "%.3f", g_pApp_4f0e90->m_198->GetDesired(11));
    scr->PrintCol(col + 100, "%.3f", g_pApp_4f0e90->m_198->GetCurrent(11));
    scr->PrintCol(col + 200, "%5d mB", g_pApp_4f0e90->m_198->GetXACT(11));
    scr->PrintCol(col + 300, "%6.2f dB", g_pApp_4f0e90->m_198->GetAdjustment(11));
}

// --- 0x0047b4f0 (714 B): EScene_47b4f0::SetMotionBlurState ---
struct EScene_47b4f0 {
    unsigned char m_pad0[0xec];
    unsigned char m_ec;
    unsigned char m_padEd[3];
    float m_f0;
    float m_f4;
    float m_f8;
    float m_fc;
    float m_100;
    float m_104;
    float m_108;
    int m_10c;
    int m_110;
    float m_114;
    float m_118;
    int m_11c;

    void SetMotionBlurState(int mode, float duration);
};

void EScene_47b4f0::SetMotionBlurState(int mode, float duration) {
    switch (mode) {
    case 0:
        if (duration == 0.0f) {
            m_ec = 0;
            m_f0 = 0.0f;
            m_f4 = 0.0f;
            m_f8 = 0.0f;
            m_fc = 0.0f;
            m_108 = 1.0f;
            m_10c = 0;
        } else {
            m_fc = 0.0f;
        }
        break;
    case 1:
        m_ec = 1;
        m_f0 = 0.6f;
        m_f4 = 0.0f;
        m_f8 = 0.0f;
        m_fc = 0.15f;
        m_108 = 1.01f;
        m_10c = 0;
        break;
    case 2:
        m_ec = 1;
        m_f0 = 0.3f;
        m_f4 = 0.0f;
        m_f8 = 0.0f;
        m_fc = 0.4f;
        m_108 = 1.01f;
        m_10c = 0;
        break;
    case 3:
        m_ec = 1;
        m_f0 = 0.3f;
        m_f4 = 0.0f;
        m_f8 = 0.0f;
        m_fc = 0.4f;
        m_108 = 1.01f;
        m_10c = 3;
        break;
    case 4:
        m_ec = 1;
        m_f0 = 0.0f;
        m_f4 = 0.1f;
        m_f8 = 0.01f;
        m_fc = 1.0f;
        m_108 = 1.01f;
        m_10c = 2;
        break;
    case 5:
        m_ec = 1;
        m_f0 = 0.0f;
        m_f4 = 0.0f;
        m_f8 = -0.01f;
        m_fc = 1.0f;
        m_108 = 0.99f;
        m_10c = 2;
        break;
    default:
        return;
    }
    m_104 = duration;
    if (duration == 0.0f) {
        m_100 = m_fc;
    }
    m_110 = 0;
    m_114 = 0.0f;
    m_118 = 0.0f;
    m_11c = 0;
}

// --- 0x004f3060 (585 B): EFigmentControlHandler_4f3060::SetupAssets ---
struct EResMgr_4f3060 {
    int LoadTex(const char *path, int flags, int a);
    void *GetTexture(int h, int a);
};

struct ERenderer_4f3060 {
    void *CreateTexture(int a, int w, int h, int b, int fmt, int c);
};

struct EApp_4f3060 {
    unsigned char m_pad0[0x194];
    ERenderer_4f3060 *m_194;
    void *m_198;
    EResMgr_4f3060 *m_19c;
    void SetPaused(bool p);
};

extern EApp_4f3060 *g_pApp_4f3060;

struct EVec2_4f3060 {
    float x, y;
    void Set(float x_, float y_) { x = x_; y = y_; }
};

struct EFigmentControlHandler_4f3060 {
    unsigned char m_pad0[0x230];
    unsigned char m_230;
    unsigned char m_231;
    unsigned char m_232;
    unsigned char m_pad233[9];
    float m_23c;
    float m_240;
    int m_244;
    unsigned char m_pad248[0x30];
    void *m_278;
    void *m_27c;
    void *m_280;
    void *m_284;
    void *m_288;
    void *m_28c;
    void *m_290;
    int m_294;
    int m_298;
    int m_29c;
    int m_2a0;
    unsigned char m_pad2a4[8];
    EVec2_4f3060 m_2ac;

    void SetupAssets();
};

void EFigmentControlHandler_4f3060::SetupAssets() {
    g_pApp_4f3060->SetPaused(true);
    m_244 = -1;
    m_294 = g_pApp_4f3060->m_19c->LoadTex("WorkResource/Textures/MenuUI/Journal/FigViewer_BG.tga", 8, 0);
    m_28c = g_pApp_4f3060->m_19c->GetTexture(m_294, 0);
    m_298 = g_pApp_4f3060->m_19c->LoadTex("WorkResource\\Textures\\vaults\\title.tga", 8, 0);
    m_284 = g_pApp_4f3060->m_19c->GetTexture(m_298, 0);
    m_29c = g_pApp_4f3060->m_19c->LoadTex("WorkResource/Textures/MenuUI/Journal/FigViewer_QuestionMark.tga", 8, 0);
    m_288 = g_pApp_4f3060->m_19c->GetTexture(m_29c, 0);
    m_2a0 = g_pApp_4f3060->m_19c->LoadTex("Workresource/Textures/MenuUI/Journal/FigViewerMask.tga", 8, 0);
    m_280 = g_pApp_4f3060->m_19c->GetTexture(m_2a0, 0);
    int h = g_pApp_4f3060->m_19c->LoadTex("Workresource/Textures/UI/arrow.tga", 8, 0);
    m_278 = g_pApp_4f3060->m_19c->GetTexture(h, 0);
    h = g_pApp_4f3060->m_19c->LoadTex("WorkResource/Textures/MenuUI/Journal/FigViewer_SelectBox.tga", 1, 0);
    m_27c = g_pApp_4f3060->m_19c->GetTexture(h, 0);
    m_290 = g_pApp_4f3060->m_194->CreateTexture(0, 0x200, 0x200, 1, 0xc, 0);
    g_pApp_4f3060->SetPaused(false);
    m_230 = 0;
    m_231 = 0;
    m_232 = 1;
    m_240 = 0.0f;
    m_23c = 0.0f;
    m_2ac.Set(0.0f, 0.0f);
}

// --- 0x00536490 (389 B): PCGameApp_536490::HandleCommandLineArg ---
extern int g_width_536490;
extern int g_height_536490;
extern int g_refresh_536490;
extern unsigned char g_fullscreen_536490;
extern unsigned char g_antialias_536490;

struct PCGameApp_536490 {
    unsigned char m_pad0[0x9574];
    unsigned char m_9574;

    void HandleCommandLineArg(char *cmdLine);
};

void PCGameApp_536490::HandleCommandLineArg(char *cmdLine) {
    if (cmdLine) {
        char delim[] = " ";
        char *tok = strtok(cmdLine, delim);
        while (tok) {
            if (_stricmp(tok, "-width") == 0) {
                tok = strtok(0, delim);
                if (tok) {
                    g_width_536490 = atoi(tok);
                }
            } else if (_stricmp(tok, "-height") == 0) {
                tok = strtok(0, delim);
                if (tok) {
                    g_height_536490 = atoi(tok);
                }
            } else if (_stricmp(tok, "-fullscreen") == 0) {
                g_fullscreen_536490 = 1;
            } else if (_stricmp(tok, "-antialias") == 0) {
                g_antialias_536490 = 1;
            } else if (_stricmp(tok, "-refresh") == 0) {
                tok = strtok(0, delim);
                if (tok) {
                    g_refresh_536490 = atoi(tok);
                }
            } else if (_stricmp(tok, "-nosound") == 0) {
                m_9574 = 0;
            }
            tok = strtok(0, delim);
        }
    }
}

// --- 0x00637e70 (381 B): EScrapBookSheet_637e70::Startup ---
struct EScrapBookSheet_637e70 {
    int m_0;
    int m_4;
    int m_8;
    void *m_c;
    unsigned char m_pad10[0x70];
    void *m_80;
    void *m_84;
    void *m_88;
    void *m_8c;
    void *m_90;
    unsigned char m_pad94[0xc];
    EVec2_4f3060 m_a0;

    void Setup_6449f0();
    void Startup(void *owner);
};

void EScrapBookSheet_637e70::Startup(void *owner) {
    int h = g_pApp_4f3060->m_19c->LoadTex("WorkResource\\Textures\\MenuUi\\Journal\\ViewReel_Icon1.dds", 1, 0);
    m_80 = g_pApp_4f3060->m_19c->GetTexture(h, 0);
    h = g_pApp_4f3060->m_19c->LoadTex("WorkResource\\Textures\\MenuUi\\Journal\\ViewReel_Icon2.dds", 1, 0);
    m_84 = g_pApp_4f3060->m_19c->GetTexture(h, 0);
    m_4 = 0;
    m_8 = 0;
    h = g_pApp_4f3060->m_19c->LoadTex("WorkResource\\Textures\\icons\\UI_Icons\\UI_buttonA.tga", 1, 0);
    m_88 = g_pApp_4f3060->m_19c->GetTexture(h, 0);
    h = g_pApp_4f3060->m_19c->LoadTex("Workresource\\Textures\\UI\\arrow.tga", 1, 0);
    m_8c = g_pApp_4f3060->m_19c->GetTexture(h, 0);
    h = g_pApp_4f3060->m_19c->LoadTex("WorkResource/Textures/MenuUI/Journal/Projector_Icon.tga", 1, 0);
    m_90 = g_pApp_4f3060->m_19c->GetTexture(h, 0);
    Setup_6449f0();
    m_a0.Set(0.0f, 0.0f);
    m_c = owner;
}

// --- 0x005d5f10 (372 B): EDialogChoiceControlHandler_5d5f10::ResetDialogBubble ---
struct EScriptCtrl_5d5f10 {
    void SetScript(void *s);
};

struct ESoundMgr_5d5f10 {
    virtual void V0();
    virtual void V1();
    virtual void V2();
    virtual void V3();
    virtual void V4();
    virtual void V5();
    virtual void V6();
    virtual void V7();
    virtual void V8();
    virtual void V9();
    virtual void V10();
    virtual void V11();
    virtual void StopSound(int snd, int a, int b);
};

struct EApp_5d5f10 {
    unsigned char m_pad0[0x198];
    ESoundMgr_5d5f10 *m_198;
    void *GetControlHandler(int id);
    void SetControlHandler(int id, int a);
};

extern EApp_5d5f10 *g_pApp_5d5f10;
extern void SetPlayerDontRun_4e69b0(bool b);

struct EEnt_5d5f10 {
    virtual void V0();
    virtual void V1();
    virtual void V2();
    virtual void V3();
    virtual void V4();
    virtual void V5();
    virtual void V6();
    virtual void V7();
    virtual void V8();
    virtual void V9();
    virtual void V10();
    virtual void V11();
    virtual void V12();
    virtual void V13();
    virtual void V14();
    virtual void V15();
    virtual void V16();
    virtual void V17();
    virtual void V18();
    virtual void V19();
    virtual void V20();
    virtual void V21();
    virtual void V22();
    virtual void V23();
    virtual void V24();
    virtual void V25();
    virtual void V26();
    virtual void V27();
    virtual void V28_Hide();
    virtual void V29();
    virtual void V30();
    virtual void V31();
    virtual void V32();
    virtual void V33();
    virtual void V34();
    virtual void V35();
    virtual void V36();
    virtual void V37();
    virtual void V38();
    virtual void V39();
    virtual void V40();
    virtual void V41_Disable();
};

struct EDialogChoiceControlHandler_5d5f10 {
    unsigned char m_pad0[0x23c];
    EEnt_5d5f10 *m_23c;
    EEnt_5d5f10 *m_240[3];
    unsigned char m_pad24c[0x18];
    void *m_264;
    unsigned char m_pad268[0xc];
    int m_274;
    unsigned char m_pad278;
    unsigned char m_279;
    bool m_27a;
    unsigned char m_pad27b[0x89];
    int m_304;

    void Cleanup_5d9030();
    void ResetDialogBubble();
};

void EDialogChoiceControlHandler_5d5f10::ResetDialogBubble() {
    if (!m_279) {
        return;
    }
    if (m_274 == 0xb && m_264) {
        EScriptCtrl_5d5f10 *h = (EScriptCtrl_5d5f10 *)g_pApp_5d5f10->GetControlHandler(0xb);
        h->SetScript(m_264);
    }
    g_pApp_5d5f10->SetControlHandler(m_274, 0);
    SetPlayerDontRun_4e69b0(m_27a);
    m_264 = 0;
    m_274 = 0;
    m_279 = 0;
    m_23c->V28_Hide();
    m_23c->V41_Disable();
    for (int i = 0; i < 3; i++) {
        m_240[i]->V28_Hide();
        m_240[i]->V41_Disable();
    }
    g_pApp_5d5f10->m_198->StopSound(m_304, 0, 0);
    Cleanup_5d9030();
}

// --- 0x00656290 (365 B), 0x00656130 (351 B), 0x00661870 (314 B): Profile/Save Menu ---
struct EDialogMgr_656290 {
    int ShowMessage(const char *txt, int flags, int a, int b);
    void CloseMessage(int id);
};

struct EProfileSlot_656290 {
    unsigned char m_pad[0x1724];
};

struct EProfileMgr_656290 {
    unsigned char m_pad0[0xc];
    int m_c;
    unsigned char m_pad10[0x234];
    EProfileSlot_656290 m_slots[1];
    bool IsBusy_553a70();
    void Save_5538c0(int a);
};

struct ESoundMgr_656290 {
    virtual void V0();
    virtual void V1();
    virtual void V2();
    virtual void V3();
    virtual void V4();
    virtual void V5();
    virtual void V6();
    virtual void V7();
    virtual void V8_GetSound(const char *name);
    virtual void V9();
    virtual void V10();
    virtual void PlaySound(int snd, int a, int b);
    virtual void V12();
    virtual bool IsPlaying(int snd);
};

struct ESoundMgr2_656290 {
    virtual void V0();
    virtual void V1();
    virtual void V2();
    virtual void V3();
    virtual void V4();
    virtual void V5();
    virtual void V6();
    virtual void V7();
    virtual int GetSound(const char *name);
    virtual void V9();
    virtual void V10();
    virtual void PlaySound(int snd, int a, int b);
    virtual void V12();
    virtual bool IsPlaying(int snd);
};

struct EApp_656290 {
    unsigned char m_pad0[0x14c];
    float m_14c;
    unsigned char m_pad150[0x48];
    ESoundMgr2_656290 *m_198;
    unsigned char m_pad19c[0x873c];
    EDialogMgr_656290 *m_88d8;
    unsigned char m_pad88dc[0x3a4];
    EProfileMgr_656290 *m_8c80;

    const char *GetText(const char *key);
    float GetDtMs() { return (float)(m_14c * 1000.0); }
};

extern EApp_656290 *g_pApp_656290;

struct EMenuParent_656290 {
    virtual void V0();
    virtual void V1();
    virtual void V2();
    virtual void V3();
    virtual void V4();
    virtual void V5();
    virtual void V6();
    virtual void V7();
    virtual void V8();
    virtual void V9();
    virtual void V10();
    virtual void V11();
    virtual void V12();
    virtual void V13_Refresh();
};

struct EProfileMenu_656290 {
    virtual void V0();
    virtual void V1();
    virtual void V2();
    virtual void V3();
    virtual void V4();
    virtual void V5();
    virtual void V6();
    virtual void V7();
    virtual void V8();
    virtual void V9();
    virtual void V10();
    virtual void V11();
    virtual void V12();
    virtual void V13();
    virtual void V14();
    virtual void V15();
    virtual void V16();
    virtual void V17();
    virtual void V18_OnSaved();

    unsigned char m_pad4[0xec];
    int m_f0;
    unsigned char m_padF4[8];
    unsigned char m_fc;
    unsigned char m_padFd[7];
    EMenuParent_656290 *m_104;
    unsigned char m_pad108[8];
    float m_110;
    int m_114;
    unsigned char m_pad118[0xc];
    unsigned char m_124;
    unsigned char m_125;
    unsigned char m_pad126[2];
    float m_128;
    int m_12c;
    unsigned char m_pad130[2];
    unsigned char m_132;
    unsigned char m_133;
    unsigned char m_134;

    void TrySave(bool force);
    void Update();
    void OnAction();
};

void EProfileMenu_656290::TrySave(bool force) {
    if (m_fc || m_110 < 1.0f) {
        return;
    }
    if (force) {
        m_124 = 1;
        m_125 = 1;
        m_128 = 800.0f;
        m_12c = g_pApp_656290->m_88d8->ShowMessage(g_pApp_656290->GetText("/GLZD507TO/"), 8, 0, 0);
        return;
    }
    EProfileMgr_656290 *pm = g_pApp_656290->m_8c80;
    if (pm->m_slots[pm->m_c].m_pad[0]) {
        V18_OnSaved();
        m_104->V13_Refresh();
    } else if (g_pApp_656290->m_8c80->IsBusy_553a70()) {
        m_124 = 1;
        m_125 = 1;
        m_128 = 800.0f;
        m_12c = g_pApp_656290->m_88d8->ShowMessage(g_pApp_656290->GetText("/GLZD434TO/"), 8, 0, 0);
    } else {
        g_pApp_656290->m_8c80->Save_5538c0(0);
    }
}

void EProfileMenu_656290::Update() {
    if (m_125) {
        m_128 -= g_pApp_656290->GetDtMs();
        if (m_128 <= 0.0f) {
            m_128 = 0.0f;
            g_pApp_656290->m_88d8->CloseMessage(m_12c);
            m_125 = 0;
            m_104->V13_Refresh();
            if (!g_pApp_656290->m_198->IsPlaying(g_pApp_656290->m_198->GetSound("JournalDown"))) {
                g_pApp_656290->m_198->PlaySound(g_pApp_656290->m_198->GetSound("JournalDown"), 0, 0);
            }
        }
    }
    if (m_124) {
        V18_OnSaved();
        m_124 = 0;
    }
}

void EProfileMenu_656290::OnAction() {
    switch (m_114) {
    case 0:
        TrySave(false);
    case 1:
        m_104->V13_Refresh();
        g_pApp_656290->m_198->PlaySound(g_pApp_656290->m_198->GetSound("JournalDown"), 0, 0);
    case 2:
        m_132 = 1;
        m_f0 = 0;
    case 3:
        m_132 = 0;
        m_f0 = 0;
    case 4:
        m_133 = 1;
        m_f0 = 1;
    case 5:
        m_133 = 0;
        m_f0 = 1;
    case 6:
        m_134 = 1;
        m_f0 = 2;
    case 7:
        m_134 = 0;
        m_f0 = 2;
    }
    if (m_114 != -1) {
        return;
    }
    TrySave(false);
}

// --- 0x0043d770 (733 B): EPostFxParams_43d770::IsDefault ---
struct EMat4_43d770 {
    unsigned char d[0x40];
    bool operator==(const EMat4_43d770 &o) const {
        return memcmp(this, &o, 0x40) == 0;
    }
};

extern EMat4_43d770 g_identMat_7933e0;

struct EPostFxParams_43d770 {
    float m_0, m_4, m_8, m_c;
    float m_10, m_14, m_18, m_1c;
    float m_20, m_24, m_28, m_2c;
    float m_30, m_34, m_38, m_3c;
    float m_40, m_44, m_48, m_4c;
    float m_50, m_54, m_58, m_5c;
    float m_60, m_64, m_68;
    int m_6c;
    int m_70;
    unsigned char m_pad74[0xc];
    EMat4_43d770 m_80;

    bool IsBaseDefault() { return true; }
    bool IsDefault();
};

bool EPostFxParams_43d770::IsDefault() {
    return IsBaseDefault() &&
           m_0 == 0.0f && m_4 == 0.0f && m_8 == 0.0f && m_c == 0.0f &&
           m_10 == 0.0f && m_14 == 1.0f && m_18 == 1.0f && m_1c == 0.0f &&
           m_20 == 0.0f && m_24 == 0.0f && m_28 == 0.0f &&
           m_2c == 0.8 && m_30 == 0.2 && m_34 == 0.2 && m_38 == 1.0f &&
           m_3c == 0.0f && m_40 == 0.0f && m_44 == 0.0f && m_48 == 0.0f && m_4c == 0.0f &&
           m_50 == 10.0f && m_54 == 1.0f && m_58 == 1.0f && m_5c == 1.0f &&
           m_60 == 1.0f && m_64 == 1.0f && m_68 == 1.0f &&
           m_6c == 0 && m_70 == 0 &&
           g_identMat_7933e0 == m_80;
}

// --- 0x004f0bb0 (726 B): GameApp_4f0bb0::ShowDebugParticles ---
struct EProfTimer_4f0bb0 {
    float GetTime_6a75a0();
};

extern int g_numSimEmit_78787c;
extern int g_numEmptyEmit_787880;
extern int g_numNotSimEmit_787884;
extern int g_totalEmit_787868;
extern int g_numSimPart_787888;
extern int g_numNotSimPart_78788c;
extern int g_numDrawnEmit_787890;
extern int g_numNotDrawnEmit_787894;
extern int g_partFlag_787898;
extern EProfTimer_4f0bb0 g_partUpdateTimer_7878a4;
extern EProfTimer_4f0bb0 g_partPreprocTimer_7878a5;
extern EProfTimer_4f0bb0 g_partRenderTimer_7878a6;

struct EPartMgr_4f0bb0 {
    unsigned char m_pad0[0x18];
    int m_18;
    unsigned char m_pad1c[0xc];
    int m_28;
    int GetBillboards() { return m_18; }
    int GetPointSprites() { return m_28; }
};

struct GameApp_4f0bb0 {
    unsigned char m_pad0[0x14c];
    float m_14c;
    unsigned char m_pad150[0x64];
    EPartMgr_4f0bb0 *m_1b4;

    float GetFrameTime() { return m_14c; }
    void ShowDebugParticles(EDebugScreen_4eb720 *scr);
};

extern const float kMsPerSec_4f0bb0;

void GameApp_4f0bb0::ShowDebugParticles(EDebugScreen_4eb720 *scr) {
    scr->m_c = 0x14a;
    scr->m_10 = 0x2d;
    scr->Printf("FPS = %.1f", 1.0f / GetFrameTime());
    scr->m_c = 0x2d;
    scr->m_10 = 0x2d;
    scr->Printf("Particle Info");
    scr->NewLine(1);
    scr->Printf("Num simulated emitters = %i", g_numSimEmit_78787c);
    scr->Printf("Num empty emitters = %i", g_numEmptyEmit_787880);
    scr->Printf("Num not simulated emitters = %i", g_numNotSimEmit_787884);
    scr->Printf("Num sleeping emitters = %i", g_totalEmit_787868 - (g_numSimEmit_78787c + g_numNotSimEmit_787884 + g_numEmptyEmit_787880));
    scr->Printf("Total emitters = %i", g_totalEmit_787868);
    scr->Printf("Total emitters = %i", g_totalEmit_787868);
    scr->NewLine(1);
    scr->Printf("Num simulated particles = %i", g_numSimPart_787888);
    scr->Printf("Num not simulated particles = %i", g_numNotSimPart_78788c);
    scr->NewLine(1);
    scr->Printf("Particle update time = %.1f", g_partUpdateTimer_7878a4.GetTime_6a75a0() * kMsPerSec_4f0bb0);
    scr->Printf("Particle preprocess time = %.1f", g_partPreprocTimer_7878a5.GetTime_6a75a0() * kMsPerSec_4f0bb0);
    scr->NewLine(1);
    scr->Printf("Num drawn emitters = %i", g_numDrawnEmit_787890);
    scr->Printf("Num not drawn emitters = %i", g_numNotDrawnEmit_787894);
    scr->Printf("Particle render time = %.1f", g_partRenderTimer_7878a6.GetTime_6a75a0() * kMsPerSec_4f0bb0);
    scr->Printf("Billboard particles = %i", m_1b4->GetBillboards());
    scr->Printf("Point sprite particles = %i", m_1b4->GetPointSprites());
    if (g_partFlag_787898) {
        scr->m_10 = 0xf0;
    }
    g_numDrawnEmit_787890 = 0;
    g_numNotDrawnEmit_787894 = 0;
}

// --- 0x00653340 (693 B): EUIMenu_653340::ReturnToGame ---
struct ESoundMgr_653340 {
    virtual void V0();
    virtual void V1();
    virtual void V2();
    virtual void V3();
    virtual void V4();
    virtual void V5();
    virtual void V6();
    virtual void V7();
    virtual void V8();
    virtual void V9();
    virtual void V10();
    virtual void V11();
    virtual void StopSound(int snd, int a, int b);
    virtual bool IsPlaying(int snd);
    virtual void V14();
    virtual void V15();
    virtual void V16();
    virtual void V17();
    virtual void V18();
    virtual void V19();
    virtual void V20();
    virtual void V21();
    virtual void V22();
    virtual void V23();
    virtual void V24();
    virtual void V25();
    virtual void V26();
    virtual void V27();
    virtual void V28();
    virtual void V29();
    virtual void V30();
    virtual void V31();
    virtual void V32();
    virtual void V33();
    virtual void V34_Unpause();
};

struct ECamBlock32_653340 { int d[8]; };

struct EHudMgr_653340 {
    void Reset_61f310();
};

struct EProfileFlag_653340 {
    unsigned char m_0;
};

struct EApp_653340 {
    unsigned char m_pad0[0x100];
    float m_100;
    float m_104;
    unsigned char m_pad108[4];
    unsigned char m_10c;
    unsigned char m_pad10d[0x8b];
    ESoundMgr_653340 *m_198;
    unsigned char m_pad19c[0x8038];
    float m_81d4;
    float m_81d8;
    float m_81dc;
    float m_81e0;
    float m_81e4;
    float m_81e8;
    ECamBlock32_653340 m_81ec;
    ECamBlock32_653340 m_820c;
    unsigned char m_pad822c[0x220];
    int m_844c;
    int m_8450;
    int m_8454;
    unsigned char m_pad8458[0x4d8];
    EHudMgr_653340 m_8930;
    unsigned char m_pad8931[0x34f];
    EProfileFlag_653340 *m_8c80;

    void OnMenuClosed_503e10();
};

extern EApp_653340 *g_pApp_653340;

struct EJournal_653340 {
    unsigned char m_pad0[0x100];
    void *m_100;
    unsigned char m_pad104[0x58];
    void *m_15c;

    void SetVisible(bool v);
    void OnProfileActive_63d1e0();
};

struct EUIMenu_653340 {
    int m_0;
    unsigned char m_pad4[0x14];
    float m_18;
    float m_1c;
    ECamBlock32_653340 m_20;
    ECamBlock32_653340 m_40;
    float m_60;
    float m_64;
    float m_68;
    float m_6c;
    unsigned char m_pad70[0x160];
    EJournal_653340 *m_1d0;

    void ReturnToGame();
};

void EUIMenu_653340::ReturnToGame() {
    if (!m_0) {
        return;
    }
    void *cur = m_1d0->m_100;
    void *page = m_1d0->m_15c;
    if (cur == page) {
        g_pApp_653340->m_100 = g_pApp_653340->m_104;
        g_pApp_653340->m_10c = 0;
    }
    g_pApp_653340->m_8930.Reset_61f310();
    m_0 = 0;
    m_1d0->SetVisible(false);
    g_pApp_653340->m_198->V34_Unpause();
    if (g_pApp_653340->m_198->IsPlaying(g_pApp_653340->m_844c)) {
        g_pApp_653340->m_198->StopSound(g_pApp_653340->m_844c, 0, 0);
    }
    if (g_pApp_653340->m_198->IsPlaying(g_pApp_653340->m_8450)) {
        g_pApp_653340->m_198->StopSound(g_pApp_653340->m_8450, 0, 0);
    }
    if (g_pApp_653340->m_198->IsPlaying(g_pApp_653340->m_8454)) {
        g_pApp_653340->m_198->StopSound(g_pApp_653340->m_8454, 0, 0);
    }
    if (g_pApp_653340->m_8c80->m_0) {
        EJournal_653340 *j = m_1d0;
        j->OnProfileActive_63d1e0();
        g_pApp_653340->OnMenuClosed_503e10();
        return;
    }
    g_pApp_653340->m_81d4 = m_18;
    g_pApp_653340->m_81d8 = m_1c;
    g_pApp_653340->m_81ec = m_20;
    g_pApp_653340->m_820c = m_40;
    g_pApp_653340->m_81e0 = m_60;
    g_pApp_653340->m_81e4 = m_64;
    g_pApp_653340->m_81dc = m_68;
    g_pApp_653340->m_81e8 = m_6c;
}
#endif
