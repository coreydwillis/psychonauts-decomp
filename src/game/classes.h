// Engine classes the script functions use, as far as they are known.
// Like engine.h: members at the offsets the code uses, padding in between.

#ifndef CLASSES_H
#define CLASSES_H

#include "engine.h"
#include "draw_state.h"
#include "geometry.h"
#include "device_caps.h"

// shader settings for the player's invisibility effect; names provisional
struct EInvisibilityShader {
    char pad0[0x7c];
    float m_amount;                 // 0x7c
    float m_scaledFade;             // 0x80
    float m_paramB;                 // 0x84
    float m_paramC;                 // 0x88
};

struct EPowerButton {
    int m_power;                    // 0x00
    char pad4[0x74 - 0x4];
};

// The player: powers, inventory, thought bubble.
class EPlayer : public EControlHandler {
public:
    void ItemRemoved(const char *name);
    void AddItem(const char *name, bool flag);
    void FirestartingIgnited();
    void FirestartingDetonated();
    void ActivateLevitation(int frames);
    void SetConfused(bool on);
    void SetInvisibilityShader(float a, float b, float c, float d);
    bool IsPowerCoolingDown(int power);
    void DisablePower(int power);
    void EnablePower(int power, bool coolDown);
    bool CanMapPower(int power);
    bool IsPowerBlocked(int power);
    int GetButtonPower(int button);   // 0x004c5610, provisional name    // 0x004c97a0, provisional name: reads bBrainMode
    void StartClairvoyance();
    bool CancelPsiBlast();
    void AssignPowerButton(bool show, int power);   // 0x004c5c30, provisional name
    void MapButton(int button, int power) { m_buttons[button].m_power = power; }
    EEntity *GetBubbleItem() { return m_bubbleItem; }
    int GetNumPowers() { return m_numPowers; }
    void SetPowerEnabled(int power, bool on) { s_powerEnabled[power] = on; }
    void SetPowerCoolDown(int power, bool on) { s_powerCoolDown[power] = on; }
    bool IsPowerEnabled(int power)
    {
        if (power < 8)
            return s_powerEnabled[power] && !IsPowerCoolingDown(power);
        else
            return false;
    }

    static bool s_powerEnabled[32];
    static bool s_powerCoolDown[8];
    static bool s_powerHasCoolDown[8];  // 0x00787928, provisional name: powers that can cool down

    char pad230[0x23c - 0x230];
    EEntity *m_bubbleItem;          // 0x23c
    int m_powerState;               // 0x240
    char pad244[0x24c - 0x244];
    int m_numPowers;                // 0x24c
    char pad250[0x264 - 0x250];
    struct EInvisibilityShader *m_invisShader;  // 0x264

    const char *m_powerAnim;        // 0x268
    char pad26c[0x274 - 0x26c];
    bool m_bubbleSelectOnRelease;   // 0x274
    bool m_bubbleUseLeftStick;      // 0x275
    char pad276[0x290 - 0x276];
    bool m_confused;                // 0x290
    char pad291[0x294 - 0x291];
    float m_fmi;                    // 0x294
    char pad298[0x2e4 - 0x298];
    EPowerButton m_buttons[6];      // 0x2e4
    char pad59c[0x5a0 - 0x59c];
    EMeshEntity *m_bubbleSource;   // 0x5a0
};

class EFirestarting {
public:
    void PunchBalloon();
    void SlamGround();
    void StartFireBlast(const Vector3 &pos, int flags);

    char pad0[0x6c];
    int m_mode;                     // 0x6c, 2 after a balloon punch
};

class EPsiBlastManager {
public:
    float GetCharge(int index);
    void SetAmmo(int ammo);
    void AdjustAmmo(int amount);
    void SetColor(int index, const Color &color);
    void SetTexture(int index, void *texture);
    bool Detonate(const Vector3 &pos, int owner);
    int FindBlast(class EPlayerEntity *owner, int flags);  // 0x005f3260, provisional name
    void Explode(const Vector3 &pos, int owner);            // 0x005f3520, provisional name
    int Launch(const Vector3 &pos, const Vector3 &dir, int owner, float speed, bool homing, float delay);
    void Fire(EEntity *target, float range, EEntity **ignore, int numIgnore, int chain);
    class EPsiBlast *GetBlast(int index)
    {
        if (index >= 0 && index < m_count)
            return m_blasts[index];
        else
            return 0;
    }

    class EPsiBlast **m_blasts;     // 0x00
    int m_count;                    // 0x04
    char pad8[0xc - 0x8];
    int m_current;                  // 0x0c
    char pad10[0x1c - 0x10];
    EMeshEntity *m_source;         // 0x1c
    char pad20[0x28 - 0x20];
    bool m_new;                     // 0x28
    char pad29[0x2c - 0x29];
    int m_ammo;                     // 0x2c
};

struct EPowerSlot {
    char pad0[0x8];
    int m_power;                    // 0x08
    char padc[0x10 - 0xc];
    bool m_shown;                   // 0x10
    char pad11[0x14 - 0x11];
};

// the three powers shown in the corner of the screen
class EPowerHUD {
public:
    void SetButton(int button);
    void Refresh();                 // 0x00621520, provisional name
    void ClearButton(int button)
    {
        if (button == 0) {
            m_slots[1].m_shown = false;
            m_slots[1].m_power = 0;
        } else if (button == 1) {
            m_slots[0].m_shown = false;
            m_slots[0].m_power = 0;
        } else if (button == 2) {
            m_slots[2].m_shown = false;
            m_slots[2].m_power = 0;
        }
    }

    char pad0[0x18];
    EPowerSlot m_slots[3];          // 0x18
};

class EPsiBlast {
public:
    float GetCharge();

    char pad0[0x110];
    int m_charging;                 // 0x110
    float m_charge;                 // 0x114, milliseconds
};

// the telekinesis hand
class ETKClaw {
public:
    static EClassInfo s_class;

    void PunchBalloon();
    void OpenClaw();
    void HideBubble();
    void SetSnapType(const char *type);
    void RemoveTarget(EEntity *ent, bool now);
    void SetState(int state);
    void SetTarget(EEntity *ent);
    void SetMoving(bool on);
    bool MoveToward(const Vector3 &pos, float turn);
    float GetAngle() { return m_angle; }
    Vector3 GetVelocity() { return m_velocity; }
    void UseDefaultSource() { m_defaultSource = true; }
    void SetSource(const Vector3 &pos)
    {
        m_defaultSource = false;
        m_source = pos;
    }

    char pad0[0x110];
    int m_state;                    // 0x110
    char pad114[0x11c - 0x114];
    EEntity *m_target;              // 0x11c
    char pad120[0x148 - 0x120];
    float m_angle;                  // 0x148
    Vector3 m_velocity;             // 0x14c
    char pad158[0x15e - 0x158];
    bool m_render;                  // 0x15e
    char pad15f[0x25c - 0x15f];
    Vector3 m_apparentDestination;  // 0x25c
    char pad268[0x2a0 - 0x268];
    bool m_defaultSource;           // 0x2a0
    char pad2a1[0x2a4 - 0x2a1];
    Vector3 m_source;               // 0x2a4
};

class ETelekinesis {
public:
    ETKClaw *GetClaw() { return m_claws[m_current]; }

    char pad0[0x230];
    ETKClaw *m_claws[4];            // 0x230
    int m_current;                  // 0x240
};

// control handler 8
class ETKControlHandler : public EControlHandler {
public:
    ETKControlHandler(GameApp *game);                       // 0x00560c30
    virtual ~ETKControlHandler();                           // 0x00560d50
    virtual void Update();                                  // 0x00560d80
    virtual void Vf0c();                                    // 0x00561120
    virtual bool Activate(int flags);                       // 0x00561180
    virtual bool Deactivate();                              // 0x00562080
    virtual int GetId();                                    // 0x00560d00
    virtual const char *GetName();                          // 0x00560d10
    virtual void HandleControls_Internal(struct EInput &input); // 0x00562640

    void Shutdown();                                        // 0x005610b0

    int m_230[3];                   // 0x230
    int m_23c;                      // 0x23c
    int m_240;                      // 0x240
    int m_244;                      // 0x244
    int m_248;                      // 0x248
    char pad24c[0x254 - 0x24c];
    bool m_holding;                 // 0x254
    bool m_requireHeldButton;       // 0x255
    bool m_requireTarget;           // 0x256
    bool m_oldWay;                  // 0x257
    bool m_258;                     // 0x258
    bool m_259;                     // 0x259
    char pad25a[2];
    Vector3 m_25c;                  // 0x25c
    int m_268;                      // 0x268
    int m_26c;                      // 0x26c
    int m_270;                      // 0x270
};

// control handler 3
class ELevitationControlHandler : public EControlHandler {
public:
    ELevitationControlHandler(GameApp *game);               // 0x004b7600
    virtual ~ELevitationControlHandler();                   // 0x004b7780
    virtual void Reset();                                   // 0x004b77a0
    virtual bool Activate(int flags);                       // 0x004b77e0
    virtual bool Deactivate();                              // 0x004b7cd0
    virtual int GetId();                                    // 0x004b7730
    virtual const char *GetName();                          // 0x004b7740
    virtual void HandleControls_Internal(struct EInput &input); // 0x004b9650
    virtual void Vf3c(int unknown);                         // 0x004bbaa0

    void InhibitJump(float secs);                           // 0x004b7c60

    Vector3 m_230;                  // 0x230
    int m_23c;                      // 0x23c
    int m_240;                      // 0x240
    bool m_244;                     // 0x244
    bool m_245;                     // 0x245
    bool m_246;                     // 0x246
    bool m_247;                     // 0x247
    int m_248;                      // 0x248
    float m_24c;                    // 0x24c
    Vector3 m_250;                  // 0x250
    float m_25c;                    // 0x25c
    float m_jumpInhibitUntil;       // 0x260, game time in seconds
};

struct ECollideTriangle {
    unsigned int m_flags;           // 0x00
    unsigned short m_vertices[3];   // 0x04
    unsigned short m_lastQuery;     // 0x0a, so that no triangle is found twice
    char padc[0x14 - 0xc];
};

// The triangles of a model for collision. Names are provisional.
struct ECollideMesh {
    void FindTriangles(const struct ESphere &sphere, class EMemStack *stack, unsigned int flags, int **triangles, int *count);  // 0x004182a0
    struct ETriangle GetTriangle(int index);        // 0x00414770
    bool TestLine(class ELineQuery *query);         // 0x004158a0
    void DebugDraw(const EMatrix &matrix, int mode, const Color &color, int flags); // 0x00414eb0, provisional name

    int m_numQueries;               // 0x00
    char pad4[0xc - 4];
    ECollideTriangle *m_triangles;  // 0x0c
    char pad10[0x18 - 0x10];
    Vector3 *m_vertices;            // 0x18
    struct ECollideTree *m_tree;    // 0x1c
    EAABB m_box;                    // 0x20
};

struct EModel {
    const char *GetName() { return m_name; }

    const char *m_name;             // 0x00
    char pad4[0x80 - 4];
    ECollideMesh *m_collide;        // 0x80
    char pad84[0xa0 - 0x84];
    unsigned int m_numLights;       // 0xa0, provisional name
};

struct EBoneInfo {
    const char *GetName() { return m_name; }

    char pad0[0x40];
    Vector3 m_restPos;              // 0x40
    char pad4c[0x5c - 0x4c];
    const char *m_name;             // 0x5c
};

struct ESkeleton {
    char pad0[4];
    EBoneInfo *m_bones;             // 0x04
};

struct ESkelBone {
    EBoneInfo *GetInfo() { return &m_skeleton->m_bones[m_index]; }
    ESkelBone *GetNext();           // 0x004378b0
    ESkelBone *GetParent();         // 0x00492720
    ESkelBone *GetFirstChild() { return m_hasChildren ? this + 1 : 0; }

    char pad0[0x9c];
    Vector3 m_pos;                  // 0x9c
    ESkeleton *m_skeleton;          // 0xa8
    unsigned char m_index;          // 0xac
    char padad[0xaf - 0xad];
    unsigned char m_af_0 : 2;       // 0xaf
    unsigned char m_hasChildren : 1;
    unsigned char m_af_3 : 5;
};

