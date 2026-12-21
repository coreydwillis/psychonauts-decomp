// Portable replacements for the 9 D3DX9 math imports used by Psychonauts.exe.
#include "d3dx9_math_compat.h"

#include <math.h>
#include <string.h>

PsyVec4 *PsyD3DXVec4Transform(PsyVec4 *out, const PsyVec4 *v, const PsyMat4 *m)
{
    PsyVec4 r;
    r.x = v->x * m->m[0][0] + v->y * m->m[1][0] + v->z * m->m[2][0] + v->w * m->m[3][0];
    r.y = v->x * m->m[0][1] + v->y * m->m[1][1] + v->z * m->m[2][1] + v->w * m->m[3][1];
    r.z = v->x * m->m[0][2] + v->y * m->m[1][2] + v->z * m->m[2][2] + v->w * m->m[3][2];
    r.w = v->x * m->m[0][3] + v->y * m->m[1][3] + v->z * m->m[2][3] + v->w * m->m[3][3];
    *out = r;
    return out;
}

// D3DX9 convention: D3DXQuaternionMultiply(out, Q1, Q2) produces Q2 * Q1 in Hamilton order
// so that rotating by Q1 then Q2 matches M(Q1) * M(Q2) for row vectors.
PsyQuat *PsyD3DXQuaternionMultiply(PsyQuat *out, const PsyQuat *q1, const PsyQuat *q2)
{
    PsyQuat r;
    r.x = q2->w * q1->x + q2->x * q1->w + q2->y * q1->z - q2->z * q1->y;
    r.y = q2->w * q1->y - q2->x * q1->z + q2->y * q1->w + q2->z * q1->x;
    r.z = q2->w * q1->z + q2->x * q1->y - q2->y * q1->x + q2->z * q1->w;
    r.w = q2->w * q1->w - q2->x * q1->x - q2->y * q1->y - q2->z * q1->z;
    *out = r;
    return out;
}

PsyMat4 *PsyD3DXMatrixRotationQuaternion(PsyMat4 *out, const PsyQuat *q)
{
    float xx = q->x * q->x;
    float yy = q->y * q->y;
    float zz = q->z * q->z;
    float xy = q->x * q->y;
    float xz = q->x * q->z;
    float yz = q->y * q->z;
    float wx = q->w * q->x;
    float wy = q->w * q->y;
    float wz = q->w * q->z;

    out->m[0][0] = 1.0f - 2.0f * (yy + zz);
    out->m[0][1] = 2.0f * (xy + wz);
    out->m[0][2] = 2.0f * (xz - wy);
    out->m[0][3] = 0.0f;

    out->m[1][0] = 2.0f * (xy - wz);
    out->m[1][1] = 1.0f - 2.0f * (xx + zz);
    out->m[1][2] = 2.0f * (yz + wx);
    out->m[1][3] = 0.0f;

    out->m[2][0] = 2.0f * (xz + wy);
    out->m[2][1] = 2.0f * (yz - wx);
    out->m[2][2] = 1.0f - 2.0f * (xx + yy);
    out->m[2][3] = 0.0f;

    out->m[3][0] = 0.0f;
    out->m[3][1] = 0.0f;
    out->m[3][2] = 0.0f;
    out->m[3][3] = 1.0f;
    return out;
}

PsyQuat *PsyD3DXQuaternionRotationMatrix(PsyQuat *out, const PsyMat4 *m)
{
    float trace = m->m[0][0] + m->m[1][1] + m->m[2][2];
    PsyQuat r;
    if (trace > 0.0f) {
        float s = sqrtf(trace + 1.0f);
        r.w = 0.5f * s;
        float inv = 0.5f / s;
        r.x = (m->m[1][2] - m->m[2][1]) * inv;
        r.y = (m->m[2][0] - m->m[0][2]) * inv;
        r.z = (m->m[0][1] - m->m[1][0]) * inv;
    } else if (m->m[0][0] >= m->m[1][1] && m->m[0][0] >= m->m[2][2]) {
        float s = sqrtf(1.0f + m->m[0][0] - m->m[1][1] - m->m[2][2]);
        r.x = 0.5f * s;
        float inv = 0.5f / s;
        r.y = (m->m[0][1] + m->m[1][0]) * inv;
        r.z = (m->m[0][2] + m->m[2][0]) * inv;
        r.w = (m->m[1][2] - m->m[2][1]) * inv;
    } else if (m->m[1][1] >= m->m[2][2]) {
        float s = sqrtf(1.0f + m->m[1][1] - m->m[0][0] - m->m[2][2]);
        r.y = 0.5f * s;
        float inv = 0.5f / s;
        r.x = (m->m[0][1] + m->m[1][0]) * inv;
        r.z = (m->m[1][2] + m->m[2][1]) * inv;
        r.w = (m->m[2][0] - m->m[0][2]) * inv;
    } else {
        float s = sqrtf(1.0f + m->m[2][2] - m->m[0][0] - m->m[1][1]);
        r.z = 0.5f * s;
        float inv = 0.5f / s;
        r.x = (m->m[0][2] + m->m[2][0]) * inv;
        r.y = (m->m[1][2] + m->m[2][1]) * inv;
        r.w = (m->m[0][1] - m->m[1][0]) * inv;
    }
    *out = r;
    return out;
}

