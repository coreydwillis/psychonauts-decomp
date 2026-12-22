// Products and sums of matrices.
#include "engine.h"
#include "matrix3.h"

EMatrix SSEMultiply(const EMatrix &a, const EMatrix &b);    // 0x006932d0, provisional name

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
        return EMatrix(b.m[0][0] * m[0][0] + b.m[0][1] * m[1][0] + b.m[0][2] * m[2][0] + b.m[0][3] * m[3][0],
                       b.m[0][0] * m[0][1] + b.m[0][1] * m[1][1] + b.m[0][2] * m[2][1] + b.m[0][3] * m[3][1],
                       b.m[0][0] * m[0][2] + b.m[0][1] * m[1][2] + b.m[0][2] * m[2][2] + b.m[0][3] * m[3][2],
                       b.m[0][0] * m[0][3] + b.m[0][1] * m[1][3] + b.m[0][2] * m[2][3] + b.m[0][3] * m[3][3],
                       b.m[1][0] * m[0][0] + b.m[1][1] * m[1][0] + b.m[1][2] * m[2][0] + b.m[1][3] * m[3][0],
                       b.m[1][0] * m[0][1] + b.m[1][1] * m[1][1] + b.m[1][2] * m[2][1] + b.m[1][3] * m[3][1],
                       b.m[1][0] * m[0][2] + b.m[1][1] * m[1][2] + b.m[1][2] * m[2][2] + b.m[1][3] * m[3][2],
                       b.m[1][0] * m[0][3] + b.m[1][1] * m[1][3] + b.m[1][2] * m[2][3] + b.m[1][3] * m[3][3],
                       b.m[2][0] * m[0][0] + b.m[2][1] * m[1][0] + b.m[2][2] * m[2][0] + b.m[2][3] * m[3][0],
                       b.m[2][0] * m[0][1] + b.m[2][1] * m[1][1] + b.m[2][2] * m[2][1] + b.m[2][3] * m[3][1],
                       b.m[2][0] * m[0][2] + b.m[2][1] * m[1][2] + b.m[2][2] * m[2][2] + b.m[2][3] * m[3][2],
                       b.m[2][0] * m[0][3] + b.m[2][1] * m[1][3] + b.m[2][2] * m[2][3] + b.m[2][3] * m[3][3],
                       b.m[3][0] * m[0][0] + b.m[3][1] * m[1][0] + b.m[3][2] * m[2][0] + b.m[3][3] * m[3][0],
                       b.m[3][0] * m[0][1] + b.m[3][1] * m[1][1] + b.m[3][2] * m[2][1] + b.m[3][3] * m[3][1],
                       b.m[3][0] * m[0][2] + b.m[3][1] * m[1][2] + b.m[3][2] * m[2][2] + b.m[3][3] * m[3][2],
                       b.m[3][0] * m[0][3] + b.m[3][1] * m[1][3] + b.m[3][2] * m[2][3] + b.m[3][3] * m[3][3]);
}

// Scales the three axes and keeps the position.
void EMatrix::ScaleAxes(float x, float y, float z) // 0x0043c020
{
    Set(x * m[0][0], x * m[0][1], x * m[0][2], x * m[0][3],
        y * m[1][0], y * m[1][1], y * m[1][2], y * m[1][3],
        z * m[2][0], z * m[2][1], z * m[2][2], z * m[2][3],
        m[3][0], m[3][1], m[3][2], m[3][3]);
}