// how EMeshEntity::PlayAnim plays an animation
struct EAnimPlayParams {
    EAnimPlayParams() : m_priority(0.0f), m_channel(0), m_position(-1), m_c(false), m_d(false), m_reused(0) {}

    float m_priority;               // 0x00, provisional name
    int m_channel;                  // 0x04, provisional name
    int m_position;                 // 0x08, place in the list for an animation that already plays, or -1
    bool m_c;                       // 0x0c
    bool m_d;                       // 0x0d
    bool *m_reused;                 // 0x10, optional: set when the animation was already playing
};

const char *GetFileName(const char *path);  // 0x00495460, provisional name: the part after the last slash

// a skeletal animation playing on a joint, partial view
struct ESkelAnimInstance {
    const char *GetName();              // 0x004954c0, without the folder
    const char *GetPath();              // 0x004954e0
    bool HasReached(float fraction);    // 0x00495500, provisional name
    void Changed();                     // 0x00494c10, empty in the release build
    void SetPosition(unsigned short position);          // 0x00495600, provisional name
    void SetBlendState(unsigned int state, bool all);   // 0x00495590, provisional name
    void FinishBlend();                                 // 0x00495540, provisional name
    void SetStopping(bool on) { Changed(); m_stopping = on; }
    void Keep() { m_kept = true; }
    void Release() { m_kept = false; }
    void SetBit5(bool on) { Changed(); m_48_5 = on; }
    struct EJoint *GetJoint() { return m_joint; }
    bool IsDone() { return m_frame >= m_numFrames; }
    void SetRotation(const EQuat &q);   // 0x00445f40, provisional name

    float m_weight;                 // 0x00
    class AnimationStub *m_anim;    // 0x04
    float m_frame;                  // 0x08
    char padc[0xf - 0xc];
    unsigned char m_f_0 : 1;        // 0x0f
    unsigned char m_hasRootOffset : 1;
    unsigned char m_blendState : 2;
    unsigned char m_f_4 : 4;
    char pad10[0x14 - 0x10];
    Vector3 m_rootOffset;           // 0x14, provisional name
    EQuat m_rotation;               // 0x20
    struct EJoint *m_joint;         // 0x30
    char pad34[0x40 - 0x34];
    int m_numFrames;                // 0x40, at 30 frames per second
    int m_channel;                  // 0x44, provisional name
    unsigned char m_looping : 1;    // 0x48
    unsigned char m_kept : 1;       // provisional name: a control handler still uses it
    unsigned char m_48_2 : 1;
    unsigned char m_48_3 : 1;
    unsigned char m_stopping : 1;   // provisional name
    unsigned char m_48_5 : 1;
    unsigned char m_48_6 : 1;
    unsigned char m_48_7 : 1;
    char pad49[0x4c - 0x49];
    float m_speed;                  // 0x4c
};

struct EJoint {
    void Update();
    EBone *GetBone(unsigned short number);  // 0x0049a9b0, provisional name
    void AttachToBone(EBone *bone);         // 0x0049a480, provisional name
    void UpdateScale();                     // 0x0049a380, provisional name
    bool HasNoSkelAnim() { return m_skelAnims.m_count == 0; }
    // the animation started last
    ESkelAnimInstance *GetNewestSkelAnim() { return (ESkelAnimInstance *)m_skelAnims.GetFirst()->m_data; }

    struct ESkeletonData { char pad0[8]; unsigned int m_numBones; } *m_data;  // 0x00, provisional name
    char pad4[0x8 - 0x4];
    ESkelBone *m_bone;              // 0x08
    char padc[0x10 - 0xc];
    EBone *m_bones;                 // 0x10, provisional name
    Vector3 m_scale;                // 0x14
    char pad20[0x24 - 0x20];
    TList<ESkelAnimInstance> m_skelAnims;   // 0x24, the newest one first
    unsigned char m_scaleDirty : 1;         // 0x3c, provisional name
};

inline const char *GetBoneName(ESkelBone *bone) { return bone->GetInfo()->GetName(); }

struct EBlendStopFlags {
    bool m_now;
    char pad1[3];
};

// the entity at GameApp 0x8190, only its script object is used here
struct EScriptHolder {
    EScriptObject *GetScriptObject() { return m_scriptObject; }
    EPhysics *GetPhysics() { return m_physics; }

    char pad0[0xc];
    EScriptObject *m_scriptObject;  // 0x0c
    EPhysics *m_physics;            // 0x10
};


// a Vector3 whose default constructor clears it (back to front)
// Ease-in/ease-out timing curve: accel and decel are the fractions of the
// blend spent speeding up and slowing down.
struct EEaseCurve {
    void Init(float accel, float decel);    // 0x006a12d0

    float m_accel;                  // 0x00
    float m_decel;                  // 0x04
    float m_peakRate;               // 0x08
    float m_accelArea;              // 0x0c
    float m_decelArea;              // 0x10
};

// One of the cameras of the game (Game/Camera.cpp). Type 1 follows a
// camera path, type 2 is the chase camera.

struct ECamera {
    // In pixels, or for a screen of 640 by 480. z is the distance.
    Vector3 WorldToScreen(const Vector3 &pos, bool scaled); // 0x004cfe20
    EMatrix &GetViewMatrix() { return m_view; }
    EMatrix &GetMatrix() { return m_matrix; }
    EMatrix &GetMatrix_d0() { return m_d0; }
    EMatrix &GetViewProjection() { return m_viewProjection; }
    const Vector3 &GetPositionRef() const { return m_position; }
    int GetType() { return m_type; }
    EEntity *GetPrimaryTarget() { return m_primaryTarget; }
    void SetType(unsigned int type);    // 0x004cada0, provisional name
    Vector3 GetPosition() { return m_position; }
    EQuat GetOrientation() { return m_orientation; }
    Vector3 GetRight() { return Vector3(m_matrix.m[0][0], m_matrix.m[1][0], m_matrix.m[2][0]); }
    Vector3 GetView() { return Vector3(-m_matrix.m[0][2], -m_matrix.m[1][2], -m_matrix.m[2][2]); }
    // the stack layout of the callers shows a local that is not used
    Vector3 GetTargetPoint(bool smoothed);
    Vector3 ToSpherical(const Vector3 &offset);         // 0x004d1580
    Vector3 FromSpherical(const Vector3 &angles);       // 0x004d15e0, provisional name
    Vector3 VectorToAngles(const Vector3 &v);           // 0x004d13a0, provisional name
    Vector3 AnglesToVector(const Vector3 &angles);      // 0x004d1400, provisional name
    // to and from the tilted axes, provisional names
    Vector3 AdjustTargetOffset(const Vector3 &offset);  // 0x004d1460
    Vector3 RestoreTargetOffset(const Vector3 &offset); // 0x004d14f0
    Vector3 GetEntityTarget(EMeshEntity *entity, bool smoothed);    // 0x004d21f0, provisional name
    Vector3 GetTargetHeightOffset();                    // 0x004cfba0, provisional name
    // not inlined by MSVC (it returns a temporary), the callers keep its stack space
    Vector3 GetChaseAngles() { return ToSpherical(m_position - GetTargetPoint(true)); }
    float GetChaseAzimuth() { return GetChaseAngles().y; }
    void SetHintAzimuth(float azimuth)
    {
        m_hintAzimuth = azimuth;
    }
    void SetLadderAzimuth(float azimuth)
    {
        m_ladderAzimuth = azimuth;
    }
    void SetPosition(const Vector3 &pos) { m_position = pos; }
    void SetOrientation(const EQuat &rot) { m_orientation = rot; }
    void SetMoved() { m_moved = true; }
    void SetRailRadius(float radius) { m_railRadius = radius; }
    void SetRailAltitude(float altitude) { m_railAltitude = altitude; }
    void ResetMode();
    void MoveToIdeal();
    float GetFieldOfView();
    float GetTargetHeight();
    void SetTargetHeight(float height);
    void ClearPath();
    bool IsPathRunning();
    void StopShake();
    void StartShakeDriven(float amount);
    void StartShake(const Vector3 &amount, float secs, float period, float phase);
    Vector3 GetIdealPosition();
    EQuat GetIdealOrientation();
    void SetAltitude(float altitude);
    void SetRadius(float radius);
    float GetRadius();              // 0x004e3b60, provisional name
    float GetAltitude();            // 0x004e3c60, provisional name
    void SetRailPaths(void *a, void *b);
    float ComputeRailLength();      // 0x00548e80, provisional name
    void SetFreePosition(bool on);
    void SetFloatingTarget(const Vector3 &pos);
    void SetFixedTarget(const Vector3 &pos, bool snap);
    void SetFixedSpherical(const Vector3 &spherical, bool snap);
    void StartShakePeriodic(const Vector3 &amount, float period, float secs, float a, float b);
    void SetFieldOfView(float fov, float secs, float a, float b);
    void SetTertiaryTarget(class EMeshEntity *ent);
    void SetPrimaryTarget(void *ent, bool snap);
    void SetSecondaryTarget(void *ent, unsigned int mode, bool snap);
    void SetFixedPosition(const Vector3 &pos, bool snap, bool keepTarget, bool freePosition);
    ECamera();
    ~ECamera();                     // 0x004cad80
    POOL_ELEMENT_DELETE
    Vector3 GetTargetPosition();
    void AttachTo(EMeshEntity *ent, const Vector3 &offset, const EQuat &rot, bool snap);
    Vector3 GetAttachedPosition();  // 0x004d2b20, provisional name
    void PlaceAt(const Vector3 &pos, const Vector3 &target); // 0x004d24b0, provisional name
    static void Pause(int type);
    void *operator new(size_t size) { return _aligned_malloc(size, 16); }
    void SetFreeOrientation(bool on);
    bool TestSphere(const Vector3 &center, float radius);
    bool BoxVisible(EAABB box, void *cache, bool b);    // 0x004cdc60
    Vector3 QuatToEuler(const EQuat &q);                // 0x004d1200, provisional name
    void SetIdealAzimuth(float azimuth);                // 0x004e3990
    static void SetPhysicsAltitude(unsigned int index, float altitude);
    static void SetPhysicsRadius(unsigned int index, float radius);

