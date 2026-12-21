// Small math helpers called by script bindings; names follow those callers.
#include "engine.h"
#include "classes.h"
#include <math.h>

// Reference constants kept external: 360.0f at 0x00703cbc, 180.0f at
// 0x00703cc8, and the degrees-to-radians double at 0x00795328.
extern const float g_fullTurnDegrees;
extern const float g_halfTurnDegrees;
extern double g_degreesToRadians;

// 0x0042e090. Wraps to (-180, 180]; far-out values are reduced with fmod first.
float NormalizeAngle(float degrees)
{
    if (degrees > g_fullTurnDegrees + g_halfTurnDegrees || degrees <= -(g_fullTurnDegrees + g_halfTurnDegrees))
        degrees = fmodf(degrees, g_fullTurnDegrees);
    if (degrees > g_halfTurnDegrees)
        degrees -= g_fullTurnDegrees;
    if (degrees <= -g_halfTurnDegrees)
        degrees += g_fullTurnDegrees;
    return degrees;
}

// 0x0069f650. Angle in degrees; a negative half angle is shifted by 180.
void EQuat::SetAxisAngle(const EAxisAngle &aa)
{
    float half = aa.angle * 0.5;
    if (half < 0.0)
        half += 180.0;
    float s = sin(half * g_degreesToRadians);
    x = aa.axis.x * s;
    y = aa.axis.y * s;
    z = aa.axis.z * s;
    w = cos(half * g_degreesToRadians);
}

// 1/255 at 0x007037cc.
extern const float g_inverseByteMax;

struct PackedColor {
    unsigned char r, g, b, a;
};

// 0x0041c5c0. 0xAARRGGBB to normalized floats.
Color UnpackColor(unsigned int packed)
{
    PackedColor c;
    c.r = (packed >> 16) & 0xff;
    c.g = (packed >> 8) & 0xff;
    c.b = packed & 0xff;
    c.a = packed >> 24;
    return Color(c.r * g_inverseByteMax, c.g * g_inverseByteMax, c.b * g_inverseByteMax, c.a * g_inverseByteMax);
}
