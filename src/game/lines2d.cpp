// Lines on the screen, drawn as a row of small images. Names are provisional.
#include <math.h>
#include "engine.h"
#include "geometry.h"
#include "sprites.h"
#include "lines2d.h"

extern ERect g_wholeImage;                  // 0x007915ec
extern ERect g_wholeTexture;                // 0x007915fc

static const float g_lineEpsilon = 1e-5f;

void ELine2DManager::Clear() // 0x00555380
{
    for (int i = 0; i < MAX_LINES; i++) {
        ELine2D *line = m_lines->ElementTryToGet(m_lineIds[i].m_id);
        if (!line)
            continue;
        m_lines->ElementDeleteByID(line->m_dataId);
    }
}

void ELine2DManager::Dispose() // 0x005553e0
{
    Clear();
    if (m_lineIds) {
        delete[] m_lineIds;
        m_lineIds = 0;
    }
    if (m_lines) {
        delete m_lines;
        m_lines = 0;
    }
}

// OB-032: the line in the last place gets -1, the value for "no room".
int ELine2DManager::Add(const ELine2D &line) // 0x005554d0
{
    if (m_lines->m_count + 1 > MAX_LINES)
        return -1;
    unsigned int nId = m_lines->ElementNew();
    if (!nId)
        return -1;
    ELine2D *added = m_lines->ElementGet(nId);
    added->m_width = line.m_width;
    added->m_color = line.m_color;
    added->m_to = line.m_to;
    added->m_from = line.m_from;
    added->m_fadeTime = line.m_fadeTime;
    added->m_layer = line.m_layer;
    m_lineIds[m_next].m_id = nId;
    m_next++;
    if (m_next >= MAX_LINES)
        m_next = 0;
    return m_next - 1;
}

inline void ELine2DManager::DrawCurve(const ECurve &curve, int steps, const Color &color, float startWidth, float endWidth, int layer) // 0x00555cf0
{
    Color lineColor = color;
    float drawAlpha = lineColor.a;
    Vector3 theFrom = curve.Evaluate(0.0f);
    EZeroVector3 curTo;
    float step = 1.0f / steps;
    float dT = step;
    float myGrowth = (endWidth - startWidth) / steps;
    float dWidth = startWidth;
    for (int rI = 0; rI < steps; rI++) {
        (Vector3 &)curTo = curve.Evaluate(dT);
        DrawLine(theFrom, curTo, dWidth, dWidth + myGrowth, lineColor, layer);
        dT += step;
        dWidth += myGrowth;
        theFrom = curTo;
    }
    lineColor.a = drawAlpha;
}

void ELine2DManager::DrawCurve(const Vector3 *points, int count, int steps, float width, const Color &color, int layer, const int *corners, const float *widths) // 0x005555d0
{
    ECurve dstCurve;
    int i = 0;
    int iBefore = 0;
    int iAfter = 2;
    int dwLast = 3;
    EZeroVector3 drawP[4];
    if (corners) {
        for (i = 1; i < count - 2; i++) {
            if (corners[iAfter] == 0) {
                (Vector3 &)drawP[0] = corners[i] == 1 ? points[i] : points[iBefore];
                (Vector3 &)drawP[1] = points[i];
                (Vector3 &)drawP[2] = points[iAfter];
                (Vector3 &)drawP[3] = corners[dwLast] == 1 ? points[iAfter] : points[dwLast];
                if ((drawP[2] - drawP[1]).LengthSq() > g_lineEpsilon * g_lineEpsilon) {
                    dstCurve.SetPoints(drawP, corners[i] ? -1.0f : 0.0f, 0.0f, 0.0f);
                    if (widths)
                        DrawCurve(dstCurve, steps, color, widths[i] * width, widths[iAfter] * width, layer);
                    else
                        DrawCurve(dstCurve, steps, color, m_width * width, m_width * width, layer);
                }
            }
            if (i)
                iBefore++;
            if (iAfter < count - 1)
                iAfter++;
            if (dwLast < count - 1)
                dwLast++;
        }
    } else {
        for (i = 1; i < count - 2; i++) {
            (Vector3 &)drawP[0] = points[iBefore];
            (Vector3 &)drawP[1] = points[i];
            (Vector3 &)drawP[2] = points[iAfter];
            (Vector3 &)drawP[3] = points[dwLast];
            dstCurve.SetPoints(drawP);
            DrawCurve(dstCurve, steps, width, color, layer);
            if (i)
                iBefore++;
            if (iAfter < count - 1)
                iAfter++;
            if (dwLast < count - 1)
                dwLast++;
        }
    }
}

