// Passes the D3DX maths imports to the portable versions shared with the native engine.
#include "../../src/platform/d3dx9_math_compat.h"

extern "C" float *recomp_d3dx(int which, void *out, const void *a, const void *b, const void *d, const float *f) {
    PsyMat4 *m = static_cast<PsyMat4 *>(out);
    const PsyMat4 *ma = static_cast<const PsyMat4 *>(a);
    const PsyQuat *qa = static_cast<const PsyQuat *>(a);
    void *r = 0;
    switch (which) {
    case 0: r = PsyD3DXVec4Transform(static_cast<PsyVec4 *>(out), static_cast<const PsyVec4 *>(a), static_cast<const PsyMat4 *>(b)); break;
    case 1: r = PsyD3DXQuaternionMultiply(static_cast<PsyQuat *>(out), qa, static_cast<const PsyQuat *>(b)); break;
    case 2: r = PsyD3DXQuaternionRotationMatrix(static_cast<PsyQuat *>(out), ma); break;
    case 3: r = PsyD3DXMatrixRotationQuaternion(m, qa); break;
    // The determinant comes second in the call.
    case 4: r = PsyD3DXMatrixInverse(m, static_cast<float *>(const_cast<void *>(a)), static_cast<const PsyMat4 *>(b)); break;
    case 5: r = PsyD3DXMatrixReflect(m, static_cast<const PsyPlane *>(a)); break;
    case 6: r = PsyD3DXMatrixOrthoRH(m, f[0], f[1], f[2], f[3]); break;
    case 7: r = PsyD3DXMatrixPerspectiveFovRH(m, f[0], f[1], f[2], f[3]); break;
    case 8: r = PsyD3DXMatrixLookAtRH(m, static_cast<const PsyVec3 *>(a), static_cast<const PsyVec3 *>(b), static_cast<const PsyVec3 *>(d)); break;
    }
    return static_cast<float *>(r);
}
