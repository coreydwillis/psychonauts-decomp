// Engine classes as far as they are known. Class and member names are made up
// unless the class has RTTI in Psychonauts.exe; the pads keep the members at
// the offsets the original code uses.
#ifndef ENGINE_H
#define ENGINE_H

extern "C" {
#ifdef _MSC_VER
#include <malloc.h>
#ifndef _M_IX86
#include <math.h>
#endif
#else
#include <stdlib.h>
#endif
#include <string.h>
#include "../lua/lua.h"
#include "../lua/lstate.h"
}
#include "portable.h"
#ifdef _MSC_VER
// Placement new without <new>: that header makes VC++ 2008 emit an unused
// "bad allocation" string into every object. Same guard as the CRT header.
#ifndef __PLACEMENT_NEW_INLINE
#define __PLACEMENT_NEW_INLINE
inline void *operator new(size_t, void *where) throw() { return where; }
inline void operator delete(void *, void *) throw() {}
#endif
#else
#include <math.h>
#include <new>
#define __forceinline inline
#endif

class EScriptObject;
class EEntity;

// Node of the engine's doubly linked lists.
struct EListNode {
    EListNode *m_next;              // 0x00
    EListNode *m_prev;              // 0x04
    void *m_data;                   // 0x08
};

// steps node to the next one and returns the one it was on
inline EListNode *ListAdvance(EListNode *&node)
{
    EListNode *cur = node;
    node = node->m_next;
    return cur;
}

inline void *ListNext(EListNode *&node)
{
    EListNode *cur = node;
    node = node->m_next;
    return cur->m_data;
}

inline void *ListData(EListNode *node) { return node->m_data; }


inline float Sqrt(float x)
{
#if defined(_MSC_VER) && defined(_M_IX86)
    __asm {
        fld x
        fsqrt
        fstp x
    }
    return x;
#elif defined(_MSC_VER)
    return sqrtf(x);
#else
    return __builtin_sqrtf(x);
#endif
}

// To the nearest whole number, or the even one of two.
#if defined(_MSC_VER) && defined(_M_IX86)
__forceinline int RoundToInt(float x)
{
    int result;
    __asm {
        fld x
        fistp result
    }
    return result;
}
#else
inline int RoundToInt(float x) { return (int)lrintf(x); }
#endif

inline float Square(float x) { return x * x; }

// clears the sign bit
inline float Abs(float x)
{
    *(unsigned int *)&x &= 0x7fffffff;
    return x;
}

inline bool IsNear(float a, float b, float eps) { return Square(a - b) <= Square(eps); }

static const float g_tinyLength = 1e-5f;     // 0x00703688

// The functions with inline asm (Sqrt) are never inlined, but MSVC still keeps
// stack space for their locals in every caller.
struct Vector3 {
    inline Vector3 Min(const Vector3 &v) const;     // 0x00413250
    inline Vector3 Max(const Vector3 &v) const;     // 0x00413190

    float x, y, z;
    Vector3() {}
    Vector3(float x_, float y_, float z_) { x = x_; y = y_; z = z_; }
    void Zero() { z = 0.0f; y = 0.0f; x = 0.0f; }
    // MSVC does not inline these (they return a temporary built by a
    // constructor), but keeps stack space for their locals in the callers
    Vector3 operator+(const Vector3 &v) const { return Vector3(x + v.x, y + v.y, z + v.z); }
    Vector3 operator-(const Vector3 &v) const { return Vector3(x - v.x, y - v.y, z - v.z); }
    Vector3 operator*(float s) const { return Vector3(x * s, y * s, z * s); }
    Vector3 operator-() const { return Vector3(-x, -y, -z); }
    float Length() const { return Sqrt(x * x + y * y + z * z); }
    float GetLength() const { return Sqrt(x * x + y * y + z * z); } // 0x00413570, a second copy of Length; provisional name
    float Normalize()
    {
        float lenSq = x * x + y * y + z * z;
        if (Square(1e-5f) > lenSq)
            return 0.0f;
        else if (IsNear(lenSq, 1.0f, 1e-5f))
            return 1.0f;
        else {
            float len = Sqrt(lenSq);
            float inv = 1.0f / len;
            x *= inv;
            y *= inv;
            z *= inv;
            return len;
        }
    }
    Vector3 &operator+=(const Vector3 &v);
    Vector3 &operator-=(const Vector3 &v);
    Vector3 &operator*=(float s);
    Vector3 &operator*=(const Vector3 &v) { x *= v.x; y *= v.y; z *= v.z; return *this; }    // 0x00492ce0
    Vector3 ToSpherical() const;            // 0x0042e140, provisional name
    Vector3 EulerToVector() const;
    struct EMatrix ToMatrix() const;
    float GetYaw() const;
    float GetPitch() const;
    // Vectors that are too short give (0, 0, -1).
    Vector3 Normalized() const      // 0x00413410
    {
        float len = Sqrt(x * x + y * y + z * z);
        if (len < g_tinyLength)
            return Vector3(0.0f, 0.0f, -1.0f);
        else {
            float inv = 1.0f / len;
            return Vector3(x * inv, y * inv, z * inv);
        }
    }
    Vector3 Normalized(float *length) const;    // 0x00433b50
    void Set(float x_, float y_, float z_) { x = x_; y = y_; z = z_; }
    Vector3 operator/(float s) const    // 0x0045aaa0
    {
        float inv = 1.0f / s;
        return Vector3(x * inv, y * inv, z * inv);
    }
    Vector3 Scale(const Vector3 &v) const { return Vector3(x * v.x, y * v.y, z * v.z); }    // 0x00413050, provisional name
    Vector3 ToEuler() const;
    void Set(const Vector3 &v)
    {
        x = v.x;
        y = v.y;
        z = v.z;
    }
    Vector3 Cross(const Vector3 &v) const { return Vector3(y * v.z - z * v.y, z * v.x - x * v.z, x * v.y - y * v.x); }
    Vector3 CrossNormalized(const Vector3 &v) const;   // cross product made unit length, with fallbacks for parallel vectors
    float Dot(const Vector3 &v) const;
    float LengthSq() const;
    float SquaredLength() const;    // 0x00413530, a second copy of LengthSq; provisional name
    Vector3 &operator/=(float s)    // 0x00465000
    {
        float inv = 1.0f / s;
        x *= inv;
        y *= inv;
        z *= inv;
        return *this;
    }
    bool operator==(const Vector3 &v) const { return x == v.x && y == v.y && z == v.z; }
    bool operator!=(const Vector3 &v) const { return x != v.x || y != v.y || z != v.z; }
    Vector3 Rotate(const Vector3 &v) const;
    struct EAxisAngle ToAxisAngle() const;
};

inline Vector3 operator*(float s, const Vector3 &v) { return Vector3(s * v.x, s * v.y, s * v.z); }
inline float Dot(const Vector3 &a, const Vector3 &b) { return a.Dot(b); }
inline Vector3 Cross(const Vector3 &a, const Vector3 &b) { return a.Cross(b); }
float DistanceSq(const Vector3 &a, const Vector3 &b);   // provisional name

struct EVector4 {
    EVector4() {}
    float x, y, z, w;
};

// MSVC keeps an out-of-line copy of this one (0x0043bf20 in the mesh code)
inline bool IsNear(const Vector3 &a, const Vector3 &b, float eps)
{
    return IsNear(a.x, b.x, eps) && IsNear(a.y, b.y, eps) && IsNear(a.z, b.z, eps);
}

struct EAABB {
    EAABB Transform(const struct EMatrix &matrix) const;    // 0x0069a980, provisional name
    Vector3 GetCenter() const { return (max + min) * 0.5f; }
    Vector3 GetExtent() const { return (max - min) * 0.5f; }

    Vector3 min;
    Vector3 max;
};

// debug output, compiled out of the release build but its arguments are still evaluated
#define DebugPrintf(...) ((void)(__VA_ARGS__))

struct EZeroVector3 : public Vector3 {
    __forceinline EZeroVector3() { z = 0; y = 0; x = 0; }
};

struct Vector2 {
    float x, y;
    Vector2() {}
    Vector2(float x_, float y_) { x = x_; y = y_; }
    void Set(float x_, float y_) { x = x_; y = y_; }
    Vector2 &operator+=(const Vector2 &v)
    {
        x += v.x;
        y += v.y;
        return *this;
    }
    Vector2 &operator-=(const Vector2 &v)
    {
        x -= v.x;
        y -= v.y;
        return *this;
    }
    Vector2 operator+(const Vector2 &v) const { return Vector2(x + v.x, y + v.y); }
    Vector2 operator-(const Vector2 &v) const { return Vector2(x - v.x, y - v.y); }
    Vector2 operator*(float s) const { return Vector2(x * s, y * s); }
    void operator*=(Vector2 v) { x *= v.x; y *= v.y; }
    Vector2 operator*(Vector2 v) const { return Vector2(x * v.x, y * v.y); }
    float Dot(const Vector2 &v) const { return x * v.x + y * v.y; }
    float Cross(const Vector2 &v) const { return x * v.y - y * v.x; }
    float LengthSq() const { return x * x + y * y; }
    float Length() const { return Sqrt((float)(x * x + y * y)); }   // 0x00557930, the cast keeps it from being inlined
    float Normalize()   // 0x004c6650
    {
        static const float eps = 1e-5f;
        float lenSq = x * x + y * y;
        if (lenSq < Square(eps))
            return 0.0f;
        else if (IsNear(lenSq, 1.0f, eps))
            return 1.0f;
        else {
            float len = Sqrt(lenSq);
            float inv = 1.0f / len;
            x *= inv;
            y *= inv;
            return len;
        }
    }
    Vector2 ClampBarycentric() const;
    Vector2 Max(const Vector2 &v) const;
    Vector2 Min(const Vector2 &v) const;
};

struct Color {
    float r, g, b, a;
    Color() {}
    Color(float r_, float g_, float b_, float a_) { r = r_; g = g_; b = b_; a = a_; }
    void Set(float r_, float g_, float b_, float a_) { r = r_; g = g_; b = b_; a = a_; }
    Color &operator*=(float s);
    Color operator*(const Color &c) const { return Color(r * c.r, g * c.g, b * c.b, a * c.a); }
    Color &operator/=(float s)      // 0x005061a0
    {
        float inv = 1.0f / s;
        r *= inv;
        g *= inv;
        b *= inv;
        a *= inv;
        return *this;
    }
};

inline int Clamp(int x, int lo, int hi)
{
    if (x > hi)
        return hi;
    else if (x < lo)
        return lo;
    else
        return x;
}

inline float Clamp(float x, float lo, float hi)
{
    if (x > hi)
        return hi;
    else if (x < lo)
        return lo;
    else
        return x;
}


// limits a point in triangle coordinates to the triangle
inline Vector2 Vector2::ClampBarycentric() const    // 0x00697db0
{
    return Vector2(Clamp(x, 0.0f, 1.0f), Clamp(y, 0.0f, 1.0f - x));
}

inline float Max(float a, float b) { return a > b ? a : b; }
inline float Min(float a, float b) { return a < b ? a : b; }
inline unsigned int Min(unsigned int a, unsigned int b) { return a < b ? a : b; }
inline unsigned int Max(unsigned int a, unsigned int b) { return a > b ? a : b; }

inline Vector3 Vector3::Min(const Vector3 &v) const // 0x00413250
{
    return Vector3(::Min(x, v.x), ::Min(y, v.y), ::Min(z, v.z));
}

inline Vector3 Vector3::Max(const Vector3 &v) const // 0x00413190
{
    return Vector3(::Max(x, v.x), ::Max(y, v.y), ::Max(z, v.z));
}

#ifdef _MSC_VER
#define ENGINE_ALIGN(n) __declspec(align(n))
#else
#define ENGINE_ALIGN(n) __attribute__((aligned(n)))
#endif

// a Vector3 padded to 16 bytes for the SSE code
struct ENGINE_ALIGN(16) Vector3A : public Vector3 {
};

// set when the CPU has SSE
extern bool g_useSSE;
struct EMatrix;
extern struct EMatrix g_identityMatrix;
void SSETransformPoint(Vector3 *out, const EMatrix *m, const Vector3 *v);

// 16 byte aligned for the SSE code, like D3DXMATRIXA16
struct ENGINE_ALIGN(16) EMatrix {
    EMatrix() {}
    EMatrix(float m00, float m01, float m02, float m03, float m10, float m11, float m12, float m13,
            float m20, float m21, float m22, float m23, float m30, float m31, float m32, float m33)
    {
        m[0][0] = m00; m[0][1] = m01; m[0][2] = m02; m[0][3] = m03;
        m[1][0] = m10; m[1][1] = m11; m[1][2] = m12; m[1][3] = m13;
        m[2][0] = m20; m[2][1] = m21; m[2][2] = m22; m[2][3] = m23;
        m[3][0] = m30; m[3][1] = m31; m[3][2] = m32; m[3][3] = m33;
    }
    void Set(float m00, float m01, float m02, float m03, float m10, float m11, float m12, float m13,
             float m20, float m21, float m22, float m23, float m30, float m31, float m32, float m33)
    {
        m[0][0] = m00; m[0][1] = m01; m[0][2] = m02; m[0][3] = m03;
        m[1][0] = m10; m[1][1] = m11; m[1][2] = m12; m[1][3] = m13;
        m[2][0] = m20; m[2][1] = m21; m[2][2] = m22; m[2][3] = m23;
        m[3][0] = m30; m[3][1] = m31; m[3][2] = m32; m[3][3] = m33;
    }
    enum EIdentity { IDENTITY };
    explicit EMatrix(EIdentity) { *this = g_identityMatrix; }
    EMatrix &operator=(const EMatrix &o)
    {
        memcpy(this, &o, sizeof(EMatrix));
        return *this;
    }
    explicit EMatrix(const struct EQuat &q);
    EMatrix(const struct EQuat &q, const Vector3 &pos);
    explicit EMatrix(const struct EMatrix3 &m); // 0x0060f590
    EMatrix Inverse() const;
    EMatrix RigidInverse() const;           // 0x006927c0, of a matrix that only turns and moves; provisional name
    struct EPlane TransformPlane(const struct EPlane &plane) const;  // 0x00692e80
    EMatrix Conjugate(const EMatrix &b) const;
    EMatrix ConjugateInverse(const EMatrix &b) const;
    struct EAxisAngle ToAxisAngle() const;
    void SetAxisAngle(const struct EAxisAngle &aa);
    void Orthonormalize();
    void RotateBy(const Vector3 &angles);
    struct EVector4 Transform(const struct EVector4 &v) const;
    EMatrix GetRotation() const;
    void GetBillboardAxes(Vector3 *right, Vector3 *up, Vector3 *dir);
    Vector3 ToEuler() const;
    Vector3 TransformPoint(const Vector3 &v) const
    {
        if (g_useSSE) {
            Vector3A out;
            SSETransformPoint(&out, this, &v);
            return out;
        } else {
            return Vector3(v.x * m[0][0] + v.y * m[1][0] + v.z * m[2][0] + m[3][0],
                           v.x * m[0][1] + v.y * m[1][1] + v.z * m[2][1] + m[3][1],
                           v.x * m[0][2] + v.y * m[1][2] + v.z * m[2][2] + m[3][2]);
        }
    }
    Vector3 TransformVector(const Vector3 &v) const // 0x004137f0, rotation only, no translation
    {
        return Vector3(v.x * m[0][0] + v.y * m[1][0] + v.z * m[2][0],
                       v.x * m[0][1] + v.y * m[1][1] + v.z * m[2][1],
                       v.x * m[0][2] + v.y * m[1][2] + v.z * m[2][2]);
    }
    Vector3 &GetTranslation() { return *(Vector3 *)m[3]; }
    void SetTranslation(const Vector3 &v) { m[3][0] = v.x; m[3][1] = v.y; m[3][2] = v.z; }
    Vector3 GetPosition() const { return *(const Vector3 *)m[3]; }
    void SetRotationPart(const EMatrix &rot); // 0x0046ddb0
    void SetAxes(const Vector3 &right, const Vector3 &up, const Vector3 &back);     // 0x0046dd20, provisional name
    void SetOrientation(const Vector3 &dir, const Vector3 &up); // 0x00692c50, provisional name
    EMatrix Transposed() const  // 0x0042e2a0, provisional name
    {
        return EMatrix(m[0][0], m[1][0], m[2][0], m[3][0],
                       m[0][1], m[1][1], m[2][1], m[3][1],
                       m[0][2], m[1][2], m[2][2], m[3][2],
                       m[0][3], m[1][3], m[2][3], m[3][3]);
    }
    EMatrix WithoutTranslation() const  // 0x004bc230, provisional name
    {
        return EMatrix(m[0][0], m[0][1], m[0][2], 0.0f,
                       m[1][0], m[1][1], m[1][2], 0.0f,
                       m[2][0], m[2][1], m[2][2], 0.0f,
                       0.0f, 0.0f, 0.0f, 1.0f);
    }
    EMatrix operator*(const EMatrix &b) const;
    void ScaleAxes(float x, float y, float z);  // 0x0043c020, provisional name
    void Translate(float x, float y, float z);  // 0x0047e110, provisional name
    inline void RotateZ(float angle);
    void ScaleAxes(const Vector3 &scale) { ScaleAxes(scale.x, scale.y, scale.z); }
    bool operator==(const EMatrix &b) const { return memcmp(this, &b, sizeof(EMatrix)) == 0; }

    float m[4][4];
};

EMatrix RotationZMatrix(float angle);       // 0x00692220

inline void EMatrix::RotateZ(float angle)
{
    if (angle != 0.0)
        *this = *this * RotationZMatrix(angle);
}

// Turns around the axes in degrees. Provisional name.
struct EEulerAngles : Vector3 {
    explicit EEulerAngles(const Vector3 &v) { x = v.x; y = v.y; z = v.z; }
};

struct EAxisAngle {
    EAxisAngle() {}
    EAxisAngle(float x, float y, float z, float an) { axis.x = x; axis.y = y; axis.z = z; angle = an; }
    EAxisAngle(const Vector3 &a, float an)
    {
        axis.x = a.x;
        axis.y = a.y;
        axis.z = a.z;
        angle = an;
    }

    EAxisAngle &operator=(const struct EQuat &q);
    EEulerAngles ToEuler() const;

    Vector3 axis;
    float angle;
};

struct EQuat {
    EQuat() {}
    EQuat(float x_, float y_, float z_, float w_) { x = x_; y = y_; z = z_; w = w_; }
    EQuat(const Vector3 &v, float w_) { x = v.x; y = v.y; z = v.z; w = w_; }
    explicit EQuat(const EAxisAngle &aa) { SetAxisAngle(aa); }
    void Set(float x_, float y_, float z_, float w_) { x = x_; y = y_; z = z_; w = w_; }
    EQuat(const EMatrix &m);
    explicit EQuat(const Vector3 &euler) { SetEuler(euler); }
    EQuat(const EQuat &q)
    {
        x = q.x;
        y = q.y;
        z = q.z;
        w = q.w;
    }
    EQuat &operator=(const EQuat &q)
    {
        x = q.x;
        y = q.y;
        z = q.z;
        w = q.w;
        return *this;
    }
    float Dot(const EQuat &q) const { return x * q.x + y * q.y + z * q.z + w * q.w; }  // 0x004944c0
    float LengthSq() const { return x * x + y * y + z * z + w * w; }                    // 0x00494660
    float Length() const { return Sqrt(LengthSq()); }
    inline float Normalize();           // 0x00494510
    EQuat Conjugate() const { return EQuat(-x, -y, -z, w); }                            // 0x00445b80
    void SetEuler(const Vector3 &angles);           // 0x0069f400
    void SetRotationVector(const Vector3 &v);       // 0x0069f590, provisional name
    void SetAxisAngle(const EAxisAngle &aa);
    EQuat operator+(const EQuat &q) const { return EQuat(x + q.x, y + q.y, z + q.z, w + q.w); }    // 0x006a0290
    EQuat operator-(const EQuat &q) const { return EQuat(x - q.x, y - q.y, z - q.z, w - q.w); }    // 0x004e5470
    EQuat operator*(const EQuat &q) const;
    Vector3 operator*(const Vector3 &v) const // 0x004942e0
    {
        const EQuat &q = *this;
        EQuat p(v.x * q.w - v.y * q.z + v.z * q.y,
                v.x * q.z + v.y * q.w - v.z * q.x,
                -v.x * q.y + v.y * q.x + v.z * q.w,
                v.x * q.x + v.y * q.y + v.z * q.z);
        return Vector3(q.w * p.x + q.x * p.w + q.y * p.z - q.z * p.y,
                       q.w * p.y - q.x * p.z + q.y * p.w + q.z * p.x,
                       q.w * p.z + q.x * p.y - q.y * p.x + q.z * p.w);
    }
    EQuat operator*(float s) const { return EQuat(x * s, y * s, z * s, w * s); }
    EQuat operator/(float s) const { return EQuat(x / s, y / s, z / s, w / s); }        // 0x004d5020
    EQuat Slerp(const EQuat &to, float t, bool shortest) const;     // 0x0069f7d0
    EQuat Lerp(const EQuat &to, float t) const;     // 0x006a0300
    EQuat Exp() const;                              // 0x0069f9b0
    EQuat Log() const;                              // 0x0069fae0
    EQuat WithUp(const Vector3 &up) const;          // 0x0069fbf0, provisional name
    EEulerAngles ToEuler() const;            // 0x0069f530
    EAxisAngle ToAxisAngle() const;     // 0x0069f6e0
    void SetMatrix(const EMatrix &m);   // 0x0069f380, provisional name
    EMatrix ToMatrix() const;           // 0x0069f3b0, provisional name
    float x, y, z, w;
};