PsyMat4 *PsyD3DXMatrixInverse(PsyMat4 *out, float *determinant, const PsyMat4 *m)
{
    const float *a = &m->m[0][0];
    float inv[16];

    inv[0]  =  a[5]*a[10]*a[15] - a[5]*a[11]*a[14] - a[9]*a[6]*a[15] + a[9]*a[7]*a[14] + a[13]*a[6]*a[11] - a[13]*a[7]*a[10];
    inv[4]  = -a[4]*a[10]*a[15] + a[4]*a[11]*a[14] + a[8]*a[6]*a[15] - a[8]*a[7]*a[14] - a[12]*a[6]*a[11] + a[12]*a[7]*a[10];
    inv[8]  =  a[4]*a[9]*a[15]  - a[4]*a[11]*a[13] - a[8]*a[5]*a[15] + a[8]*a[7]*a[13] + a[12]*a[5]*a[11] - a[12]*a[7]*a[9];
    inv[12] = -a[4]*a[9]*a[14]  + a[4]*a[10]*a[13] + a[8]*a[5]*a[14] - a[8]*a[6]*a[13] - a[12]*a[5]*a[10] + a[12]*a[6]*a[9];

    inv[1]  = -a[1]*a[10]*a[15] + a[1]*a[11]*a[14] + a[9]*a[2]*a[15] - a[9]*a[3]*a[14] - a[13]*a[2]*a[11] + a[13]*a[3]*a[10];
    inv[5]  =  a[0]*a[10]*a[15] - a[0]*a[11]*a[14] - a[8]*a[2]*a[15] + a[8]*a[3]*a[14] + a[12]*a[2]*a[11] - a[12]*a[3]*a[10];
    inv[9]  = -a[0]*a[9]*a[15]  + a[0]*a[11]*a[13] + a[8]*a[1]*a[15] - a[8]*a[3]*a[13] - a[12]*a[1]*a[11] + a[12]*a[3]*a[9];
    inv[13] =  a[0]*a[9]*a[14]  - a[0]*a[10]*a[13] - a[8]*a[1]*a[14] + a[8]*a[2]*a[13] + a[12]*a[1]*a[10] - a[12]*a[2]*a[9];

    inv[2]  =  a[1]*a[6]*a[15]  - a[1]*a[7]*a[14]  - a[5]*a[2]*a[15] + a[5]*a[3]*a[14] + a[13]*a[2]*a[7]  - a[13]*a[3]*a[6];
    inv[6]  = -a[0]*a[6]*a[15]  + a[0]*a[7]*a[14]  + a[4]*a[2]*a[15] - a[4]*a[3]*a[14] - a[12]*a[2]*a[7]  + a[12]*a[3]*a[6];
    inv[10] =  a[0]*a[5]*a[15]  - a[0]*a[7]*a[13]  - a[4]*a[1]*a[15] + a[4]*a[3]*a[13] + a[12]*a[1]*a[7]  - a[12]*a[3]*a[5];
    inv[14] = -a[0]*a[5]*a[14]  + a[0]*a[6]*a[13]  + a[4]*a[1]*a[14] - a[4]*a[2]*a[13] - a[12]*a[1]*a[6]  + a[12]*a[2]*a[5];

    inv[3]  = -a[1]*a[6]*a[11]  + a[1]*a[7]*a[10]  + a[5]*a[2]*a[11] - a[5]*a[3]*a[10] - a[9]*a[2]*a[7]   + a[9]*a[3]*a[6];
    inv[7]  =  a[0]*a[6]*a[11]  - a[0]*a[7]*a[10]  - a[4]*a[2]*a[11] + a[4]*a[3]*a[10] + a[8]*a[2]*a[7]   - a[8]*a[3]*a[6];
    inv[11] = -a[0]*a[5]*a[11]  + a[0]*a[7]*a[9]   + a[4]*a[1]*a[11] - a[4]*a[3]*a[9]  - a[8]*a[1]*a[7]   + a[8]*a[3]*a[5];
    inv[15] =  a[0]*a[5]*a[10]  - a[0]*a[6]*a[9]   - a[4]*a[1]*a[10] + a[4]*a[2]*a[9]  + a[8]*a[1]*a[6]   - a[8]*a[2]*a[5];

    float det = a[0]*inv[0] + a[1]*inv[4] + a[2]*inv[8] + a[3]*inv[12];
    if (determinant)
        *determinant = det;
    if (fabsf(det) < 1e-12f)
        return 0;

    float invDet = 1.0f / det;
    float *dst = &out->m[0][0];
    for (int i = 0; i < 16; ++i)
        dst[i] = inv[i] * invDet;
    return out;
}

