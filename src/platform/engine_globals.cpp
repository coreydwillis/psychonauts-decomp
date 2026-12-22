// Portable definitions for read-only engine math constants referenced by
// matched src/game/*.cpp modules when linked into the 64-bit CMake core (#74).
// This translation unit is built only by CMakeLists.txt (not strictbuild.py).

double g_degreesToRadians = 3.14159265358979323846 / 180.0;
const float g_inverseByteMax = 1.0f / 255.0f;