extern EQuat g_identityQuat;            // 0x00795318

// The length before the change comes back, or 0 if it was too short.
inline float EQuat::Normalize() // 0x00494510
{
    static const float epsilon = 1e-5f;
    float len = Length();
    if (len < epsilon) {
        *this = g_identityQuat;
        return 0.0f;
    }
    if (!IsNear(len, 1.0f, epsilon)) {
        float inv = 1.0f / len;
        x = x * inv;
        y = y * inv;
        z = z * inv;
        w = w * inv;
    }
    w = Clamp(w, -1.0f, 1.0f);
    return len;
}

extern Vector3 g_zeroVector;
extern Vector3 g_upVector;
EMatrix EulerToMatrix(const Vector3 &angles);
EMatrix TranslationMatrix(const Vector3 &pos);
EQuat QuatFromVectors(const Vector3 &from, const Vector3 &to);
Vector3 GetRandomVector(float maxCos, float minCos, float random0, float random1);

// growable array, the first two words are bit fields
inline void *MemAlloc(int size, int category)
{
#ifdef _MSC_VER
    void *p = _aligned_malloc(size, 16);
    return p;
#else
    void *p = 0;
    if (size > 0 && posix_memalign(&p, 16, (size_t)size) != 0)
        return 0;
    return p;
#endif
}

// Untyped storage of the pools: allocated in bytes with a memory category, freed
// without running destructors.
struct EMemStorage {
#ifdef _MSC_VER
    void *operator new[](size_t size, int category) { return _aligned_malloc(size, 16); }
    void operator delete[](void *block) { _aligned_free(block); }
#else
    void *operator new[](size_t size, int category) { return MemAlloc((int)size, category); }
    void operator delete[](void *block) { free(block); }
#endif
    void operator delete[](void *block, int) { operator delete[](block); }
    char m_byte;
};

inline void MemFree(void *block)
{
    void *mem = block;
#ifdef _MSC_VER
    _aligned_free(mem);
#else
    free(mem);
#endif
}

class EArrayBase {
public:
    EArrayBase() {}
    EArrayBase(int category, bool flag)     // 0x0042b7d0
    {
        m_category = category;
        m_count = 0;
        m_flag = flag;
        m_capacity = 0;
    }
    // not inlined by MSVC either, but its locals take stack space in the callers
    void Reserve(int elemSize, int count)
    {
        int size = elemSize == 0 ? -1 : m_capacity * elemSize;
        void *newMem = count ? (void *)new (m_category) EMemStorage[elemSize * count] : 0;
        void *oldData = m_data;
        if (m_count > (unsigned int)count)
            m_count = count;
        if (m_count)
            memcpy(newMem, oldData, m_count * elemSize);
        delete[] (EMemStorage *)oldData;
        m_capacity = count;
        m_data = newMem;
    }

    // 0x00408bc0: grows by 3/8 + 16 unless exact; returns the first new index.
    unsigned int AddRaw(int elemSize, int count, bool exact)
    {
        unsigned int newSize = m_count + count;
        if (newSize > m_capacity)
            Reserve(elemSize, newSize + (exact ? 0 : newSize * 3 / 8 + 16));
        unsigned int oldSize = m_count;
        m_count = newSize;
        return oldSize;
    }

    // 0x0040ad50: gives memory back when less than half of it is in use.
    void Shrink(int elemSize)
    {
        if (!m_count || m_capacity - m_count > (m_count * 3 / 8 + 16) * 2) {
            if (m_count == m_capacity)
                return;
            Reserve(elemSize, m_count);
        }
    }

    // 0x0040acc0: the elements behind the gap move up and keep their order.
    void RemoveOrderedRaw(int elemSize, int index, int count)
    {
        char *data = (char *)m_data;
        memmove(data + elemSize * index, data + (index + count) * elemSize, (m_count - (index + count)) * elemSize);
        m_count = m_count - count;
        Shrink(elemSize);
    }

    // 0x0040ac00: the last elements fill the gap when there are enough of them.
    void RemoveRaw(int elemSize, int index, int count)
    {
        if (m_count - (index + count) < (unsigned int)count) {
            RemoveOrderedRaw(elemSize, index, count);
            return;
        }
        char *data = (char *)m_data;
        memmove(data + elemSize * index, (m_count - count) * elemSize + data, elemSize * count);
        m_count = m_count - count;
        Shrink(elemSize);
    }

    unsigned int GetCount() { return m_count; }

    unsigned int m_category : 5;
    unsigned int m_count : 27;
    unsigned int m_flag : 1;
    unsigned int m_capacity : 31;
    void *m_data;
};

// Exchanges the contents of two arrays.
inline void SwapArrays(EArrayBase *a, EArrayBase *b) // 0x0041f450
{
    void *data = a->m_data;
    a->m_data = b->m_data;
    b->m_data = data;
    int value = a->m_category;
    a->m_category = b->m_category;
    b->m_category = value;
    bool flag = a->m_flag;
    a->m_flag = b->m_flag;
    b->m_flag = flag;
    value = a->m_count;
    a->m_count = b->m_count;
    b->m_count = value;
    int capacity = a->m_capacity;
    a->m_capacity = b->m_capacity;
    b->m_capacity = capacity;
}

// The Steam build retains the element loop for class and pointer arrays.
template <class T> struct ArrayClearUsesElementLoop {
    enum { value = __is_class(T) };
};

template <class T> struct ArrayClearUsesElementLoop<T *> {
    enum { value = true };
};

template <class T> class TArray : public EArrayBase {
public:
    TArray(int category = 0x1a, bool flag = false) : EArrayBase(category, flag) { m_data = 0; }
    ~TArray() { Clear(); Reserve(0, 0); }
    void Clear()
    {
        if (ArrayClearUsesElementLoop<T>::value) {
            for (unsigned int i = 0; i < m_count; i++)
                GetData()[i].~T();
        }
        Reserve(sizeof(T), 0);
    }
    // 0x0040bb50 for TArray<char>: grows by 3/8 + 16 unless exact.
    void SetCount(unsigned int count, bool exact)
    {
        if (!ArrayClearUsesElementLoop<T>::value) {
            if (exact || count > m_capacity)
                Reserve(sizeof(T), count + (exact ? 0 : count * 3 / 8 + 16));
            m_count = count;
        } else if (count > m_count) {
            if (exact || count > m_capacity)
                Reserve(sizeof(T), count + (exact ? 0 : count * 3 / 8 + 16));
            for (unsigned int i = m_count; i < count; i++)
                new (&((T *)m_data)[i]) T;
            m_count = count;
        } else if (count < m_count) {
            for (unsigned int j = count; j < m_count; j++)
                ;
            m_count = count;
            if (exact)
                Reserve(sizeof(T), count);
        }
    }
    unsigned int GetCapacity() { return m_capacity; }
    void MakeRoom(unsigned int capacity)
    {
        if (m_capacity < capacity)
            Reserve(sizeof(T), capacity);
    }
    // Gives back the memory that is not in use.
    void Trim()
    {
        if (m_count == m_capacity)
            return;
        Reserve(sizeof(T), m_count);
    }
    T *GetData() { return (T *)m_data; }
    T &operator[](int i) { return ((T *)m_data)[i]; }
    __forceinline int Add(const T &value)
    {
        int index = AddRaw(sizeof(T), 1, false);
        new (&((T *)m_data)[index]) T(value);
        return index;
    }
    // The same as Add, but the compiler decides whether to inline it.
    int Append(const T &value)
    {
        int index = AddRaw(sizeof(T), 1, false);
        new (&((T *)m_data)[index]) T(value);
        return index;
    }
    // Adds an element that is made from something else.
    template <class U> int AddFrom(U value)
    {
        int index = AddRaw(sizeof(T), 1, false);
        new (&((T *)m_data)[index]) T(value);
        return index;
    }
    // A step of its own: the inliner stops here, which shows in the stack size of the callers.
    int AddEmpty() { return AddRaw(sizeof(T), 1, false); }
    // Adds an element with its default value.
    __forceinline int AddNew()
    {
        int index = AddEmpty();
        if (ArrayClearUsesElementLoop<T>::value) {
            for (int i = index; i < index + 1; i++)
                new (&((T *)m_data)[i]) T;
        }
        return index;
    }
    int AddCount(int count, bool exact)
    {
        int index = AddRaw(sizeof(T), count, exact);
        if (ArrayClearUsesElementLoop<T>::value) {
            for (int i = index; i < index + count; i++)
                new (&((T *)m_data)[i]) T;
        }
        return index;
    }
#ifdef _M_IX86
    int InsertRaw(int elemSize, int index, int count); // 0x00649830
    int InsertCount(int pos, int count)
    {
        int index = InsertRaw(sizeof(T), pos, count);
        if (ArrayClearUsesElementLoop<T>::value) {
            for (int i = index; i < index + count; i++)
                new (&((T *)m_data)[i]) T;
        }
        return index;
    }
#endif
    bool IsValid(unsigned int i) { return i < m_count; }
    // The order of the other elements can change.
    void Remove(int index, int count)
    {
        if (ArrayClearUsesElementLoop<T>::value) {
            for (int i = index; i < index + count; i++)
                ((T *)m_data)[i].~T();
        }
        RemoveRaw(sizeof(T), index, count);
    }
};

// Makes a new element at the end of an array.
template <class T> void *operator new(size_t size, TArray<T> &array, int *index) // 0x00418ea0
{
    int added = array.AddRaw(sizeof(T), 1, false);
    if (index)
        *index = added;
    return &array[added];
}

// Goes through the elements of an array.
template <class T> class TArrayIterator {
public:
    TArrayIterator(TArray<T> &array) : m_array(array), m_index(0) {}
    bool IsValid() { return m_array.IsValid(m_index); }
    void Next() { m_index++; }
    T &Get() { return m_array[m_index]; }
    void Remove() { m_array.Remove(m_index, 1); }
    // The same as Remove. The game has two copies of it; this one is only used right before a loop ends.
    void RemoveLast() { m_array.Remove(m_index, 1); }
    void Previous() { m_index--; }

    TArray<T> &m_array;             // 0x00
    int m_index;                    // 0x04
};


// Explicit destructor calls on pool elements go through a deleting destructor, so
// every element class with a destructor carries this operator.
#ifdef _MSC_VER
#define POOL_ELEMENT_NEW void *operator new(size_t size) { return _aligned_malloc(size, 16); }
#define POOL_ELEMENT_DELETE void operator delete(void *block) { _aligned_free(block); }
#else
#define POOL_ELEMENT_NEW void *operator new(size_t size) { return malloc(size); }
#define POOL_ELEMENT_DELETE void operator delete(void *block) { free(block); }
#endif

// Pool of elements that are found by an id (DFUtil/DataArray.inl). The id of
// a free element is 0.
template <class T>
class EDataArray {
public:
    EDataArray(const char *name, int capacity, int flags, int category);
    POOL_ELEMENT_NEW
    POOL_ELEMENT_DELETE
    ~EDataArray() { Dispose(); }
    unsigned int ElementNew();
    T *ElementGet(unsigned int id);
    T *ElementTryToGet(unsigned int id);
    void ElementDeleteByID(unsigned int id);
    bool ElementIsUsed(const T *element) { return element->m_dataId != 0; }

    void ElementDelete(T *element);
    void ElementDeleteAll();
    void Dispose();
    void SortIds(unsigned int *ids, int count, bool (*inOrder)(T *, T *));
    bool SetCapacity(int capacity, bool force);
    void ResetCapacity(bool force);

    enum { FIRST_KEY = -0x8000 };
    enum { CAN_GROW = 1 };          // bit of m_flags
    static unsigned int MakeId(int index, int key) { return (key << 16) | (index & 0xffff); }

    char m_name[0xc];               // 0x00
    int m_capacity;                 // 0x0c
    int m_count;                    // 0x10
    int m_lastIndex;                // 0x14
    T *m_data;                      // 0x18
    int m_initialCapacity;          // 0x1c
    int m_firstFree;                // 0x20
    int m_nextKey;                  // 0x24
    int m_category;                 // 0x28, memory category
    int m_flags;                    // 0x2c
};

// the low 16 bits of an id are the element index
template <class T> T *EDataArray<T>::ElementTryToGet(unsigned int id)
{
    if (id) {
        unsigned int index = id & 0xffff;
        T *entry = &m_data[index];
        if (entry->m_dataId == id)
            return entry;
    }
    return 0;
}

template <class T> T *EDataArray<T>::ElementGet(unsigned int id)
{
    T *element = ElementTryToGet(id);
    return element;
}

template <class T> void EDataArray<T>::ElementDeleteByID(unsigned int id)
{
    T *element = ElementTryToGet(id);
    if (element)
        ElementDelete(element);
}

template <class T> EDataArray<T>::EDataArray(const char *name, int capacity, int flags, int category)
{
    m_data = (T *)new (category) EMemStorage[capacity * sizeof(T)];
    strncpy(m_name, name, sizeof(m_name));
    m_name[sizeof(m_name) - 1] = 0;
    m_initialCapacity = capacity;
    m_capacity = capacity;
    m_category = category;
    m_flags = flags;
    for (int i = 0; i < capacity; i++)
        m_data[i].m_dataId = 0;
    m_lastIndex = -1;
    m_count = 0;
    m_firstFree = 0;
    m_nextKey = FIRST_KEY;
}

// Frees every element and the storage.
template <class T> void EDataArray<T>::Dispose()
{
    if (m_data) {
        int i = 0;
        for (T *element = &m_data[i]; i <= m_lastIndex; i++, element++) {
            if (ElementIsUsed(element))
                element->~T();
        }
        delete[] (EMemStorage *)m_data;
        m_data = 0;
    }
}

// Returns the id of a new element, or 0 if the pool is full and may not grow.
template <class T> unsigned int EDataArray<T>::ElementNew()
{
    int i;
    T *entry;
    if (m_count == m_capacity && (m_flags & CAN_GROW)) {
        T *newData;
        int newMax = m_capacity * 2;
        newData = (T *)new (m_category) EMemStorage[newMax * sizeof(T)];
        if (newData) {
            memcpy(newData, m_data, m_capacity * sizeof(T));
            delete[] (EMemStorage *)m_data;
            m_data = newData;
            for (int j = m_capacity; j < newMax; j++)
                m_data[j].m_dataId = 0;
            m_capacity = newMax;
        }
    }
    i = m_firstFree;
    for (entry = &m_data[i]; i < m_capacity; i++, entry++) {
        if (ElementIsUsed(entry))
            continue;
        new (entry) T;
        entry->m_dataId = MakeId(i, m_nextKey++);
        if (m_nextKey == 0)
            m_nextKey = FIRST_KEY;
        m_count++;
        m_firstFree = i + 1;
        if (m_lastIndex < i)
            m_lastIndex = i;
        return entry->m_dataId;
    }
    return 0;
}

// OB-001 in docs/original-bugs.md: the original clears the id before it reads the
// index back from it, so index is always 0 here. Kept to match the game's code.
template <class T> void EDataArray<T>::ElementDelete(T *element)
{
    element->m_dataId = 0;
    element->~T();
    int index = element->m_dataId & 0xffff;
    if (index < m_firstFree)
        m_firstFree = index;
    if (index == m_lastIndex) {
        do {
            element--;
            m_lastIndex--;
        } while (m_lastIndex >= 0 && !ElementIsUsed(element));
    }
    m_count--;
}

template <class T> void EDataArray<T>::ElementDeleteAll()
{
    int i = 0;
    for (T *element = &m_data[i]; i <= m_lastIndex; i++, element++) {
        if (ElementIsUsed(element)) {
            element->m_dataId = 0;
            element->~T();
        }
    }
    m_lastIndex = -1;
    m_count = 0;
    m_firstFree = 0;
    m_nextKey = FIRST_KEY;
}

// Shell sort of a list of ids; inOrder tells whether its first argument may stay in front.
template <class T> void EDataArray<T>::SortIds(unsigned int *ids, int count, bool (*inOrder)(T *, T *))
{
    int gap;
    if (count < 14)
        gap = 1;
    else if (count > 29524)
        gap = 3280;
    else {
        gap = 1;
        while (gap < count)
            gap = gap * 3 + 1;
        gap /= 3;
        gap /= 3;
    }
    while (gap > 0) {
        for (int i = gap; i < count; i++) {
            unsigned int key = ids[i];
            T *element = ElementGet(key);
            int j = 0;
            for (j = i - gap; j >= 0; j -= gap) {
                T *other = ElementGet(ids[j]);
                if (!inOrder(other, element))
                    break;
                ids[j + gap] = ids[j];
            }
            ids[j + gap] = key;
        }
        gap /= 3;
    }
}

// Reallocates to the given capacity, or to the used part if it is not positive.
// Does nothing for a pool of fixed size unless forced.
template <class T> bool EDataArray<T>::SetCapacity(int capacity, bool force)
{
    if (m_capacity == capacity || (!force && !(m_flags & CAN_GROW)))
        return true;
    m_lastIndex = -1;
    int i = 0;
    for (T *element = &m_data[i]; i < m_capacity; i++, element++) {
        if (ElementIsUsed(element))
            m_lastIndex = i;
    }
    if (capacity <= 0) {
        if (m_lastIndex == -1)
            capacity = 1;
        else
            capacity = m_lastIndex + 1;
    }
    if (m_lastIndex >= capacity)
        return false;
    T *newData = (T *)new (m_category) EMemStorage[capacity * sizeof(T)];
    if (newData) {
        memcpy(newData, m_data, (m_lastIndex + 1) * sizeof(T));
        delete[] (EMemStorage *)m_data;
        m_data = newData;
        for (int j = m_lastIndex + 1; j < capacity; j++)
            m_data[j].m_dataId = 0;
        m_capacity = capacity;
    }
    return true;
}

template <class T> void EDataArray<T>::ResetCapacity(bool force)
{
    SetCapacity(m_initialCapacity, force);
}

// Pool headers and list names are provisional; offsets come from native calls.
struct ResourceListPool {
    ResourceListPool *m_next;
    char opaque4[4];
    void Release();
};


struct ResourceListNode {
    ResourceListNode *m_prev;
    ResourceListNode *m_next;
    void *m_data;
};

class ResourceList {
public:
    void AppendList(const ResourceList *source);
    void PrependList(const ResourceList *source);
    void RefillNodes();
    ResourceListNode *InsertBefore(ResourceListNode *position, void *data);
    void RemoveNode(ResourceListNode *position);
    void *PopFront();
    ResourceListNode *GetFromBack(unsigned int index);
    void ReleaseNode(ResourceListNode *node);
    void Clear();
    ResourceListNode *AllocateNode(ResourceListNode *next, ResourceListNode *prev);
    ResourceListNode *PushBack(void *data);
    ResourceListNode *PushFront(void *data);
    void *PopBack();
    ResourceListNode *InsertAfter(ResourceListNode *position, void *data);
    ResourceListNode *FindFromBack(void *data, ResourceListNode *start);
#ifdef _M_IX86
    int FindNodeIndex(ResourceListNode *node); // 0x006a56d0
    void BubbleSort(int (*cmp)(void *, void *)); // 0x006a5720
#endif
    bool IsEmpty() { return m_count == 0; }

