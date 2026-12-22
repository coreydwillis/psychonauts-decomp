// The game's own entity classes. Class names come from the game's type information; members and
// methods without a script function behind them have provisional names.
#ifndef PSYCHO_ENTITY_TYPES_H
#define PSYCHO_ENTITY_TYPES_H

#include "engine.h"
#include "classes.h"
#include "geometry.h"
#include <malloc.h>
#include <math.h>

#define ENTITY_CREATE(type) \
    static EEntity *Create(class EDomain *domain, const char *name) { return new type(domain, name); }

#ifdef _MSC_VER
#define FORCE_INLINE __forceinline
#else
#define FORCE_INLINE inline
#endif

// inlined even though it is written in assembly
FORCE_INLINE float SquareRoot(float x)
{
#if defined(_MSC_VER) && defined(_M_IX86)
    __asm {
        fld x
        fsqrt
        fstp x
    }
    return x;
#else
    return sqrtf(x);
#endif
}

// a vector that starts at zero, also when it is in an array
struct EZeroVectorItem : public Vector3 {
    FORCE_INLINE EZeroVectorItem() { z = 0.0f; y = 0.0f; x = 0.0f; }
};

// A damped spring; T holds its current position and speed.
template <class T>
struct TSpring {
    TSpring(float mass, float damping, float stiffness)
    {
        m_mass = mass;
        m_damping = damping;
        m_stiffness = stiffness;
        m_state.Zero();
    }

    float m_mass;                   // 0x00
    float m_damping;                // 0x04
    float m_stiffness;              // 0x08
    T m_state;                      // 0x0c
};

struct ESpringState1 {
    void Zero() { m_pos = 0.0f; m_vel = 0.0f; }
    float m_pos;
    float m_vel;
};

struct ESpringState2 {
    void Zero() { m_posX = 0.0f; m_velX = 0.0f; m_posY = 0.0f; m_velY = 0.0f; }
    float m_posX;
    float m_velX;
    float m_posY;
    float m_velY;
};

class EThoughtBubbleEntity;

class EMeshEmitterMeshEntity : public EMeshEntity {
public:
    EMeshEmitterMeshEntity(class EDomain *domain, const char *name); // 0x004a3d20
    virtual EAABB GetLookBox();

    EBox m_box;                     // 0x110
};

struct EItem_5e9530 {
    ~EItem_5e9530();
    POOL_ELEMENT_DELETE

    float m_0;                      // 0x00
    char pad4[0x1c - 0x4];
};
template <> void TArray<EItem_5e9530>::Clear();

// The trail behind the thought bubble's ball.
class EBallTrailEntity : public EMeshEntity {
public:
    EBallTrailEntity(class EDomain *domain, const char *name); // 0x005e85a0
    virtual ~EBallTrailEntity();                            // 0x005e8630
    virtual void Init(class EDomain *domain);
    virtual void UpdateCollision();
    void SetTexture(void *tex);
    void SetOwner(class EThoughtBubbleEntity *owner);       // 0x005e8920, provisional name
    void SetCount(int count);       // 0x005e8980, provisional name
    static EBallTrailEntity *Cast(EEntity *e) { return (EBallTrailEntity *)e; }

    EThoughtBubbleEntity *m_owner;  // 0x110
    bool m_114;                     // 0x114
    EZeroVector3 m_118;             // 0x118
    TArray<EItem_5e9530> m_segments; // 0x124, provisional name
    float m_130;                    // 0x130
    float m_134;                    // 0x134
    float m_138;                    // 0x138
    float m_13c;                    // 0x13c

    static EClassInfo s_class;
};

class EMMGravityEntity : public EMeshEntity {
public:
    EMMGravityEntity(class EDomain *domain, const char *name); // 0x005eba40
    virtual void Update();
    void Register(EEntity *ent);
    void Unregister(EEntity *ent);
    void DoWork();

    TArray<EEntity *> m_entities;   // 0x110

    static EClassInfo s_class;
};

class EMoverEntity : public EMeshEntity {
public:
    EMoverEntity(class EDomain *domain, const char *name);  // 0x005ec680
    virtual void OnSupporting(EEntity *other);
    virtual void CreatePhysics();
    ENTITY_CREATE(EMoverEntity)
    class EMoverPhysics *GetPhysics() { return (class EMoverPhysics *)m_physics; }

    bool m_physicsCreated;          // 0x110

