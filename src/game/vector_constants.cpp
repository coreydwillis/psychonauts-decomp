// The fixed directions and rotations of the engine, in the order in which the game sets them when
// it starts. The values are the original ones, the names are provisional.
#include "engine.h"
#include "angle_constants.h"

// 0x007952f8. This file has no copy of the first factor with less precision.
static const double g_rotationPi = PI;
double g_rotationDegToRad = g_rotationPi / 180.0;       // 0x00795308
double g_vectorRadToDeg = 180.0 / g_rotationPi;         // 0x00795300
float g_vectorRadToDegF = g_vectorRadToDeg;             // 0x007952f8
Vector2 g_origin(0.0f, 0.0f);                           // 0x007952b0
Vector3 g_zeroVector(0.0f, 0.0f, 0.0f);                 // 0x007952b8
Color g_black(0.0f, 0.0f, 0.0f, 0.0f);                  // 0x007952c4, black that is not visible
Vector3 g_unitX(1.0f, 0.0f, 0.0f);                      // 0x007952d4
Vector3 g_unitY(0.0f, 1.0f, 0.0f);                      // 0x007952e0
Vector3 g_unitZ(0.0f, 0.0f, 1.0f);                      // 0x007952ec

static const double g_quatPi = PI;
double g_quatDegToRad = g_quatPi / 180.0;               // 0x00795328
double g_quatRadToDeg = 180.0 / g_quatPi;               // 0x00795338
float g_quatRadToDegF = g_quatRadToDeg;                 // 0x00795330
EQuat g_identityQuat(0.0f, 0.0f, 0.0f, 1.0f);           // 0x00795318