    unsigned int m_count;
    ResourceListPool *m_pool;      // +0x04
    unsigned int m_growth;         // +0x08
    ResourceListNode *m_free;      // +0x0c
    ResourceListNode *m_last;       // +0x10
    ResourceListNode *m_first;      // +0x14
};

// A list that releases its nodes when it goes away.
class ContextListBase {
public:
    ContextListBase(int mode);
    ~ContextListBase();
    void Clear();
    void *PushFront(void *data);    // 0x006a5300, ResourceList::PushFront
    unsigned int m_count;
    void *m_pool;
    unsigned int m_growth;
    void *m_cursor;
    void *m_last;
    void *m_first;
};

// A position in a list and the list it belongs to.
struct ListCursor {
    ListCursor(ResourceListNode *&position, ContextListBase &list) : m_position(position), m_list(list) {}

    ResourceListNode *&m_position;  // 0x00
    ContextListBase &m_list;        // 0x04
};

template <class T> class TList : public ContextListBase {
public:
    TList() : ContextListBase(1) {}
    ResourceListNode *GetFirst() { return (ResourceListNode *)m_first; }
    ResourceListNode *GetLast() { return (ResourceListNode *)m_last; }
    ResourceListNode *Begin(bool forward) { return !forward ? GetLast() : GetFirst(); }
    bool IsValid(ResourceListNode *position) { return position != 0; }
    T *Get(ResourceListNode *position) { return (T *)position->m_data; }
    // Both return the node they leave.
    ResourceListNode *StepForward(ResourceListNode *&position)
    {
        ListCursor cursor(position, *this);
        ResourceListNode *previous = cursor.m_position;
        cursor.m_position = cursor.m_position->m_next;
        return previous;
    }
    ResourceListNode *StepBack(ResourceListNode *&position)
    {
        ListCursor cursor(position, *this);
        ResourceListNode *previous = cursor.m_position;
        cursor.m_position = cursor.m_position->m_prev;
        return previous;
    }
    void PushFront(T *item) { ((ResourceList *)this)->PushFront(item); }
    // The item at the position, which moves on to the one before it.
    static T *Next(ResourceListNode *&position)
    {
        ResourceListNode *node = position;
        position = position->m_prev;
        return (T *)node->m_data;
    }
};

struct EBitSet {
    void Set(int bit)
    {
        int index = bit >> 5;
        unsigned int mask = 1 << (bit & 31);
        m_bits[index] |= mask;
    }
    void Clear(int bit)
    {
        int index = bit >> 5;
        unsigned int mask = 1 << (bit & 31);
        m_bits[index] &= ~mask;
    }
    bool Test(int bit)
    {
        int index = bit >> 5;
        unsigned int mask = 1 << (bit & 31);
        return (m_bits[index] & mask) != 0;
    }
    unsigned int m_bits[1];
};

char *StrDup(const char *s, int category);
// frees what StrDup returned
inline void StrFree(char *s)
{
#ifdef _MSC_VER
    _aligned_free(s);
#else
    free(s);
#endif
}
void StrToLower(char *s);

// m_10 of every entity, RTTI EPhysics and subclasses
// what the collision code found under an entity
struct ESurfaceInfo {
    unsigned int m_bits : 24;
    unsigned int m_material : 4;
    unsigned int m_number : 4;
};

struct ECollideSphere {
    ECollideSphere *FromBox(const struct EAABB &box); // 0x0042e790, provisional name

    Vector3 m_center;
    float m_radius;
};

// What an entity's physics is attached to, and where.
struct EPhysicsAttachment : public EMatrix {
    POOL_ELEMENT_DELETE

    EMatrix GetInverse();           // 0x0046f860, provisional name
    void UpdateBone();              // 0x0046fa20

    class EPhysics *m_parent;       // 0x40
    struct EBone *m_bone;           // 0x44, of the parent, or null; provisional name
    unsigned short m_boneIndex;     // 0x48
};

class EPhysics {
public:
    EPhysics(EEntity *entity);                              // 0x00466120
    virtual ~EPhysics();                                    // 0x00
    virtual void SetSleeping(bool sleeping);                // 0x04, 0x00466cf0, provisional name
    virtual void OnDomainChange(class EDomain *from, class EDomain *to);    // 0x08, provisional name
    virtual void OnDelete();                                // 0x0c, provisional name
    virtual void Update();                                  // 0x10, provisional name
    virtual void SetMass(float mass);                       // 0x14
    virtual void UpdateCollision();                         // 0x18, provisional name
    virtual void ProcessFrame(float secs);                  // 0x1c, 0x00467f70
    virtual unsigned int Move(EMatrix &matrix, float secs); // 0x20, 0x00468100
    virtual bool Collide_Internal(const EMatrix &from, EMatrix &to, bool flag); // 0x24, 0x004689b0
    virtual void Simulate(float ms);                        // 0x28, 0x004690f0, provisional name
    POOL_ELEMENT_NEW
    POOL_ELEMENT_DELETE

    void TakeOver(EPhysics *other);                         // 0x00466590, provisional name
    void SetGround(EPhysics *ground, bool quiet);           // 0x00466850, provisional name
    class EMeshEntity *GetOwnerME() const;                  // 0x00466d10
    EPhysics *GetParent() { return m_localMatrix ? m_localMatrix->m_parent : 0; }
    EEntity *GetEntity() { return m_entity; }
    EPhysics *GetGround() { return m_ground; }
    EEntity *GetGroundEntity() { return m_ground ? m_ground->GetEntity() : 0; }
    void GetNavInfo(unsigned int &zone, unsigned int &cell) { zone = m_navInfo.m_zone; cell = m_navInfo.m_cell; }
    unsigned int GetPhysFlags() { return m_physFlags; }
    EEntity *GetIgnoreEntity() { return m_ignoreEntity; }
    bool TestPhysFlag(unsigned int flag) { return (flag & m_physFlags) != 0; }
    struct ETriCache *GetTriCache(bool create);    // 0x00466a40
    unsigned int GetSurfaceFlags() { return *(unsigned int *)&m_surface; }
    void SetCollideMode(int type);
    struct EAABB *GetBox(struct EAABB *box, const EMatrix *matrix);  // 0x00467520, provisional name
    void DetachFromParent();        // 0x00466f10, provisional name
    ESurfaceInfo GetSurface() { return m_surface; }
    int GetNumSpheres() { return m_numSpheres; }
    struct ESphere GetWorldSphere(int i);       // 0x0046a200, provisional name
    struct EScene *GetScene() { return m_scene; }
    ECollideSphere &GetCollideSphere(int i) { return m_spheres[i]; }
    int GetNumCollideSpheres() { return m_numSpheres; }
    EEntity *GetTouching(int i) { return m_touching[i].m_entity; }
    void SetNavGroup(unsigned int group);
    int GetMode();
    void SetMode(int mode, bool on);
    void SetModeOn(int mode);       // 0x0046b9e0, provisional name
    void SetModeOff(int mode);      // 0x0046b8d0, provisional name
    void UpdateLater();             // provisional name
    void MoveByDelta(const Vector3 &delta, int unknown);    // 0x004671b0, provisional name
    void SetIgnoreEntity(EEntity *entity, float secs) { m_ignoreEntity = entity; m_ignoreTime = secs; }
    void SetCollideSpheres(const ECollideSphere *spheres, int count);   // 0x0046b6b0, provisional name
    void UpdateMode1();             // 0x0046bb80, provisional name
    void MoveWithModes(float ms);   // 0x00467950, provisional name
    void Shutdown();                // 0x00467320
    void AddEffectiveAnimationVelocity();                   // 0x00467350
    void SendMessage_BiDir(EEntity *other, const char *msg, const Vector3 *normal); // 0x004673d0
    void SendMessage_BiDir(EEntity *other, const char *msg1, const char *msg2, const Vector3 *normal); // 0x00467400
    bool IsAttachedToJoint() const; // 0x00467910
    unsigned int Move_GenericAir(EMatrix &matrix, float secs);      // 0x004682e0
    void SaveRelAnimVel(const Vector3 &vel);                // 0x00468400
    unsigned int Move_Animation(EMatrix &matrix, float secs, bool saveVel, bool keepRelVel); // 0x00468470
    unsigned int Move_External(EMatrix &matrix, float secs);        // 0x00468610
    unsigned int Move_GenericGround(EMatrix &matrix, float secs);   // 0x00468660
    void Collide(const EMatrix &from, EMatrix &to, bool flag);      // 0x00468790
    void Collide_UnsetFlags();      // 0x0046a320
    void Collide_UnsetAttachFlags(); // 0x0046a730
    bool SafeSetNumCollideSpheres(int count); // 0x0046b5e0
    bool PointCheck(const EMatrix &m, Vector3 *outNormal, float *outPenetration); // 0x0046cae0
    bool CanPush(EPhysics *other);  // 0x0046d430
    void onPushed(EPhysics *pusher, const Vector3 &dir, float dist); // 0x0046d4d0
    const Vector3 &GetUltimateGravityDir(); // 0x0046d610
    void ResetNavInfo(bool resetMask); // 0x0046de70
    bool SRT_MoveAttachments(const EMatrix &m, unsigned int flags, bool flag); // 0x0046ea80
    void onMeshChange();            // 0x0046f650
    void onEnterCanoe(bool enter);  // 0x004702c0
    void DetachChildren();          // 0x00466db0, provisional name
    void End_ProcessTouch();        // 0x00469110
    void GetNavCell(unsigned int &zone, unsigned int &cell) { zone = m_navInfo.m_zone; cell = m_navInfo.m_cell; }
    void GetPrevNavCell(unsigned int &zone, unsigned int &cell) { zone = m_prevNavInfo.m_zone; cell = m_prevNavInfo.m_cell; }
    Vector3 &GetPosition() { return *(Vector3 *)m_matrix.m[3]; }
    bool HasFlag(unsigned int flag) { return (flag & m_physFlags) != 0; }
    unsigned int *GetFlagWords() { return m_flags.m_bits; }
    bool GetStateFlag(int bit)
    {
        int index = bit >> 5;
        unsigned int mask = 1 << (bit & 31);
        bool b = (m_flags.m_bits[index] & mask) != 0;
        return b;
    }
    bool IsPhysFlagSet(unsigned int flag) { return !!(flag & m_physFlags); }
    Vector3 &GetVelocity() { return m_velocity; }
    Vector3 GetRelVelocity() const { return m_velocity; }
    Vector3 &GetAnimVelocity() { return m_animVelocity; }
    Vector3 GetTotalVelocity() { return m_velocity + m_animVelocity; }
    const EMatrix &GetMatrix() { return m_matrix; }
    EMatrix &GetLocalMatrix() { return m_localMatrix ? *m_localMatrix : m_matrix; }
    void ResetSplineDelta();
    void SetPosition(const Vector3 &pos, bool teleport);
    bool MoveTo(const Vector3 &pos, unsigned short mode, bool flags);
    // The result is a place in the world: pos, or one near it when something is in the way.
    bool FindFreePlace(Vector3 *place, const Vector3 &pos, unsigned short mode, bool flags, int unknown);  // 0x0046c760, provisional name
    EMatrix MakeRotation(const Vector3 &a, const Vector3 &b, const Vector3 &c); // 0x00467090, provisional name
    void ApplyMove(const Vector3 &pos, bool teleport);      // 0x0046f1b0, provisional name
    void SetAbsRotation(const Vector3 &fwd, const Vector3 &up, const Vector3 &right, bool teleport); // 0x0046f2d0
    void ApplyRotation(const EMatrix &rot, bool teleport);  // 0x0046f400, provisional name
    void MoveToPosition(const Vector3 &pos, bool teleport);
    void SetAbsPosition(const Vector3 &pos, bool collide);
    void SetRotation(const EMatrix &rot, int flags);
    void SetLocalRotation(const EMatrix &rot, bool teleport);
    void SetMatrix(const EMatrix &m, int flags);
    void ApplyTransform(const EMatrix &m, unsigned int flags, int unknown); // 0x0046eb20
    Vector3 MoveBy(const Vector3 &delta)
    {
        Vector3 pos = GetLocalMatrix().GetTranslation();
        SetPosition(pos + delta, false);
        return GetLocalMatrix().GetTranslation();
    }

    // the matrix is aligned, so the members start at 0x10
    EMatrix m_matrix;               // 0x10
    EEntity *m_entity;                  // 0x50
    unsigned int m_physFlags;           // 0x54
    struct EScene *m_scene;             // 0x58
    EPhysics *m_ground;                 // 0x5c, what this stands on
    EPhysics *m_nextOnGround;           // 0x60
    EPhysics *m_firstOnGround;          // 0x64, what stands on this
    Vector3 m_velocity;                 // 0x68
    Vector3 m_animVelocity;             // 0x74
    Vector3 m_splineDelta;              // 0x80
    struct ENavInfo {
        unsigned int m_zone : 8;
        unsigned int m_cell : 16;
        unsigned int m_mask : 8;
    };
    ENavInfo m_navInfo;                 // 0x8c
    ENavInfo m_prevNavInfo;             // 0x90
    EBitSet m_flags;                // 0x94
    char pad98[0x9c - 0x98];
    ESurfaceInfo m_surface;         // 0x9c
    EEntity *m_a0;                      // 0xa0
    unsigned int m_numTouching : 2;     // 0xa4 bits 0-1
    unsigned int m_a4_2 : 1;
    unsigned int m_a4_3 : 1;
    unsigned int m_a4_4 : 1;
    unsigned int m_navGroup : 3;        // 0xa4 bits 5-7
    unsigned int m_a4High : 24;
    struct Touch {
        EEntity *m_entity;
    };
    Touch m_touching[2];                // 0xa8
    struct ETouchNode *m_pendingTouches; // 0xb0, provisional name
    int m_b4;                           // 0xb4

    EPhysicsAttachment *m_localMatrix;  // 0xb8
    EPhysics *m_nextSibling;            // 0xbc
    EPhysics *m_firstChild;             // 0xc0
    struct EPhysicsWatcher *m_firstWatcher; // 0xc4, provisional name
    Vector3 m_forward;              // 0xc8
    char padd4[0xe0 - 0xd4];
    Vector3 m_up;                   // 0xe0
    Vector3 m_gravityDir;           // 0xec
    struct ETriCache *m_triCache;   // 0xf8, handed over by TakeOver
    EEntity *m_ignoreEntity;        // 0xfc
    float m_ignoreTime;             // 0x100
    float m_mass;                   // 0x104, provisional name
    unsigned short m_pushSpeed;     // 0x108
    unsigned char m_pushPriority;   // 0x10a
    char pad10b;
    float m_10c;                    // 0x10c
    int m_collideType;              // 0x110
    float m_stepHeight;             // 0x114
    Vector3 m_surfaceNormal;        // 0x118
    Vector3 m_smoothSurfaceNormal;  // 0x124
    float m_surfaceDistance;        // 0x130
    Vector3 m_moveTarget;           // 0x134, where MoveToPosition sends the entity
    ECollideSphere m_spheres[3];    // 0x140
    int m_numSpheres;               // 0x170
    char pad174[0x180 - 0x174];

    // 0x68 is the velocity
    void AddVelocity(const Vector3 &v);
};

class EClassInfo *GetClassByType(int type);

// run time type of the entities
class EClassInfo {
public:
    EClassInfo(const char *name, int type, EEntity *(*create)(class EDomain *domain, const char *name), EClassInfo *parent);
    bool IsDerivedFrom(EClassInfo *base);

    const char *m_name;
    int m_type;
    EClassInfo *m_parent;           // 0x08
    EClassInfo *m_next;             // 0x0c, list of all classes
    EEntity *(*m_create)(class EDomain *domain, const char *name);  // 0x10
};

extern EClassInfo *g_classList;         // 0x007831f4, newest class first, chained by m_next


// An event in an animation. Types below 8 are for the engine, the others are for scripts.
struct EAnimEvent {
    unsigned int m_type;            // 0x00
    int m_flags;                    // 0x04, provisional name
    float m_time;                   // 0x08, provisional name
    const char *m_text;             // 0x0c
};

class EEntity {
public:
    EEntity(class EDomain *domain, const char *name);       // 0x00420960
    virtual void Init(class EDomain *domain);               // 0x00
    virtual ~EEntity();                                     // 0x04, 0x00420b60
    virtual void UpdateSleeping();                          // 0x08, provisional name
    virtual void OnDomainChange(class EDomain *from);       // 0x0c, provisional name
    virtual bool HasMesh();                                 // 0x10
    virtual void LoadChunk(unsigned int *chunk);            // 0x14, provisional name
    virtual void UpdateCollision();                         // 0x18
    virtual void Update();                                  // 0x1c, provisional name
    virtual void Vf20();
    virtual void Vf24();
    virtual void OnCollide(EEntity *other, const Vector3 &direction, int unknown1, int unknown2, bool flip); // 0x28, provisional name
    virtual void OnSupporting(EEntity *other);              // 0x2c, provisional name
    virtual void OnSupportingExit(EEntity *other);          // 0x30, provisional name
    virtual void OnGroundChange(EEntity *from, EEntity *to, bool quiet); // 0x34, provisional name
    virtual void OnDelete();                                // 0x38, provisional name
    virtual void CreatePhysics();                           // 0x3c, provisional name
    virtual void Vf40(int unknown);
    virtual void Simulate(float ms);                        // 0x44, provisional name
    virtual void Vf48() = 0;
    virtual void Vf4c() = 0;
    virtual void Vf50(const Vector3 &delta, int unknown);
    virtual bool TestLine(class ELineQuery *query);
    virtual Vector3 GetLookOffsetPos();                     // 0x58
    virtual Vector3 GetLookOffsetPosLocal();                // 0x5c
    virtual bool OnAnimEvent(const struct EAnimEvent *event); // 0x60, provisional name
    POOL_ELEMENT_NEW
    POOL_ELEMENT_DELETE

    EEntity *GetParent() { return m_parent; }
    EDomain *GetDomain() { return m_domain; }
    struct EScene *GetScene();
    bool TestSimFlag(unsigned int flag) { return !!(m_simFlags & flag); }
    void SetSimFlag(unsigned int flag, bool on)
    {
        if (on)
            m_simFlags |= flag;
        else
            m_simFlags &= ~flag;
    }
    bool IsSimulationCulled();
    void SetSimulationCullDistance(float dist);
    void Detach();
    void SetFlag(int flag, bool on);
    void SetDomain(EDomain *domain);
    bool SetPhysics(EPhysics *physics);                     // 0x00421f40, provisional name
    void CheckPhysics();                                    // 0x004223f0, provisional name
    void DetachScript();                                    // 0x004215c0, provisional name
    void UpdateSoundInstance();                             // 0x00421ba0, provisional name
    bool Load(const char *type, const char *name, int a, bool b, bool c, bool d);   // 0x00421560
    void StopSounds();            // local verified native 0x00421520; provisional name
    void UpdateTableDomain();       // provisional name
    // Fields of the entity's script object; false without one. Provisional names.
    bool GetScriptNumber(const char *path, float *out);
    bool GetScriptString(const char *path, const char **out);
    bool GetScriptObjectField(const char *path, EScriptObject **out);
    bool GetScriptInt(const char *path, int *out);
    class ESplineController *getSplineController();
    Vector3 GetPosition() { return GetPhysics()->GetPosition(); }
    void *GetSoundInstance() { return m_soundInstance; }
    void ClearSoundInstance() { m_soundInstance = 0; }
    void *PlaySound(void *sound, bool a, bool b);
    void *PlaySoundOnce(void *sound, bool a);
    void AttachTo(EEntity *parent, const struct EMatrix *offset, const char *bone);
    EScriptObject *GetScriptObject() { return m_scriptObject; }
    EPhysics *GetPhysics() { return m_physics; }
    const char *GetName() { return m_name; }
    EClassInfo *GetClass() { return m_class; }
    bool HasFlag(unsigned int flag) { return (m_entityFlags & flag) != 0; }
    bool IsDeleted() { return (m_flags & 3) != 0; }
    bool IsSleeping() { return m_sleeping; }
    void GetScriptValue(const char *name, int *out);
    // Entities of classes that are derived from that one count too, unless it must be exact.
    bool IsType(int type, bool exact = false)
    {
        if (GetClass()->m_type == type)
            return true;
        if (exact)
            return false;
        return GetClass()->IsDerivedFrom(GetClassByType(type));
    }
    bool IsA(EClassInfo *cls)
    {
        if (cls == GetClass())
            return true;
        if (0)
            return false;
        return GetClass()->IsDerivedFrom(cls);
    }

