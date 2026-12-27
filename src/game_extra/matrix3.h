// A 3x3 matrix.
#ifndef PSY_MATRIX3_H
#define PSY_MATRIX3_H

#include "engine.h"

struct EMat3 {
    EMat3() {}
    EMat3(float m00, float m01, float m02, float m10, float m11, float m12, float m20, float m21, float m22)
    {
        m[0] = m00; m[1] = m01; m[2] = m02;
        m[3] = m10; m[4] = m11; m[5] = m12;
        m[6] = m20; m[7] = m21; m[8] = m22;
    }
    EMat3 operator*(float s) const;
    EMat3 operator+(const EMat3 &b) const;
    void operator+=(const EMat3 &b);
    void CovarianceTranslateToLocal(const EVec3 &v);
    void CovarianceTranslateFromLocal(const EVec3 &v);

    float m[9];
};

inline EMat3 EMat3::operator*(float s) const // 0x00433c40
{
    return EMat3(m[0] * s, m[1] * s, m[2] * s,
                    m[3] * s, m[4] * s, m[5] * s,
                    m[6] * s, m[7] * s, m[8] * s);
}

inline EMat3 EMat3::operator+(const EMat3 &b) const // 0x00433d10
{
    return EMat3(m[0] + b.m[0], m[1] + b.m[1], m[2] + b.m[2],
                    m[3] + b.m[3], m[4] + b.m[4], m[5] + b.m[5],
                    m[6] + b.m[6], m[7] + b.m[7], m[8] + b.m[8]);
}

#endif
