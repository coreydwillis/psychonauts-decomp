// Pictures in memory, before they become textures. Names are provisional.
#include <string.h>
#include "engine.h"
#include "picture.h"

EPicture::EPicture() // 0x006ab700
{
    m_points = 0;
    m_width = 0;
    m_height = 0;
    m_format = -1;
    m_fileFormat = -1;
    m_hasAlpha = false;
    m_borrowed = false;
    m_16 = false;
    m_18 = 0;
    m_1c = 0;
    m_20 = 0;
}

EPicture::~EPicture() // 0x006ab780
{
    Free();
}

void EPicture::Free() // 0x006ab7a0
{
    if (m_points && !m_borrowed) {
        delete[] (EMemStorage *)m_points;
        m_points = 0;
    }
    delete[] (EMemStorage *)m_20;
    m_20 = 0;
    m_width = 0;
    m_height = 0;
    m_format = -1;
    m_fileFormat = -1;
}

// Without "points", the content is not set. Without "copy", the picture uses the points of the
// caller.
bool EPicture::Create(int width, int height, int format, void *points, bool copy) // 0x006ab830
{
    m_16 = false;
    m_18 = 1;
    m_format = format;
    m_fileFormat = format;
    int bits = GetBits();
    if (!points || copy) {
        m_points = new (0x17) EMemStorage[width * height * (bits / 8)];
        if (copy)
            memcpy(m_points, points, width * height * (bits / 8));
    } else {
        m_points = points;
        m_borrowed = true;
    }
    m_width = width;
    m_height = height;
    if (format == 0 || format == 3 || format == 2)
        m_hasAlpha = true;
    else
        m_hasAlpha = false;
    return true;
}

// Per point.
int EPicture::GetBits() // 0x006ab920
{
    switch (m_format) {
    case 6: case 7:
        return 8;
    case 2: case 3: case 5:
        return 16;
    case 1:
        return 24;
    case 0:
        return 32;
    }
    return 0;
}

// Makes a copy with another size. Only for 24 bits per point.
EPicture *EPicture::Resize(int width, int height) // 0x006ab990
{
    if (m_format != 1)
        return 0;
    int theSize = GetBits() >> 3;
    EPicture *spriteResult = new EPicture;
    spriteResult->Create(width, height, m_format, 0, false);
    unsigned int oldStepX = (m_width << 16) / width;
    unsigned int nPartX = oldStepX & 0xffff;
    oldStepX >>= 16;
    unsigned int oStepY = (m_height << 16) / height;
    unsigned int thePartY = oStepY & 0xffff;
    oStepY >>= 16;
    char *lTo = (char *)spriteResult->m_points;
    char *spriteDrawFrom = (char *)m_points;
    spriteDrawFrom += m_width * theSize * (oStepY >> 1);
    unsigned int newSumY = thePartY >> 1;
    char *point1;
    unsigned int uSumX;
    for (int spriteY = 0; spriteY < height; spriteY++) {
        point1 = spriteDrawFrom;
        point1 += (oldStepX >> 1) * theSize;
        uSumX = nPartX >> 2;
        for (int x = 0; x < width; x++) {
            memcpy(lTo, point1, theSize);
            lTo += theSize;
            point1 += theSize * oldStepX;
            uSumX += nPartX;
            if (uSumX & 0xffff0000) {
                point1 += theSize;
                uSumX &= 0xffff;
            }
        }
        spriteDrawFrom += m_width * theSize * oStepY;
        newSumY += thePartY;
        if (newSumY & 0xffff0000) {
            spriteDrawFrom += m_width * theSize;
            newSumY &= 0xffff;
        }
    }
    return spriteResult;
}

void ETgaReader::Reset() // 0x006abb80
{
    m_picture = 0;
    m_flipY = false;
    m_flipX = false;
    m_232 = false;
    m_234 = 0.0f;
    m_238 = 0.0f;
}