    unsigned int m_entityFlags;     // 0x04
    unsigned int m_simFlags;        // 0x08
    EScriptObject *m_scriptObject;  // 0x0c
    EPhysics *m_physics;            // 0x10
    float m_cullDistSq;             // 0x14
    EEntity *m_parent;              // 0x18
    EClassInfo *m_class;            // 0x1c
    const char *m_name;             // 0x20
    unsigned short m_tableIndex;    // 0x24, in the entity table
    unsigned short m_sceneIndex;    // 0x26, 0xffff when it is in no scene; provisional name
    unsigned int m_simFrame;        // 0x28, provisional: the frame it was last simulated in
    void *m_echoSound;              // 0x2c, provisional
    void *m_soundShape;             // 0x30, the mouth shape that goes with that sound; provisional name
    class EDomain *m_domain;        // 0x34
    void *m_soundInstance;          // 0x38
    class ESplineController *m_splineController; // 0x3c
    Vector3 m_lookOffset;           // 0x40
    Vector3 m_4c;                   // 0x4c
    int m_interestLevel;            // 0x58
    float m_5c;                     // 0x5c
    float m_maxViewDistance;        // 0x60
    union {
        unsigned int m_flags;       // 0x64
        struct {
            unsigned int m_deleteState : 2; // 1 after OnDelete, 2 in the destructor
            unsigned int m_echo : 1;
            unsigned int m_64_3 : 1;
            unsigned int m_64_4 : 1;
            unsigned int m_sleeping : 1;
        };
    };
    class ESplineCollision *m_splineCollision;     // 0x68
};

// An entity with a mesh. All other entity classes except the particle, power and table
// emitter ones are derived from it.
class EMeshEntity : public EEntity {
public:
    EMeshEntity(class EDomain *domain, const char *name);   // 0x0043c2e0
    virtual ~EMeshEntity();                                 // 0x0043c5d0
    static EEntity *Create(class EDomain *domain, const char *name) { return new EMeshEntity(domain, name); }   // 0x00445fa0
    virtual void Init(class EDomain *domain);
    virtual void UpdateSleeping();
    virtual void OnDomainChange(class EDomain *from);
    virtual bool HasMesh();
    virtual void Update();
    virtual void Simulate(float ms);
    virtual void Vf48();
    virtual void Vf4c();
    virtual void Vf50(const Vector3 &delta, int unknown);
    virtual bool TestLine(class ELineQuery *query);
    virtual Vector3 GetLookOffsetPos();
    // 0x64, provisional name: may play another file at another speed
    virtual bool ReplaceAnim(const char *name, TArray<char> *file, float *speed);
    virtual bool OnActionEvent(struct EActionCursor *cursor);   // 0x68, provisional name
    virtual bool LoadMesh(const char *name, int flags);     // 0x6c
    virtual void GetMatrix(EMatrix *out);                   // 0x70, provisional name
    virtual EAABB GetLookBox();                             // 0x74
    virtual void Vf78();
    virtual bool Vf7c(int unknown);
    virtual void LookAt(EEntity *target, bool on, bool smooth);  // 0x80

    class ETriggerA8 *GetMesh() { return m_mesh; }
    void SetVisibility(float alpha);    // 0x004450f0, provisional name
    void DisableDeltaTransAnims();
    void UnloadPriorityAnim(int anim, float blend);
    void UpdateCollisionMesh();
    void FadeIn(float secs);
    void SetMesh(class ETriggerA8 *mesh, bool unknown); // 0x0043cad0
    void SetHeadBone(const char *name);
    class ETriggerA8 *GetActualMesh();
    float GetAlpha();
    void SetAuraColor(const Color &color);
    void SetCameraAlphaRadius(float radius);
    void SetDistortionScale(float scale);
    Vector2 GetTexCoordVel();
    void SetTexCoordVel(const Vector2 &vel);
    void SetDistortionColor(const Vector3 &color);
    void SetLightRigScale(const Vector3 &scale);
    void SetSolidColorIntensity(float intensity, float secs);
    void SetAlpha(float alpha, float ms);
    void SetAmbientLight(const Vector3 &color);
    void SetSolidColor(const Color &color);
    void SetRenderCamera(struct ECamera *camera);   // 0x00445260, provisional name
    void SetRenderTexture(int texture);             // 0x004452d0, provisional name
    void SetGlow(float scale, float ms);
    // all names from here to MakeGlowUnique are provisional
    void SetColor(const Vector3 &color, float ms);
    Vector3 GetColor();
    bool GetGroundPlane(struct EPlane *plane);  // 0x00444300, provisional name
    float GetGlow();
    Vector3 GetAmbientLight();
    void Set_ec(const Vector3 &v);
    Vector3 Get_ec();
    Color GetAuraColor();
    void ShowAura(float secs);
    void HideAura(float secs);
    Color GetSolidColor();
    float GetSolidColorIntensity();
    void SetInvisibility(float amount);
    float GetWantedInvisibility();
    float GetInvisibility();        // on its way to the wanted one
    float GetVisibleInvisibility();
    void SetRender14(float value);
    float GetRender18();
    float GetCameraAlphaRadius();
    float GetVisibility();
    float GetDrawAlpha();
    float GetDrawAlphaNoVisibility();
    struct ECamera *GetRenderCamera();
    int GetRenderTexture();
    void SetCollisionMesh(struct ECollisionMesh *mesh);
    struct ECollisionMesh *GetCollisionMesh();
    void SetCollisionMesh2(struct ECollisionMesh *mesh);
    struct ECollisionMesh *GetCollisionMesh2();
    void SetRenderMatrix(const EMatrix &matrix);
    EMatrix GetRenderMatrix();
    float GetDistortionScale();
    Vector3 GetDistortionColor();
    Vector3 GetLightRigScale();
    Vector3 GetWorldLookOffset();
    void MakeGlowUnique();          // provisional name
    void MakeRenderPropsUnique();   // provisional name
    EMatrix *GetLookMatrix() { return m_lookMatrix; }
    EEntity *GetLookTarget() { return m_lookAt; }
    bool SetHeadJoint(const char *joint);
    bool TestLineSpheres(class ELineQuery *query);  // 0x00441e40, provisional name
    void UpdateLookAt();                            // 0x004436f0, provisional name

    // the last skeletal animation
    void PreloadAnim(const char *name, float priority, bool unknown);
    struct ESkelAnimInstance *PlayAnim(const char *name, float blend, bool looping, struct EAnimPlayParams *params);
    struct ESkelAnimInstance *FindSkelAnim(const char *name);
    bool HasSkelAnim(struct ESkelAnimInstance *anim);
    void SetNewestAnimBlendState(int state);
    void FinishAnimBlends();
    void SetPhysicsBit(int bit)    // 0x00445de0, provisional name
    {
        EPhysics *phys = m_physics;
        unsigned int *words = phys->GetFlagWords();
        int index = bit >> 5;
        unsigned int theMask = 1 << (bit & 31);
        words[index] |= theMask;
    }
    void ClearPhysicsBit(int bit)    // 0x00445e40, provisional name
    {
        EPhysics *phys = m_physics;
        unsigned int *words = phys->GetFlagWords();
        int index = bit >> 5;
        unsigned int theMask = 1 << (bit & 31);
        words[index] &= ~theMask;
    }
    bool HasPhysicsBit(int bit)
    {
        EPhysics *phys = m_physics;
        int index = bit >> 5;
        unsigned int theMask = 1 << (bit & 31);
        bool on = (phys->m_flags.m_bits[index] & theMask) != 0;
        return on;
    }
    int FindAction(const char *name);   // 0x00440a70, provisional name
    bool IsCurrentActionNamed(const char *text);    // 0x00441c60, provisional name: the name contains the text
    bool HasReachedActionAnim(float fraction);  // 0x00441190, provisional name
    bool RunActionEvent(struct EActionCursor *cursor, bool flag, struct EActionInstruction *instruction);
    bool IsSkelAnimDone();
    void SetLastSkelAnimTranslateMode(int mode);
    float GetLastSkelAnimLenSecs();

    // actions, see action_table.cpp
    void ResetAction();
    const char *GetActionState(int index);
    void ResetIdleAnimationTimer();
    bool SetActionTable(const char *name, bool flag, int a);
    void ApplyRelativeVelocity(Vector3 *v);
    bool SetNewAction(const char *action, bool flag);
    bool SetNewActionState(const char *action, int debug, bool flag, const char *state);
    bool ChangeAction(int index, int debug, bool flag, const char *state);
    bool SwitchAction(int index, bool flag, const char *state);
    bool ExecuteStep(struct EActionCursor &cursor, bool flag);
    bool AdvanceStep(struct EActionCursor &cursor, bool flag);
    bool IsCurrentAction(int index);    // provisional name

    static EClassInfo s_class;

    EMatrix *m_lookMatrix;          // 0x6c
    EQuat m_lookRot;                // 0x70
    EEntity *m_lookAt;              // 0x80, flags 0x80 and 0x100 go with it
    char m_headConstraint[3];       // 0x84
    Vector3 m_88;                   // 0x88
    char pad94[0x98 - 0x94];
    float m_viewCone;               // 0x98
    float m_9c;                     // 0x9c
    float m_a0;                     // 0xa0
    float m_a4;                     // 0xa4
    class ETriggerA8 *m_mesh;       // 0xa8
    struct EActionTable *m_actionTable; // 0xac, owned, see action_table.cpp
    int m_currentAction;            // 0xb0
    int m_previousAction;           // 0xb4
    const char *m_actionState;      // 0xb8
    struct EActionCursor *m_actionCursor; // 0xbc, owned
    float m_idleAnimationTime;      // 0xc0, script time of the next idle animation
    Vector3 m_c4;                   // 0xc4, with m_d0 the plane of the ground
    float m_d0;                     // 0xd0
    int m_d4;                       // 0xd4, frame in which the ground was looked for
    float m_animMovementScale;      // 0xd8
    Color m_auraColor;              // 0xdc
    Vector3 m_ec;                   // 0xec
    float m_visibility;             // 0xf8, provisional
    struct ECollisionMesh *m_collisionMesh;     // 0xfc
    struct ECollisionMesh *m_collisionMesh2;    // 0x100
    struct EGlowProps *m_glow;      // 0x104, shared default until first change
    struct ERenderProps *m_render;  // 0x108, shared default until first change
    bool m_meshBackwards : 1;       // 0x10c
    bool m_10c_1 : 1;
    bool m_10c_2 : 1;
    bool m_10c_3 : 1;
};

// per-entity alpha and glow, copied from g_defaultGlowProps on first change
extern Vector3 g_soundOrigin;               // 0x007952b8

struct EGlowProps {
    EGlowProps() // 0x00444670
        : m_colorTarget(1.0f, 1.0f, 1.0f)
    {
        m_colorMs = 0.0f;
        m_color.Set(1.0f, 1.0f, 1.0f);
        m_alphaTarget = 1.0f;
        m_alphaMs = 0.0f;
        m_alpha = 1.0f;
        m_glowTarget = 0.0f;
        m_glowMs = 0.0f;
        m_glow = 0.0f;
        m_dirty = false;
    }
    ~EGlowProps() {}
    EGlowProps *Update();           // 0x0043d520, provisional name
    POOL_ELEMENT_NEW
    POOL_ELEMENT_DELETE

    Vector3 m_colorTarget;          // 0x00
    float m_colorMs;                // 0x0c
    Vector3 m_color;                // 0x10
    float m_alphaTarget;            // 0x1c
    float m_alphaMs;                // 0x20, time left to reach m_alphaTarget
    float m_alpha;                  // 0x24
    float m_glowTarget;             // 0x28
    float m_glowMs;                 // 0x2c
    float m_glow;                   // 0x30
    bool m_dirty : 1;               // 0x34
};

// per-entity render settings, copied from g_defaultRenderProps on first change
struct ERenderProps {
    ERenderProps() // 0x00444760
    {
        m_ambientLight = g_soundOrigin;
        m_invisibility = 0.0f;
        m_currentInvisibility = 0.0f;
        m_14 = 1.0f;
        m_18 = 1.0f;
        m_cameraAlphaRadius = 0.0f;
        m_auraTarget = 0.0f;
        m_auraMs = 0.0f;
        m_aura = 0.0f;
        m_solidColor.Set(0.8f, 0.2f, 0.2f, 1.0f);
        m_solidColorTarget = 0.0f;
        m_solidColorMs = 0.0f;
        m_solidColorIntensity = 0.0f;
        m_texCoordVel.Set(0.0f, 0.0f);
        m_distortionScale = 10.0f;
        m_distortionColor.Set(1.0f, 1.0f, 1.0f);
        m_lightRigScale.Set(1.0f, 1.0f, 1.0f);
        m_camera = 0;
        m_texture = 0;
        m_80.Set(1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
        m_dirty = false;
    }
    ~ERenderProps();                // 0x0043c770
    ERenderProps *Update();         // 0x0043d6e0, provisional name
    POOL_ELEMENT_NEW
    POOL_ELEMENT_DELETE

    Vector3 m_ambientLight;         // 0x00
    float m_invisibility;           // 0x0c
    float m_currentInvisibility;    // 0x10
    float m_14;                     // 0x14
    float m_18;                     // 0x18, a factor of the alpha
    float m_cameraAlphaRadius;      // 0x1c
    float m_auraTarget;             // 0x20
    float m_auraMs;                 // 0x24
    float m_aura;                   // 0x28, a factor of the alpha of the aura color
    Color m_solidColor;             // 0x2c
    float m_solidColorTarget;       // 0x3c
    float m_solidColorMs;           // 0x40
    float m_solidColorIntensity;    // 0x44
    Vector2 m_texCoordVel;          // 0x48
    float m_distortionScale;        // 0x50
    Vector3 m_distortionColor;      // 0x54
    Vector3 m_lightRigScale;        // 0x60
    struct ECamera *m_camera;       // 0x6c, owned; provisional name
    int m_texture;                  // 0x70, render texture; provisional name
    char pad74[0x80 - 0x74];
    EMatrix m_80;                   // 0x80
    bool m_dirty : 1;               // 0xc0
};

extern EGlowProps g_defaultGlowProps;       // 0x0078347c
extern ERenderProps g_defaultRenderProps;   // 0x007834d0

// the C++ side of a script object (the table field m_pScriptObject points here)
class EScriptObject {
public:
    const char *GetName();
    int GetId();
    void SetState(lua_State *L);
    bool CanHandleMessage(const char *msg);
    bool HasFunction(const char *name);     // 0x005cb380, provisional name
    bool IsA(const char *className);        // 0x005cb050
    bool CallV(const char *name, const char *fmt, char *args);  // 0x005ceb60, provisional name
    bool GetStringField(const char *key, const char **out);
    bool GetIntField(const char *path, int *out);
    bool GetFloatField(const char *path, float *out);
    bool GetObjectField(const char *path, EScriptObject **out);
    bool SetFloatField(const char *path, float value);
    bool SetIntField(const char *path, int value);
    bool SetStringField(const char *path, const char *value);
    bool SetObjectField(const char *path, EScriptObject *value);
    EEntity *GetEntity();
    void SendMessage(const char *msg, EScriptObject *from, const char *data, int delay);    // 0x005cff20

    bool IsDead() { return m_dead; }
    bool IsPendingKill() { return m_pendingKill != 0; }
    void ReleaseTable();            // provisional name
#ifdef _M_IX86
    const char *GetDebugName();             // 0x005caf00
    void *GetEntityClass();                 // 0x005cb0a0
    bool AttachEntity(EEntity *entity);     // 0x005cb140
    bool DetachEntity();                    // 0x005cb190
#endif

    EEntity *m_entity;      // 0x00
    char pad4[0x1c - 4];
    bool m_dead : 1;        // 0x1c
    bool m_1c_1 : 1;
    bool m_1c_2 : 1;
    bool m_1c_3 : 1;
    bool m_1c_4 : 1;
    bool m_paused : 1;
    unsigned char m_1d;         // 0x1d, bit 5: it gets no Destroyed message
    unsigned char m_pendingKill; // 0x1e, provisional name: set objects are not reported as speakers
    unsigned char m_threadIndex; // 0x1f: one-based script-thread token
    short m_ref;            // 0x20 lua_ref of the script table
};

// owns the Lua state and all script objects, embedded in GameApp
struct EScriptThread {
    void Reset();
    char unknown00[0x40];
    lua_State *m_L;             // 0x40
    char unknown44[0x4c - 0x44];
    int m_status;              // 0x4c
    char unknown50[0x58 - 0x50];
    unsigned int m_field58;     // 0x58
};

class EScriptManager {
public:
    EScriptObject *CreateObject(const char *type, const char *name, EEntity *entity, const char *code, bool ownThread, bool b, int c, bool d);  // 0x005cdb40, provisional name
    void DeleteObject(EScriptObject *so, bool deleteEntity);    // 0x005cfb20, provisional name
    struct EScriptThread *GetThread(unsigned char index);
    void ReleaseThread(struct EScriptThread *thread);
    EScriptObject *FindById(int id);
    EScriptObject *FindByName(const char *name);
    EScriptObject *GetLevelScript();        // 0x005d4310, provisional name
    bool Yield(lua_State *L);
    void KillAllTimers(EScriptObject *so);
    void DoFile(const char *name, bool once);
    void KillScript(EScriptObject *so);
    bool Call(const char *global, const char *fmt, char *args, EScriptObject *self);    // 0x005cec50, provisional name
    void GetTableArray(EScriptObject *so, const char *name, TArray<EScriptObject *> *out);
    void CreateTimer(EScriptObject *so, float secs, unsigned short id, int repeat, const char *name);
    bool KillTimer(EScriptObject *so, unsigned short id, const char *name);
    struct ETimer *FindTimer(EScriptObject *so, unsigned short id, const char *name, int *outIndex);
    void SendMessage(const char *msg, const char *data, EScriptObject *to, EScriptObject *from, int delay);
    void SendMessageV(const char *msg, EScriptObject *to, EScriptObject *from, int delay, const char *fmt, char *args);   // 0x005cfcc0, provisional name
    bool PushPath(const char *path, bool forSet);   // 0x005d1520
    bool SetValue(EScriptObject *so, const char *path, EScriptObject *value);
    bool SetValue(EScriptObject *so, const char *path, const char *value);
    bool SetValue(EScriptObject *so, const char *path, float value);
    bool SetValue(EScriptObject *so, const char *path, int value);
    bool SetRawValue(EScriptObject *so, const char *path, int bits);
    bool GetNumber(EScriptObject *so, const char *path, float *out);
    bool GetValue(EScriptObject *so, const char *path, int *out);
    bool GetRawValue(EScriptObject *so, const char *path, void **out);
    bool GetString(EScriptObject *so, const char *path, const char **out);
    bool GetObject(EScriptObject *so, const char *path, EScriptObject **out);
    EScriptObject *GetGameScriptObject();
    const char *GetCallerName(lua_State *L);
    void RegisterCutscene(EScriptObject *so);
    bool UnregisterCutscene(EScriptObject *so);
    void Break(const char *msg, int flags);
    void PreloadClass(const char *name);
    bool IsBusy();
    void DumpDoFileArray(bool all);
    void DumpBaseClassHash();
    void DumpLSODupes();
    int GetSharedBase(const char *name, const char *source, int flags);
    bool ReloadClass(const char *name, char *buf, int size, const char *source, int flags);
    int GetMemoryUsage();
    void ClearBitfield(EScriptObject *so, const char *name);                // 0x005d12b0
    bool SetBitfieldBit(EScriptObject *so, const char *name, int bit, bool value);  // 0x005d1cb0
    bool GetBitfieldBit(EScriptObject *so, const char *name, int bit);      // 0x005d1e30
    int LoadClass(const char *name, const char *parent, bool flag);         // 0x005cd3a0