    static EClassInfo s_class;
};

class EPlayerEntity : public EMeshEntity {
public:
    EPlayerEntity(class EDomain *domain, const char *name); // 0x005eea70
    virtual void Update();
    virtual void OnDelete();
    virtual void Simulate(float ms);
    virtual void CreatePhysics();
    virtual void Vf40(int unknown);
    ENTITY_CREATE(EPlayerEntity)

    void SetLookTarget(EEntity *target);    // 0x005f0c70, provisional name
    void UpdateMoveSpeed(float secs);       // 0x005eff90, provisional name
    void UpdateHead();                      // 0x005efdb0, provisional name
    void UpdateFace();                      // 0x005f06c0, provisional name

    EEntity *m_110;                 // 0x110, deleted with the player
    EEntity *m_114;                 // 0x114, the same
    EEntity *m_lookTarget;          // 0x118, provisional name
    float m_lookTargetSearchDist;   // 0x11c
    float m_120;                    // 0x120
    bool m_124;                     // 0x124
    bool m_125;                     // 0x125
    EEntity *m_128;                 // 0x128, deleted with the player
    int m_12c;                      // 0x12c
    EEntity *m_130;                 // 0x130
    float m_134;                    // 0x134
    TArray<EItem_485280> m_138;     // 0x138
    bool m_144;                     // 0x144
    bool m_145;                     // 0x145
    bool m_146;                     // 0x146
    int m_148;                      // 0x148
    int m_14c;                      // 0x14c
    char pad150[0x154 - 0x150];
    Vector3 m_154;                  // 0x154
    Vector3 m_160;                  // 0x160
    Vector3 m_16c;                  // 0x16c
    float m_178;                    // 0x178
    float m_17c;                    // 0x17c
    float m_averageSpeed;           // 0x180, provisional name
    bool m_184;                     // 0x184
    bool m_185;                     // 0x185
    bool m_186;                     // 0x186
    bool m_187_0 : 1;               // 0x187
    bool m_187_1 : 1;
    bool m_187_2 : 1;
    float m_188;                    // 0x188
    float m_18c;                    // 0x18c

    static EClassInfo s_class;
};

class EPsiBlastEntity : public EMeshEntity {
public:
    EPsiBlastEntity(class EDomain *domain, const char *name); // 0x005f3e50
    virtual ~EPsiBlastEntity();                             // 0x005f3f90
    virtual void Init(class EDomain *domain);
    virtual void Update();

    int m_110;                      // 0x110
    float m_114;                    // 0x114
    float m_118;                    // 0x118
    bool m_11c;                     // 0x11c
    EZeroVector3 m_120;                 // 0x120
    EZeroVector3 m_12c;                 // 0x12c
    EZeroVector3 m_138;                 // 0x138
    char pad144[0x14c - 0x144];
    EEntity *m_14c;                 // 0x14c, forgotten when it is deleted
};

class ERopeEntity : public EMeshEntity {
public:
    ERopeEntity(class EDomain *domain, const char *name);   // 0x005f70a0
    ENTITY_CREATE(ERopeEntity)
    void SetPoint(Vector3 *dst, Vector3 *src);
    void SetEnds(const Vector3 &end, const Vector3 &start); // 0x005f71f0, provisional name

    int m_110;                      // 0x110
    EZeroVector3 m_side;                // 0x114, across the rope
    EZeroVector3 m_planeNormal;         // 0x120, of the plane the rope hangs in
    float m_planeDistance;          // 0x12c
    char pad130[0x134 - 0x130];
    float m_134;                    // 0x134
    float m_138;                    // 0x138
    EZeroVector3 m_end;                 // 0x13c
    EZeroVector3 m_start;               // 0x148
    float m_k;                      // 0x154
    float m_m;                      // 0x158
    float m_damp;                   // 0x15c

    static EClassInfo s_class;
};

class ETelekinesisEntity : public EMeshEntity {
public:
    ETelekinesisEntity(class EDomain *domain, const char *name); // 0x005f87c0
    virtual ~ETelekinesisEntity();                          // 0x005f9980
    virtual void OnDelete();