    int m_type;                     // 0x00
    char pad4[0x8 - 0x4];
    Vector3 m_position;             // 0x08
    char pad14[0x20 - 0x14];
    EQuat m_orientation;            // 0x20
    float m_fieldOfView;            // 0x30
    char pad34[0x40 - 0x34];
    unsigned int m_width;           // 0x40, of the picture in pixels; provisional name
    unsigned int m_height;          // 0x44
    char pad48[0x50 - 0x48];
    EMatrix m_matrix;               // 0x50
    EMatrix m_90;                   // 0x90
    EMatrix m_d0;                   // 0xd0
    char pad110[0x150 - 0x110];
    EMatrix m_viewProjection;       // 0x150, provisional name
    EMatrix m_view;                 // 0x190
    char pad1d0[0x210 - 0x1d0];
    EMeshEntity *m_attachEntity;   // 0x210
    Vector3 m_attachOffset;         // 0x214
    EQuat m_attachRotation;         // 0x220
    bool m_attachSnap : 1;          // 0x230
    char pad231[0x310 - 0x231];
    bool m_tilted : 1;              // 0x310, provisional name
    char pad311[0x320 - 0x311];
    EMatrix m_toTilted;             // 0x320, provisional name
    EMatrix m_fromTilted;           // 0x360, provisional name
    char pad3a0[0x3b0 - 0x3a0];
    float m_fovBlendTime;           // 0x3b0, milliseconds
    float m_fovBlendElapsed;        // 0x3b4
    float m_fovStart;               // 0x3b8
    float m_fovTarget;              // 0x3bc
    EEaseCurve m_fovCurve;          // 0x3c0
    float m_shakeTime;              // 0x3d4, milliseconds
    float m_shakePeriod;            // 0x3d8, milliseconds
    float m_shakePhase;             // 0x3dc, milliseconds
    float m_shakeElapsed;           // 0x3e0
    Vector3 m_shakeAmount;          // 0x3e4
    float m_periodicShakeTime;      // 0x3f0, milliseconds
    float m_periodicShakeA;         // 0x3f4, milliseconds
    float m_periodicShakeB;         // 0x3f8, milliseconds
    float m_periodicShakeElapsed;   // 0x3fc
    Vector3 m_periodicShakeAmount;  // 0x400
    float m_periodicShakePeriod;    // 0x40c
    Vector3 m_shakeOffset;          // 0x410, current offsets; names provisional
    Vector3 m_shakeOffsetPrev;      // 0x41c
    Vector3 m_periodicShakeOffset;  // 0x428
    Vector3 m_periodicShakeOffsetPrev;  // 0x434
    char pad440[0x458 - 0x440];
    float m_idealBlend;             // 0x458
    char pad45c[0x47c - 0x45c];
    EEntity *m_primaryTarget;       // 0x47c
    EEntity *m_secondaryTarget;     // 0x480
    EEntity *m_tertiaryTarget;      // 0x484
    char m_targetBone[0x20];        // 0x488, provisional name
    bool m_useTargetBone : 1;       // 0x4a8, provisional name
    bool m_useTargetPoint : 1;      // provisional name
    bool m_upwardTracking : 1;
    bool m_upwardOnly : 1;
    bool m_rotateToTarget : 1;
    bool m_hasFloatingTarget : 1;
    char pad4a9[0x4ac - 0x4a9];
    Vector3 m_floatingTarget;       // 0x4ac
    Vector3 m_smoothedTarget;       // 0x4b8, provisional name
    char pad4c4[0x4e8 - 0x4c4];
    Vector3 m_targetPoint;          // 0x4e8, provisional name
    char pad4f4[0x530 - 0x4f4];
    bool m_moved : 1;               // 0x530
    bool m_530_1 : 4;
    bool m_ir : 1;
    bool m_530_6 : 2;
    unsigned char m_531_0 : 1;      // 0x531
    unsigned char m_531_1 : 1;
    unsigned char m_flyCam : 1;     // provisional name
    char pad532[0x534 - 0x532];
    void *m_path;                   // 0x534
    float m_time;                   // 0x538, provisional: a running clock in seconds
    float GetTime() { return m_time; }
    char pad53c[0x908 - 0x53c];
    int m_positionMode;             // 0x908, 3 is a fixed position
    unsigned int m_secondaryMode;   // 0x90c
    char pad910[0x914 - 0x910];
    float m_hintAzimuth;            // 0x914
    float m_ladderAzimuth;          // 0x918
    Vector2 m_autoRotateRange;      // 0x91c
    float m_distanceAdjustRange;    // 0x924
    float m_distanceAdjustParam;    // 0x928
    float m_fallingAltitude;        // 0x92c
    Vector3 m_fixedPosition;        // 0x930
    Vector3 m_fixedOffset;          // 0x93c, eased away after a snap; names provisional
    Vector3 m_fixedOffsetVel;       // 0x948
    bool m_keepTarget : 1;          // 0x954
    bool m_free : 1;
    char pad955[0x968 - 0x955];
    float m_radius;                 // 0x968
    float m_altitude;               // 0x96c
    float m_targetHeight;           // 0x970
    float m_radiusOffset;           // 0x974
    char pad978[0x97c - 0x978];
    float m_altitudeOffset;         // 0x97c
    char pad980[0x98c - 0x980];
    Vector3 m_targetOffset;         // 0x98c, y is the target height offset
    char pad998[0xa08 - 0x998];
    bool m_defaultTargetHeight : 1; // 0xa08
    char pada09[0xa38 - 0xa09];
    bool m_zLock : 1;               // 0xa38
    char pada39[0xa3c - 0xa39];
    void *m_railPathA;              // 0xa3c
    void *m_railPathB;              // 0xa40
    char pada44[0xa48 - 0xa44];
    float m_railRadius;             // 0xa48
    char pada4c[0xa50 - 0xa4c];
    float m_railAltitude;           // 0xa50
    float m_railLength;             // 0xa54
    char pada58[0xab0 - 0xa58];
};

class ECameraPathManager;

struct EFragmentGeometry;

// It also owns the geometry of all fragments. All names are provisional.
class ELightmaps : public EDataArray<EFragmentGeometry> {
public:
    ELightmaps();                                           // 0x00455950
    ~ELightmaps();                                          // 0x00455980
    void Palettize();
    EFragmentGeometry *NewGeometry();                       // 0x004559a0
    void DeleteGeometry(EFragmentGeometry *geometry);       // 0x004559d0
};

struct ELightShadow {
    float m_fov;                    // 0x00, provisional name
    float m_width;                  // 0x04, provisional name
    float m_height;                 // 0x08, provisional name
    float m_attenStart;             // 0x0c
    float m_attenEnd;               // 0x10
    char pad14[0x20 - 0x14];
    EMeshEntity *m_entity;         // 0x20
    char pad24[0x30 - 0x24];
    EFrustum m_frustum;             // 0x30, provisional name
};

// RTEngine/Light.cpp
class ELight {
public:
    ELight();                       // 0x00429d10
    ~ELight();                      // 0x00429fc0
    POOL_ELEMENT_DELETE

    Vector3 GetPosition(const Vector3 *viewer, EMeshEntity *entity);
    void UpdateWorld();             // 0x0042af60, provisional name
    Vector3 GetDirection() { UpdateWorld(); return m_worldDirection; }
    struct EFrustum *GetShadowFrustum();    // 0x0042b500, provisional name
    Vector3 GetColor(EMeshEntity *entity);  // 0x0042b520, provisional name
    void Update();

    unsigned int m_dataId;          // 0x00, id in ELightManager's pool
    ETriggerA8 *m_mesh;             // 0x04, the light moves with it; provisional name
    int m_type;                     // 0x08
    unsigned int m_flags;           // 0x0c
    char pad10[0x14 - 0x10];
    Vector3 m_color;                // 0x14
    float m_brightness;             // 0x20
    Vector3 m_24;                   // 0x24, goes to the shaders
    Vector3 m_position;             // 0x30
    Vector3 m_direction;            // 0x3c, provisional name
    Vector3 m_up;                   // 0x48, provisional name
    float m_radius;                 // 0x54
    char pad58[0x5c - 0x58];
    Vector3 m_targetColor;          // 0x5c
    float m_colorFadeTime;          // 0x68
    float m_targetBrightness;       // 0x6c
    float m_fadeTime;               // 0x70
    struct ELightCone { char pad0[8]; const float &GetFar() { return m_8; } float m_8, m_c; } *m_cone;    // 0x74, provisional name
    ELightShadow *m_shadow;         // 0x78
    char pad7c[0x128 - 0x7c];
    Vector3 m_worldPosition;        // 0x128, provisional name
    Vector3 m_worldDirection;       // 0x134, provisional name
    Vector3 m_worldUp;              // 0x140, provisional name
    EAABB m_box;                    // 0x14c, what the light can reach; provisional name
    char pad164[0x170 - 0x164];
};

// The lights that reach a mesh. Provisional name.
struct ELightList {
    ELight *GetLight(int i) { return m_lights[i]; }

    ELight *m_lights[12];           // 0x00
    float m_scales[12];             // 0x30
    int m_count;                    // 0x60
};

bool IsRenderTargetTexture(void *texture);  // 0x00686ec0, provisional name

// One bit for each index. The class name comes from the game's type information.
class BitArray {
public:
    virtual ~BitArray();
    bool IsSet(unsigned int i) { return (m_words[i / 32] & (1 << (i % 32))) != 0; }
    unsigned int &Word(unsigned int i) { return m_words[i / 32]; }
    unsigned int &GetWord(unsigned int i) { return m_words[i / 32]; }
    void Set(unsigned int i) { GetWord(i) |= 1 << (i % 32); }
    void ClearAll() { memset(m_words, 0, m_wordCount * 4); }

    unsigned int *m_words;          // 0x04
    unsigned int m_bitCount;        // 0x08, provisional name
    int m_wordCount;                // 0x0c
};

struct EShaderConstant {
    EShaderConstant() {}
    EShaderConstant(float x_, float y_, float z_, float w_) { x = x_; y = y_; z = z_; w = w_; }
    EShaderConstant(const Vector3 &v, float w_) { x = v.x; y = v.y; z = v.z; w = w_; }
    void Set(float x_, float y_, float z_, float w_) { x = x_; y = y_; z = z_; w = w_; }
    bool operator!=(const EShaderConstant &c) const;
    EShaderConstant operator*(const Color &c) const { return EShaderConstant(x * c.r, y * c.g, z * c.b, w * c.a); }
    float x, y, z, w;
};

inline EShaderConstant MakeConstant(const Vector2 &v, float z, float w)
{
    return EShaderConstant(v.x, v.y, z, w);
}

struct EDirect3DSurface;

struct EBufferList {
    unsigned int m_dataId;          // 0x00, of the first buffer
    unsigned int m_capacity;        // 0x04, vertices
    unsigned int m_buffers;         // 0x08
    unsigned int m_used;            // 0x0c
};

struct ERenderer {
    enum { NUM_TEXTURES = 4 };

    void ReleaseTexture(unsigned int id, bool destroy); // 0x00685200, provisional name
    int GetTextureFlags(void *texture);                 // 0x00685970, provisional name
    int GetTextureFormat(void *texture);                // 0x00685930, provisional name
    bool SaveTexture(void *texture, unsigned int palette, const char *path);    // 0x00687990, provisional name
    int GetTextureSize(void *texture, int level);       // 0x00685a20, provisional name
    void FreePalette(unsigned int id);                  // 0x00689820, provisional name
    void GetViewport(unsigned int *width, unsigned int *height);
    void GetTextureSize(void *texture, int *width, int *height);
    bool FogSupported() { return m_caps.m_fogSupported; }
    void *CreateTexture(int format, unsigned int width, unsigned int height, int levels, int flags, int existing);

    // vertex and index buffers, gpu_buffers.cpp
    unsigned int CreateIndexBuffer(unsigned int count, unsigned int flags);
    void *LockIndices(unsigned int id, unsigned int count, unsigned int first, unsigned int flags);
    void UnlockIndices(unsigned int id);
    unsigned int GetIndexCount(unsigned int id);
    void ReleaseIndexBuffer(unsigned int id);
    unsigned int CreateVertices(int format, unsigned int count, unsigned int flags, const char *name);
    void *LockVertices(unsigned int id, unsigned int count, unsigned int first, unsigned int flags);
    void UnlockVertices(unsigned int id);
    unsigned int GetVertexCount(unsigned int id);
    unsigned int GetVertexFlags(unsigned int id);
    void Draw(unsigned int id, int type, unsigned int count, unsigned int first);
    void DrawIndexed(unsigned int id, unsigned int indexBuffer, int type, unsigned int count, unsigned int first);
    void DrawStreams(int type, int streams, unsigned int *ids, unsigned int count, unsigned int first);
    void DrawIndexedStreams(int type, int streams, unsigned int *ids, unsigned int indexBuffer,
        unsigned int count, unsigned int first);
    void ReleaseVertices(unsigned int id);
    unsigned int CreateVertexBuffer(int format, unsigned int count, unsigned int flags);
    void DrawBuffers(int type, int streams, struct EPoolElement0x24 **buffers, unsigned int vertexCount,
        unsigned int *firsts, struct EPoolElement0x14 *indexBuffer, unsigned int indexCount, unsigned int firstIndex);
    void FreeUnusedBuffers();
    unsigned int GetPrimitiveCount(int type, unsigned int vertices);
    void SetStreams(struct EPoolElement0x24 **buffers, unsigned int *firsts, int count);
    void PrepareDraw();             // 0x00680190
    bool BeginScene();              // 0x0067e5e0
    void EndScene();                // 0x0067e630
    void SetVertexShader(unsigned int id);
    void SetPixelShader(unsigned int id);
    void SetVertexConstants(int first, const EShaderConstant *data, int count);
    void SetPixelConstants(int first, const EShaderConstant *data, int count);      // 0x0067efa0, provisional name
    void SetNamedConstants(int index, const EShaderConstant *data, int count);      // 0x0067d2a0, provisional name