    char pad0[8];
    lua_State *m_L;         // 0x08
    lua_State *GetState() { return m_L; }
    struct EListNode *GetObjects() { return (struct EListNode *)m_objects.m_last; }
    char pad0c[0x114 - 0x0c];
    ResourceList m_objects;            // 0x114, every script object
    struct ETimerQueue *m_timerQueue; // 0x12c
    char pad130[0x138 - 0x130];
    struct EScriptThread *m_threads[64]; // 0x138
    unsigned int m_threadUsed[2];      // 0x238
    char pad240[0x258 - 0x240];
    ResourceList m_cutscenes;          // 0x258, script objects running a cutscene
    char pad25c[0x2bc - 0x258 - sizeof(ResourceList)];
    unsigned int m_baseClasses[8];     // 0x2bc, a TResourceCache<EScriptBaseClass>

    bool ThreadIsUsed(unsigned int index) const {
        return (m_threadUsed[index >> 5] & (1u << (index & 31))) ? 1 : 0;
    }
    unsigned int &ThreadUseWord(unsigned int index) {
        return m_threadUsed[index >> 5];
    }
    void ClearThreadUsed(unsigned int index) {
        ThreadUseWord(index) &= ~(1u << (index & 31));
    }
};



// the player, also called the player control
class EPlayerEntity : public EMeshEntity {
public:
    EPlayerEntity(class EDomain *domain, const char *name); // 0x005eea70
    virtual void Update();
    virtual void OnDelete();
    virtual void Simulate(float ms);
    virtual void CreatePhysics();
    virtual void Vf40(int unknown);
    static EEntity *Create(class EDomain *domain, const char *name) { return new EPlayerEntity(domain, name); }

    class EThoughtBubbleEntity *GetBubble() { return m_bubble; }
    class EKnapsackEntity *GetBackpack() { return m_backpack; }
    bool IsZLocked() { return m_zLocked; }
    void SetZLock(bool on);                 // 0x005f0c70
    void ClearExtraIdles();
    void AddExtraIdle(const char *anim, bool a, bool b);
    bool LoadPlayerMesh(const char *name, int flags, bool keep);    // 0x005ef390, provisional name
    void UpdateMoveSpeed(float secs);       // 0x005eff90, provisional name
    void UpdateHead();                      // 0x005efdb0, provisional name
    void UpdateFace();                      // 0x005f06c0, provisional name
    EMeshEntity *GetThoughtBubble() { return (EMeshEntity *)m_bubble; }

    EEntity *m_110;                 // 0x110, deleted with the player
    EEntity *m_114;                 // 0x114, the same
    class EThoughtBubbleEntity *m_bubble;   // 0x118
    float m_lookTargetSearchDist;   // 0x11c
    float m_movementScale;          // 0x120
    bool m_noFallOffBall;           // 0x124
    unsigned char m_wallMaterial;   // 0x125
    class EKnapsackEntity *m_backpack;      // 0x128, deleted with the player
    int m_12c;                      // 0x12c
    EEntity *m_130;                 // 0x130
    float m_134;                    // 0x134
    TArray<struct EItem_485280> m_138;     // 0x138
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
    bool m_zLocked;                 // 0x184
    bool m_confused;                // 0x185
    bool m_jumpingEnabled;          // 0x186
    bool m_187_0 : 1;               // 0x187
    bool m_187_1 : 1;
    bool m_187_2 : 1;
    float m_lookBoxWidth;           // 0x188
    float m_lookBoxHeight;          // 0x18c

    static EClassInfo s_class;
};

// One per player state (slide, ladder, ...). The class names come from the game's type
// information, most member names are provisional.
class EControlHandler {
public:
    EControlHandler(class GameApp *game);                   // 0x004e5c70
    virtual ~EControlHandler();                             // 0x00
    virtual void Update();                                  // 0x04, provisional name
    virtual void Reset();                                   // 0x08, provisional name
    virtual void Vf0c();
    virtual bool Activate(int flags);                       // 0x10, false refuses the switch
    virtual bool Deactivate();                              // 0x14
    virtual void Vf18();
    virtual int GetId();                                    // 0x1c
    virtual const char *GetName();                          // 0x20, provisional name
    virtual void Vf24(int unknown);
    virtual void Vf28(int unknown);
    virtual void Vf2c(int unknown1, int unknown2);
    virtual EEntity *GetItem();                             // 0x30, provisional name
    virtual bool Vf34();
    virtual void HandleControls_Internal(struct EInput &input) = 0; // 0x38
    virtual void Vf3c(int unknown);
    POOL_ELEMENT_DELETE

    class EPlayerEntity *GetPlayerControl();                // 0x004e5d90
    bool IsPlayerOnFire();                                  // 0x004e6010, provisional name
    bool HasPlayerPhysicsBit(int bit);                      // 0x004e6070, provisional name
    bool IsCurrentActionNamed(const char *text);            // 0x004e60d0, provisional name
    bool IsCurrentAction(int action);                       // 0x004e6100, provisional name
    struct ESkelAnimInstance *FindAnimOnChannel(int channel);   // 0x004e61a0, provisional name
    bool IsSideAnimAction();                                // 0x004e6270, provisional name
    bool IsSideAnimAction(const char *action);              // 0x004e62c0, provisional name
    void ClearSideAnims();                                  // 0x004e6300, provisional name
    static void EnableDoubleJump(float delay, float duration); // 0x004e63d0
    void SetSideAnims(const char *action, struct ESkelAnimInstance *left, struct ESkelAnimInstance *right); // 0x004e65d0, provisional name
    static bool ButtonPressed(int button, float window);    // 0x004e68a0
    static bool POVPressed(int pov, float window);          // 0x004e6900
    void MaybeApplyConfusion(struct EInput &input);         // 0x004e7180
    void PostHandleControls(struct EInput &input);          // 0x004e7410
    bool ShouldInterrupt(struct EInput &input);             // 0x004e76c0
    float GetPlayerControlInput(const struct EInput &input, Vector3 &dir, bool flag); // 0x004e7720
    void LockInputTransform(bool flag);                     // 0x004e7900
    void ConvertControlInputToWorldSpace(Vector3 &dir, float &mag, const Vector3 &up, bool flag); // 0x004e7990
    float GetPlayerControlInputWorldSpace(const struct EInput &input, Vector3 &dir, bool flag1, bool flag2); // 0x004e7db0
    float GetPlayerControlInputWorldSpace(const struct EInput &input, Vector3 &dir, const Vector3 &up, bool flag); // 0x004e7e70
    void interpToPosition(const Vector3 &pos, float speed, bool flag); // 0x004e7eb0
    void playJumpSound();                                   // 0x004e80a0
    bool OpenThoughtBubble(int mode, bool flag);            // 0x004e80e0
    bool CheckHotkeys(const struct EInput &input, int &power, int &slot); // 0x004e84b0
    bool HC_CheckOneHotkey(struct EInput &input, bool flag, int slot); // 0x004e8580
    bool HC_DoHotkeys(struct EInput &input, bool flag);     // 0x004e87e0
    bool TryAttachTrapeze();                                // 0x004e89e0
    void attachToTrapeze();                                 // 0x004e9aa0
    bool TryAttachClimbWall(const Vector3 &normal);         // 0x004e9cf0
    void HC_CheckForUseItem(struct EInput &input);          // 0x004ea250
    void PutAwayItem();                                     // 0x004ea2e0
    void ControlsNeedBothHands(bool needed);                // 0x004ea320
    void HC_CheckForPutAwayItem(struct EInput &input);      // 0x004ea3f0
    void Detach_JumpBackwards();                            // 0x004ea440
    void Detach_DisableControl(float secs);                 // 0x004ea510
    static void Detach_DisableAirControl(float secs);       // 0x004ea550
    void Detach_DisableAttach(float secs);                  // 0x004ea580
    void Detach_IgnoreEntity(EEntity *ent, float secs);     // 0x004ea5b0
    bool IsOwnerObstructed(const Vector3 &offset);          // 0x004ea610

    // the matrices are aligned, so the members start at 0x10
    int m_10;                       // 0x10
    int m_14;                       // 0x14
    class GameApp *m_game;          // 0x18
    bool m_active;                  // 0x1c, provisional name
    bool m_1d;                      // 0x1d
    signed char m_1e;               // 0x1e
    char pad1f[0x124 - 0x1f];
    int m_124;                      // 0x124
    char pad128[0x130 - 0x128];
    EMatrix m_130;                  // 0x130
    int m_previousHandler;          // 0x170
    bool m_174;                     // 0x174
    bool m_175;                     // 0x175
    Vector3 m_178;                  // 0x178
    char pad184[0x190 - 0x184];
    EMatrix m_190;                  // 0x190
    float m_1d0;                    // 0x1d0
    float m_blink1;                    // 0x1d4
    float m_blink2;                    // 0x1d8
    float m_blink3;                    // 0x1dc
    float m_1e0;                    // 0x1e0
    float m_1e4[10];                // 0x1e4
    int m_20c;                      // 0x20c
    float m_210;                    // 0x210
    const char *m_sideAnimAction;   // 0x214, the action that the two animations belong to; provisional name
    float m_218;                    // 0x218
    struct ESkelAnimInstance *m_leftAnim;   // 0x21c, provisional name
    struct ESkelAnimInstance *m_rightAnim;  // 0x220, provisional name
    float m_224;                    // 0x224
    float m_228;                    // 0x228
    float m_activateTime;           // 0x22c, game time in seconds; provisional name
};

bool IsInAnyAction(EControlHandler *handler, int action, ...);  // 0x004e6130, provisional name: list ends with 0

class EFreezeManager {
public:
    void SetInstaThaw();
    void AddFrozen(const char *name, char **arg2, void *arg3, const Vector3 &pos, const EQuat &rot);

    char pad0[0x40 - 0x0];

    bool m_instaThaw;               // 0x40

    char pad41[0x44 - 0x41];
    float m_freezeDistSq;           // 0x44
    float m_thawDistSq;             // 0x48
};

// One line in a settings file: Name=value or, for the second input of an action, Name_Alt=value.
// The names of this struct and its members are provisional, those of the lists are original.
struct EGameSetting {
    enum EType { BOOLEAN = 1, INTEGER, NUMBER, INPUT };
    union EValue {
        bool m_bool;
        int m_int;                  // also the input
        float m_float;
        char m_bytes[4];
    };

    POOL_ELEMENT_NEW
    POOL_ELEMENT_DELETE
    EGameSetting(const char *name, bool value, bool second)
    {
        m_name = name;
        m_type = BOOLEAN;
        m_second = second;
        m_default.m_bool = value;
        m_value.m_bool = value;
    }
    EGameSetting(const char *name, int value, EType type, bool second)
    {
        m_name = name;
        m_type = type;
        m_second = second;
        m_default.m_int = value;
        m_value.m_int = value;
    }
    EGameSetting(const char *name, float value, bool second)
    {
        m_name = name;
        m_type = NUMBER;
        m_second = second;
        m_default.m_float = value;
        m_value.m_float = value;
    }
    EGameSetting(const char *name, int input, bool second)  // 0x00519cc0
    {
        m_name = name;
        m_type = INPUT;
        m_second = second;
        m_default.m_int = input;
        m_value.m_int = input;
    }
    const char *GetName() { return m_name; }
    bool IsSecond() { return m_second; }
    void SetBool(bool value) { m_value.m_bool = value; m_type = BOOLEAN; }
    void SetInt(int value) { m_value.m_int = value; m_type = INTEGER; }
    void SetFloat(float value) { m_value.m_float = value; m_type = NUMBER; }
    void SetInput(int input) { m_value.m_int = input; m_type = INPUT; }
    void Parse(const char *text);   // 0x00517d30
    void Write(char *line);         // 0x00517f90

    const char *m_name;             // 0x00
    int m_type;                     // 0x04
    EValue m_default;               // 0x08
    EValue m_value;                 // 0x0c
    bool m_second;                  // 0x10
};

class EGameSettingsList {
public:
    EGameSettingsList(const char *section) : m_section(section), m_settings(0, false) {}
    POOL_ELEMENT_DELETE
    virtual ~EGameSettingsList()    // 0x0050b040
    {
        for (TArrayIterator<EGameSetting *> it(m_settings); it.IsValid(); it.Next())
            delete it.Get();
    }
    EGameSetting *Find(const char *name, bool second)          // 0x00406870
    {
        for (TArrayIterator<EGameSetting *> it(m_settings); it.IsValid(); it.Next()) {
            if (it.Get()->IsSecond() == second && stricmp(name, it.Get()->GetName()) == 0)
                return it.Get();
        }
        return 0;
    }
    void Read(struct _iobuf *file);     // 0x00518390
    void Write(struct _iobuf *file);    // 0x00518570
    void AddBool(const char *name, bool value, bool second)     // 0x005199a0
    {
        EGameSetting *setting = new EGameSetting(name, value, second);
        (void)m_settings.Append(setting);
    }
    void AddFloat(const char *name, float value, bool second)   // 0x00519a50
    {
        EGameSetting *setting = new EGameSetting(name, value, second);
        (void)m_settings.Append(setting);
    }
    void AddInput(const char *name, int input, bool second)     // 0x00519b00
    {
        EGameSetting *setting = new EGameSetting(name, input, second);
        (void)m_settings.Append(setting);
    }
    void AddInt(const char *name, int value, bool second)       // 0x00519bb0
    {
        EGameSetting *setting = new EGameSetting(name, value, EGameSetting::INTEGER, second);
        (void)m_settings.Append(setting);
    }
    template <class T> bool Set(const char *name, T value, bool flag)
    {
        EGameSetting *option = Find(name, flag);
        if (option) {
            *(T *)option->m_value.m_bytes = value;
            option->m_type = EGameSetting::BOOLEAN;
            return true;
        } else {
            return false;
        }
    }

    const char *m_section;          // 0x04, its name in the file
    TArray<EGameSetting *> m_settings;      // 0x08
};

class EGlobalSettings : public EGameSettingsList {
public:
    EGlobalSettings(const char *section);   // 0x00518680
};

class EBindingsSettings : public EGameSettingsList {
public:
    EBindingsSettings(const char *section); // 0x005187c0
};

class EGraphicsSettings : public EGameSettingsList {
public:
    EGraphicsSettings(const char *section); // 0x005196f0
};

class ESoundSettings : public EGameSettingsList {
public:
    ESoundSettings(const char *section);    // 0x00519820
};

struct EProfileSettings {
    char pad0[2];
    bool m_invertCamX;              // 0x02
    bool m_invertCamY;              // 0x03
    bool m_camAssist;               // 0x04
    char pad5[3];
    float m_sfxVol;                 // 0x08
    float m_musicVol;               // 0x0c
    float m_voiceVol;               // 0x10
    bool m_vibration;               // 0x14
    bool m_subtitles;               // 0x15
    char pad16[2];
    float m_masterVol;              // 0x18
};

struct EProfile {
    const char *GetName() { return m_name; }
    template <class T> bool SetOption(const char *name, T *value, bool flag)
    {
        if (m_options.Set(name, *value, flag)) {
            return true;
        } else if (m_moreOptions.Set(name, *value, flag)) {
            return true;
        } else {
            return false;
        }
    }
    void Save();

    char pad0[0xc];
    EProfileSettings m_settings;    // 0x0c
    char pad28[0x16f4 - 0x0c - sizeof(EProfileSettings)];
    const char *m_name;             // 0x16f4
    char pad16f8[0x16fc - 0x16f8];
    EGlobalSettings m_options;          // 0x16fc
    EBindingsSettings m_moreOptions;    // 0x1710
};

class ESaveManager {
public:
    void GetSaveString(TArray<char> &out);
    void ClearRazTable();
    void SetProfileSettings(int profile, EProfileSettings *settings); // 0x00551900
    EProfile *GetCurrentProfile() { return &m_profiles[m_current]; }
    EProfileSettings *GetCurrentProfileSettings() { return &m_profiles[m_current].m_settings; }
    void SetCurrentProfileSettings(EProfileSettings *settings) { SetProfileSettings(m_current, settings); }
    const char *GetCurrentProfileName() { return GetCurrentProfile()->GetName(); }

    char pad0[0xc];
    int m_current;                  // 0x0c
    char pad10[4];
    EProfile m_profiles[3];         // 0x14
    char pad4580[0x46b0 - 0x14 - 3 * 0x1724];
    bool m_anyProfile;              // 0x46b0
    bool m_continueExists;          // 0x46b1
};

// animation state of an animated texture
struct ERunMode {
    char pad0[0xf];
    bool m_skipLevelCheck;          // 0x0f
};

struct EAnimTexture {
    POOL_ELEMENT_NEW
    POOL_ELEMENT_DELETE
    EAnimTexture()                  // 0x00429590
        : m_frameCount(1), m_frame(0.0f), m_loopFrame(0.0f), m_startTime(0.0f), m_framerate(0.0f), m_playMode(LOOP), m_forward(true) {}
#ifdef _MSC_VER
    void *operator new[](size_t size) { return _aligned_malloc(size, 16); }
    void operator delete[](void *block) { _aligned_free(block); }
#else
    void *operator new[](size_t size) { return MemAlloc((int)size, 0); }
    void operator delete[](void *block) { free(block); }
#endif
    template <class T> void Transfer(T *stream) { stream->Transfer(this, sizeof(*this), 1); }

    // provisional names
    enum { LOOP, ONCE, INTRO_LOOP, PING_PONG, PING_PONG_TO_START, PING_PONG_TO_END, PING_PONG_ONCE, STOPPED, NONE };

    int m_frameCount;               // 0x00
    float m_frame;                  // 0x04
    float m_loopFrame;              // 0x08, the first frame of the loop; provisional name
    float m_startTime;              // 0x0c, in milliseconds; provisional name
    float m_framerate;              // 0x10
    int m_playMode;                 // 0x14
    bool m_forward;                 // 0x18, provisional name
};

struct EFramePointer {
#ifdef _MSC_VER
    void *operator new[](size_t size) { return _aligned_malloc(size, 16); }
#else
    void *operator new[](size_t size) { return MemAlloc((int)size, 0); }
#endif

    void *m_texture;
};

struct EResource {
    EResource();                    // 0x00428940
    ~EResource();                   // 0x004289b0
    POOL_ELEMENT_DELETE

    void *GetHandle() { return m_handle; }
    const char *GetName() { return m_name; }
    bool MayBeTransparent();        // 0x00428b50
    bool HasTransparentPoints();    // 0x00428b80
    int GetFormat();                // 0x00428bb0
    const char *GetFormatName();    // 0x00428be0
    int GetSize();                  // 0x00428c00
    float Unused428c80();           // 0x00428c80
    void Unused428c90();            // 0x00428c90
    int GetImportance();            // 0x00428ca0
    int GetSizeScore();             // 0x00429010
    void WriteAndRelease(class EStream *out);   // 0x004290d0
    void ReadAgain(class EFileReader *in);      // 0x00429160
    void Write(class EStream *out); // 0x004291f0
    void Read(class EFileReader *in);           // 0x004292d0
    bool IsLocked() { return (m_flags & 1) != 0; }
    bool IsProcedural() { return (m_flags & 4) != 0; }
    bool CanRelease() { return (m_flags & 8) != 0; }
    int GetFrameCount() { return m_anim ? m_anim->m_frameCount : 1; }
    void SetPlayMode(int mode, float timeMs, int loops);
    union {
        void *m_handle;
        unsigned int m_dataId;      // the handle is the EDataArray id
    };
    void **m_data;
    unsigned int *m_palette;        // 0x08, owned
    const char *m_name;             // 0x0c
    EAnimTexture *m_anim;           // 0x10
    float m_14;                     // 0x14
    int m_importance;               // 0x18, -1: not known yet
    int m_sizeScore;                // 0x1c, -1: not known yet
    int m_savedBytes;               // 0x20, by leaving out large levels
    unsigned int m_flags;           // 0x24
};

class EWater {
public:
    void SetBumpTexture(void *tex) { m_bumpTexture = tex; }
    void SetRefractionTexture(void *tex) { m_refractionTexture = tex; }
    void SetFresnelTexture(void *tex) { m_fresnelTexture = tex; }

    char pad0[0x114];
    void *m_bumpTexture;            // 0x114
    char pad118[0x1a4 - 0x118];
    void *m_refractionTexture;      // 0x1a4
    char pad1a8[0x1b0 - 0x1a8];
    void *m_fresnelTexture;         // 0x1b0
};

class EOverlay {
public:
    int Display(void *tex, Vector2 pos, float sx, float sy, float u0, float v0, float u1, float v1,
                int a, int b, Color color);
    void SetSpriteColor(void *sprite, Color color);
    void FadeSprite(void *sprite, bool in, int frames);
    void RemoveSprite(void *sprite);
    struct EOverlaySprite *FindSprite(void *handle); // 0x00559080
    struct EListNode *GetSprites() { return m_sprites; }