    char pad110[0x114 - 0x110];
    int m_114;                      // 0x114
    EEntity *m_118;                 // 0x118, deleted with this
    int m_11c;                      // 0x11c
    EEntity *m_120;                 // 0x120, deleted with this
    EEntity *m_124;                 // 0x124, the same
    EEntity *m_128;                 // 0x128, the same
    int m_12c;                      // 0x12c
    int m_130;                      // 0x130
    char pad134[0x13c - 0x134];
    float m_13c;                    // 0x13c
    float m_140;                    // 0x140
    char pad144[0x148 - 0x144];
    float m_148;                    // 0x148
    Vector3 m_14c;                  // 0x14c
    char pad158[0x159 - 0x158];
    bool m_159;                     // 0x159
    bool m_15a;                     // 0x15a
    char pad15b[0x15e - 0x15b];
    bool m_15e;                     // 0x15e
    bool m_15f;                     // 0x15f
    char pad160[0x168 - 0x160];
    float m_168;                    // 0x168
    float m_16c;                    // 0x16c
    char pad170[0x188 - 0x170];
    EZeroVectorItem m_188[7];      // 0x188
    EZeroVector3 m_1dc;                 // 0x1dc
    EZeroVector3 m_1e8;                 // 0x1e8
    EZeroVector3 m_1f4;                 // 0x1f4
    EZeroVector3 m_200;                 // 0x200
    char pad20c[0x210 - 0x20c];
    EMatrix m_210;                  // 0x210
    EZeroVector3 m_250;                 // 0x250
    EZeroVector3 m_25c;                 // 0x25c
    EZeroVector3 m_268;                 // 0x268
    char pad274[0x278 - 0x274];
    EZeroVector3 m_278;                 // 0x278
    char pad284[0x288 - 0x284];
    EZeroVector3 m_288;                 // 0x288
    EZeroVector3 m_294;                 // 0x294
    bool m_2a0;                     // 0x2a0
    EZeroVector3 m_2a4;                 // 0x2a4
    EZeroVector3 m_2b0;                 // 0x2b0
    EZeroVectorItem m_2bc[7];      // 0x2bc
    float m_310;                    // 0x310
};

class EThoughtBubbleEntity : public EMeshEntity {
public:
    EThoughtBubbleEntity(class EDomain *domain, const char *name); // 0x00608e10
    virtual void UpdateCollision();
    virtual void Update();
    virtual void OnDelete();
    virtual void Vf48();
    ENTITY_CREATE(EThoughtBubbleEntity)
    void SetTrail(EBallTrailEntity *trail);
    float GetAverageSpeed() { return m_averageSpeed; }

    // entities that belong to the bubble and are deleted with it
    EEntity *m_110;                 // 0x110
    EEntity *m_114;                 // 0x114
    EEntity *m_118[3];              // 0x118
    EEntity *m_124;                 // 0x124
    EBallTrailEntity *m_trail;      // 0x128
    EZeroVector3 m_12c;                 // 0x12c
    EZeroVector3 m_138;                 // 0x138
    EZeroVector3 m_144;                 // 0x144
    float m_averageSpeed;           // 0x150
    char pad154[0x160 - 0x154];
    EZeroVector3 m_160;                 // 0x160
    EZeroVector3 m_16c;                 // 0x16c
    char pad178[0x190 - 0x178];
    EMatrix m_190;                  // 0x190

    static EClassInfo s_class;
};

class ETightropeEntity : public EMeshEntity {
public:
    ETightropeEntity(class EDomain *domain, const char *name); // 0x006100c0
    virtual void LoadChunk(unsigned int *chunk);
    virtual void CreatePhysics();
    ENTITY_CREATE(ETightropeEntity)

    bool m_bouncy;                  // 0x110
    TSpring<ESpringState2> m_spring; // 0x114
    bool m_130;                     // 0x130
    float m_134;                    // 0x134
    Vector3 m_138;                  // 0x138

    static EClassInfo s_class;
};

struct ETrampolineVertex {
    POOL_ELEMENT_DELETE
};

class ETrampolineEntity : public EMeshEntity {
public:
    ETrampolineEntity(class EDomain *domain, const char *name); // 0x006122e0
    virtual ~ETrampolineEntity();                           // 0x00612480
    virtual void Simulate(float ms);
    ENTITY_CREATE(ETrampolineEntity)
    void OnBeginLevel();
    void OnEntered(EMeshEntity *trigger);
    void SetBouncer(EEntity *bouncer);
    void UpdateSurface();           // 0x006136d0, provisional name
    void UpdateBouncer();           // 0x00613880, provisional name