    // the settings of the card, render_state.cpp
    void SetDrawState(EDrawState &state);
    void ApplyBlendMode(EDrawState &state, bool isSet);
    void ApplyStencilMode(EDrawState &state, bool isSet);
    void SetShadeMode(int mode);
    void SetFillMode(int mode);
    void SetCullMode(int mode);
    void SetDepthTest(bool enabled);
    void SetDepthWrite(bool enabled);
    void SetDepthCompare(int compare);
    void SetDepthBias(unsigned char bias);
    void SetAlphaTest(bool enabled);
    void SetAlphaCompare(int compare);
    void SetAlphaReference(unsigned char value);
    void SetPointSprites(bool enabled);
    void SetPointSize(float size, float minSize, float scaleA, float scaleB, float scaleC);
    void SetSpecular(bool enabled);
    void SetFog(bool enabled);
    void SetFogColor(int color);
    void Set4c(float value);
    void SetHalfSize(bool halfSize);
    void SetColorWrite(int mode);
    void SetBlend(bool enabled);
    void SetBlendOp(int op);
    void SetSourceBlend(int blend);
    void SetDestBlend(int blend);
    void SetStencil(bool enabled);
    void SetStencilCompare(int compare);
    void SetStencilPass(int op);
    void SetStencilFail(int op);
    void SetStencilDepthFail(int op);
    void SetStencilReference(unsigned char value);
    void SetStencilMask(unsigned char mask);
    void SetStencilWriteMask(unsigned char mask);
    void SetTextureStates(ETextureState *states, unsigned int count);
    void SetTexture(unsigned int stage, void *texture);
    void SetTextureWrap(unsigned int stage, int wrap);
    void SetTextureFilter(unsigned int stage, int filter);
    void SetTextureMipFilter(unsigned int stage, int filter);
    void SetTextureColorOp(unsigned int stage, int op);
    void SetTextureColorArg1(unsigned int stage, int arg);
    void SetTextureColorArg2(unsigned int stage, int arg);
    void SetTextureAlphaOp(unsigned int stage, int op);
    void SetTextureAlphaArg1(unsigned int stage, int arg);
    void SetTextureAlphaArg2(unsigned int stage, int arg);
    void SetTextureBorderColor(unsigned int stage, int color);
    void SetTextureMaxAnisotropy(unsigned int stage, int value);
    void SetTextureMipBias(unsigned int stage, float bias);
    void SetTexture38(unsigned int stage, bool value);
    void SetTexture39(unsigned int stage, bool value);
    void SetTexture3c(unsigned int stage, int value);
    void SetTextureProjected(unsigned int stage, bool projected);
    void *CopyScreen();             // 0x0067c720

    // textures and what is drawn on, gpu_textures.cpp
    EDirect3DSurface *GetTargetSurface();
    EDirect3DSurface *GetSecondSurface();
    EDirect3DSurface *GetDepthSurface();
    void SetTarget(void *texture, void *depth, int face);
    void RestoreTarget();
    void GetTargetSize(unsigned int *width, unsigned int *height);  // 0x0067ebc0, provisional name
    void Clear(const Color &color, bool target, bool depth, bool stencil, float depthValue);
    void Unused67fa20(struct EPixelRect clip, int);
    bool Unused67fa30();
    void Unused67fa40();
    int Unused67fb30();
    void Unused67fb40();
    int GetScreenWidth();
    int GetScreenHeight();
    int GetFrameRate();
    void *CreateCubeTexture(int format, unsigned int size, int levels, int flags);
    void *CreateVolumeTexture(int format, unsigned int width, unsigned int height, unsigned int depth, int levels, int flags);
    void *CreateDepthBuffer(unsigned int width, unsigned int height, int bits);
    void *CreateSimilarTexture(void *texture, int type, unsigned int width, unsigned int height);
    void *LockTexture(void *texture, unsigned int level, int *pitch, bool convert, int face);
    void UnlockTexture(void *texture, unsigned int level, bool convert, int face);
    int GetTextureType(void *texture);
    unsigned int GetTextureLevels(void *texture);
    void SetBumpMatrix(unsigned int stage, float m00, float m01, float m10, float m11);
    void FilterTexture(void *texture, bool smooth);
    bool DropTextureLevels(void *texture, unsigned int count);
    bool MayBeTransparent(void *texture);
    bool HasTransparentPoints(void *texture);
    void ConvertFromCard(void *texture, unsigned int level, int face);     // 0x0067a9f0, not needed on this platform
    void ConvertToCard(void *texture, unsigned int level, int face);       // 0x0067a9e0

    // the device, device.cpp
    void Unused67bc70(int);
    bool Unused67bc80();
    void Unused67fa50(int format, unsigned int count);                  // 0x0067fa50
    bool StartDevice(void *window, int flags);
    void ResetDevice(int flags);
    void SetPresentParameters(int flags);
    // compile the text of a shader; provisional names
    unsigned int CompileVertexShader(const char *source, int length, const char *name, const int *vertexFormats, long long time);  // 0x0067af60
    unsigned int CompilePixelShader(const char *source, int length, const char *name, long long time);    // 0x0067b6b0
    unsigned int CreateVertexShader(struct EShaderCode *code, int *formats);
    unsigned int CreatePixelShader(struct EShaderCode *code, struct EShaderConstantTable *constants);
    bool FindDisplayMode();
    void PlaceWindow(bool keepVisible);
    void SetGamma(Vector3 gamma, bool force);
    void EvictResources();
    void CheckDeviceLost();                     // 0x0067cbc0
    unsigned int GetAvailableTextureMem();      // 0x0067d0e0
    void SetDisplayMode(int flags);             // 0x0067e140
    void ClearPools();                          // 0x0067e170
    void EndFrame(bool b);                      // 0x0067e680
    void PreEndFrame();                         // 0x0067e6b0
    void PresentFrame(bool b);                  // 0x0067e6c0
    void ClearVertexShader();                   // 0x0067ecb0
    void DeleteVertexShader(unsigned int id);   // 0x0067edb0
    void DeletePixelShader(unsigned int id);    // 0x0067edf0
    void SetNamedVertexConstants(int index, const EShaderConstant *data, int count); // 0x0067d260
    void BeginOcclusionQuery();                 // 0x0067ab90
    bool EndOcclusionQuery(int id);             // 0x0067acb0
    unsigned int GetOcclusionQueryResult(int id); // 0x0067ad20
    unsigned int *AllocConstantBuffer(int id, unsigned int count); // 0x0067b860
    void InvalidateState();                     // 0x006800e0

    // textures in files, texture_files.cpp
    bool ReduceColors(void *texture, void **reduced, unsigned int *palette);
    void *ReadDDS(class DiagnosticFile *file, const char *name, int flags, unsigned int *palette);
    void *LoadDDS(const char *name, int flags, unsigned int *palette);
    bool ReadLevels(void *texture, int face, class DiagnosticFile *file, bool convert, unsigned int levels);
    unsigned int GetPackedSize(void *texture);
    unsigned int GetLevelsSize(void *texture, int face);
    bool WriteLevels(void *texture, int face, class EStream *out, bool convert);
    int Unused688670(int, int);
    bool WriteTexture(void *texture, class EStream *out, unsigned int *palette);
    void *ReadTexture(class EFileReader *in, unsigned int **palette, void **existing);
    unsigned int CreatePalette();
    unsigned int *LockPalette(unsigned int id);
    void UnlockPalette(unsigned int id);

    EDataArray<struct ETexture> *m_textures;    // 0x00
    EDataArray<struct EPalette> *m_palettes;    // 0x04
    EDataArray<struct EPoolElement0x18> *m_ranges;         // 0x08
    EDataArray<struct EPoolElement0x14> *m_indexBuffers;   // 0x0c
    EDataArray<struct EPoolElement0x24> *m_vertexBuffers; // 0x10
    EDataArray<struct EPoolElement0x18_67d140> *m_vertexShaders; // 0x14
    EDataArray<struct EPoolElement0x4c_67d1e0> *m_pixelShaders; // 0x18
    unsigned int m_vertexShader;    // 0x1c
    unsigned int m_pixelShader;     // 0x20
    struct EDeviceOwner *m_owner;          // 0x24
    unsigned int m_vertexBytes[10]; // 0x28, by category
    unsigned int m_vertexCapacity;  // 0x50
    unsigned int m_vertexCount;     // 0x54
    unsigned int m_indexBytes;      // 0x58
    unsigned int m_indexCount;      // 0x5c
    int m_textureBytes[10];         // 0x60, by category
    int m_systemTextureBytes;       // 0x88
    char pad8c[0x94 - 0x8c];
    unsigned int m_shaderBytes;     // 0x94
    unsigned int m_wastedBytes;     // 0x98, to the end of the last page
    float m_lockTime;               // 0x9c, never raised in this build
    float m_drawTime;               // 0xa0, never raised in this build
    char pada4[4];
    int m_drawCalls;                // 0xa8
    char padac[0x168 - 0xac];
    EBufferList m_bufferLists[21];  // 0x168, never filled
    unsigned int *m_2b8;            // 0x2b8
    int m_2bc;                      // 0x2bc
    int m_2c0;                      // 0x2c0

    unsigned int m_viewportWidth;   // 0x2c4

    unsigned int m_viewportHeight;  // 0x2c8

    unsigned int m_refreshRate;     // 0x2cc
    bool m_isFullscreen;            // 0x2d0
    float m_gamma;                  // 0x2d4
    EDeviceCaps m_caps;             // 0x2d8
    EDrawState m_drawState;         // 0x330, the last settings given to the card
    ETextureState m_textureStates[NUM_TEXTURES];    // 0x3b0
    void *m_target;                 // 0x4c0, the texture that is drawn on
    void *m_depthTarget;            // 0x4c4
    char pad4c8[0x590 - 0x4c8];
    unsigned int m_targetWidth;     // 0x590
    unsigned int m_targetHeight;    // 0x594
    bool m_targetConstantsSet;      // 0x598
    int m_59c;                      // 0x59c, bit 2: the target has half its height only
    bool m_inScene;                 // 0x5a0
    bool m_screenLocked;            // 0x5a1
    char pad5a2[0x5a4 - 0x5a2];
    BitArray *m_vertexConstantsSet; // 0x5a4
    EShaderConstant m_vertexConstants[256]; // 0x5a8, the last values sent to the device
    char pad15a8[0x15b8 - 0x15a8];
    BitArray *m_pixelConstantsSet;  // 0x15b8
    EShaderConstant m_pixelConstants[8];    // 0x15bc, the last values sent to the device
    struct EQueryEntry *m_freeQueries;  // 0x163c
    struct EQueryEntry *m_usedQueries;  // 0x1640
    void *m_window;                 // 0x1644
    bool m_isLost;                  // 0x1648
    Vector3 m_gammaColor;           // 0x164c
};

// one projected decal, partial view
struct EDecalPart {
    char pad0[8];
    unsigned int m_indexBuffer;     // 0x08, 0 or its id
};

struct EDecal {
    EDecal();                       // 0x0041b510
    ~EDecal();                      // 0x0041b5d0
    void ReleaseBuffers();          // 0x0041b5f0, provisional name
    POOL_ELEMENT_DELETE

    unsigned int m_dataId;          // 0x00
    void *m_texture;                // 0x04
    char pad8[0x44 - 8];
    class ETriggerA8 *m_mesh;       // 0x44
    TArray<EDecalPart> m_parts;     // 0x48
    int m_partCount;                // 0x54
    char pad58[0x5c - 0x58];
    float m_removeTime;             // 0x5c, game time when it fades out
    char pad60[0x6c - 0x60];
};

class EDecalManager {
public:
    EDecalManager();                // 0x00418ee0
    void RemoveDecal(void *id);
    void RemoveDecalNow(void *id);
    bool RemoveAll(class ETriggerA8 *mesh, void *texture);

