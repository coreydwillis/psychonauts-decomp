// A 2x2 matrix.
#ifndef PSY_MATRIX2_H
#define PSY_MATRIX2_H

#include "engine.h"

struct EMatrix2 {
    EMatrix2() {}
    EMatrix2(float m00, float m01, float m10, float m11)
    {
        m[0] = m00; m[1] = m01;
        m[2] = m10; m[3] = m11;
    }
    EMatrix2 operator*(float s) const;
    EMatrix2 operator+(const EMatrix2 &b) const;
    void SubtractOuterProduct(const Vector2 &v);
    void AddOuterProduct(const Vector2 &v);

    float m[4];
};

inline EMatrix2 EMatrix2::operator*(float s) const // 0x0067a670
{
    return EMatrix2(m[0] * s, m[1] * s, m[2] * s, m[3] * s);
}

inline EMatrix2 EMatrix2::operator+(const EMatrix2 &b) const // 0x0067a6e0
{
    return EMatrix2(m[0] + b.m[0], m[1] + b.m[1], m[2] + b.m[2], m[3] + b.m[3]);
}

float OuterProduct1(float a, float b);                              // 0x0069c6c0
EMatrix2 OuterProduct2(const Vector2 &a, const Vector2 &b);         // 0x0069c6e0
struct EMatrix3 OuterProduct3(const Vector3 &a, const Vector3 &b);  // 0x0069c750

#endif
