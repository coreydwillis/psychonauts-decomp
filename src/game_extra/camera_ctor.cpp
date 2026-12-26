// Reconstructed ECamera::ECamera() (0x004c9890, 5,356 bytes).

struct ECamVec2 {
    float x, y;
    ECamVec2() {}
    ECamVec2(float ax, float ay) {
        x = ax;
        y = ay;
    }
};

struct ECamVec3 {
    float x, y, z;
    ECamVec3() {
        z = 0.0f;
        y = 0.0f;
        x = 0.0f;
    }
    ECamVec3(float ax, float ay, float az) {
        float v3 = ax;
        float v14 = ay;
        float v6 = az;
        x = v3;
        y = v14;
        z = v6;
    }
    void Set(float ax, float ay, float az) {
        float v3 = ax;
        float v14 = ay;
        float v6 = az;
        x = v3;
        y = v14;
        z = v6;
    }
};

struct ECamQuat {
    float x, y, z, w;
    ECamQuat() {
        x = 0.0f;
        y = 0.0f;
        z = 0.0f;
        w = 1.0f;
    }
    ECamQuat(const ECamQuat &q) {
        x = q.x;
        y = q.y;
        z = q.z;
        w = q.w;
    }
};

struct ECamMat4 {
    float m[4][4];
    ECamMat4();
};

extern ECamMat4 g_camIdentityMatrix; // 0x007933e0
extern ECamVec2 g_camZeroVec2;       // 0x007952b0
extern ECamVec3 g_camZeroVector;     // 0x007952b8
extern ECamQuat g_camIdentityQuat;   // 0x00795318

inline ECamMat4::ECamMat4() {
    *this = g_camIdentityMatrix;
}

struct ECamPlane {
    ECamVec3 normal;
    float d;
};

struct ECamBox {
    ECamBox(); // 0x00413970
    ECamVec3 min;
    ECamVec3 max;
};

struct ECamFrustum {
    ECamFrustum() : m_valid(false) {} // 0x0042e6f0
    bool m_valid;                     // +0x00
    ECamPlane m_planes[6];            // +0x04
    ECamVec3 m_corners[8];            // +0x64
    ECamBox m_box;                    // +0xc4
};

struct ECamEaseCurve {
    float m_accel;
    float m_decel;
    float m_peakRate;
    float m_accelArea;
    float m_decelArea;
    ECamEaseCurve() {
        m_accel = -1.0f;
        m_decel = -1.0f;
    }
};

struct ECamRenderer {
    unsigned int GetScreenWidth();  // 0x0067fb50
    unsigned int GetScreenHeight(); // 0x0067fb60
};

struct ECamGameApp {
    char pad0[0x194];
    ECamRenderer *m_renderer; // +0x194
};

extern ECamGameApp *g_camApp; // 0x0078bc20

struct ECamera {
    ECamera(); // 0x004c9890