    EDataArray<EDecal> *m_decals;   // 0x00
    int m_4;                        // 0x04
    int m_8;                        // 0x08
    int m_c;                        // 0x0c
    int m_10;                       // 0x10
};

// One node of a tree that belongs to a mesh, 0x80 bytes. What it is for is not known.
struct EMeshNode80 {
    void RemoveDeleted();               // 0x00463640, provisional name
    void OnEntityEnterZone(EEntity *entity, unsigned int zone, unsigned int cell);  // 0x00462b80, provisional name
    void OnEntityLeaveZone(EEntity *entity, unsigned int zone, unsigned int cell);  // 0x00462bf0, provisional name
    void *FindNavLink(const char *name);                    // 0x00462a20, provisional name
    void ConnectNavLinks(void *a, void *b, bool twoWay);    // 0x00462b00, provisional name
    void DisconnectNavLink(void *link);                     // 0x00462b50, provisional name
    void RenderReachable(int zone, unsigned int cell);      // 0x0045c8a0, provisional name
    void ListObstacles(int zone);                           // 0x00463510, provisional name
    void ClearObstacles();                                  // 0x004637a0, provisional name
    void *GetOwnerMesh() { return m_64; }

    char pad0[0x64];
    void *m_64;                                             // 0x64
};

// Something that is drawn with a mesh; probably a decal or a particle effect.
struct EMeshEffect {
    void SetVisible(bool visible);      // 0x0042ae90, provisional name

    char pad0[0xc];
    unsigned int m_flags;               // 0x0c
};

// A light of a mesh, off while the mesh sleeps. Only the virtual functions that the scene calls have names, and those are
// provisional.
class EMeshLight {
public:
    virtual void Vf00();
    virtual void Vf04();
    virtual void Vf08();
    virtual void Vf0c();
    virtual void Vf10();
    virtual EAABB GetBox();             // 0x14
    virtual void AddEntity(struct ELightQuery *query, bool unknown);    // 0x18
    virtual void RemoveEntity(EEntity *entity);     // 0x1c
    virtual void Update();              // 0x20
    virtual void OnMove(const EAABB &box);  // 0x24

    void SetOff(bool off);              // 0x00485a40, provisional name
    void SetScene(struct EScene *scene); // 0x004859f0, provisional name

    char pad4[0xc - 0x4];
    unsigned short m_sceneIndex;        // 0x0c, 0xffff at first (0x00485550, not rebuilt yet); provisional name
    unsigned short m_off;               // 0x0e
    char pad10[0x24 - 0x10];
    struct EScene *m_scene;             // 0x24
    char pad28[0x90 - 0x28];
};

inline EScene *EEntity::GetScene() { return m_domain->m_scene; }

class ETriggerA8 {
public:
    float GetAnimSpeedScale() { return m_animSpeedScale; }
    ESkelAnimInstance *PlayAnim(const char *name, float blend, bool looping, EAnimPlayParams *params);   // 0x00437260, provisional name
    struct ELineHit *FindHit(class ELineQuery *query, struct ELineHit *hit);    // 0x004391d0, provisional name
    void SetSleeping(bool sleeping);                    // 0x00437060, provisional name
    void RemoveBlendShape(void *shape);                 // 0x0043a0e0, provisional name
    void OnDomainChange(EDomain *from, EDomain *to);    // 0x004370f0, provisional name; from is not used
    EAABB GetBox();                                     // 0x00438900, provisional name
    void UpdateBounds();                                // 0x004389b0, provisional name
    Vector3 &GetScale() { return m_scale; }
    Vector3 GetScaleCopy() { return m_scale; }

    struct EBone *FindBone(const char *name);
    struct EJoint *FindJoint(const char *name);         // 0x00438be0
    Vector3 GetBonePosition(const char *name);          // 0x00438e00
    Vector3 GetBonePosition(struct EBone *bone);        // 0x00438d80, provisional name
    void SetBaseTexture(void *texture, void *alt, bool flag);
    float GetTextureFrame(void *texture);
    float GetTextureFramerate(void *texture);
    int GetTexturePlayMode(void *texture);
    void SetTextureFrame(void *texture, float frame);
    void SetTextureFramerate(void *texture, float rate);
    void SetTexturePlayMode(void *texture, int mode, float timeMs, int loops);
    bool HasCollideGeometry();
    ETriggerA8 *FindByName(const char *name);   // 0x00438ca0, provisional name
    bool Contains(Vector3 *point, int flags);
    struct EBone *GetBoneByNumber(unsigned short number);   // 0x00438f30, provisional name
    void StartMeshAnim(int anim, bool loop);
    void StopMeshAnim(bool now);
    void LockLODLevel(unsigned char level);
    void SetScale(const Vector3 &scale);
    void ApplyScale();              // 0x00439fb0, provisional name
    void StopBlendAnim(const char *name, float blend);
    void StopBlendAnimNow(const char *name);
    void UnloadPriorityAnim(int anim, float blend);  // 0x0043aee0
    void CopyStaticPose(ETriggerA8 *from, bool flag);
    EAABB GetBounds();
    struct EModel *GetModel() { return m_model; }
    void SetProperty(unsigned int prop, bool on, void *texture);
    void SetMaterialProperty(unsigned int prop, bool on, void *texture);
    void SetMonitorChannel(int channel, int flags);

    EListNode *GetEffects() { return m_effects; }
    ETriggerA8 *GetRoot()
    {
        ETriggerA8 *mesh = this;
        while (mesh->m_parent)
            mesh = mesh->m_parent;
        return mesh;
    }
    EDomain *GetDomain();               // 0x00437bd0, provisional name
    void SetVisible(bool visible);      // 0x00439fd0, provisional name
    const EMatrix &GetWorldMatrix();    // 0x00438390, provisional name
    const EMatrix &GetInverseWorldMatrix();     // 0x004385e0, provisional name
    bool WorldMatrixIsIdentity();       // 0x004387f0, provisional name
    bool TestLine(class ELineQuery *query);     // 0x004395d0, provisional name
    void UpdateCollision();             // 0x00439f10, provisional name
    void SetPosition(const Vector3 &pos);       // 0x00439bb0, provisional name
    void SetRotation(const EMatrix &mat);       // 0x00439c10, provisional name
    void SetRotation(const Vector3 &degrees);   // 0x00439cc0, provisional name
    bool UpdateAnims(float ms);         // 0x00438f90, provisional name
    bool AreJointAnimsDone();           // 0x00437910, provisional name
    bool HasJoints() { return m_joints.m_count > 0; }
    void UpdateAnims2(float secs);      // 0x0043a150, provisional name

    char pad0[0x10 - 0x0];
    ETriggerA8 *m_parent;               // 0x10
    EMeshEntity *m_entity;              // 0x14
    struct EModel *m_model;             // 0x18
    EAABB m_box;                        // 0x1c
    struct EMeshNode80 *m_34;           // 0x34, holds on to entities
    int m_drawList;                 // 0x38, list of the fragments, 0 to 3; provisional name
    TArray<struct EMeshFragment *> m_parts; // 0x3c
    TArray<ETriggerA8 *> m_children;    // 0x48
    TArray<struct EJoint *> m_joints;   // 0x54
    char pad60[0x70 - 0x60];
    EListNode *m_effects;               // 0x70, provisional name
    char pad74[0x94 - 0x74];
    bool m_94_0 : 1;                // 0x94
    bool m_meshAnimPlaying : 1;
    bool m_94_2 : 1;
    bool m_followsEntity : 1;       // provisional name
    bool m_94_4 : 2;
    bool m_worldBoxValid : 1;       // provisional name
    bool m_matrixValid : 1;         // provisional name
    bool m_inverseMatrixValid : 1;  // 0x95, provisional name
    bool m_95_1 : 1;
    bool m_worldMatrixIsIdentity : 1;   // provisional name
    char pad96[0x98 - 0x96];
    class EMeshLight *m_lights;        // 0x98, one for each of the model's; provisional name
    Vector3 m_offset;                   // 0x9c, provisional name
    char pada8[0xb0 - 0xa8];
    EMatrix m_animMatrix;               // 0xb0
    EMatrix m_worldMatrix;              // 0xf0, provisional name
    EMatrix m_inverseWorldMatrix;       // 0x130, provisional name
    char pad170[0x1b0 - 0x170];
    Vector3 m_scale;                // 0x1b0
    char pad1bc[0x1d0 - 0x1bc];
    EDomain *m_domain;                  // 0x1d0, used without an entity
    class EMeshAnimState *m_animState;  // 0x1d4
    float m_animSpeedScale;         // 0x1d8
    EAABB m_worldBox;               // 0x1dc, provisional name
};

// a file on disk, only used here to see if one exists
class EFile {
public:
    EFile();
    ~EFile();
    bool Open(const char *path, int mode);
    bool Close();
    unsigned int Read(void *data, unsigned int size, unsigned int count);   // 0x006aaf30
    unsigned int GetSize();             // 0x006aaf70
    unsigned int ReadLine(char *buf, unsigned int cap); // 0x006aaf90
    const char *GetName();              // 0x006ab020
    unsigned int ReadAll(void **out);   // 0x006ab040

    class DiagnosticFile *m_handle; // 0x00
    bool m_open;                    // 0x04
    char pad5[8 - 5];
};

// Reads from a block of memory. The class name is made up.
class EMemFile {
public:
    EMemFile();                     // 0x006ab0b0
    ~EMemFile();                    // 0x006ab0e0
    bool Open(void *data, unsigned int size, bool unknown, bool owned);    // 0x006ab100
    void Close();                   // 0x006ab160
    unsigned int Read(void *data, unsigned int size, unsigned int count);  // 0x006ab1c0
    unsigned int Seek(int offset, int origin);                             // 0x006ab240
    unsigned int ReadLine(char *buf, int cap);                             // 0x006ab340

    bool m_open;                    // 0x00
    char *m_data;                   // 0x04
    unsigned int m_size;            // 0x08
    char *m_current;                // 0x0c
    unsigned int m_position;        // 0x10
    bool m_owned;                   // 0x14
};

#pragma pack(push, 4)
struct ETimer {
    char pad0[0xc];
    double m_endTime;               // 0x0c
};
#pragma pack(pop)

double GetScriptTime();

bool IsInAnyAction(EMeshEntity *ent, int action, ...);   // 0x00441c10, provisional name: list ends with 0

void MakeSharedTableWritableImpl(lua_State *L);

static const float kMinPeriod = 0.00001f;

struct EPhysicsVel {
    char pad0[0x68];
    Vector3 m_velocity;             // 0x68
};

// Laid out like a domain: child managers at 0x14 and meshes at 0x2c.
class EMeshAnimManager {
public:
    ETriggerA8 *Find(const char *name);
    void UpdateDomainSleep();       // 0x0041d390, provisional name
    EListNode *GetChildren() { return m_children; }
    EListNode *GetMeshes() { return m_meshes; }
    bool HasNoChildren() { return m_childCount == 0; }

    char pad0[0x4];
    unsigned int m_childCount;      // 0x04
    char pad8[0x14 - 0x8];
    EListNode *m_children;          // 0x14
    char pad18[0x2c - 0x18];
    EListNode *m_meshes;            // 0x2c
};

class EScriptControlHandler : public EControlHandler {
public:
    EScriptControlHandler(GameApp *game);                   // 0x00558330
    virtual ~EScriptControlHandler();                       // 0x005583c0
    virtual void Update();                                  // 0x00558830
    virtual bool Activate(int flags);                       // 0x005583e0
    virtual bool Deactivate();                              // 0x00558460
    virtual int GetId();                                    // 0x00558370
    virtual const char *GetName();                          // 0x00558380
    virtual void HandleControls_Internal(struct EInput &input); // 0x005584c0

    void SetScript(EScriptObject *so);                      // 0x00558440

    EScriptObject *m_script;        // 0x230
};

class EActionItems : public EControlHandler {
public:
    void LockInputTransform(bool on);
    float GetCameraRelativeVector(const float *input, Vector3 *out, int a, int b);
    void PassItem(const char *name);
    void SetLadderEntity(EEntity *ent);
    bool OpenThoughtBubble(EEntity *item, int flags);
};

