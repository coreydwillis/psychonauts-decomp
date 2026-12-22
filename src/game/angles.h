// Angles in degrees.
#ifndef ANGLES_H
#define ANGLES_H

#include <math.h>
#include "engine.h"

extern const float g_fullTurnDegrees;       // 360.0f at 0x00703cbc
extern const float g_halfTurnDegrees;       // 180.0f at 0x00703cc8
extern float g_rotationRadToDeg;            // 0x00783280

// Wraps to (-180, 180]; far-out values are reduced with fmod first.
inline float NormalizeAngle(float degrees) // 0x0042e090
{
    if (degrees > g_fullTurnDegrees + g_halfTurnDegrees || degrees <= -(g_fullTurnDegrees + g_halfTurnDegrees))
        degrees = fmodf(degrees, g_fullTurnDegrees);
    if (degrees > g_halfTurnDegrees)
        degrees -= g_fullTurnDegrees;
    if (degrees <= -g_halfTurnDegrees)
        degrees += g_fullTurnDegrees;
    return degrees;
}

inline void Vector3::NormalizeAngles() // 0x0043be60
{
    x = NormalizeAngle(x);
    y = NormalizeAngle(y);
    z = NormalizeAngle(z);
}

extern float g_vectorRadToDeg;              // 0x00783380, provisional name

inline Vector3 Vector3::ToDegrees() const // 0x0043bec0
{
    return Vector3(g_vectorRadToDeg * x, g_vectorRadToDeg * y, g_vectorRadToDeg * z);
}

inline float ACosDeg(float x) // 0x0042e1e0
{
    x = Clamp(x, -1.0f, 1.0f);
    float rad = acosf(x);
    float deg = rad * g_rotationRadToDeg;
    return NormalizeAngle(deg);
}

inline float ATan2Deg(float y, float x) // 0x0042e260
{
    float rad = atan2f(y, x);
    float deg = rad * g_rotationRadToDeg;
    return NormalizeAngle(deg);
}

#endif