    int m_type;                        // 0x000
    int m_004;                         // 0x004
    ECamVec3 m_position;               // 0x008
    ECamVec3 m_014;                    // 0x014
    ECamQuat m_orientation;            // 0x020
    float m_fieldOfView;               // 0x030
    ECamVec3 m_034;                    // 0x034
    unsigned int m_width;              // 0x040
    unsigned int m_height;             // 0x044
    float m_nearClip;                  // 0x048
    float m_farClip;                   // 0x04c
    ECamMat4 m_matrix;                 // 0x050
    ECamMat4 m_090;                    // 0x090
    ECamMat4 m_0d0;                    // 0x0d0
    ECamMat4 m_110;                    // 0x110
    ECamMat4 m_viewProjection;         // 0x150
    ECamMat4 m_view;                   // 0x190
    ECamMat4 m_1d0;                    // 0x1d0
    void *m_attachEntity;              // 0x210
    ECamVec3 m_attachOffset;           // 0x214
    ECamQuat m_attachRotation;         // 0x220
    bool m_attachSnap : 1;             // 0x230
    char pad231[3];
    ECamFrustum m_frustum;             // 0x234..0x310
    bool m_tilted : 1;                 // 0x310 bit 0
    bool m_310_1 : 1;                  // 0x310 bit 1
    char pad311[0x320 - 0x311];
    ECamMat4 m_toTilted;               // 0x320
    ECamMat4 m_fromTilted;             // 0x360
    float m_3a0;                       // 0x3a0
    ECamVec3 m_3a4;                    // 0x3a4
    float m_fovBlendTime;              // 0x3b0
    char pad3b4[0x3c0 - 0x3b4];
    ECamEaseCurve m_fovCurve;          // 0x3c0..0x3d4
    float m_shakeTime;                 // 0x3d4
    char pad3d8[0x3e4 - 0x3d8];
    ECamVec3 m_shakeAmount;            // 0x3e4
    float m_periodicShakeTime;         // 0x3f0
    char pad3f4[0x400 - 0x3f4];
    ECamVec3 m_periodicShakeAmount;    // 0x400
    float m_periodicShakePeriod;       // 0x40c
    ECamVec3 m_shakeOffset;            // 0x410
    ECamVec3 m_shakeOffsetPrev;        // 0x41c
    ECamVec3 m_periodicShakeOffset;    // 0x428
    ECamVec3 m_periodicShakeOffsetPrev;// 0x434
    float m_440;                       // 0x440
    ECamEaseCurve m_444;               // 0x444..0x458
    float m_idealBlend;                // 0x458
    float m_45c;                       // 0x45c
    ECamVec3 m_460;                    // 0x460
    ECamQuat m_46c;                    // 0x46c
    void *m_primaryTarget;             // 0x47c
    void *m_secondaryTarget;           // 0x480
    void *m_tertiaryTarget;            // 0x484
    char m_targetBone[0x20];           // 0x488
    bool m_useTargetBone : 1;          // 0x4a8 bit 0
    bool m_useTargetPoint : 1;         // 0x4a8 bit 1
    bool m_upwardTracking : 1;         // 0x4a8 bit 2
    bool m_upwardOnly : 1;             // 0x4a8 bit 3
    bool m_rotateToTarget : 1;         // 0x4a8 bit 4
    bool m_hasFloatingTarget : 1;      // 0x4a8 bit 5
    char pad4a9[3];
    ECamVec3 m_floatingTarget;         // 0x4ac
    ECamVec3 m_smoothedTarget;         // 0x4b8
    ECamVec3 m_4c4;                    // 0x4c4
    ECamVec3 m_4d0;                    // 0x4d0
    ECamVec3 m_4dc;                    // 0x4dc
    ECamVec3 m_targetPoint;            // 0x4e8
    ECamQuat m_4f4;                    // 0x4f4
    ECamVec3 m_504;                    // 0x504
    int m_510;                         // 0x510
    int m_514;                         // 0x514
    char pad518[8];
    ECamVec3 m_520;                    // 0x520
    float m_52c;                       // 0x52c
    bool m_moved : 1;                  // 0x530 bit 0
    bool m_530_1 : 1;                  // 0x530 bit 1
    bool m_530_2 : 1;                  // 0x530 bit 2
    bool m_530_3 : 1;                  // 0x530 bit 3
    bool m_530_4 : 1;                  // 0x530 bit 4
    bool m_ir : 1;                     // 0x530 bit 5
    bool m_530_6 : 1;                  // 0x530 bit 6
    bool m_530_7 : 1;                  // 0x530 bit 7
    bool m_531_0 : 1;                  // 0x531 bit 0
    bool m_531_1 : 1;                  // 0x531 bit 1
    bool m_flyCam : 1;                 // 0x531 bit 2
    char pad532[2];
    void *m_path;                      // 0x534
    float m_time;                      // 0x538
    bool m_53c_0 : 1;                  // 0x53c bit 0
    char pad53d[3];
    int m_540;                         // 0x540
    char pad544[0x550 - 0x544];
    ECamMat4 m_550;                    // 0x550
    ECamVec3 m_590;                    // 0x590
    ECamVec3 m_59c;                    // 0x59c
    ECamVec3 m_5a8;                    // 0x5a8
    ECamVec3 m_historyA[32];           // 0x5b4..0x734
    int m_historyAIdx;                 // 0x734
    ECamVec3 m_738;                    // 0x738
    ECamVec3 m_historyB[32];           // 0x744..0x8c4
    int m_historyBIdx;                 // 0x8c4
    ECamVec3 m_8c8;                    // 0x8c8
    ECamVec3 m_8d4;                    // 0x8d4
    ECamVec3 m_8e0;                    // 0x8e0
    ECamVec3 m_8ec;                    // 0x8ec
    ECamQuat m_8f8;                    // 0x8f8
    int m_positionMode;                // 0x908
    int m_secondaryMode;               // 0x90c
    float m_910;                       // 0x910
    float m_hintAzimuth;               // 0x914
    float m_ladderAzimuth;             // 0x918
    ECamVec2 m_autoRotateRange;        // 0x91c
    float m_distanceAdjustRange;       // 0x924
    float m_distanceAdjustParam;       // 0x928
    float m_fallingAltitude;           // 0x92c
    ECamVec3 m_fixedPosition;          // 0x930
    ECamVec3 m_fixedOffset;            // 0x93c
    ECamVec3 m_fixedOffsetVel;         // 0x948
    bool m_keepTarget : 1;             // 0x954 bit 0
    bool m_free : 1;                   // 0x954 bit 1
    char pad955[3];
    ECamVec3 m_958;                    // 0x958
    bool m_964_0 : 1;                  // 0x964 bit 0
    bool m_964_1 : 1;                  // 0x964 bit 1
    char pad965[3];
    float m_radius;                    // 0x968
    float m_altitude;                  // 0x96c
    float m_targetHeight;              // 0x970
    ECamVec3 m_974;                    // 0x974
    ECamVec3 m_980;                    // 0x980
    ECamVec3 m_targetOffset;           // 0x98c
    ECamVec3 m_998;                    // 0x998
    bool m_9a4_0 : 1;                  // 0x9a4 bit 0
    char pad9a5[3];
    float m_9a8;                       // 0x9a8
    float m_9ac;                       // 0x9ac
    float m_9b0;                       // 0x9b0
    float m_9b4;                       // 0x9b4
    bool m_9b8_0 : 1;                  // 0x9b8 bit 0
    bool m_9b8_1 : 1;                  // 0x9b8 bit 1
    char pad9b9[3];
    ECamVec3 m_9bc;                    // 0x9bc
    ECamVec3 m_9c8;                    // 0x9c8
    ECamVec3 m_9d4;                    // 0x9d4
    ECamVec3 m_9e0;                    // 0x9e0
    bool m_9ec_0 : 1;                  // 0x9ec bit 0
    char pad9ed[3];
    float m_9f0;                       // 0x9f0
    float m_9f4;                       // 0x9f4
    float m_9f8;                       // 0x9f8
    float m_9fc;                       // 0x9fc
    float m_a00;                       // 0xa00
    float m_a04;                       // 0xa04
    bool m_defaultTargetHeight : 1;    // 0xa08 bit 0
    bool m_a08_1 : 1;                  // 0xa08 bit 1
    bool m_a08_2 : 1;                  // 0xa08 bit 2
    char pada09[3];
    float m_a0c;                       // 0xa0c
    float m_a10;                       // 0xa10
    float m_a14;                       // 0xa14
    float m_a18;                       // 0xa18
    float m_a1c;                       // 0xa1c
    bool m_a20_0 : 1;                  // 0xa20 bit 0
    bool m_a20_1 : 1;                  // 0xa20 bit 1
    bool m_a20_2 : 1;                  // 0xa20 bit 2
    bool m_a20_3 : 1;                  // 0xa20 bit 3
    bool m_a20_4 : 1;                  // 0xa20 bit 4
    bool m_a20_5 : 1;                  // 0xa20 bit 5
    char pada21[3];
    float m_a24;                       // 0xa24
    float m_a28;                       // 0xa28
    ECamVec2 m_a2c;                    // 0xa2c
    float m_a34;                       // 0xa34
    bool m_zLock : 1;                  // 0xa38 bit 0
    bool m_a38_1 : 1;                  // 0xa38 bit 1
    bool m_a38_2 : 1;                  // 0xa38 bit 2
    char pada39[3];
    void *m_railPathA;                 // 0xa3c
    void *m_railPathB;                 // 0xa40
    float m_a44;                       // 0xa44
    ECamVec3 m_a48;                    // 0xa48
    float m_a54;                       // 0xa54
    float m_a58;                       // 0xa58
    char pada5c[0xa6c - 0xa5c];
    ECamVec3 m_a6c;                    // 0xa6c
    char pada78[0xab0 - 0xa78];
};

