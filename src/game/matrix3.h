// A 3x3 matrix.
#ifndef PSY_MATRIX3_H
#define PSY_MATRIX3_H

#include "engine.h"

struct EMatrix3 {
    EMatrix3() {}
    EMatrix3(float m00, float m01, float m02, float m10, float m11, float m12, float m20, float m21, float m22)
    {
        m[0] = m00; m[1] = m01; m[2] = m02;
        m[3] = m10; m[4] = m11; m[5] = m12;
        m[6] = m20; m[7] = m21; m[8] = m22;
    }
    EMatrix3 operator*(float s) const;
    EMatrix3 operator+(const EMatrix3 &b) const;
    void operator+=(const EMatrix3 &b);
    void SubtractOuterProduct(const Vector3 &v);
    void AddOuterProduct(const Vector3 &v);

    float m[9];
};

inline EMatrix3 EMatrix3::operator*(float s) const // 0x00433c40
{
    return EMatrix3(m[0] * s, m[1] * s, m[2] * s,
                    m[3] * s, m[4] * s, m[5] * s,
                    m[6] * s, m[7] * s, m[8] * s);
}

inline EMatrix3 EMatrix3::operator+(const EMatrix3 &b) const // 0x00433d10
{
    return EMatrix3(m[0] + b.m[0], m[1] + b.m[1], m[2] + b.m[2],
                    m[3] + b.m[3], m[4] + b.m[4], m[5] + b.m[5],
                    m[6] + b.m[6], m[7] + b.m[7], m[8] + b.m[8]);
}

#endif