void ELine2DManager::DrawCurve(const ECurve &curve, int steps, float width, const Color &color, int layer) // 0x005559d0
{
    Vector3 theFrom = curve.Evaluate(0.0f);
    EZeroVector3 curTo;
    float step = 1.0f / steps;
    float dT = step;
    for (int uI = 0; uI < steps; uI++) {
        (Vector3 &)curTo = curve.Evaluate(dT);
        Vector3 delta = curTo - theFrom;
        float fDensity = 0.5f;
        float dCount = delta.GetLength() * fDensity;
        float dPart = 1.0f / dCount;
        if (m_fromCorner) {
            for (float s = 0.0f; s < 1.0; s += dPart) {
                Vector3 at = theFrom + delta * s;
                g_game->m_sprites->Draw(m_texture, at.x - m_textureWidth * 0.5f * width, at.y - m_textureHeight * 0.5f * width,
                    layer, g_wholeImage, &color, &g_origin, &Vector2(width, width), 0.0f, 0, 0, 0, 0);
            }
        } else {
            Vector2 pivot(m_textureWidth / 2.0f, m_textureWidth / 2.0f);
            for (float s = 0.0f; s < 1.0; s += dPart) {
                Vector3 theAt = theFrom + delta * s;
                g_game->m_sprites->Draw(m_texture, theAt.x, theAt.y, layer, g_wholeTexture, &color, &pivot, &Vector2(width, width), 0.0f, 0, 0, 0, 0);
            }
        }
        dT += step;
        theFrom = curTo;
    }
}

void ELine2DManager::DrawLine(const Vector3 &from, const Vector3 &to, float startWidth, float endWidth, const Color &color, int layer) // 0x00555e00
{
    Vector2 cPivot(m_textureWidth / 2.0f, m_textureWidth / 2.0f);
    Vector3 myDelta = to - from;
    float fDensity = 0.4f;
    float theCount = myDelta.GetLength() * fDensity;
    float theAverage = (startWidth + endWidth) * 0.5f;
    float dLength = theCount;
    int changes = (int)(dLength / (theAverage / 15.0f));
    if (changes == 0)
        changes = 1;
    float unused = (float)changes;
    float outGrowth = (startWidth - endWidth) / changes;
    float localWidth = startWidth;
    float localPart = 1.0f / theCount;
    for (float newS = 0.0f; newS < 1.0; newS += localPart) {
        Vector3 at = from + myDelta * newS;
        g_game->m_sprites->Draw(m_texture, at.x, at.y, layer, g_wholeTexture, &color, &cPivot, &Vector2(localWidth, localWidth), 0.0f, 0, 0, 0, 0);
        localWidth += outGrowth;
    }
}

void ELine2DManager::DrawLine(Vector2 from, Vector2 to, float width, const Color &color, int layer) // 0x00555fa0
{
    Vector2 delta = to - from;
    float fDensity = 0.6f;
    float dCount = delta.Length() * fDensity;
    float dPart = 1.0f / dCount;
    if (m_fromCorner) {
        for (float s = 0.0f; s < 1.0; s += dPart) {
            Vector2 at = from + delta * s;
            g_game->m_sprites->Draw(m_texture, at.x - m_textureWidth * 0.5f * width, at.y - m_textureHeight * 0.5f * width,
                layer, g_wholeImage, &color, &g_origin, &Vector2(width, width), 0.0f, 0, 0, 0, 0);
        }
    } else {
        Vector2 pivot(0.0f, 0.0f);
        for (float s = 0.0f; s < 1.0; s += dPart) {
            Vector2 theAt = from + delta * s;
            g_game->m_sprites->Draw(m_texture, theAt.x, theAt.y, layer, g_wholeTexture, &color, &pivot, &Vector2(width, width), 0.0f, 0, 0, 0, 0);
        }
    }
}

// OB-033: a removed line is never deleted if it has a fade time.
void ELine2DManager::DrawAll() // 0x00556200
{
    if (!m_texture)
        return;
    float ms = g_game->m_frameSecs * 1000.0f;
    for (int i = 0; i < MAX_LINES; i++) {
        ELine2D *pLine = m_lines->ElementTryToGet(m_lineIds[i].m_id);
        if (!pLine)
            continue;
        pLine->m_life += ms;
        float curT = pLine->m_life / pLine->m_fadeTime;
        if (curT > 1.0)
            curT = 1.0f;
        pLine->m_color.a = pLine->m_removing ? 1.0 - curT : curT;
        Vector2 pivot(m_textureWidth / 2.0f, m_textureWidth / 2.0f);
        Vector2 newDelta = pLine->m_to - pLine->m_from;
        float fDensity = fabsf((1.0f - pLine->m_width) * 0.5f) + 0.2f;
        float dCount = newDelta.Length() * fDensity;
        float spritePart = 1.0f / dCount;
        for (float newS = 0.0f; newS < 1.0; newS += spritePart) {
            Vector2 at = pLine->m_from + newDelta * newS;
            g_game->m_sprites->Draw(m_texture, at.x, at.y, pLine->m_layer, g_wholeTexture, &pLine->m_color, &pivot, &Vector2(pLine->m_width, pLine->m_width), 0.0f, 0, 0, 0, 0);
        }
        if (pLine->m_fadeTime <= 0.0 && pLine->m_removing)
            m_lines->ElementDeleteByID(pLine->m_dataId);
    }
}