ECamera::ECamera()
    : m_type(1),
      m_004(-1),
      m_position(g_camZeroVector),
      m_014(1e9f, 1e9f, 1e9f),
      m_orientation(g_camIdentityQuat),
      m_fieldOfView(104.0f),
      m_034(g_camZeroVector),
      m_nearClip(10.0f),
      m_farClip(50000.0f),
      m_matrix(g_camIdentityMatrix),
      m_090(g_camIdentityMatrix),
      m_0d0(g_camIdentityMatrix),
      m_110(g_camIdentityMatrix),
      m_viewProjection(g_camIdentityMatrix),
      m_view(g_camIdentityMatrix),
      m_1d0(g_camIdentityMatrix),
      m_attachEntity(0),
      m_attachOffset(g_camZeroVector),
      m_attachRotation(g_camIdentityQuat),
      m_attachSnap(true),
      m_tilted(false),
      m_310_1(false),
      m_toTilted(g_camIdentityMatrix),
      m_fromTilted(g_camIdentityMatrix),
      m_3a0(0.0f),
      m_fovBlendTime(0.0f),
      m_shakeTime(0.0f),
      m_periodicShakeTime(0.0f),
      m_shakeOffset(g_camZeroVector),
      m_shakeOffsetPrev(g_camZeroVector),
      m_periodicShakeOffset(g_camZeroVector),
      m_periodicShakeOffsetPrev(g_camZeroVector),
      m_440(1.0f),
      m_idealBlend(0.0f),
      m_primaryTarget(0),
      m_secondaryTarget(0),
      m_tertiaryTarget(0),
      m_useTargetBone(false),
      m_useTargetPoint(false),
      m_upwardTracking(false),
      m_upwardOnly(false),
      m_rotateToTarget(false),
      m_hasFloatingTarget(false),
      m_smoothedTarget(g_camZeroVector),
      m_4c4(g_camZeroVector),
      m_4d0(g_camZeroVector),
      m_4dc(g_camZeroVector),
      m_targetPoint(g_camZeroVector),
      m_4f4(g_camIdentityQuat),
      m_504(g_camZeroVector),
      m_510(0),
      m_514(-1),
      m_moved(true),
      m_530_1(true),
      m_530_2(false),
      m_530_3(false),
      m_530_4(true),
      m_ir(false),
      m_530_6(false),
      m_530_7(false),
      m_531_0(false),
      m_531_1(false),
      m_flyCam(false),
      m_path(0),
      m_time(0.0f),
      m_53c_0(true),
      m_540(0),
      m_590(g_camZeroVector),
      m_59c(1e9f, 1e9f, 1e9f),
      m_5a8(1e9f, 1e9f, 1e9f),
      m_historyAIdx(0),
      m_738(1e9f, 1e9f, 1e9f),
      m_historyBIdx(0),
      m_8c8(1e9f, 1e9f, 1e9f),
      m_8d4(1e9f, 1e9f, 1e9f),
      m_8e0(1e9f, 1e9f, 1e9f),
      m_positionMode(0),
      m_secondaryMode(2),
      m_910(1e9f),
      m_hintAzimuth(1e9f),
      m_ladderAzimuth(0.0f),
      m_autoRotateRange(1.0f, 15.0f),
      m_distanceAdjustRange(10000.0f),
      m_distanceAdjustParam(0.5f),
      m_fallingAltitude(40.0f),
      m_fixedPosition(g_camZeroVector),
      m_fixedOffset(g_camZeroVector),
      m_fixedOffsetVel(g_camZeroVector),
      m_keepTarget(false),
      m_free(false),
      m_964_0(false),
      m_964_1(false),
      m_radius(735.0f),
      m_altitude(14.0f),
      m_targetHeight(150.0f),
      m_974(g_camZeroVector),
      m_980(g_camZeroVector),
      m_targetOffset(g_camZeroVector),
      m_998(g_camZeroVector),
      m_9a4_0(false),
      m_9a8(0.0f),
      m_9ac(0.0f),
      m_9b0(0.0f),
      m_9b4(0.0f),
      m_9b8_0(false),
      m_9b8_1(false),
      m_9bc(1e9f, 1e9f, 1e9f),
      m_9c8(1e9f, 1e9f, 1e9f),
      m_9d4(1e9f, 1e9f, 1e9f),
      m_9e0(g_camZeroVector),
      m_9ec_0(false),
      m_9f0(0.0f),
      m_9f4(0.0f),
      m_9f8(0.0f),
      m_9fc(0.0f),
      m_a00(0.0f),
      m_a04(0.0f),
      m_defaultTargetHeight(false),
      m_a08_1(false),
      m_a08_2(true),
      m_a0c(0.0f),
      m_a10(104.0f),
      m_a14(0.0f),
      m_a18(60.0f),
      m_a1c(0.0f),
      m_a20_0(false),
      m_a20_1(false),
      m_a20_2(false),
      m_a20_3(false),
      m_a20_4(false),
      m_a20_5(false),
      m_a24(0.0f),
      m_a28(0.0f),
      m_a2c(g_camZeroVec2),
      m_a34(735.0f),
      m_zLock(false),
      m_a38_1(false),
      m_a38_2(false),
      m_railPathA(0),
      m_railPathB(0),
      m_a44(150.0f),
      m_a48(1e9f, 1e9f, 1e9f),
      m_a54(0.0f),
      m_a58(0.0f)
{
    m_520 = g_camZeroVector;
    m_52c = 0.0f;
    m_width = g_camApp->m_renderer->GetScreenWidth();
    m_height = g_camApp->m_renderer->GetScreenHeight();
    for (int v6 = 0; v6 < 32; v6++) {
        m_historyA[v6].Set(1e9f, 1e9f, 1e9f);
    }
    for (int v14 = 0; v14 < 32; v14++) {
        m_historyB[v14].Set(1e9f, 1e9f, 1e9f);
    }
}