struct EFadeInfo {
    Color color;                    // 0x00
    char name[300];                 // 0x10
    float completion;               // 0x13c
};

class EFader {
public:
    void GetFadeInfo(EFadeInfo *info);
};

class EEventFileManager {
public:
    void MakeEventFile(const char *name, const char *src);
};

class EBlendAnims {
public:
    float GetCompletion(const char *name);
};

class EAnimState {
public:
    float GetBlendAnimCompletion(const char *name)
    {
        if (m_blends)
            return m_blends->GetCompletion(name);
        else
            return 1.0f;
    }

    char pad0[0x1d4];
    EBlendAnims *m_blends;          // 0x1d4
};

class EAnimEntity {
public:
    EAnimState *GetAnimState() { return m_anim; }

    char pad0[0xa8];
    EAnimState *m_anim;             // 0xa8
};

class EConsole {
public:
    void Print(const char *msg);
    void __cdecl Printf(int level, const char *fmt, ...);
    void PrintfV(int level, const char *fmt, char *args);  // 0x006a43a0, provisional name

    void (__cdecl *m_printHandler)(const char *msg);    // 0x00, when set, takes all output
};

void __cdecl DebugOutput(const char *msg);  // 0x006a4a90, provisional name

extern EConsole g_console;
int __cdecl FormatString(TArray<char> *str, const char *fmt, ...);  // 0x00482df0
int __cdecl SafeSnprintf(char *buf, int size, const char *fmt, ...);   // 0x00505b00, provisional name

struct ELevelSelectPage {
    void Refresh();                 // 0x00657160, provisional name
};

class EMenuManager2 {
public:
    void RefreshLevels();

    char pad0[0x1cc];
    ELevelSelectPage *m_levelSelect;    // 0x1cc
};

// collision geometry of a mesh entity, partial view
struct ECollisionMesh {
    void Clear();                   // 0x00489c50
    POOL_ELEMENT_DELETE
    int m_0[4];                     // 0x00
    char pad10[0x60 - 0x10];
    int m_cachedFrame;              // 0x60, -1 forces a rebuild
};

struct EPhysicsAnims {
    void DisableAllDeltaTransAnims();

    char pad0[0x74];
    Vector3 m_deltaTrans;           // 0x74
};

void LinkScriptFunctions1();
void LinkScriptFunctions2();
void LinkScriptFunctions3();
void LinkScriptFunctions4();
void LinkScriptFunctions5();

extern float g_hackAnimYaw;

void PhysicsChanged(EPhysics *phys, const char *reason);
bool SetPlayerControlsPaused(bool pause, bool flag);

// the action the player control switches to for a forced jump
void ResetPlayerInput(int flags);
bool SetPlayerDontRun(bool on);

class ENormalControlHandler : public EControlHandler {
public:
    void ForceJump(bool on, const char *target);
};
void SetPhysicsConstant(int id, float value);
void SetKnapsackConstant(int id, float value);
float GetKnapsackConstant(int id);

class EAnimManager;
extern EAnimManager *g_animManager;

// A bone of a skeleton. mesh.cpp has its own partial view of the same class.
struct EBone {
    unsigned short GetId();
    EMatrix GetMatrix() const;      // 0x00492b70, with the scale of the skeleton; provisional name

    EMatrix m_matrix;               // 0x00, provisional name
    char pad40[0xa8 - 0x40];
    struct EJoint *m_skeleton;      // 0xa8, provisional name
    char padac[0xaf - 0xac];
    unsigned char m_boneBits : 4;   // 0xaf
    unsigned char m_noDraw : 1;
    unsigned char m_noDrawSkip : 1;
    unsigned char m_noDrawChildren : 1;
    unsigned char m_flare : 1;
};

void ScriptWarning(const char *fmt, ...);
void ScriptError(const char *fmt, ...);

// compiled out in the release build, the argument is still evaluated
inline void DebugName(const char *name) {}

extern int g_controlsPausedCount;

inline bool ControlsPaused() { return g_controlsPausedCount > 0; }

// a camera path, partial view
struct ECameraPath {
    ECameraPath();                  // 0x004d3740
    ~ECameraPath();                 // 0x004d37a0
    POOL_ELEMENT_DELETE

    unsigned int m_dataId;          // 0x00
    float m_4;                      // 0x04
    Vector2 m_8;                    // 0x08
    char pad10[0x1c - 0x10];
    void *m_points;                 // 0x1c, owned, provisional name
    int m_20;                       // 0x20
    bool m_24;                      // 0x24
};

class ECameraPathManager : public EDataArray<ECameraPath> {
public:
    void *Find(unsigned int ref);
    void Delete(void *path);
};

// A spline an entity can move along. Paths are shared and counted by EPathManager.
class ESplinePath {
public:
    void createGravityPath(int count, const Vector3 &start, const Vector3 &end, float time, float gravity, const Vector3 &up);
    int getLastWaypoint() const { return m_lastWaypoint; }

    float getWayPointParametricValue(unsigned int index);
    float getNearestPoint(const Vector3 &point);
    void SetExplicitParametricValues(float *values, unsigned int count);

    int m_lastWaypoint;             // 0x00
    char pad4[0x8 - 0x4];
    float m_length;                 // 0x08
    unsigned int m_numNormals;      // 0x0c
    char pad10[0x14 - 0x10];
};

struct EPathEntry {
    unsigned int m_dataId;          // 0x00
    ESplinePath m_path;             // 0x04
    unsigned int m_reference;       // 0x18
    int m_refCount;                 // 0x1c
    bool m_deleted;                 // 0x20
};

// Path/EPathManager.h
class EPathManager {
public:
    unsigned int getNewPath()
    {
        unsigned int id = m_paths->ElementNew();
        EPathEntry *entry = m_paths->ElementGet(id);
        entry->m_reference = id;
        entry->m_refCount = 1;
        entry->m_deleted = false;
        m_nPathCount++;
        return id;
    }
    ESplinePath *getPathByReference(unsigned int ref)
    {
        if (ref) {
            EPathEntry *entry = m_paths->ElementGet(ref);
            return &entry->m_path;
        } else {
            ref = getNewPath();
            if (ref) {
                EPathEntry *created = m_paths->ElementGet(ref);
                created->m_refCount = 1;
                created->m_deleted = false;
                return &created->m_path;
            }
        }
        return 0;
    }
    ESplinePath *getPath(unsigned int ref) { return getPathByReference(ref); }
    bool deletePathByReference(unsigned int ref)
    {
        EPathEntry *entry = m_paths->ElementTryToGet(ref);
        if (!entry)
            return false;
        if (entry->m_deleted)
            return false;
        entry->m_refCount--;
        entry->m_deleted = true;
        if (entry->m_refCount <= 0) {
            m_paths->ElementDeleteByID(ref);
            m_nUseCount--;
            m_nPathCount--;
        }
        return true;
    }
    bool releasePath(unsigned int ref)
    {
        EPathEntry *entry = m_paths->ElementGet(ref);
        entry->m_refCount--;
        if (entry->m_refCount <= 0) {
            m_paths->ElementDeleteByID(ref);
            m_nPathCount--;
        }
        return true;
    }
    void referencePath(unsigned int ref)
    {
        if (ref) {
            EPathEntry *entry = m_paths->ElementGet(ref);
            entry->m_refCount++;
        }
    }
    unsigned int findPath(ESplinePath *path)
    {
        for (int i = 0; i <= m_paths->m_lastIndex; i++) {
            EPathEntry *entry = &m_paths->m_data[i];
            if (m_paths->ElementIsUsed(entry) && &entry->m_path == path)
                return entry->m_dataId;
        }
        return 0;
    }

    static int m_nPathCount;
    static int m_nUseCount;

    EDataArray<EPathEntry> *m_paths;    // 0x00
};

// Collision along a spline, used for rails and tightropes (EEntity +0x68)
// Runs an action table one instruction at a time.
struct EActionInstruction;
struct EActionCursor {
    POOL_ELEMENT_NEW
    POOL_ELEMENT_DELETE
    EActionCursor(EActionInstruction *instruction);
    EActionInstruction *m_instruction;  // 0x00, null when finished
    union {
        ESkelAnimInstance *m_anim;      // 0x04, the animation it waits for
        float m_startTime;              // 0x04, for an event that waits
    };
    bool m_done;                        // 0x08, provisional name: go on although the wait is not over
};

// array elements with a destructor, named by the address of the array's Clear or of the
// destructor; Clear is in array_owners.cpp
// Eight-byte header row of an action table.
struct EActionRow {
    ~EActionRow();                  // 0x00407c20
    POOL_ELEMENT_DELETE

    const char *m_name;             // 0x0
    bool m_locked;                  // 0x4, blocks switching away
    char pad05[3];
};

// What a play animation instruction holds.
struct EPlayAnimStep {
    const char *m_name;             // 0x00, owned by the instruction
    float m_blend;                  // 0x04
    int m_channel;                  // 0x08, provisional name
    unsigned char m_looping : 1;    // 0x0c
    unsigned char m_1 : 1;          // see AdvanceStep
    unsigned char m_atFront : 1;    // provisional name
    unsigned char m_3 : 1;
    unsigned char m_fixRoot : 1;    // provisional name
    unsigned char m_replaceable : 1;    // provisional name
    unsigned char m_stopOthers : 1; // provisional name
};

// Changes a bit of the physics object, or one of its modes.
struct ESetPhysicsStep {
    int m_bit;                      // 0x00
    int m_mode;                     // 0x04
    bool m_isBit;                   // 0x08
    bool m_on;                      // 0x09
    bool m_warn;                    // 0x0a, provisional name: only used for a message the game leaves out
};

struct EActionEventStep {
    int m_kind;                     // 0x00, 1 to 4
    int m_value;                    // 0x04
    int m_8;                        // 0x08
    float m_seconds;                // 0x0c
};

// 24-byte instruction record selected by the transition matrix.
struct EActionInstruction {
    enum Opcode { NOTHING, PLAY_ANIM, CHANGE_ACTION, CALL_SCRIPT, WAIT, SET_PHYSICS, EVENT, PRELOAD_ANIM, END };

    ~EActionInstruction();          // 0x00407b00
    POOL_ELEMENT_DELETE

    int m_opcode;                   // 0x00
    union {                         // 0x04
        EPlayAnimStep m_play;       // PLAY_ANIM and PRELOAD_ANIM
        unsigned short m_action;    // CHANGE_ACTION
        int m_ref;                  // CALL_SCRIPT, a Lua reference
        ESetPhysicsStep m_physics;  // SET_PHYSICS
        EActionEventStep m_event;   // EVENT
    };
    int m_14;                       // 0x14
};

// an array of bytes, probably a string
struct EItem_485280 {
    TArray<char> m_0;               // 0x00
    POOL_ELEMENT_DELETE
};
template <> inline void TArray<EActionRow>::Clear();
template <> inline void TArray<EActionInstruction>::Clear();
template <> inline void TArray<EItem_485280>::Clear();

// A loaded action table: the actions, and what to run between any two of them.
struct EActionTable {
    POOL_ELEMENT_NEW
    POOL_ELEMENT_DELETE
    EActionTable();                 // 0x00407c40
    ~EActionTable();                // 0x00407c90
    bool Load(class EMemFile &file);    // 0x00407f50, provisional name
    void PreloadAnims();                // 0x004086f0, provisional name
    EActionRow *GetRow(unsigned short index);
    const char *GetName(unsigned short index);
    unsigned short FindAction(const char *name);
    EActionInstruction *GetEntryTransition(unsigned short action);
    EActionInstruction *GetExitTransition(unsigned short action);
    EActionInstruction *GetTransition(unsigned short from, unsigned short to);

    // Row-major matrix offset.
    unsigned int GetMatrixIndex(unsigned short from, unsigned short to) {
        return from * m_rows.m_count + to;
    }
    bool IsValidPair(unsigned short from, unsigned short to) {
        return from < m_rows.m_count && to < m_rows.m_count;
    }

