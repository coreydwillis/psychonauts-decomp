// Products and sums of matrices.
#include "engine.h"
#include "matrix3.h"

EMatrix SSEMultiply(const EMatrix &a, const EMatrix &b);    // 0x006932d0, provisional name

EMatrix3 EMatrix3::operator*(float s) const // 0x00433c40
{
    return EMatrix3(s * m[0], s * m[1], s * m[2],
                    s * m[3], s * m[4], s * m[5],
                    s * m[6], s * m[7], s * m[8]);
}

EMatrix3 EMatrix3::operator+(const EMatrix3 &b) const // 0x00433d10
{
    return EMatrix3(m[0] + b.m[0], m[1] + b.m[1], m[2] + b.m[2],
                    m[3] + b.m[3], m[4] + b.m[4], m[5] + b.m[5],
                    m[6] + b.m[6], m[7] + b.m[7], m[8] + b.m[8]);
}

void EMatrix3::operator+=(const EMatrix3 &b) // 0x00433e00
{
    const float *from = b.m;
    float *to = m;
    for (int i = 0; i < 9; i++)
        to[i] += from[i];
}

// Applies b first, then this matrix.
EMatrix EMatrix::operator*(const EMatrix &b) const // 0x00433e50
{
    if (g_useSSE)
        return SSEMultiply(*this, b);
    else
        return EMatrix(m[0][0] * b.m[0][0] + m[1][0] * b.m[0][1] + m[2][0] * b.m[0][2] + m[3][0] * b.m[0][3],
                       m[0][1] * b.m[0][0] + m[1][1] * b.m[0][1] + m[2][1] * b.m[0][2] + m[3][1] * b.m[0][3],
                       m[0][2] * b.m[0][0] + m[1][2] * b.m[0][1] + m[2][2] * b.m[0][2] + m[3][2] * b.m[0][3],
                       m[0][3] * b.m[0][0] + m[1][3] * b.m[0][1] + m[2][3] * b.m[0][2] + m[3][3] * b.m[0][3],
                       m[0][0] * b.m[1][0] + m[1][0] * b.m[1][1] + m[2][0] * b.m[1][2] + m[3][0] * b.m[1][3],
                       m[0][1] * b.m[1][0] + m[1][1] * b.m[1][1] + m[2][1] * b.m[1][2] + m[3][1] * b.m[1][3],
                       m[0][2] * b.m[1][0] + m[1][2] * b.m[1][1] + m[2][2] * b.m[1][2] + m[3][2] * b.m[1][3],
                       m[0][3] * b.m[1][0] + m[1][3] * b.m[1][1] + m[2][3] * b.m[1][2] + m[3][3] * b.m[1][3],
                       m[0][0] * b.m[2][0] + m[1][0] * b.m[2][1] + m[2][0] * b.m[2][2] + m[3][0] * b.m[2][3],
                       m[0][1] * b.m[2][0] + m[1][1] * b.m[2][1] + m[2][1] * b.m[2][2] + m[3][1] * b.m[2][3],
                       m[0][2] * b.m[2][0] + m[1][2] * b.m[2][1] + m[2][2] * b.m[2][2] + m[3][2] * b.m[2][3],
                       m[0][3] * b.m[2][0] + m[1][3] * b.m[2][1] + m[2][3] * b.m[2][2] + m[3][3] * b.m[2][3],
                       m[0][0] * b.m[3][0] + m[1][0] * b.m[3][1] + m[2][0] * b.m[3][2] + m[3][0] * b.m[3][3],
                       m[0][1] * b.m[3][0] + m[1][1] * b.m[3][1] + m[2][1] * b.m[3][2] + m[3][1] * b.m[3][3],
                       m[0][2] * b.m[3][0] + m[1][2] * b.m[3][1] + m[2][2] * b.m[3][2] + m[3][2] * b.m[3][3],
                       m[0][3] * b.m[3][0] + m[1][3] * b.m[3][1] + m[2][3] * b.m[3][2] + m[3][3] * b.m[3][3]);
}
