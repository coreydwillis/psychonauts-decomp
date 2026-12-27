// Directions as colors and as numbers of 8 bits. Names are provisional.
#ifndef NORMAL_MAPS_H
#define NORMAL_MAPS_H

#include <math.h>
#include "engine.h"
#include "geometry.h"
#include "angles.h"

extern double g_radiansPerDegree;           // 0x0078ba30, set at the start

static const float STRAIGHT_UP = 90.0f;     // 0x00708398

inline float SinDegrees(float degrees) { return (float)sin(degrees * g_radiansPerDegree); }
inline float CosDegrees(float degrees) { return (float)cos(degrees * g_radiansPerDegree); }

// A vector as a length and two angles in degrees.
struct ESphericalVector {
    ESphericalVector(float length, float yaw, float pitch) : m_length(length), m_yaw(yaw), m_pitch(pitch) {}
    Vector3 ToVector() const // 0x004d4d90
    {
        float x = -m_length * SinDegrees(m_yaw) * SinDegrees(STRAIGHT_UP + m_pitch);
        float y = -m_length * CosDegrees(STRAIGHT_UP + m_pitch);
        float z = -m_length * CosDegrees(m_yaw) * SinDegrees(STRAIGHT_UP + m_pitch);
        return Vector3(x, y, z);
    }

    float m_length;                 // 0x00
    float m_yaw;                    // 0x04
    float m_pitch;                  // 0x08
};

inline unsigned int DirectionToColor(const Vector3 &direction) // 0x00485150
{
    unsigned int r = RoundToInt((direction.x + 1.0) * 127.5);
    unsigned int g = RoundToInt((direction.y + 1.0) * 127.5);
    unsigned int b = RoundToInt((direction.z + 1.0) * 127.5);
    unsigned int a = 255;
    return (a << 24) | (r << 16) | (g << 8) | b;
}

inline Vector3 ColorToDirection(unsigned int color) // 0x004851f0
{
    unsigned char r = (color >> 16) & 0xff;
    unsigned char g = (color >> 8) & 0xff;
    unsigned char b = color & 0xff;
    return Vector3(r / 127.5 - 1.0, g / 127.5 - 1.0, b / 127.5 - 1.0);
}

Vector3 GetIndexedDirection(int index);                     // 0x00682c10

// As a length and two angles, see ESphericalVector.
inline Vector3 Vector3::ToSpherical() const // 0x0042e140
{
    float length = Length();
    float azimuth = ATan2Deg(-x, -z);
    float pitch = NormalizeAngle(ACosDeg(SafeDivide(-y, length)) - STRAIGHT_UP);
    return Vector3(length, azimuth, pitch);
}

#endif