PsyMat4 *PsyD3DXMatrixReflect(PsyMat4 *out, const PsyPlane *plane)
{
    float len = sqrtf(plane->a * plane->a + plane->b * plane->b + plane->c * plane->c);
    float inv = len > 0.0f ? (1.0f / len) : 0.0f;
    float a = plane->a * inv;
    float b = plane->b * inv;
    float c = plane->c * inv;
    float d = plane->d * inv;

    out->m[0][0] = -2.0f * a * a + 1.0f;
    out->m[0][1] = -2.0f * b * a;
    out->m[0][2] = -2.0f * c * a;
    out->m[0][3] = 0.0f;

    out->m[1][0] = -2.0f * a * b;
    out->m[1][1] = -2.0f * b * b + 1.0f;
    out->m[1][2] = -2.0f * c * b;
    out->m[1][3] = 0.0f;

    out->m[2][0] = -2.0f * a * c;
    out->m[2][1] = -2.0f * b * c;
    out->m[2][2] = -2.0f * c * c + 1.0f;
    out->m[2][3] = 0.0f;

    out->m[3][0] = -2.0f * a * d;
    out->m[3][1] = -2.0f * b * d;
    out->m[3][2] = -2.0f * c * d;
    out->m[3][3] = 1.0f;
    return out;
}

PsyMat4 *PsyD3DXMatrixOrthoRH(PsyMat4 *out, float w, float h, float zn, float zf)
{
    memset(out, 0, sizeof(*out));
    out->m[0][0] = 2.0f / w;
    out->m[1][1] = 2.0f / h;
    out->m[2][2] = 1.0f / (zn - zf);
    out->m[3][2] = zn / (zn - zf);
    out->m[3][3] = 1.0f;
    return out;
}

PsyMat4 *PsyD3DXMatrixPerspectiveFovRH(PsyMat4 *out, float fovy, float aspect, float zn, float zf)
{
    memset(out, 0, sizeof(*out));
    float yScale = 1.0f / tanf(fovy * 0.5f);
    float xScale = yScale / aspect;
    out->m[0][0] = xScale;
    out->m[1][1] = yScale;
    out->m[2][2] = zf / (zn - zf);
    out->m[2][3] = -1.0f;
    out->m[3][2] = (zn * zf) / (zn - zf);
    return out;
}

static PsyVec3 vec3_norm(PsyVec3 v)
{
    float len = sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
    if (len > 0.0f) {
        float inv = 1.0f / len;
        v.x *= inv;
        v.y *= inv;
        v.z *= inv;
    }
    return v;
}

static PsyVec3 vec3_cross(PsyVec3 a, PsyVec3 b)
{
    PsyVec3 r = { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x };
    return r;
}

static float vec3_dot(PsyVec3 a, PsyVec3 b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

PsyMat4 *PsyD3DXMatrixLookAtRH(PsyMat4 *out, const PsyVec3 *eye, const PsyVec3 *at, const PsyVec3 *up)
{
    PsyVec3 diff = { eye->x - at->x, eye->y - at->y, eye->z - at->z };
    PsyVec3 zaxis = vec3_norm(diff);
    PsyVec3 xaxis = vec3_norm(vec3_cross(*up, zaxis));
    PsyVec3 yaxis = vec3_cross(zaxis, xaxis);

    out->m[0][0] = xaxis.x;  out->m[0][1] = yaxis.x;  out->m[0][2] = zaxis.x;  out->m[0][3] = 0.0f;
    out->m[1][0] = xaxis.y;  out->m[1][1] = yaxis.y;  out->m[1][2] = zaxis.y;  out->m[1][3] = 0.0f;
    out->m[2][0] = xaxis.z;  out->m[2][1] = yaxis.z;  out->m[2][2] = zaxis.z;  out->m[2][3] = 0.0f;
    out->m[3][0] = -vec3_dot(xaxis, *eye);
    out->m[3][1] = -vec3_dot(yaxis, *eye);
    out->m[3][2] = -vec3_dot(zaxis, *eye);
    out->m[3][3] = 1.0f;
    return out;
}
