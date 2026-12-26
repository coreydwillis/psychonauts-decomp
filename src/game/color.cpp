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