    TArray<EActionRow> m_rows;      // 0x00
    unsigned short *m_transitions;  // 0x0c, owned, row-major count x count
    TArray<EActionInstruction> m_instructions;  // 0x10
    unsigned short m_entryAction;   // 0x1c
    unsigned short m_exitAction;    // 0x1e
};

// a list element nothing is known of but its size
struct EItem_4228c0 { char m_bytes[1]; };
struct EItem_422650;

class ESplineCollision {
public:
    void *operator new(size_t size) { return _aligned_malloc(size, 16); }
    POOL_ELEMENT_DELETE
    ESplineCollision(EEntity *owner);
    void setRadius(float radius);
    void clearSkips();
    Vector3 parametricToPoint(float t, int flags);
    void createFromPoints(TArray<Vector3> *points, TArray<Vector3> *normals, int type, TArray<float> *lengths, bool looping);   // 0x004302d0
    void setLengths(int type, TArray<float> *lengths);  // 0x00430330, provisional name
    void rebuild(bool full);        // 0x00430860, provisional name
    float GetLengthAt(int seg, float t); // 0x00430690, provisional name
    float GetLength(float from, float to);      // 0x00433180, provisional name
    unsigned int FindSegment(float t, float *frac, int flags); // 0x00431ab0
    void AddSkip(unsigned int index);           // 0x00430540
    void Eval(float t, Vector3 *pos, Vector3 *tangent, Vector3 *accel, int flags); // 0x004323d0
    Vector3 GetUp(float t, int flags);          // 0x00432d30
    bool &IsSkipped(int i) { return (bool &)m_b0[i]; }
    const EBox &GetSegment(int i) { return (const EBox &)m_bc[i]; }     // two points in a row

    EEntity *m_owner;               // 0x00
    float m_radius;                 // 0x04
    EBox m_box;                     // 0x08
    EMatrix m_20;                   // 0x20
    EMatrix m_60;                   // 0x60
    Color m_color;                  // 0xa0
    TArray<EItem_4228c0> m_b0;      // 0xb0, a bool for each segment to skip; provisional
    TArray<Vector3> m_bc;           // 0xbc
    TArray<Vector3> m_c8;           // 0xc8
    TArray<Vector3> m_d4;           // 0xd4
    TArray<float> m_e0;             // 0xe0, the place of each point
    int m_ec;                       // 0xec
    bool m_f0;                      // 0xf0
    char padf1[0x100 - 0xf1];
};

// Moves an entity along a spline path. Every entity can have one.
class ESplineController {
public:
    ESplineController() // 0x00422a50
    {
        m_origin.Zero();
        m_formationPosition.Zero();
        m_worldOffset.Zero();
        m_78.Zero();
        m_84.Zero();
        m_active = false;
        m_relative = false;
        m_character = false;
        m_display = false;
        m_displayUp = false;
        m_displayAxis = false;
        m_orientate = true;
        m_follow = false;
        m_formation = false;
        m_animation = false;
        m_fwdOrientate = false;
        m_conformJoints = false;
        m_forceMove = false;
        m_5_5 = false;
        m_hasWorldOffset = false;
        m_5_6 = false;
        m_2c = 0.0f;
        m_30 = 0.0f;
        m_rollFactor = 1.0f;
        m_uniDirection = 0.0f;
        m_10 = -1;
        m_path = 0;
        m_pathManager = 0;
        m_controller = 0;
        m_loopMode = 0;
        m_speed = 0.0f;
        m_offset = 0.0f;
        m_period = 1.0f;
        m_relSpeed = 1.0f;
        m_direction = 1.0f;
        m_90 = 0.0f;
        m_94 = 0.0f;
        m_splineEntity = 0;
        m_listener = 0;
        m_origin.Set(0.0f, 0.0f, 0.0f);
        m_74 = 0.0f;
        m_70 = 0.0f;
    }
    ~ESplineController() // 0x00422cc0
    {
        if (m_path && m_pathManager) {
            unsigned int ref = m_pathManager->findPath(m_path);
            if (ref)
                m_pathManager->releasePath(ref);
        }
    }
    POOL_ELEMENT_NEW
    POOL_ELEMENT_DELETE
    void RemoveDeleted();           // 0x005e2290, provisional name
    void SetPathManager(EPathManager *manager) { m_pathManager = manager; }
    void releasePath()
    {
        if (m_path) {
            unsigned int ref = m_pathManager->findPath(m_path);
            if (ref)
                m_pathManager->releasePath(ref);
            m_path = 0;
        }
        m_listener = 0;
    }
    void setPath(unsigned int ref)
    {
        releasePath();
        if (ref) {
            m_path = m_pathManager->getPathByReference(ref);
            m_pathManager->referencePath(ref);
        }
    }
    void setPath(ESplinePath *path)
    {
        releasePath();
        if (path) {
            unsigned int ref = m_pathManager->findPath(path);
            if (ref) {
                m_path = m_pathManager->getPathByReference(ref);
                m_pathManager->referencePath(ref);
            }
        }
    }
    float getLength() const { return m_path->m_length; }
    void setSync(bool on) {}    // nothing left of it in the release build
    float splineTraversalPeriod() const { return 1.0f / m_period; }
    void setFormationPosition(float x, float y, float z) { m_formationPosition.Set(x, y, z); }
    void init(int loopMode, float secs);
    void createUniformPath(int count);
    void setSplineTraversalPosition(float t);
    void setSplineTraversalPositionInMeters(float meters);
    void setSplineEaseInOut(float in, float out, bool smooth);

    static void setExplicitEvaluation(bool on) { m_bExplicitEvaluation = on; }
    void SetListener(EScriptObject *listener) { m_listener = listener; }
    ESplinePath *getSplinePath() const { return m_path; }
    void setActive(bool on) { m_active = on; }
    bool IsActive() { return m_active; }
    void Update(EEntity *entity, float secs);           // 0x005e2370, provisional name
    void UpdateAfterPhysics(EEntity *entity);           // 0x005e4e60, provisional name
    void setRelativeSplineFlag(bool on) { m_relative = on; }
    void setCharacterSplineFlag(bool on) { m_character = on; }
    void setDisplaySplineFlag(bool on) { m_display = on; }
    void setDisplaySplineUpFlag(bool on) { m_displayUp = on; }
    void setDisplaySplineAxisFlag(bool on) { m_displayAxis = on; }
    void setOrientateWithSplineFlag(bool on) { m_orientate = on; }
    void setFollowSplineFlag(bool on) { m_follow = on; }
    void setFormationFlag(bool on) { m_formation = on; }
    void setAnimationFlag(bool on) { m_animation = on; }
    void setFwdOrientateSplineFlag(bool on) { m_fwdOrientate = on; }
    void setConformJointsFlag(bool on) { m_conformJoints = on; }
    void setForceMoveFlag(bool on) { m_forceMove = on; }
    void setExternalController(EEntity *ent) { m_controller = ent; }
    void setSplineLoopMode(unsigned int mode) { m_loopMode = mode; }
    unsigned int splineLoopMode() const { return m_loopMode; }
    void setSplineTraversalPeriod(float secs) { m_period = 1.0f / secs; }
    void setSplineRelSpeed(float speed) { m_relSpeed = speed; }
    void setSplineTraversalDirection(float dir) { m_direction = dir; }
    float splineTraversalDirection() const { return m_direction; }
    void setOffset(float offset)
    {
        float len = getLength();
        if (len != 0)
            m_offset = offset / len;
    }
    void setSplineUniDirection(float dir) { m_uniDirection = dir; }
    void setSplineRollFactor(float factor) { m_rollFactor = factor; }
    void setSplineChaseDistance(float dist) { m_chaseDistance = dist; }
    void setSplineChaseVelocity(float min, float max) { m_chaseMinVelocity = min; m_chaseMaxVelocity = max; }
    void setSplineOrigin(const Vector3 &origin) { m_origin = origin; }
    void setSplineEntity(EEntity *ent) { m_splineEntity = ent; }
    void SplineUniformSubdivision(int count) { createUniformPath(count); }
    void setSplineAbsSpeed(float speed)
    {
        if (m_path) {
            float len = m_path->m_length;
            if (len != 0)
                m_period = 1.0f / (len / speed);
            m_relSpeed = 1.0f;
        }
    }
    void setSplineTraversalToWaypoint(unsigned int index)
    {
        if (m_path) {
            float t = m_path->getWayPointParametricValue(index);
            setSplineTraversalPosition(t);
        }
    }
    void setWorldOffset(Vector3 &offset)
    {
        m_worldOffset = offset;
        if (m_worldOffset.LengthSq() > 0)
            m_hasWorldOffset = true;
        else
            m_hasWorldOffset = false;
    }

    static bool m_bExplicitEvaluation;

    EEntity *m_controller;          // 0x00
    bool m_active : 1;              // 0x04
    bool m_relative : 1;
    bool m_character : 1;
    bool m_display : 1;
    bool m_displayUp : 1;
    bool m_displayAxis : 1;
    bool m_orientate : 1;
    bool m_follow : 1;
    bool m_formation : 1;           // 0x05
    bool m_animation : 1;
    bool m_fwdOrientate : 1;
    bool m_conformJoints : 1;
    bool m_forceMove : 1;
    bool m_5_5 : 1;
    bool m_5_6 : 1;
    bool m_hasWorldOffset : 1;
    char pad6[0x8 - 0x6];
    unsigned int m_loopMode;        // 0x08
    int m_c;                        // 0x0c
    int m_10;                       // 0x10
    float m_period;                 // 0x14
    float m_speed;                  // 0x18
    float m_relSpeed;               // 0x1c
    float m_direction;              // 0x20
    float m_offset;                 // 0x24
    float m_uniDirection;           // 0x28
    float m_2c;                     // 0x2c
    float m_30;                     // 0x30
    float m_rollFactor;             // 0x34
    float m_chaseDistance;          // 0x38
    float m_chaseMinVelocity;       // 0x3c
    float m_chaseMaxVelocity;       // 0x40
    Vector3 m_origin;               // 0x44
    Vector3 m_formationPosition;    // 0x50
    EEntity *m_splineEntity;        // 0x5c
    Vector3 m_worldOffset;          // 0x60
    EScriptObject *m_listener;      // 0x6c
    float m_70;                     // 0x70
    float m_74;                     // 0x74
    Vector3 m_78;                   // 0x78
    Vector3 m_84;                   // 0x84
    float m_90;                     // 0x90
    float m_94;                     // 0x94
    ESplinePath *m_path;            // 0x98
    EPathManager *m_pathManager;    // 0x9c
};

Color UnpackColor(unsigned int packed);

// the script object that runs the current Lua thread
inline EScriptObject *GetThreadScript(lua_State *L) { return *(EScriptObject **)((char *)L + 0x20); }

template <class T> inline T *CreateEntity(class EDomain *domain, const char *name)
{
    T *result;
    EEntity *e = T::s_class.m_create(domain, name);
    e->m_class = &T::s_class;
    e->Init(domain);
    result = (T *)e;
    return result;
}

// where the particles of an emitter come from, type 6 is text
class EParticleSource {
public:
    int GetType() { return m_type; }
    void SetText(const char *text);
    void AddFlags(unsigned int flags) { m_flags |= flags; }
    void RemoveFlags(unsigned int flags) { m_flags &= ~flags; }

    char pad0[0x8];
    int m_type;                     // 0x08
    unsigned int m_flags;           // 0x0c
};

struct EParticle {
    char pad0[0x40];
};

// per-particle texture animation state
struct EParticleTexAnim {
    char pad0[0x28];
    int m_frame;                    // 0x28
    char pad2c[0x30 - 0x2c];
};

// One stage of an emitter; durations are fractions of the emitter's life.
struct EParticleStage {
    char pad0[0x10];
    float m_duration;               // 0x10
};

// RTEngine/ParticleEmitterEntity.cpp
class EParticleEmitter {
public:
    static EClassInfo s_class;