    char pad0[0x10];
    struct EListNode *m_sprites;    // 0x10, nodes hold EOverlaySprite
};

// one sprite on the 2D overlay, partial view
struct EOverlaySprite {
    char pad0[4];
    void *m_handle;                 // 0x04, what Display returned
    float m_x;                      // 0x08
    float m_y;                      // 0x0c
    char pad10[0x1c - 0x10];
    float m_sx;                     // 0x1c
    float m_sy;                     // 0x20
    char pad24[0x2c - 0x24];
    float m_rot;                    // 0x2c
    Color m_color;                  // 0x30
    char pad40[0x48 - 0x40];
    float m_u1;                     // 0x48
    float m_v1;                     // 0x4c
    bool m_fadeIn;                  // 0x50
    int m_fadeFrames;               // 0x54
};

extern Color g_red;
extern Color g_green;
extern Color g_blue;
extern Color g_white;

// size EScriptManager 0xc
// size EDebugDisplay 0x4
// size EHUD 0x494
// size EHUDElements 0x24

// debug display modes, embedded in GameApp
class EDebugDisplay {
public:
    void CycleCollisionDisplay();
    void CycleDebugInfo();
    void CycleHighlightedSurface(int step);
    void CycleHighlightedSurface2();

    int m_mode;
};

// HUD messages, embedded in GameApp
// GameApp embeds EHUD at 0x95a0 and the next field at 0x989a, so the partial view keeps byte packing
#pragma pack(push, 1)
class EHUD {
public:
    void DeletePrintMessages();
    bool IsPrintMessageDone();
    void PrintNote(const char *text);
    void SetProximityHint(const char *text, bool flag);
    void SetCollectedItemText(const char *text, bool flag);
    void ClearCollectedItemText() { m_collectedText.Clear(); }
    struct EPrintMessage *GetPrintMessage() { return m_printQueue.GetHead(); }

    char pad0[0x294];
    struct EPrintQueue {
        struct EPrintMessage *GetHead() { return m_head; }
        struct EPrintMessage *m_head;
    } m_printQueue;                 // 0x294, messages waiting to be shown
    char pad298[0x2e0 - 0x298];
    struct EHUDTextLine {
        void Clear();
        char pad[0x1a];
    } m_collectedText;              // 0x2e0
};
#pragma pack(pop)

// one frame of pad and keyboard input, 0x80 bytes
struct EControllerInput {
    EControllerInput();

    char pad0[0x1c];
    bool m_accept;                      // 0x1c, provisional: the confirm button
    char pad1d[0x4c - 0x1d];
    int m_stickA[4];                    // 0x4c, -1 when unused
    int m_stickB[4];                    // 0x5c, -1 when unused
    int m_stickC[4];                    // 0x6c, -1 when unused
    bool m_7c;                          // 0x7c
    char pad7d[0x80 - 0x7d];
};

class EKeypad {
public:
    void Init(const char *name, bool flag, EScriptObject *listener);
    void Exit();
    void AddNumber(int number);
    void HandleInput(EControllerInput *input);  // provisional name

    char pad0[0x18];
    int m_digitTextures[6];             // 0x18, texture ids
    char pad30[0x240 - 0x30];
    int m_selected;                     // 0x240, zero based key
    char pad244[0x24c - 0x244];
    bool m_active;                      // 0x24c
    char pad24d[0x26c - 0x24d];
    EScriptObject *m_listener;          // 0x26c
};

// HUD elements, embedded in GameApp
class EHUDElements {
public:
    void Show(int what, int on);
    void CustomAutosave(const char *name);
    void Autosave(const char *name);
    void AddNewGoal(const char *name);
    bool IsNewGoalDone();
    bool IsCompletedGoalDone();
    void ShowDemoEnd(bool show, int flags);
    void AddCompletedGoal(const char *name);

    class EPowerHUD *m_powers;          // 0x00
    char pad4[4];
    struct EHUDCounter *m_arrowheads;   // 0x08
    struct EHUDCounter *m_psiCards;     // 0x0c
    struct EHUDCounter *m_rank;         // 0x10
    EKeypad *m_keypad;                  // 0x14
    char pad18[4];
    struct ECheer *m_rankupCheer;       // 0x1c
    struct ECheer *m_cheering;          // 0x20
};

struct EMapDisplay {
    void Show(bool on);                 // 0x00533510, provisional name
};

struct EMenuItem {
    void Select();                      // 0x00629690, provisional name

    char pad0[0x18];
    bool m_checked;                     // 0x18
    char pad19[0x24 - 0x19];
    const char *m_name;                 // 0x24
};

struct EMenuList {
    EMenuList();             // 0x00628d00
    EMenuItem *GetItem(int index);  // 0x00628ec0, provisional name
    void Init(const char *name, int index);     // 0x00628d60
    void UpdateItem(int index, int item);       // 0x00629270, calls 0x00629690 on the item
    int GetIndex() { return m_index; }
    const char *GetName() { return m_name; }
    unsigned int m_dataId;          // 0x00
    char pad4[0xc - 4];
    Vector2 m_c;                    // 0x0c
    struct Item { char m_bytes[0x12c]; };
    TArray<Item> m_items;           // 0x14
    int m_index;                    // 0x20, in its set
    int m_24;                       // 0x24
    int m_28;                       // 0x28
    const char *m_name;             // 0x2c
    int m_30;                       // 0x30
    POOL_ELEMENT_DELETE
};

struct EMenuListSet {
    EMenuList *GetList(const char *name);
    EMenuList *Add(const char *name);
    void UpdateItem(int index, int item);
    int GetItemCount(int index);

    int m_0;                        // 0x00
    EDataArray<EMenuList> *m_pool;  // 0x04
    int m_8;                        // 0x08
    int m_count;                    // 0x0c
    unsigned int *m_ids;            // 0x10
};

extern const char *g_menuListNames[5];  // 0x00780fdc, provisional name

// Clears the sign bit. The original returns its own argument by reference, which only works
// where the call is inlined: three functions do not match without it. Other compilers get a
// version that returns the value.
#if defined(_MSC_VER) && _MSC_VER == 1500
inline float &AbsInPlace(float x) { *(unsigned int *)&x &= 0x7fffffff; return x; }
#else
inline float AbsInPlace(float x) { return x < 0.0f ? -x : x + 0.0f; }
#endif
struct ERect {
    float x0, y0, x1, y1;
    ERect() {}
    ~ERect() {}
    ERect(const Vector2 &topLeft, const Vector2 &bottomRight) { *(Vector2 *)&x0 = topLeft; *(Vector2 *)&x1 = bottomRight; }
    ERect(float left, float top, float right, float bottom) { x0 = left; y0 = top; x1 = right; y1 = bottom; }
    void Clear() { memset(this, 0, sizeof(*this)); }
    float GetWidth() const { return AbsInPlace(x1 - x0); }
    float GetHeight() const { return AbsInPlace(y1 - y0); }
    Vector2 GetSize() const { return Vector2(GetWidth(), GetHeight()); }
    Vector2 &TopLeft() { return *(Vector2 *)&x0; }
    Vector2 &BottomRight() { return *(Vector2 *)&x1; }
    void Move(const ERect &by) { x0 += by.x0; y0 += by.y0; }
    bool Contains(const Vector2 *point) const;  // 0x00679e20
    bool Overlaps(const ERect *other) const;    // 0x00679ea0
};

// One page of a menu. The widgets on it have their own classes.
class EMenuPage {
public:
    EMenuPage();                                        // 0x00655fd0
    const char *GetName();                              // 0x00655f80
    virtual void Vf00();
    virtual void SetOwner(class EMenuPage *owner);      // 0x04, 0x00656400
    virtual void Vf08();
    virtual void Vf0c();
    virtual void Vf10();
    virtual void Vf14();
    virtual void Vf18();
    virtual void Vf1c();
    virtual void Vf20();
    virtual void Vf24();
    virtual void Vf28();
    virtual void SetSubPage(EMenuPage *page, bool start);   // 0x2c, 0x00627030
    virtual void Vf30();
    virtual int Vf34();                                 // 0x34, 0x00656120
    virtual void Start();                               // 0x38, 0x00656970
    virtual void ClearSelection();                      // 0x3c, 0x0062af70
    virtual void HandleInput(int input);                // 0x40, 0x00627060
    virtual bool IsShown();                             // 0x44, 0x006270a0
    virtual void Leave();                               // 0x48

    void DrawMouseCursor(void *texture);                // 0x00655ed0
    void SaveAndLeave(bool flag);                       // 0x00656290
    void CloseOwner();                                  // 0x006581e0
    float DrawTurningPicture(bool secondHalf, float width, float height, Vector2 *position, int unknown, int layer, bool centered, void *texture);  // 0x00656420
    float GetFadeIn();                                  // 0x006569a0
    void SetName(const char *name);                     // 0x00656c50, provisional name
    void SetTitle(const char *title);                   // 0x00656ce0, provisional name

    ERect m_rect;                   // 0x04
    int m_14;                       // 0x14
    char pad18[0x7c - 0x18];
    bool m_7c;                      // 0x7c
    char m_name[50];                // 0x7d, provisional name
    char m_title[50];               // 0xaf, provisional name
    char pade1[0xe4 - 0xe1];
    int m_numItems;                 // 0xe4
    Vector2 m_pos;                  // 0xe8
    int m_selected;                 // 0xf0
    void *m_bgTexture;              // 0xf4
    bool m_f8;                      // 0xf8
    char padf9[0xfb - 0xf9];
    bool m_started;                 // 0xfb
    bool m_saving;                  // 0xfc
    EMenuPage *m_subPage;           // 0x100, this page when there is none
    EMenuPage *m_owner;             // 0x104
    char pad108[0x10c - 0x108];
    bool m_10c, m_10d, m_10e;       // 0x10c
    float m_shown;                  // 0x110, 1 when the page is fully on the screen
    int m_114;                      // 0x114
    float m_fadeTime;               // 0x118, milliseconds
    float m_11c;                    // 0x11c
    float m_turnTime;               // 0x120, milliseconds
    bool m_leaveLater;              // 0x124
    bool m_messageShown;            // 0x125
    float m_messageTime;            // 0x128, milliseconds left
    int m_message;                  // 0x12c
};

// The debug menu, with lists of options that scripts can add to.
class EInGameDebugPage : public EMenuPage {
public:
    void Reset();
    void Append(const char *name, const char *arg3, const char *arg2);
    void SetCheck(const char *name, bool check);
    bool Select(const char *name);

    EMenuListSet *m_lists;              // 0x130
    char pad134[0x13c - 0x134];
    EMenuList *m_list;                  // 0x13c
};

class EMenuManager {
public:
    bool IsOpen() { return m_state ? true : false; }
    struct EScavengerSheet *GetScavengerSheet() { return m_scavenger; }
    struct EListNode *GetPages() { return m_pages; }
    void CloseAll();                                    // 0x00655ad0
    void InitMap(const char *name);
    void ShowMap();
    void AddMapLabel(Vector3 pos, const char *label, Color color, float size); // 0x00655990
    EMenuPage *GetPage(const char *name);
    void ToggleInGameMenu();
    void ShowQuickPickMenu(bool all);
    void HideQuickPickMenu();
    void ExitJournal();

    int m_state;                        // 0x00, 2 while the quick pick menu is up
    char pad4[0x7c - 0x4];
    TArray<struct ETextArea> m_textAreas;   // 0x7c
    char pad88[0x1a0 - 0x88];
    struct EListNode *m_pages;          // 0x1a0
    char pad1a4[0x1c8 - 0x1a4];
    struct EGameMenuPage *m_quickPickPage;  // 0x1c8
    struct EMainMenuPage *m_mainPage;   // 0x1cc
    struct EScavengerSheet *m_scavenger;    // 0x1d0
    bool m_quickPickAll;                // 0x1d4, provisional
    bool m_mapVisible;                  // 0x1d5
    char pad1d6[0x1d8 - 0x1d6];
    class ETriggerA8 *m_map;            // 0x1d8
};
class ESoundManager;
class EBlendShapeManager;
// Provisional name and members.
struct ETextureName {
    ~ETextureName();                    // 0x004844d0
    POOL_ELEMENT_DELETE
    int m_name;                         // 0x00
    bool m_locked;                      // 0x04
};

class EResourceManager {
public:
    int AddTexture(void *tex, bool keep, const char *name);     // 0x00480580
    EResource *GetById(int id);
    void DumpInfo(bool all);
    void WriteAllToPackFile(bool all, unsigned short flags);
    EResource *Get(void *handle);
    void *Find(const char *name);
    void *Load(const char *name, unsigned int flags, class EPicture *file);  // 0x0047fcc0
    void SetTrapTextureString(const char *str);
    unsigned int CreateDirectionPalette();                              // 0x00482510
    void *ReduceNormalMap(void *texture, float *average, float *worst); // 0x004825b0
    int FindDirection(Vector3 &normal, Vector3 *directions, float *error);  // 0x00483a40
    void *GetTexture(void *handle, struct EAnimTexture *anim);
    void ReleaseTexture(int id, bool destroy);  // 0x00481920, provisional name
    unsigned int AddEmptyTexture(const char *name, unsigned int flags); // 0x00480460, provisional name
    void SetTexture(unsigned int id, void *texture);    // 0x00480550, provisional name
    void *GetPalette(unsigned int id);          // 0x00481c20, provisional name
    void UpdateAnimations();                    // 0x00481c70, provisional name
    void *GetRealTimeTexture(void *handle);     // 0x00481cf0, provisional name
    void AdvanceAnimation(struct EAnimTexture *anim, bool realTime);   // 0x00481d60, provisional name
    void GetCacheName(char *out, const char *name);     // 0x00484220, provisional name
    void MakeRoom(unsigned int size);           // 0x00483690, provisional name
    void *LoadFromFile(class EPicture *file, unsigned int flags, bool a, bool b);   // 0x00483b00, provisional name
    bool LoadFiles(const char *name, EResource *resource);      // 0x00480b50, provisional name
    bool LoadTextureFile(const char *name, unsigned int flags, void **texture, unsigned int *palette);  // 0x00480620
    bool LoadFrames(const char *name, const char *path, EResource *resource);   // 0x00480cf0
    void Unused480ce0(const char *);            // 0x00480ce0
    bool ScalePoints(int width, int height, struct EPicturePoint *from, int newWidth, int newHeight, unsigned char *to);    // 0x00483ef0

    char pad0[0x20];
    EDataArray<EResource> *m_resources; // 0x20
    char *m_trapTextureString;          // 0x24
};

// A group of entities in a level's tree; the same object as the resource
// context that loads them (resource_context.cpp).
struct EDomain {
    void SetSleeping(bool on);
    EListNode *GetChildren() { return m_children; }
    const char *GetName() { return m_name; }
    bool IsSleeping() { return m_sleeping; }
    struct EScene *GetScene() { return m_scene; }
    class ETriggerA8 *GetLevelMesh();           // 0x0041f860, provisional name
    bool TestLine(class ELineQuery *query);     // 0x0041fe50, provisional name
    EDomain *FindDomain(const char *name);
    EEntity *FindEntity(const char *name);
    void SendMessage(EScriptObject *from, const char *msg, const char *data, int delay, bool recurse);
    EDomain *CreateChild(const char *name, int allocator);  // ResourceContext::CreateChild
    bool Load(const char *file, int flags);     // 0x0041f070, provisional name

    struct EScene *m_scene;         // 0x00, provisional name
    char pad4[0x14 - 0x4];
    EListNode *m_children;          // 0x14
    char pad18[0x40 - 0x18];
    bool m_iterating;               // 0x40, entity iterators visit only marked domains
    const char *m_name;             // 0x44
    bool m_sleeping;                // 0x48
};

class ENavMesh;

class ELevel {
public:
    void SetMotionBlurState(unsigned int state, float ms);
    ENavMesh *GetNavMesh();
    EDomain *GetRoot() { return m_root; }

    char pad0[0x8 - 0x0];
    float m_nearZ;                      // 0x8
    float m_farZ;                       // 0xc
    Vector3 m_ambientColor;             // 0x10, provisional name
    bool m_distanceFog;                 // 0x1c
    bool m_heightFog;                   // 0x1d
    char pad1e[0x20 - 0x1e];
    Vector3 m_fogColor;                 // 0x20
    float m_fogStart;                   // 0x2c
    float m_fogEnd;                     // 0x30
    Vector2 m_heightFogRange;           // 0x34
    char pad3c[0x40 - 0x3c];
    Color m_volumeFogColor;             // 0x40
    float m_detailCullStart;            // 0x50
    float m_detailCullEnd;              // 0x54
    void *m_distortionTexture;          // 0x58
    float m_distortionScale;            // 0x5c
    Vector3 m_distortionColor;          // 0x60
    unsigned int m_distortionFilter;    // 0x6c
    bool m_distortionFullScreen;        // 0x70
    char pad71[0x74 - 0x71];
    Color m_shadowColor;                // 0x74
    int m_shadowBlendMode;              // 0x84
    bool m_shadowFixedDirection;        // 0x88
    char pad89[0x8c - 0x89];
    void *m_shadowLightSource;          // 0x8c
    float m_shadowCullingBias;          // 0x90
    float m_staticLightIntensity;       // 0x94
    float m_dynamicLightIntensity;      // 0x98
    float m_lightRigIntensity;          // 0x9c
    Vector3 m_a0;                       // 0xa0, added to the colors of light rigs
    char padac[0xb8 - 0xac];
    unsigned int m_numWaterBlurs;       // 0xb8
    float m_reflectionScale;        // 0xbc
    float m_refractionScale;        // 0xc0
    float m_reflectionBumpScale;    // 0xc4
    float m_refractionBumpScale;    // 0xc8
    float m_fresnelBumpScale;       // 0xcc
    unsigned int m_numGlowBlurs;        // 0xd0
    Color m_glareColor;                 // 0xd4
    bool m_auras;                       // 0xe4
    char pade5[0xe8 - 0xe5];
    void *m_environmentMap;             // 0xe8
    bool m_motionBlur;                  // 0xec
    char paded[0xf0 - 0xed];
    float m_motionBlurInput;            // 0xf0
    float m_motionBlurCenterX;          // 0xf4
    float m_motionBlurCenterY;          // 0xf8
    float m_motionBlurOutput;           // 0xfc
    char pad100[0x104 - 0x100];
    float m_motionBlurTime;             // 0x104
    float m_motionBlurScale;            // 0x108
    unsigned int m_motionBlurFilter;    // 0x10c
    void *m_motionBlurMask;             // 0x110
    float m_motionBlurOutput2;          // 0x114
    float m_motionBlurOutputTime2;      // 0x118
    char pad11c[0x120 - 0x11c];
    void *m_movieStaticTexture;         // 0x120
    void *m_splineTexture;              // 0x124
    float m_splineThickness;            // 0x128
    float m_splineDensity;              // 0x12c
    bool m_freezeCoyoteProjections;     // 0x130
    char pad131[0x134 - 0x131];
    float m_psychedelicAlpha;           // 0x134
    float m_psychedelicTarget;          // 0x138
    float m_psychedelicTime;            // 0x13c
    char pad140[0x144 - 0x140];
    void *m_sortingSphereEntity;        // 0x144
    char pad148[0x158 - 0x148];
    unsigned int m_collideGroups;       // 0x158, one bit for each group of triangles that is on; provisional name
    bool m_shaderLOD;                   // 0x15c
    bool m_mirrorScene;                 // 0x15d
    unsigned char m_binaryAlphaThreshold; // 0x15e
    char pad15f[0x164 - 0x15f];
    EDomain *m_root;        // 0x164
    struct EMeshAnimManager *m_meshAnims;   // 0x168

    char pad16c[0x184 - 0x16c];
    struct EMeshNode80 *m_navigation;       // 0x184, provisional name

    struct EMeshAnimManager *GetMeshAnims() { return m_meshAnims; }
    struct EMeshNode80 *GetNavigation();    // 0x0047c3f0, provisional name
};

struct EDomain;

class EDomainManager {
public:
    EDomain *FindDomain(const char *name);
};

class ELevelManager {
public:
    ELevel *GetLevel() { return m_level; }
    EDomainManager *GetDomainManager();

