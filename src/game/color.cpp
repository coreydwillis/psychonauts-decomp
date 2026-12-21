// Out-of-line Color helpers.
#include "engine.h"

Color &Color::operator*=(float s)
{
    r *= s;
    g *= s;
    b *= s;
    a *= s;
    return *this;
}

Color &Color::operator/=(float s)
{
    float inv = 1.0f / s;
    r *= inv;
    g *= inv;
    b *= inv;
    a *= inv;
    return *this;
}
