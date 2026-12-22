// The fixed matrices, directions and rotations of the engine, in the order in which the game sets
// them when it starts. The values are the original ones, the names are provisional.
#include "engine.h"
#include "matrix3.h"
#include "angle_constants.h"

// 0x007933c0
ANGLE_CONSTANTS(g_geometry)

// 0x00793444
ANGLE_CONSTANTS(g_matrix)
EMatrix g_identityMatrix(1.0f, 0.0f, 0.0f, 0.0f,        // 0x007933e0
                         0.0f, 1.0f, 0.0f, 0.0f,
                         0.0f, 0.0f, 1.0f, 0.0f,
                         0.0f, 0.0f, 0.0f, 1.0f);
EMatrix3 g_identityMatrix3(1.0f, 0.0f, 0.0f,            // 0x00793420
                           0.0f, 1.0f, 0.0f,
                           0.0f, 0.0f, 1.0f);
EMatrix g_zeroMatrix(0.0f, 0.0f, 0.0f, 0.0f,            // 0x00793450
                     0.0f, 0.0f, 0.0f, 0.0f,
                     0.0f, 0.0f, 0.0f, 0.0f,
                     0.0f, 0.0f, 0.0f, 0.0f);

// 0x00793508
ANGLE_CONSTANTS(g_random)
