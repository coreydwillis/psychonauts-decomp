// Rotation conversions reconstructed from the supported Steam PE32.
#include "engine.h"

// the D3DX9 import, reached through its thunk
extern "C" EQuat *__stdcall D3DXQuaternionMultiply(EQuat *out, const EQuat *q1, const EQuat *q2);

Vector3 EAxisAngle::ToEuler() const // 0x0069bdb0
{
    EQuat q;
    q.SetAxisAngle(*this);
    return q.ToEuler();
}

// the stack layout keeps a 16-byte local that is not used
EAxisAngle Vector3::ToAxisAngle() const // 0x0069bd30
{
    EAxisAngle axis;
    EQuat q(0.0f, 0.0f, 0.0f, 1.0f);
    q.SetEuler(*this);
    return q.ToAxisAngle();
}

EQuat EQuat::operator*(const EQuat &q) const // 0x0069f320
{
    EQuat r(0.0f, 0.0f, 0.0f, 1.0f);
    D3DXQuaternionMultiply(&r, &q, this);
    return r;
}