    ELevel *m_level;
};

// Partial sound interface. Class name corroborated by Steam-reference RTTI;
// method names/signatures are reconstructed from observed binding dispatch.
// Unidentified slots are placeholders only. See docs/native-session-20261017.md.
class ESoundManager {
public:
    virtual void Vf00();
    virtual void Vf04();
    virtual void Vf08();
    virtual void Vf0c(void *handle);
    virtual void Vf10();
    virtual void Vf14();
    virtual void ReleaseSample(void *sample);  // 0x18, provisional name
    virtual void PurgeSoundData(const char *name, const char *suffix, bool all); // 0x1c
    virtual void *FindSound(const char *name); // 0x20; provisional name/handle type
    virtual void DeleteSound(void *sound);  // 0x24, provisional name
    virtual const char *GetSoundName(void *sound); // 0x28; observed pointer return
    virtual void *Play(void *sound, void *sound_instance, bool force); // 0x2c
    virtual void Stop(void *sound, void *entity_instance, void *sound_instance); // 0x30; handle semantics provisional
    virtual bool IsPlaying(void *sound); // 0x34; provisional method name
    virtual void StopOnInstance(void *instance); // 0x38; provisional name
    virtual int GetPlayCount(void *sound);  // 0x3c, provisional name
    virtual int GetCueLength(void *sound); // 0x40; result type/units provisional
    virtual bool HasFlag(void *sound, int flag); // 0x44
    virtual bool IsAvailable();     // 0x48; provisional name, AL result observed
    virtual void Update(float seconds);     // 0x4c, provisional name
    virtual int Vf50();
    virtual bool IsDolbyDigital();  // 0x54
    virtual void StopAll();         // 0x58; binding null-checks the manager
    virtual void StopCategory(int category);    // 0x5c
    virtual void Vf60(int category);
    virtual void MuteCategory(int category, float seconds);    // 0x64
    virtual void Vf68();
    virtual void UnmuteCategory(int category);  // 0x6c
    virtual void Vf70();
    virtual void PauseAll();         // 0x74
    virtual void PauseCategory(int category);   // 0x78
    virtual void ResumeAll();        // 0x7c
    virtual void ResumeCategory(int category);  // 0x80
    virtual void PauseNonMenu();     // 0x84
    virtual void ResumeNonMenu();    // 0x88
    virtual void PauseWorld();       // 0x8c, provisional name
    virtual void ResumeWorld();      // 0x90, provisional name
    virtual void SetCategoryVolume(int category, float volume, float time);  // 0x94
    virtual void ApplyCategoryVolume(int category, float volume);   // 0x98, provisional name
    virtual void SetMusicVolume(float volume, float time);  // 0x9c
    virtual void SetFXVolume(float volume, float time);     // 0xa0
    virtual void SetVoiceVolume(float volume, float time);  // 0xa4
    virtual void SetMasterVolume(float volume, float time); // 0xa8, provisional name
    virtual void SetDucking(bool enable);   // 0xac, provisional name
    virtual float GetTargetVolume(int category);    // 0xb0, provisional name
    virtual float GetVolume(int category);  // 0xb4, provisional name
    virtual float GetBaseLevel(int category);   // 0xb8, decibels; provisional name
    virtual int Vfbc(int category);
    // Third setter argument is an observed zero DWORD, semantic type unknown.
    virtual void SetTriggerVariable(unsigned int variable, float value, unsigned int unknown); // 0xc0
    virtual float GetTriggerVariable(unsigned int variable); // 0xc4
    virtual void SetParameterControl(const char *name, float value, void *instance, void *sound); // 0xc8; handle meanings provisional
    virtual void *NewInstance(void *owner, const Vector3 &position, void **replaced);    // 0xcc, provisional name
    virtual void DeleteInstance(void *instance, void *owner);   // 0xd0, provisional name
    virtual bool UpdateInstance(void *instance, const Vector3 &position);   // 0xd4, provisional name
    virtual void SetDistanceFactor(float factor);  // 0xd8
    virtual void SetRolloffFactor(float factor);   // 0xdc
    virtual void SetEcho(void *instance, bool enable);  // 0xe0
    virtual bool IsCategoryPlaying(void *instance, int category); // 0xe4
    virtual bool IsEntityPlayingCategory(EEntity *entity, int category); // 0xe8
    virtual void AttachInstance(EEntity *entity, void *sound_instance); // 0xec
    virtual void MuteInstance(void *owner, bool mute);  // 0xf0, provisional name
    virtual void SetListenerPosition(const Vector3 &position);  // 0xf4, provisional name
    virtual void SetListenerOrientation(const Vector3 &dir, const Vector3 &up); // 0xf8, provisional name
    virtual void Vffc();
    virtual void DumpSounds(bool all); // upstream observed slot 0x100
    virtual void DumpChannels();       // upstream observed slot 0x104
    virtual void Vf108();
    virtual void Set2DAttenuation(int value);   // 0x10c
    virtual int Vf110();
    virtual bool Vf114(int);
};

// one queued line of dialogue, partial view
struct ESayline {
    bool IsDone() { return m_done; }
    bool IsFinished() { return m_finished; }
    EScriptObject *GetSpeaker() { return m_speaker; }

    char pad0[0x18];
    bool m_done;                    // 0x18
    char pad19[0x58 - 0x19];
    EScriptObject *m_speaker;       // 0x58
    char pad5c[0x60 - 0x5c];
    bool m_finished;                // 0x60, provisional: the line has played out
};

struct ESaylineManager {
    bool IsDone(EScriptObject *speaker);
    bool Remove(bool all);
    EScriptObject *GetSpeaker();
    void RemoveSpeaker(EScriptObject *speaker);     // 0x005dd830, provisional name

    char pad0[0xc];
    bool m_resetPosition;           // 0x0c
    char padd[0x1c - 0xd];
    Vector2 m_position;             // 0x1c
    char pad24[0x3c - 0x24];
    ESayline *m_lines[2];           // 0x3c, the loops run over one slot; Remove checks both
};

struct EInputRecorder {
    void RecordUseSaveGame(const char *name);
    void PlaybackUseSaveGame(const char *name);
    void PlaybackFile(const char *name);
    void StopRecording();
    void StopPlayback();
    void Playback(const char *name, int flags);
    bool IsRecording() { return m_recording; }
    bool IsPlaying() { return m_playing; }
    bool WaitForPlayback();
    void PauseRecording(bool pause);
    void Record(const char *path);
    void RecordWithLevel(const char *name, const char *level);  // 0x0054c2c0, provisional name
    void StartRecording(const char *path);  // 0x0054bf70, provisional name
    void StartPlayback(const char *path);   // 0x0054c900, provisional name
    void PlaybackWithReset(const char *path, bool flag); // 0x0054d080, provisional name

    char pad0[5];
    bool m_active;                  // 0x05, provisional
    char pad6[0x12 - 6];
    bool m_showInfo;                // 0x12
    char pad13[0x14 - 0x13];
    bool m_stopRecording;           // 0x14
    bool m_stopPlayback;            // 0x15
    char pad16[0x19 - 0x16];
    bool m_recording;               // 0x19
    bool m_playing;                 // 0x1a
};

class ELight;

class ELightManager {
public:
    void DumpInfo();
    unsigned int FindLight(const char *name, void *mesh);
    void SetPsiLightColor(const Vector3 &color);
    ELight *Get(unsigned int handle);

    char pad0[0x48];
    EDataArray<ELight> *m_lights;   // 0x48
};

struct ECamera;

// The parts that a vertex shader for meshes is made of. They are named after their files.
enum EShaderGeometry {
    GEOMETRY_PROJECT, GEOMETRY_PROJECT_BASIS, GEOMETRY_SKIN, GEOMETRY_SKIN_BASIS, GEOMETRY_BLEND, GEOMETRY_TRANSFORM,
    NUM_SHADER_GEOMETRIES
};

enum EShaderDiffuse {
    DIFFUSE_MATERIAL, DIFFUSE_VERTEX_COLOR, DIFFUSE_LIGHT_POINT, DIFFUSE_LIGHT_SPOT, DIFFUSE_SPECULAR_LIGHT,
    DIFFUSE_SPECULAR_LIGHT_PIXEL, DIFFUSE_SPECULAR_LIGHTMAP, DIFFUSE_SPECULAR_VERTEX_COLOR, DIFFUSE_REFLECT_FRESNEL,
    DIFFUSE_PROJECT, DIFFUSE_LAYERED_FOG, DIFFUSE_EDGE_ALPHA, DIFFUSE_EDGE_LUMINANCE, DIFFUSE_INV_EDGE_ALPHA,
    DIFFUSE_INV_EDGE_LUMINANCE, DIFFUSE_NORMAL, DIFFUSE_BASIS,
    NUM_SHADER_DIFFUSES
};

enum EShaderFog { FOG_NONE, FOG_LAYERED, NUM_SHADER_FOGS };

enum EShaderTexture {
    TEXTURE_NONE, TEXTURE_COORD1, TEXTURE_COORD2, TEXTURE_COORD3, TEXTURE_COORD4,
    TEXTURE_DETAIL1, TEXTURE_DETAIL2, TEXTURE_DETAIL3, TEXTURE_TRANSFORM1, TEXTURE_TRANSFORM2, TEXTURE_TRANSFORM4,
    TEXTURE_ANIMATE1, TEXTURE_ANIMATE2, TEXTURE_ANIMATE_DETAIL1, TEXTURE_DIFFUSE_LIGHT_POINT, TEXTURE_DIFFUSE_LIGHT_SPOT,
    TEXTURE_SPECULAR_LIGHT_PIXEL, TEXTURE_LIGHTMAP1, TEXTURE_LIGHTMAP2, TEXTURE_LIGHTMAP3,
    TEXTURE_LIGHTMAP_BUMP1, TEXTURE_LIGHTMAP_BUMP2, TEXTURE_LIGHTMAP_BUMP3,
    TEXTURE_LIGHTMAP_LAYER1, TEXTURE_LIGHTMAP_LAYER2, TEXTURE_LIGHTMAP_LAYER3,
    TEXTURE_LIGHTMAP_INTERP1, TEXTURE_LIGHTMAP_INTERP2, TEXTURE_LIGHTMAP_INTERP3,
    TEXTURE_REFLECT, TEXTURE_ATTEN_LIGHT, TEXTURE_ATTEN_LIGHT_BASE, TEXTURE_ATTEN_LIGHT_BUMP,
    TEXTURE_ATTEN_LIGHT_LIGHTMAP1, TEXTURE_ATTEN_LIGHT_LIGHTMAP2, TEXTURE_ATTEN_LIGHT_LIGHTMAP3,
    TEXTURE_PROJECT, TEXTURE_PROJECT_BASE, TEXTURE_DISTORTION,
    NUM_SHADER_TEXTURES
};

// what one of the render channels shows (screen, monitors in the levels)
struct ERenderChannel {
    bool IsDeeLite();               // 0x00517cf0, provisional name
    ECamera *m_camera;              // 0x00
    unsigned int m_flags;           // 0x04
    int m_width;                    // 0x08
    int m_height;                   // 0x0c
    char pad10[0x18 - 0x10];
    float m_staticStart;            // 0x18
    float m_staticEnd;              // 0x1c
    float m_staticAmount;           // 0x20
    void *m_maskTexture;            // 0x24
    unsigned int m_filter;          // 0x28
    void *m_deeLiteTexture;         // 0x2c
    void *m_fixedTexture;           // 0x30
    EMeshEntity *m_deeLiteEntity;  // 0x34
    EMeshEntity *m_queryEntity;    // 0x38
    float m_visibility;             // 0x3c
};

class GameApp {
public:
    void SetScreenTransform(const Vector2 &scale, const Vector2 &offset, const Vector2 &size);  // 0x00528530, provisional name
    void SetScreenColor(const Color &color);      // 0x0051d050, provisional name
    // Flat images, see screen_draw.cpp. The names are provisional except for BlitTexture and BlitTextureFiltered.
    Vector2 GetTexCoordVel() { return *(Vector2 *)m_texCoordVel; }
    Vector2 GetTexCoordScale() { return *(Vector2 *)m_texCoordScale; }
    // Shaders, see shader_files.cpp. The names are provisional.
    char *ReadShaderFile(const char *name, unsigned int *size, long long *time, bool isPixelShader);  // 0x00519d70
    unsigned int LoadVertexShader(const char *name, const int *vertexFormats);  // 0x00519f20
    unsigned int LoadPixelShader(const char *name);                             // 0x0051a0c0
    bool LoadVertexShaders();                   // 0x0051a260
    bool LoadPixelShaders();                    // 0x0051a390
    void LoadMeshShaders();                     // 0x0051b660
    char *ReadGeometryModule(int geometry, unsigned int *size, long long *time);  // 0x0051cbd0
    char *ReadDiffuseModule(int diffuse, unsigned int *size, long long *time);    // 0x0051cc60
    char *ReadFogModule(int fog, unsigned int *size, long long *time);            // 0x0051cd80
    char *ReadTextureModule(int texture, unsigned int *size, long long *time);    // 0x0051cdd0
    void *GetScreenCopy();                      // 0x0050d000
    void *GetScreenCopyDepth();                 // 0x0050d020
    void *Get80f8();                            // 0x0050d040
    void DrawScreenQuad();                      // 0x0050db90
    void ClearTarget(const Color &color, const struct EPixelRect *clip);    // 0x0050df50
    void ClearDepth(const struct EPixelRect *clip);         // 0x0050e100
    void BlitTexture(void *texture, void *target, int blendMode, const Vector2 *pos, const Vector2 *scale,
                     const Color *color, float brightness, const struct EPixelRect *clip, bool meshCoords);     // 0x005163b0
    void BlitTextureFiltered(void *texture, void *target, int blendMode, int filter, const Vector2 *pos,
                             const Vector2 *scale, const Color *color, const struct EPixelRect *clip);          // 0x00516700
    void SetColorQuad(const Vector2 &size, const Vector2 &pos, const Vector2 &screen, const Color &color);      // 0x00525f00
    void SetTextureQuad(void *texture, const Vector2 &textureSize, const Vector2 &size, const Vector2 &pos,
                        const Vector2 &screen, const Color &color, float brightness, bool smooth, bool meshCoords);  // 0x00526010
    void SetFilterQuad(void *texture, const Vector2 &textureSize, const Vector2 &size, const Vector2 &pos,
                       const Vector2 &screen, int filter, const Color &color);      // 0x00526350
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
    virtual const Vector2 *GetMousePosition();           // 0x44, provisional name
    virtual void Vf48();
    virtual void Vf4c();
    virtual void UnlockAchievement(const char *name);   // 0x50

    ELevelManager *GetLevelManager() { return m_levels; }
    double GetTime() { return m_time; }
    void DeleteLater(EEntity *entity);          // provisional name
    void DeleteLater(EScriptObject *so);        // provisional name
    EPlayerEntity *GetPlayerControl() { return m_playerControl; }
    struct EScriptHolder *GetGameScript() { return m_gameScript; }
    struct EScriptHolder *Get8190() { return m_8190; }
    EWater *GetWater() { return m_water; }
    ELevel *GetLevel() { return GetLevelManager()->m_level; }
    EControlHandler *GetControlHandler(int id);
    struct ECamera *GetCamera();
    struct ECamera *GetRenderCamera();
    char *GetLevelName() { return m_levelName; }
    void SetRenderCamera(struct ECamera *cam);   // provisional name
    bool CamerasEnabled();
    void SetCurrentCamera(unsigned int index, unsigned int channel);
    struct ECamera *GetCameraByIndex(int index);
    struct ERenderChannel *GetChannel(unsigned int index);
    int FindTextureChannel(const char *name);           // 0x0050e6c0, provisional name
    void SetTransformConstants();                       // 0x0051d080, provisional name
    void SetShader_51dfb0(const Color &color, void *texture, bool other);
    void SetShader_51e310(const Color &color, void *texture, bool other);
    void SetShader_51e680(const Color &color, void *unused);
    void SetFilter_528f20(struct ETextureState *states, int count);
    void SetShader_51e990(const Color *color, class ELight *light, void *texture, void *other, bool useColor, bool half);
    void SetShader_51ef70(const Color *color, class ELight *light, void *texture, unsigned int palette, int offset, bool half);
    void SetShader_51f9a0(class ELight *light, float scale, void *texture);
    void SetShader_520400(const Color &color, void *texture, unsigned int palette, bool other, bool b5, bool b6);
    void SetLights(struct ELightList *lights, int first, const Color &color, bool cones, bool fewer);
    void SetShader_51f3d0(const Color &color, class ELight *light, void *texture, void *other, bool half, struct ELightList *lights, int first);
    void SetShader_51fe90(class ELight *light, float scale, void *texture, struct ELightList *lights, int first);
    void SetShader_520870(const Color &color, void *texture, void *second, unsigned int palette, bool b5);
    void SetShader_520cd0(const Color &color, void *texture, bool b5, struct ELightList *lights, int first);
    void SetShader_521150(const Color &color, void *texture, void *second, bool other, bool b5, bool clamp);
    void SetShader_5214a0(const Color &color, void *texture, void *second, void *third, unsigned int palette, bool b5);
    void SetShader_5217d0(const Color &color, void *texture, void *second, bool b5, struct ELightList *lights, int first);
    void SetShader_521b40(const Color &color, void *texture, void *second, bool other, bool b5);
    void SetShader_521e60(const Color &color, void *texture, void *second, void *third, bool other, bool b5);
    void SetShader_5223b0(const Color &color, void *texture, void *second, void *third, bool b5, struct ELightList *lights, int first);
    void SetShader_5226a0(struct ELightList *lights, int first);
    void SetShader_523270(const Color &color, float value, void *texture, struct ELightList *lights, int first);
    int GetAnisotropy() { float quality = m_32c; return RoundToInt(quality * 4.0); }
    void SetFogConstants();                             // 0x0051d3a0, provisional name
    void SetChannelSize(int channel, void *texture);    // 0x0050e750, provisional name
    void SetCameraType(struct ECamera *cam, unsigned int type);
    void SetCameraTypeByIndex(int index, unsigned int type);    // 0x004fa3d0, provisional name
    void SetChannelCamera(struct ECamera *cam, int channel);
    void ResetMainCamera();         // 0x00503870, provisional name
    void RefreshCameraState();          // 0x00503870, provisional name
    void PauseForMenu();                // 0x00503e10, provisional name
    void DumpEntityInfo();
    const char *GetLocalizedText(const char *id);
    EHUD *GetHUD() { return &m_hud; }
    struct ESaylineManager *GetSaylines() { return m_saylines; }
    struct EInputRecorder *GetRecorder() { return m_recorder; }
    struct EHUDCounter *GetArrowheadCounter() { return m_hudElements.m_arrowheads; }
    struct EHUDCounter *GetPsiCardCounter() { return m_hudElements.m_psiCards; }
    struct EDialogBubble *GetDialogBubble() { return m_dialogBubble; }
    struct EBunkhouseUI *GetBunkhouse() { return m_bunkhouse; }
    struct EMainMenu *GetMainMenu() { return m_mainMenu; }
    struct ECredits *GetCredits() { return m_credits; }
    ESaveManager *GetSave() { return m_save; }
    EMenuManager *GetMenus() { return m_menus; }
    int GetLanguage() { return m_language; }
    bool SetControlHandler(int id, int flags);
    const char *GetText(const char *id);        // 0x00504bf0, provisional name
    void AddFontTexturedMesh(EMeshEntity *ent, const char *text, Color color, Vector2 scale, float maxWidth, float maxHeight); // 0x00505b50, provisional name
    const char *FindText(const char *code);     // 0x00504af0, provisional name
    void ReplaceInputNames(char *text);         // 0x00504f60, provisional name
    void SaveProfiles();            // 0x004faca0, provisional name
    void PushControlHandler(int id);
    float GetGameTimePlayed();
    void RemoveAllFontTexturedMeshes();
    void ReturnToStartMenu();
    bool SetSkyBox(const char *name, int index);
    void ShowSkyBox(int index);     // 0x004ffa90, provisional name
    void SetActiveSkyBox(int index);
    void UpdateDomainSleep();
    void DestroyEmitter(class EParticleEmitter *pe);
    float GetFrameSecs() { return m_frameSecs; }
    bool IsRunningAtDF() { return m_runningAtDF; }
    bool IsOXMBuild() { return m_oxmBuild; }
    void ExitClairvoyanceCloud();
    void EnterClairvoyanceCloud(Color color);
    void ResetLevel(const char *name, bool keepState);
    float GetRealFrameSecs() { return m_realFrameSecs; }
    float GetRealFrameMs() { return m_realFrameSecs * 1000.0; }
    float GetFrameMs() { return m_frameSecs * 1000.0; }
    float GetTimeMs() { return m_time * 1000.0; }
    float GetRealTimeMs() { return m_realTime * 1000.0; }
    int GetCurrentControlHandlerId();
    struct EActionItems *GetActionItems() { return m_actionItems; }
    class EPlayer *GetPlayer() { return m_player; }
    void SetSteamRichPresence(const char *key, const char *value);
    void LoadSoundData(const char *name, bool a, bool b);
    void StartMusicCue();
    void StartStinger();
    EScriptManager *GetScriptVM() { return &m_scripts; }
    class EPathManager *GetPathManager() { return m_pathManager; }
    class EPsiBlastManager *GetPsiBlasts() { return m_psiBlasts; }
    void SetVideoVolume(int volume) { m_videoVolume = volume; }
#ifdef _M_IX86
    void PlayVideo(const char *name, void (*cb)(), bool skippable, float volume, int arg5, bool arg6); // 0x00489440
#endif
    class ETelekinesis *GetTelekinesis() { return m_telekinesis; }
    EScriptHolder *GetThoughtBubble() { return m_8190; }
    void SetClairvoyanceMask(void *texture) { m_clairvoyanceMask = texture; }
    void SetClairvoyanceFilter(unsigned int filter) { m_clairvoyanceFilter = filter; }
    void SetClairvoyanceTarget(EEntity *ent, bool camera);
    void SetSoundCameraRelative(bool relative, bool second)
    {
        m_soundCameraRelative = relative;
        m_soundCameraSecond = second;
    }


