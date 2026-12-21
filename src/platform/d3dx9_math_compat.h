// Portable C++ replacements for the 9 pure-CPU D3DX9 math imports in Psychonauts.exe
// (0x006eccfa..0x006ecd2a, see docs/rendering-platform-abstraction.md #26).
//
// Zero external dependencies; follows D3DX9 row-vector (v * M) conventions so both
// the static recompilation (#43) and native 64-bit engine (#17, #42) share one math layer.

#ifndef PSY_D3DX9_MATH_COMPAT_H
#define PSY_D3DX9_MATH_COMPAT_H

struct PsyVec3 {
    float x, y, z;
};

struct PsyVec4 {
    float x, y, z, w;
};

struct PsyQuat {
    float x, y, z, w;
};

struct PsyPlane {
    float a, b, c, d;
};

struct PsyMat4 {
    float m[4][4];
};

PsyVec4 *PsyD3DXVec4Transform(PsyVec4 *out, const PsyVec4 *v, const PsyMat4 *m);
PsyQuat *PsyD3DXQuaternionMultiply(PsyQuat *out, const PsyQuat *q1, const PsyQuat *q2);
PsyQuat *PsyD3DXQuaternionRotationMatrix(PsyQuat *out, const PsyMat4 *m);
PsyMat4 *PsyD3DXMatrixRotationQuaternion(PsyMat4 *out, const PsyQuat *q);
PsyMat4 *PsyD3DXMatrixInverse(PsyMat4 *out, float *determinant, const PsyMat4 *m);
PsyMat4 *PsyD3DXMatrixReflect(PsyMat4 *out, const PsyPlane *plane);
PsyMat4 *PsyD3DXMatrixOrthoRH(PsyMat4 *out, float w, float h, float zn, float zf);
PsyMat4 *PsyD3DXMatrixPerspectiveFovRH(PsyMat4 *out, float fovy, float aspect, float zn, float zf);
PsyMat4 *PsyD3DXMatrixLookAtRH(PsyMat4 *out, const PsyVec3 *eye, const PsyVec3 *at, const PsyVec3 *up);

#endif