    EEntity *m_bouncer;             // 0x110
    struct ETrampolineVertex *m_vertices; // 0x114, owned; provisional name
    char pad118[0x120 - 0x118];
    Vector3 m_normal;               // 0x120, provisional name
    EZeroVector3 m_12c;                 // 0x12c
    EZeroVector3 m_138;                 // 0x138
    Vector3 m_144;                  // 0x144
    TArray<Vector3> m_150;     // 0x150
    TSpring<ESpringState1> m_spring; // 0x15c

    static EClassInfo s_class;
};

class ETrapezeEntity : public EMeshEntity {
public:
    ETrapezeEntity(class EDomain *domain, const char *name); // 0x00614720
    virtual void Init(class EDomain *domain);
    virtual void CreatePhysics();
    ENTITY_CREATE(ETrapezeEntity)
    class ETrapezePhysics *GetPhysics() { return (class ETrapezePhysics *)m_physics; }
    void Reset();
    void ResetSwing();              // 0x00614870, provisional name

    float m_110;                    // 0x110
    float m_114;                    // 0x114
    bool m_swinging;                // 0x118, provisional name

    static EClassInfo s_class;
};

class EFirestartingEntity : public EEntity {
public:
    EFirestartingEntity(class EDomain *domain, const char *name); // 0x005e9640
    virtual ~EFirestartingEntity();                         // 0x005e9700
    virtual void Init(class EDomain *domain);
    virtual void Simulate(float ms);
    virtual void Vf48();
    virtual void Vf4c();
    void Stop();                    // 0x005e9720, provisional name
    void Reset();                   // 0x005e9800, provisional name

    int m_6c;                       // 0x6c
    float m_70;                     // 0x70
};

class EKnapsackEntity : public EEntity {
public:
    EKnapsackEntity(class EDomain *domain, const char *name); // 0x005eaea0
    virtual ~EKnapsackEntity();                             // 0x005eb300
    virtual bool HasMesh();
    virtual void Vf48();
    virtual void Vf4c();
    virtual bool Vf64(int unknown);

    bool m_6c;                      // 0x6c
    bool m_6d;                      // 0x6d
    int m_70;                       // 0x70
    Vector3 m_74;                   // 0x74
    Vector3 m_80;                   // 0x80
    int m_8c;                       // 0x8c
    char pad90[0x94 - 0x90];
    int m_94;                       // 0x94
};

class EPlayerPhysics : public EPhysics {
public:
    EPlayerPhysics(EEntity *entity);        // 0x00470cb0

    char pad180[0x1e0 - 0x180];
};

class ETightropePhysics : public EPhysics {
public:
    ETightropePhysics(EEntity *entity);     // 0x00611430
};

class ERBAffector;

class ERBSystem {
public:
    ERBSystem(EEntity *entity);             // 0x005f5500
    void AddImpulse(const Vector3 &impulse, const Vector3 &pos);   // 0x005f5a50, provisional name
    ~ERBSystem();
    void Reset();
    int Add(ERBAffector *affector);

    char pad0[0x90];
    TArray<ERBAffector *> m_affectors;      // 0x90, owned
};

class EMoverPhysics : public EPhysics {
public:
    EMoverPhysics(EEntity *entity);         // 0x005ec7d0
    void Reset();
    void CalculateMassDistribution(int mode);
    void AddRider(EPhysics *rider);         // 0x005ed550, provisional name

    EZeroVector3 m_180;             // 0x180
    ERBSystem m_rb;                 // 0x18c
    bool m_debug;                   // 0x228, right after m_rb
    char pad229[0x22c - 0x229];
    int m_contactIndex;             // 0x22c, provisional: -1 when none
    bool m_230;                     // 0x230
    char pad231[0x240 - 0x231];
    EMatrix m_240;                  // 0x240
    EMatrix m_280;                  // 0x280
};

class ETrapezePhysics : public EPhysics {
public:
    ETrapezePhysics(EEntity *entity);       // 0x00614bc0
    float GetSwingSpeed();
    void SetSwingSpeed(float speed);

    EMatrix m_180;                  // 0x180
    char pad1c0[0x1c4 - 0x1c0];
    float m_maxEnergyPct;           // 0x1c4
    float m_1c8;                    // 0x1c8
    float m_1cc;                    // 0x1cc
    float m_swingSpeed;             // 0x1d0
    float m_1d4;                    // 0x1d4, probably an angle
    char pad1d8[0x1e0 - 0x1d8];
};

#endif
