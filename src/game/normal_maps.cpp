// Normal maps with 256 directions instead of 32 bits per point. Names are provisional.
#include "engine.h"
#include "classes.h"
#include "angles.h"
#include "normal_maps.h"

enum { DIRECTIONS = 256 };

inline void Swap(float &a, float &b)
{
    float old = a;
    a = b;
    b = old;
}

static const float NEAR_EPSILON = 1e-5f;    // 0x0071c80c
static const float FULL_TURN = 360.0f;      // 0x0071c814
static const float RIGHT_ANGLE = 90.0f;     // 0x0071c824

struct EDirection : Vector3 {
    EDirection() { x = y = z = 0.0f; }
    void operator=(const Vector3 &other) { *(Vector3 *)this = other; }
};

// Makes the palette with the directions, or 0.
unsigned int EResourceManager::CreateDirectionPalette() // 0x00482510
{
    unsigned int palette = g_game->m_renderer->CreatePalette();
    if (!palette)
        return 0;
    unsigned int *colors = g_game->m_renderer->LockPalette(palette);
    for (int i = 0; i < DIRECTIONS; i++) {
        Vector3 direction = GetIndexedDirection(i);
        colors[i] = DirectionToColor(direction);
    }
    g_game->m_renderer->UnlockPalette(palette);
    return palette;
}

// Makes a copy with one byte per point. "average" and "worst" get the errors in degrees.
void *EResourceManager::ReduceNormalMap(void *texture, float *average, float *worst) // 0x004825b0
{
    int uFormat = g_game->m_renderer->GetTextureFormat(texture);
    unsigned int dstWidth, uHeight;
    g_game->m_renderer->GetTextureSize(texture, (int *)&dstWidth, (int *)&uHeight);
    int uLevels = g_game->m_renderer->GetTextureLevels(texture);
    void *dstReduced = g_game->m_renderer->CreateTexture(14, dstWidth, uHeight, uLevels, 0, 0);
    if (!dstReduced)
        return 0;
    EDirection directions[DIRECTIONS];
    for (int uI = 0; uI < DIRECTIONS; uI++) {
        Vector3 direction = GetIndexedDirection(uI);
        unsigned int nColor = DirectionToColor(direction);
        direction = ColorToDirection(nColor);
        direction.Normalize();
        directions[uI] = direction;
    }
    float theTotal = 0.0f;
    float drawMost = 0.0f;
    int count = 0;
    for (int uLevel = 0; uLevel < uLevels; uLevel++) {
        unsigned int nFromPitch, iToPitch;
        unsigned int *pFrom = (unsigned int *)g_game->m_renderer->LockTexture(texture, uLevel, (int *)&nFromPitch, true, 0);
        unsigned char *theTo = (unsigned char *)g_game->m_renderer->LockTexture(dstReduced, uLevel, (int *)&iToPitch, false, 0);
        nFromPitch /= sizeof(unsigned int);
        float error;
        for (int nY = 0; nY < (int)uHeight; nY++) {
            for (int x = 0; x < (int)dstWidth; x++) {
                Vector3 normal = ColorToDirection(pFrom[nY * nFromPitch + x]);
                normal.Normalize();
                int nIndex = FindDirection(normal, directions, &error);
                theTo[nY * iToPitch + x] = nIndex;
                theTotal += error;
                drawMost = Max(drawMost, error);
                count++;
            }
        }
        g_game->m_renderer->UnlockTexture(texture, uLevel, true, 0);
        g_game->m_renderer->UnlockTexture(dstReduced, uLevel, true, 0);
        dstWidth >>= 1;
        uHeight >>= 1;
    }
    theTotal = theTotal / count;
    if (average)
        *average = theTotal;
    if (worst)
        *worst = drawMost;
    return dstReduced;
}

// The closest of the 256 directions. "error" gets the angle to it in degrees.
int EResourceManager::FindDirection(Vector3 &normal, Vector3 *directions, float *error) // 0x00483a40
{
    int best = -1;
    float curBestDot = -1.0f;
    for (int uI = 0; uI < DIRECTIONS; uI++) {
        Vector3 &direction = directions[uI];
        float dot = normal.Dot(direction);
        if (dot > curBestDot) {
            best = uI;
            curBestDot = dot;
        }
        if (dot > 1.0f - NEAR_EPSILON)
            break;
    }
    if (error)
        *error = Abs(ACosDeg(curBestDot));
    return best;
}

// 16 steps around and 16 up, closer to each other near straight up.
Vector3 GetIndexedDirection(int index) // 0x00682c10
{
    float curPower = 1.5f;
    int uColumn = index & 0xf;
    int row = (index & 0xf0) >> 4;
    float dAcross = uColumn / 16.0;
    float up = row / 16.0;
    float spriteYaw = dAcross * FULL_TURN;
    if (row & 1)
        spriteYaw = NormalizeAngle(FULL_TURN / 32.0 + spriteYaw);
    float curPitch = (1.0f - powf(up, curPower)) * RIGHT_ANGLE;
    ESphericalVector theSpherical = ESphericalVector(1.0f, spriteYaw, curPitch);
    Vector3 direction = theSpherical.ToVector();
    Swap(direction.y, direction.z);
    if (IsNear(curPitch, RIGHT_ANGLE, NEAR_EPSILON))
        direction.Set(0.0f, 0.0f, 1.0f);
    return direction;
}