    // members of GameApp
    // start 0x8
    char pad8[0x10 - 0x8];
    EBlendShapeManager *m_blendShapes;  // 0x10
    struct EEventFileManager *m_events; // 0x14
    char pad18[0x1c - 0x18];
    class EPathManager *m_pathManager;  // 0x1c
    char pad20[0x24 - 0x20];
    int m_videoVolume;                  // 0x24
    char pad28[0x2c - 0x28];
    EDebugDisplay m_debug;              // 0x2c
    char pad30[0x38 - 0x30];
    int m_timingInfo;                   // 0x38
    char pad3c[0x55 - 0x3c];
    bool m_drawAffectors;               // 0x55, provisional name
    bool m_movieCaptureFlag;            // 0x56
    char pad57[0x5c - 0x57];
    bool m_noPlayerGlow;                // 0x5c
    char pad5d[0x65 - 0x5d];
    bool m_waterEnabled;                // 0x65
    char pad66[0x72 - 0x66];
    bool m_debugLookAt;                 // 0x72
    char pad73[0x92 - 0x73];
    bool m_92;                          // 0x92, provisional: keeps the main collision mesh cache
    char pad93[0x9b - 0x93];
    bool m_forceTextureLimit;           // 0x9b, provisional name
    char pad9c[0xa2 - 0x9c];
    unsigned char m_editableLightMode;          // 0xa2
    char pada3[0xa8 - 0xa3];
    bool m_clipScreen;                  // 0xa8, provisional name
    char pada9[0xad - 0xa9];
    bool m_ad;                          // 0xad
    bool m_ae;                          // 0xae
    char padaf[0xb2 - 0xaf];
    bool m_camerasEnabled;          // 0xb2
    char padb3[0xb9 - 0xb3];
    bool m_b9;                          // 0xb9
    bool m_subtitles;                   // 0xba
    char padbb[0xbc - 0xbb];
    bool m_compressNormalMaps;          // 0xbc, provisional name
    bool m_limitTextureMemory;          // 0xbd, provisional name
    bool m_breakOnTextureLimit;         // 0xbe, provisional name
    char padbf[0xc0 - 0xbf];
    bool m_screenshot;                  // 0xc0
    bool m_screenshotA;                 // 0xc1
    bool m_screenshotB;                 // 0xc2
    bool m_movieCapture;                // 0xc3
    char padc4[0xc6 - 0xc4];
    bool m_c6;                          // 0xc6
    char padc7[0xca - 0xc7];
    bool m_captureEnvironmentMap;       // 0xca
    bool m_refreshVertexShaders;        // 0xcb
    bool m_refreshPixelShaders;         // 0xcc
    bool m_timingInfoAll;               // 0xcd
    bool m_useTriCaches;                // 0xce, provisional name
    char padcf[0xd6 - 0xcf];
    bool m_hudHidden;                   // 0xd6
    char padd7[0xdb - 0xd7];
    bool m_packRotationKeys;            // 0xdb, provisional name
    bool m_reduceKeys;                  // 0xdc, provisional name
    char paddd[0xe5 - 0xdd];
    bool m_e5;                          // 0xe5
    char pade6[0xeb - 0xe6];
    bool m_goalDisplay;                 // 0xeb
    char padec[0xee - 0xec];
    bool m_cameraHints;                 // 0xee
    char padef[0x100 - 0xef];
    float m_gameSpeed;                  // 0x100
    char pad104[0x118 - 0x104];
    unsigned int m_environmentMapSize;  // 0x118
    float m_environmentMapTime;         // 0x11c
    char pad120[0x144 - 0x120];
    void *m_animDisplayEntity;          // 0x144
    float m_frameSecs;                  // 0x148
    float m_realFrameSecs;              // 0x14c
    double m_time;                      // 0x150
    double m_realTime;                  // 0x158, also goes on when the game is paused; provisional name
    double m_sessionStart;              // 0x160, m_time when this session started
    char pad168[0x190 - 0x168];
    unsigned int m_frameCount;          // 0x190
    struct ERenderer *m_renderer;       // 0x194
    ESoundManager *m_sound;             // 0x198
    EResourceManager *m_resources;      // 0x19c
    EWater *m_water;                    // 0x1a0
    struct ESpriteManager *m_sprites;   // 0x1a4, provisional name
    char pad1a8[0x1ac - 0x1a8];
    class ELightmaps *m_lightmaps;      // 0x1ac
    class EMeshFragmentList *m_fragments;   // 0x1b0, provisional name
    class EParticleManager *m_particles;    // 0x1b4
    ELightManager *m_lights;            // 0x1b8
    char pad1bc[0x1c0 - 0x1bc];
    struct EDecalManager *m_decals;     // 0x1c0
    class EDebugDraw *m_debugDraw;      // 0x1c4, provisional name
    class EDebugText *m_debugText;      // 0x1c8, provisional name
    ELevelManager *m_levels;            // 0x1cc
    char pad1d0[0x1dc - 0x1d0];
    EFreezeManager *m_freeze;           // 0x1dc
    class ELanguageLayout *m_languageLayout; // 0x1e0
    int m_dartTextureSize;              // 0x1e4, provisional name
    TArray<unsigned int> m_dartTextures;    // 0x1e8, provisional name
    char pad1f4[0x209 - 0x1f4];
    bool m_skipSounds;                  // 0x209
    char pad20a[0x20c - 0x20a];
    ResourceList m_fonts;               // 0x20c
    char pad224[0x228 - 0x224];
    int m_228;                          // 0x228
    char pad22c[0x230 - 0x22c];
    int m_drawList;                     // 0x230, list of fragments that is drawn; provisional name
    char pad234[0x238 - 0x234];
    int m_bonesPerVertex;               // 0x238, provisional name
    char pad23c[0x240 - 0x23c];
    float m_world[4][4];                // 0x240, provisional name
    float m_worldInverse[4][4];         // 0x280, provisional name
    float m_entityInverse[4][4];        // 0x2c0, provisional name
    class EMeshEntity *m_entity;        // 0x300, the one that is drawn; provisional name
    Vector3 m_viewer;                   // 0x304, provisional name
    float m_texCoordVel[2];             // 0x310, provisional name
    float m_texCoordScale[2];           // 0x318, provisional name
    void *m_detailTexture;              // 0x320, provisional name
    float m_detailScale[2];             // 0x324, provisional name
    float m_32c;                        // 0x32c, quality of the texture filter
    float m_330;                        // 0x330
    char pad334[0x338 - 0x334];
    // Shaders, see shader_files.cpp. They are named after their files.
    unsigned int m_xRayVertexShader;            // 0x338
    unsigned int m_diffuseColorVertexShader;    // 0x33c
    unsigned int m_spriteVertexShader;          // 0x340, for flat images
    unsigned int m_pointSpriteVertexShader;     // 0x344
    unsigned int m_zSpriteVertexShader;         // 0x348
    unsigned int m_particleVertexShader;        // 0x34c
    unsigned int m_particleNonUniformVertexShader;  // 0x350
    unsigned int m_waterVertexShader;           // 0x354
    unsigned int m_cheapWaterVertexShader;      // 0x358
    unsigned int m_baseTextureVertexShader;     // 0x35c
    unsigned int m_meshShaders[NUM_SHADER_GEOMETRIES][NUM_SHADER_DIFFUSES][NUM_SHADER_FOGS][NUM_SHADER_TEXTURES];   // 0x360
    unsigned int m_diffuseColorShader;          // 0x7fb0
    unsigned int m_diffuseColorAlphaShader;     // 0x7fb4
    // One color texture, the same with a lightmap, two color textures, the same with a lightmap;
    // then with a detail texture, then brighter.
    unsigned int m_meshPixelShaders[4][2][2];   // 0x7fb8
    unsigned int m_color2MaskShader;            // 0x7ff8
    unsigned int m_color3Shaders[2][2];         // 0x7ffc, with a detail texture, then brighter
    unsigned int m_color3LightmapShaders[2];    // 0x800c
    unsigned int m_diffuseLightBumpShader;      // 0x8014
    unsigned int m_attenLightShader;            // 0x8018
    unsigned int m_attenLightBaseShader;        // 0x801c
    unsigned int m_attenLightLightmapShader;    // 0x8020
    unsigned int m_attenLightBumpShader;        // 0x8024
    unsigned int m_filterBlitShader;            // 0x8028
    unsigned int m_luminanceTextureShader;      // 0x802c
    unsigned int m_alphaCombineBlitShader;      // 0x8030
    unsigned int m_alphaInverseCombineBlitShader;   // 0x8034
    unsigned int m_subtractBlitShader;          // 0x8038
    unsigned int m_constantAlphaBlitShader;     // 0x803c
    unsigned int m_distortionBlitShader;        // 0x8040
    unsigned int m_destAlphaShader;             // 0x8044
    char pad8048[0x804c - 0x8048];
    unsigned int m_waterShader;                 // 0x804c
    unsigned int m_cheapWaterShader;            // 0x8050
    unsigned int m_reflectCubeShaders[2];       // 0x8054, the second is brighter
    unsigned int m_specularLightShaders[2][5];  // 0x805c, brighter, then power 2, 4, 8, 16 and 32
    unsigned int m_lightmapBumpShader;          // 0x8084
    unsigned int m_lightmapInterpShader;        // 0x8088
    unsigned int m_projectBaseShader;           // 0x808c
    unsigned int m_distortionAlphaShader;       // 0x8090
    unsigned int m_edgeEnhancementShader;       // 0x8094
    unsigned int m_8098;                        // 0x8098, no file is loaded for it
    unsigned int m_screenWipeAddShader;         // 0x809c
    unsigned int m_screenWipeSubShader;         // 0x80a0
    void *m_80a4;                       // 0x80a4, a texture
    char pad80a8[0x80bc - 0x80a8];
    void *m_80bc;                       // 0x80bc, textures for lights
    void *m_80c0;                       // 0x80c0
    char pad80c4[0x80c8 - 0x80c4];
    void *m_screenCopy;                 // 0x80c8, provisional name
    char pad80cc[0x80e8 - 0x80cc];
    void *m_screenCopyDepth;            // 0x80e8, provisional name
    char pad80ec[0x80f8 - 0x80ec];
    void *m_80f8;                       // 0x80f8
    char pad80fc[0x8140 - 0x80fc];
    void *m_deeLiteTexture;             // 0x8140
    void *m_defaultTexture;             // 0x8144, used when one does not load; provisional name
    char pad8148[0x8158 - 0x8148];
    unsigned int m_screenVertices;      // 0x8158, provisional name
    char pad815c[0x8164 - 0x815c];
    unsigned int m_defaultPalette;      // 0x8164, provisional name
    char pad8168[0x8188 - 0x8168];
    struct EScriptHolder *m_gameScript; // 0x8188, owns the global game script object
    EPlayerEntity *m_playerControl;    // 0x818c
    struct EScriptHolder *m_8190;       // 0x8190
    class EFirestarting *m_firestarting; // 0x8194
    class EInvisibilityEntity *m_invisibility; // 0x8198
    char pad819c[0x81a4 - 0x819c];
    class EPsiBlastManager *m_psiBlasts; // 0x81a4
    char pad81a8[0x81b4 - 0x81a8];
    class EDomain *m_mainDomain;        // 0x81b4
    class EDomain *m_skyBoxes;          // 0x81b8, parent of the SkyBox%i domains
    char pad81bc[0x81d4 - 0x81bc];
    float m_rumbleLeftStart;            // 0x81d4
    float m_rumbleLeftEnd;              // 0x81d8
    float m_rumbleLeftInvLength;        // 0x81dc
    float m_rumbleRightStart;           // 0x81e0
    float m_rumbleRightEnd;             // 0x81e4
    float m_rumbleRightInvLength;       // 0x81e8
    Vector2 m_rumbleLeftKeys[4];        // 0x81ec, bezier control points (time, strength)
    Vector2 m_rumbleRightKeys[4];       // 0x820c
    char pad822c[0x8234 - 0x822c];
    EControlHandler *m_activeHandler;   // 0x8234
    struct EActionItems *m_actionItems; // 0x8238
    class EPlayer *m_player;                  // 0x823c
    class ETelekinesis *m_telekinesis;  // 0x8240
    EControlHandler *m_controlHandlers[20]; // 0x8244
    float m_moveInput[2];               // 0x8294
    char pad829c[0x82b0 - 0x829c];
    bool m_skipDialog;                  // 0x82b0
    char pad82b1[0x8398 - 0x82b1];
    TArray<char> m_levelFilter;         // 0x8398, a string that grows as needed
    int m_regCollectibleCount;          // 0x83a4
    char pad83a8[0x83ac - 0x83a8];
    int m_defaultFontIndex;             // 0x83ac
    void *m_83b0;                       // 0x83b0
    void *m_83b4;                       // 0x83b4
    void *m_83b8;                       // 0x83b8
    char pad83bc[0x8418 - 0x83bc];
    char pad8418[0x8420 - 0x8418];
    void *m_clawCloseSound;             // 0x8420
    void *m_clawOpenSound;              // 0x8424
    char pad8428[0x8444 - 0x8428];
    void *m_menuMoveSound;              // 0x8444
    char pad8448[0x845c - 0x8448];
    float m_soundPauseTime;             // 0x845c, provisional: while > 0 new cues start paused
    bool m_musicCuePaused;              // 0x8460
    bool m_stingerPaused;               // 0x8461
    bool m_clairvoyanceOff;             // 0x8462
    bool m_clairvoyanceOn;              // 0x8463
    char pad8464[0x8468 - 0x8464];
    void *m_clairvoyanceMask;           // 0x8468
    unsigned int m_clairvoyanceFilter;  // 0x846c
    EEntity *m_clairvoyanceTarget;      // 0x8470
    char pad8474[0x8498 - 0x8474];
    int m_reducedTextures;              // 0x8498, provisional name
    char pad849c[0x88c4 - 0x849c];
    struct EBunkhouseUI *m_bunkhouse;   // 0x88c4
    struct EMainMenu *m_mainMenu;       // 0x88c8
    char pad88cc[0x88d0 - 0x88cc];
    struct EDialogBubble *m_dialogBubble;// 0x88d0
    struct ESlideshow *m_slideshow;     // 0x88d4
    struct EScreenList88d8 *m_88d8;     // 0x88d8
    struct EScreenList88dc *m_88dc;     // 0x88dc
    char pad88e0[0x8930 - 0x88e0];
    EHUDElements m_hudElements;         // 0x8930
    char pad8954[0x895c - 0x8954];
    struct ECredits *m_credits;         // 0x895c
    char pad8960[0x89e0 - 0x8960];
    void *m_menuTexture;                // 0x89e0, provisional name
    char pad89e4[0x89f4 - 0x89e4];
    bool m_hudOverlayHidden;            // 0x89f4
    char pad89f5[0x8c64 - 0x89f5];
    EMenuManager *m_menus;              // 0x8c64
    struct EFader *m_fader;             // 0x8c68
    struct EInputRecorder *m_recorder;  // 0x8c6c
    struct ESaylineManager *m_saylines; // 0x8c70
    char pad8c74[0x8c7c - 0x8c74];
    EOverlay *m_overlay;                // 0x8c7c
    ESaveManager *m_save;               // 0x8c80
    struct ELine2DManager *m_lines2d;   // 0x8c84
    struct EText3DManager *m_text3d;    // 0x8c88
    struct ECamera *m_cameras;          // 0x8c8c, 0xab0 bytes each
    struct ECamera *m_renderCamera;     // 0x8c90
    char pad8c94[0x8c98 - 0x8c94];
    ERenderChannel m_channels[12];      // 0x8c98
    char pad8f98[0x8f9c - 0x8f98];
    class ECameraPathManager *m_cameraPaths; // 0x8f9c
    struct EMapDisplay *m_mapDisplay;   // 0x8fa0, provisional name
    char pad8fa4[0x901c - 0x8fa4];
    EEntity *m_simulatedEntity;         // 0x901c, the one that was updated last; provisional name
    char pad9020[0x9034 - 0x9020];
    bool m_levelChangePending;          // 0x9034, provisional
    union {
        struct {
            bool m_9035_0 : 1;                  // 0x9035
            bool m_9035_1 : 1;
            bool m_journalEnabled : 1;
            bool m_9035_3 : 1;
            bool m_9035_4 : 1;
            bool m_startupComplete : 1;         // the script constants also use it for less detail
        };
        struct {
            unsigned char m_unknownSoundFlags : 6;
            unsigned char m_soundCameraRelative : 1;
            unsigned char m_soundCameraSecond : 1;
        };
    };
    char pad9036[0x9154 - 0x9036];
    char m_text[0x400];                 // 0x9154, the last text from GetText; provisional name
    char pad9554[0x9570 - 0x9554];
    int m_language;                     // 0x9570
    char pad9574[0x9576 - 0x9574];
    bool m_runningAtDF;                 // 0x9576
    char pad9577[0x9579 - 0x9577];
    bool m_oxmBuild;                    // 0x9579
    char pad957a[0x9582 - 0x957a];
    bool m_breakOnRawText;              // 0x9582, provisional name
    bool m_skipLevelCheck;              // 0x9583
    bool m_productionLoading;           // 0x9584
    TArray<EEntity *> m_deletedEntities;        // 0x9588, waiting to be deleted
    TArray<EScriptObject *> m_deletedObjects;   // 0x9594, waiting to be deleted
    EHUD m_hud;                         // 0x95a0
    char m_levelName[0x98cc - 0x989a];  // 0x989a
    char m_loadingLevel[0x98fe - 0x98cc];   // 0x98cc, provisional name
    bool m_resetKeepState;              // 0x98fe, provisional: second argument of ResetLevel
    bool m_returnToStartMenu;           // 0x98ff
    bool m_resetPending;                // 0x9900
    char m_resetLevelName[300];         // 0x9901
    char pad9a2d[0x9a30 - 0x9a2d];
    int m_gameState;                    // 0x9a30
    EScriptManager m_scripts;           // 0x9a34
    EScriptManager *GetScriptManager() { return &m_scripts; }
    int GetGameState() { return m_gameState; }
    const char *GetLoadingLevel() { return m_loadingLevel; }
    struct ERunMode *GetRunMode() { return (struct ERunMode *)pad9574; }
    void GetMemoryUse(float *used, float *total);   // 0x00506690
    // end of GameApp
};

extern GameApp *g_game;

inline EScriptManager *GetScriptManager() { return &g_game->m_scripts; }


// the script object running on a Lua thread (lua_State field 0x20)
#define LUA_OWNER(L) ((EScriptObject *)(L)->unknown20)

#endif
