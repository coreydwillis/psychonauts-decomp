// Factors between degrees and radians.
#ifndef ANGLE_CONSTANTS_H
#define ANGLE_CONSTANTS_H

static const double PI = 3.14159265358979323846;

// Most of the original files with angles have their own copy of these, made by a common header.
#define ANGLE_CONSTANTS(prefix) \
    static const double prefix##Pi = PI; \
    double prefix##DegToRad = prefix##Pi / 180.0; \
    double prefix##RadToDeg = 180.0 / prefix##Pi; \
    float prefix##DegToRadF = prefix##DegToRad; \
    float prefix##RadToDegF = prefix##RadToDeg;

#endif