    virtual void Vf00();
    virtual void Vf04();
    virtual void Vf08();
    virtual void Vf0c();
    virtual void Vf10();
    virtual void Vf14();
    virtual void Vf18();
    virtual void Vf1c();
    virtual void Vf20();
    virtual void Vf24();
    virtual void Vf28();
    virtual void Vf2c();
    virtual void Vf30();
    virtual void Vf34();
    virtual void Vf38();
    virtual void Vf3c();
    virtual void Vf40();
    virtual void Vf44();
    virtual void Vf48();
    virtual void Vf4c();
    virtual void Vf50();
    virtual void Vf54();
    virtual void Vf58();
    virtual void Vf5c();
    virtual void Vf60();
    virtual void Vf64();
    virtual void SetMaxParticles(int count);    // 0x68
    virtual void Rebuild();                     // 0x6c
    virtual void Reset();                       // 0x70
    virtual bool IsTimed();                     // 0x74
    virtual bool IsMeshEmitter();               // 0x78
    virtual void Vf7c();
    virtual void Tick(float secs);              // 0x80

    void DetachChild();
    void RemoveChild(EParticleEmitter *child);  // 0x004b3f40, provisional name
    void AttachChild(EParticleEmitter *child);
    void AgeParticles(float secs);
    void SetMaxStartOffset(float offset);
    void SetStageSize(float size);
    void SetStageDuration(float secs);
    bool IsActive();
    void SetActive(bool on);
    void SetSpawning(bool on);      // 0x0049c0e0
    void SetNumStages(int count);
    void SetStartAlpha(float alpha);
    void SetEndAlpha(float alpha);
    void SetStartColor(float r, float g, float b, float a);
    void SetEndColor(float r, float g, float b, float a);
    void GetScale(float *x, float *y);
    void SetScale(float x, float y);
    void InjectParticles(int count);
    void SetParticleSize(float start, float end);
    void SetParticleStartEndSize(float start, float end);
    void SetPrimaryAffector(class EParticleAffectorEntity *aff);
    void SetSecondaryAffector(class EParticleAffectorEntity *aff);
    int AddAffector(class EParticleAffectorEntity *aff);
    void SetAffector(unsigned int index, class EParticleAffectorEntity *aff);
    void SetConeAngle(float a, float b);
    void UpdateLifetime();
    void SetParticleForce(float x, float y, float z);
    void SetPaused(bool on);
    void GetTexAnimInfo(int *a, int *b, int *c, float *d);
    void SetRotation(const Vector3 &min, const Vector3 &max, bool random);
    void SetTexAnimInfo(int a, int b, int c, float rate, bool flag);
    void RestartTexAnim(int frame);
    void Prespawn(int count);
    int GetMaxParticles() { return m_maxParticles; }
    class EParticleSource *GetSource() { return m_source; }
    EPhysics *GetPhysics() { return m_physics; }
    unsigned int GetLastStage()
    {
        unsigned int count = m_stages.m_count;
        return count - 1;
    }
    Vector3 GetPosition() { return GetPhysics()->GetPosition(); }
    void SetTexAnimInfo2D(int a, int b, int c, int d, float rate, bool flag);
    void SetActiveStage(unsigned int stage)
    {
        if (stage > m_stages.m_count - 1) {
            return;
        } else {
            m_activeStage = stage;
        }
    }
    bool TestFlag(unsigned int flag) { return (m_flags & flag) != 0; }
    void SetFlag(unsigned int flag) { m_flags |= flag; }
    void ClearFlag(unsigned int flag) { m_flags &= ~flag; }
    void SetFlag(unsigned int flag, bool on)
    {
        if (on)
            m_flags |= flag;
        else
            m_flags &= ~flag;
    }

    char pad4[0x10 - 0x4];
    EPhysics *m_physics;            // 0x10
    char pad14[0x74 - 0x14];
    struct EParticle *m_particles;  // 0x74, ring of m_maxParticles, 0x40 each
    char pad78[0x80 - 0x78];
    struct EParticleTexAnim *m_texAnims;    // 0x80, parallel to m_particles
    char pad84[0x88 - 0x84];
    TArray<EParticleStage> m_stages;    // 0x88
    unsigned int m_activeStage;     // 0x94
    Vector3 m_activatedPosition;    // 0x98, where SetActive(true) found the emitter
    int m_maxParticles;             // 0xa4
    int m_numActive;                // 0xa8
    char padac[0xb0 - 0xac];
    int m_firstActive;              // 0xb0, ring index of the oldest live particle
    float m_pendingParticles;       // 0xb4

    void *m_texture;                // 0xb8
    void *m_depthTexture;           // 0xbc
    char padc0[0xc4 - 0xc0];
    float m_coneAngle1;             // 0xc4
    float m_coneAngle2;             // 0xc8
    float m_maxStartOffset;         // 0xcc
    float m_speedMin;               // 0xd0
    float m_speedMax;               // 0xd4
    float m_sizeStart;              // 0xd8
    float m_sizeEnd;                // 0xdc
    float m_stageSizeStart;         // 0xe0
    float m_stageSizeEnd;           // 0xe4
    char pade8[0xec - 0xe8];
    unsigned int m_startColor;      // 0xec, packed
    unsigned int m_endColor;        // 0xf0, packed
    char padf4[0xf8 - 0xf4];
    float m_ppsMin;                 // 0xf8
    float m_ppsMax;                 // 0xfc
    float m_lifetimeMin;            // 0x100
    float m_lifetimeMax;            // 0x104
    char pad108[0x10c - 0x108];
    float m_rotation1;              // 0x10c
    char pad110[0x118 - 0x110];
    float m_rotation2;              // 0x118
    char pad11c[0x120 - 0x11c];
    unsigned int m_flags;           // 0x120
    unsigned char m_meshBits0 : 1;  // 0x124
    unsigned char m_meshLoaded : 1;
    char pad125[0x128 - 0x125];
    unsigned int m_blendMode;       // 0x128
    char pad12c[0x130 - 0x12c];
    float m_bounceFactor;           // 0x130
    char pad134[0x150 - 0x134];
    class EParticleSource *m_source;    // 0x150
    Vector3 m_force;                // 0x154
    float m_scaleX;                 // 0x160
    float m_scaleY;                 // 0x164
    Color m_materialColor;          // 0x168
    TArray<class EParticleAffectorEntity *> m_affectors;  // 0x178
    EParticleEmitter *m_parent;     // 0x184
    TArray<EParticleEmitter *> m_children;  // 0x188
    EMeshEntity *m_sortBuddy;      // 0x194
};

// an emitter that runs for a while and then stops
class ETimedEmitter : public EParticleEmitter {
public:
    bool IsDone() { return m_timeLeft <= 0.0; }

    char pad198[0x1b0 - 0x198];
    float m_timeLeft;               // 0x1b0
};

class EMeshEmitter : public EParticleEmitter {
public:
    static EClassInfo s_class;

    EEntity *GetMeshEntity() { return m_meshEntity; }

    char pad198[0x1a0 - 0x198];
    EEntity *m_meshEntity;          // 0x1a0
    char pad1a4[0x1a8 - 0x1a4];
    char m_meshName[0x200];         // 0x1a8
};

// the soft line particle emitters (lightning and the like)
class ELineParticleEmitter {
public:
    static EClassInfo s_class;

    virtual void Vf00();
    virtual void Vf04();
    virtual void Vf08();
    virtual void Vf0c();
    virtual void Vf10();
    virtual void Vf14();
    virtual void Vf18();
    virtual void Vf1c();
    virtual void Vf20();
    virtual void Vf24();
    virtual void Vf28();
    virtual void Vf2c();
    virtual void Vf30();
    virtual void Vf34();
    virtual void Vf38();
    virtual void Vf3c();
    virtual void Vf40();
    virtual void Vf44();
    virtual void Vf48();
    virtual void Vf4c();
    virtual void Vf50();
    virtual void Vf54();
    virtual void Vf58();
    virtual void Vf5c();
    virtual void Vf60();
    virtual void Vf64();
    virtual void Vf68();
    virtual void Vf6c();
    virtual void Vf70();
    virtual void Vf74();
    virtual void Vf78();
    virtual void Vf7c();
    virtual void Vf80();
    virtual void Vf84();
    virtual void Vf88();
    virtual void Vf8c();
    virtual void DrawLine(EMatrix *mat, const Vector3 &start, const Vector3 &end, int segments, float width, const Color &color);  // 0x90
    virtual void Vf94();
    virtual void DrawCircle(EMatrix *mat, float radius, const Color &color);  // 0x98
    virtual void DrawEllipse(EMatrix *mat, float a, float b, const Color &color);  // 0x9c
    virtual void Vfa0();
    virtual void Deactivate();                  // 0xa4
    void DrawSkeleton(const EMatrix *mat, struct EJoint *joint, const Color &color, float width, struct EBone *bone); // 0x004a1100, provisional name

    char pad4[0x1a0 - 0x4];
    float m_periodMin;              // 0x1a0
    float m_periodMax;              // 0x1a4
    char pad1a8[0x1b4 - 0x1a8];
    float m_frequency;              // 0x1b4
    float m_amplitude;              // 0x1b8
    char pad1bc[0x1c8 - 0x1bc];
    float m_density;                // 0x1c8
};

// the soft line emitter, a variant of the line emitter
class ESoftLineParticleEmitter {
public:
    static EClassInfo s_class;
};

// Pushes the particles that are near it.
class EParticleAffectorEntity : public EEntity {
public:
    enum { SPHERE = 1, CYLINDER = 2, SPHERE_2 = 8, CYLINDER_2 = 0x10 };

    EParticleAffectorEntity(class EDomain *domain, const char *name);     // 0x004a4950
    virtual ~EParticleAffectorEntity();
    virtual void Init(class EDomain *domain);
    virtual void Simulate(float ms);
    virtual void Vf48();
    virtual void Vf4c();
    virtual void Vf64(int unknown);
    static EEntity *Create(class EDomain *domain, const char *name) { return new EParticleAffectorEntity(domain, name); }    // 0x004a4fe0
    static EClassInfo s_class;

    void Setup(int type, float radius, float falloff, float x, float y, float z);
    void SetFlag(unsigned int flag, bool on)
    {
        if (on)
            m_type |= flag;
        else
            m_type &= ~flag;
    }

    unsigned int m_type;            // 0x6c
    Vector3 m_70;                   // 0x70
    Vector3 m_direction;            // 0x7c
    float m_force1;                 // 0x88
    float m_force3;                 // 0x8c
    float m_force2;                 // 0x90
    float m_width;                  // 0x94
    float m_height;                 // 0x98
    float m_widthSq;                // 0x9c
    float m_heightSq;               // 0xa0
    float m_invWidthSq;             // 0xa4
    float m_invHeightSq;            // 0xa8
    Vector3 m_turbulence;           // 0xac
    bool m_active;                  // 0xb8
};

// array that grows when an element past the end is asked for
template <class T> class EGrowArray : public EArrayBase {
public:
    void SetCount(unsigned int count, int flag);
    T &operator[](unsigned int i) { return ((T *)m_data)[i]; }
};

struct EEmitterEntry {
    EParticleEmitter *m_emitter;
    EParticleAffectorEntity *m_affectors[2];
};

// holds particle emitters and affectors for scripts, the TE* functions
class EEmitterGroup {
public:
    static EClassInfo s_class;

    EEmitterEntry &GetValidEntry(unsigned int i)
    {
        if (i >= m_entries.m_count)
            m_entries.SetCount(i + 1, 0);
        return m_entries[i];
    }
    EEmitterEntry &GetEntry(unsigned int i)
    {
        if (i >= m_entries.m_count)
            m_entries.SetCount(i + 1, 0);
        {
            // the original keeps this much stack space here, the reason is unknown
            char unused[0x24];
        }
        return m_entries[i];
    }

    char pad0[0x6c];
    EGrowArray<EEmitterEntry> m_entries;    // 0x6c
};

inline ERenderProps::~ERenderProps()
{
    delete m_camera;
    if (m_texture)
        g_game->m_renderer->ReleaseTexture(m_texture, true);
}

#endif
