// A 2x2 matrix.
#ifndef PSY_MATRIX2_H
#define PSY_MATRIX2_H

#include "engine.h"

struct EMat2 {
    EMat2() {}
    EMat2(float m00, float m01, float m10, float m11)
    {
        m[0] = m00; m[1] = m01;
        m[2] = m10; m[3] = m11;
    }
    EMat2 operator*(float s) const;
    EMat2 operator+(const EMat2 &b) const;
    void CovarianceTranslateToLocal(const EVec2 &v);
    void CovarianceTranslateFromLocal(const EVec2 &v);

    float m[4];
};

inline EMat2 EMat2::operator*(float s) const // 0x0067a670
{
    return EMat2(m[0] * s, m[1] * s, m[2] * s, m[3] * s);
}

inline EMat2 EMat2::operator+(const EMat2 &b) const // 0x0067a6e0
{
    return EMat2(m[0] + b.m[0], m[1] + b.m[1], m[2] + b.m[2], m[3] + b.m[3]);
}

float OuterProduct1(float a, float b);                              // 0x0069c6c0
EMat2 OuterProduct2(const EVec2 &a, const EVec2 &b);         // 0x0069c6e0
struct EMat3 OuterProduct3(const EVec3 &a, const EVec3 &b);  // 0x0069c750

#endif
