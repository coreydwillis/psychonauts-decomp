// Angles in degrees.
#ifndef ANGLES_H
#define ANGLES_H

#include <math.h>

extern const float g_fullTurnDegrees;       // 360.0f at 0x00703cbc
extern const float g_halfTurnDegrees;       // 180.0f at 0x00703cc8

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

#endif
