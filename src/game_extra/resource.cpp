// One texture of the game with its frames, and how textures get into memory. Names are
// provisional.
#include <math.h>
#include <string.h>
#include "engine.h"
#include "classes.h"
#include "diagnostic.h"
#include "estring.h"
#include "file_stream.h"
#include "picture.h"
#include "win32.h"

enum { NEVER_REDUCE = 0x7fffffff };

const char *g_textureFormatNames[15] = {    // 0x0077e7f0
    "8888", "0888", "4444", "1555", "0555", "565", "A8", "L8", "AL8", "DXT1", "DXT3", "DXT5",
    "V8U8", "V16U16", "P8"
};

bool SplitPath(const char *path, char *folder, char *file);     // 0x006a6fa0

void EGameTexture::SetPlayMode(int mode, float timeMs, int loops) // 0x00428a40
{
    if (!m_anim)
        return;
    m_anim->m_playMode = mode;
    m_anim->m_startTime = timeMs;
    switch (mode) {
    case EAnimTexture::LOOP:
    case EAnimTexture::ONCE:
    case EAnimTexture::PING_PONG:
    case EAnimTexture::PING_PONG_TO_START:
    case EAnimTexture::PING_PONG_TO_END:
        m_anim->m_frame = 0.0f;
        m_anim->m_forward = true;
        break;
    case EAnimTexture::INTRO_LOOP:
        m_anim->m_frame = 0.0f;
        if (loops >= 0 && loops < m_anim->m_frameCount)
            m_anim->m_loopFrame = loops;
        else if (loops < m_anim->m_frameCount)
            m_anim->m_loopFrame = m_anim->m_frameCount - 1;
        m_anim->m_forward = true;
        break;
    case EAnimTexture::PING_PONG_ONCE:
        m_anim->m_frame = m_anim->m_frameCount - 1;
        m_anim->m_forward = false;
        break;
    }
}

bool EGameTexture::HasAlpha() // 0x00428b50
{
    return g_game->m_renderer->ContainsAlpha(m_data[0]);
}

bool EGameTexture::HasBinaryAlpha() // 0x00428b80
{
    return g_game->m_renderer->ContainsBinaryAlpha(m_data[0]);
}

int EGameTexture::GetTextureFormat() // 0x00428bb0
{
    return g_game->m_renderer->GetTextureFormat(m_data[0]);
}

const char *EGameTexture::GetTextureFormatString() // 0x00428be0
{
    return g_textureFormatNames[GetTextureFormat()];
}

// The bytes of all frames.
int EGameTexture::GetTextureSize() // 0x00428c00
{
    int total = 0;
    for (int i = 0; i < GetFrameCount(); i++)
        total += g_game->m_renderer->GetTextureSize(m_data[i], 0);
    return total;
}

float EGameTexture::Unused428c80() // 0x00428c80
{
    return 0.0f;
}

void EGameTexture::Validate() // 0x00428c90
{
}

// How much a texture should stay as it is when memory is low, from its name.
int EGameTexture::GetVisualImportance() // 0x00428ca0
{
    if (m_importance != -1)
        return m_importance;
    m_importance = 0;
    if (strstr(GetName(), "_ch1.") || strstr(GetName(), "_ch2.") || strstr(GetName(), "_ch3.") || strstr(GetName(), "_ch4."))
        m_importance = 10;
    if (strstr(GetName(), "figment") || strstr(GetName(), "cobweb"))
        m_importance = 20;
    if (strstr(GetName(), "detail"))
        m_importance = 30;
    if (strstr(GetName(), "_norm") || strstr(GetName(), "bump") || strstr(GetName(), "water\\"))
        m_importance = 40;
    if (strstr(GetName(), "characters\\"))
        m_importance = 50;
    if (IsLocked())
        m_importance = 60;
    if (strstr(GetName(), "lightmaps\\"))
        m_importance = 70;
    if (strstr(GetName(), "dart\\"))
        m_importance = 80;
    if (strstr(GetName(), "fonts\\") || strstr(GetName(), "hud\\") || strstr(GetName(), "ui\\")
        || strstr(GetName(), "loading_screens\\") || strstr(GetName(), "icons\\") || strstr(GetName(), "tutorialbox")
        || strstr(GetName(), "vault_reel_") || strstr(GetName(), "projector_icon") || strstr(GetName(), "saylinecloud"))
        m_importance = NEVER_REDUCE;
    if (IsProcedural())
        m_importance = NEVER_REDUCE;
    return m_importance;
}

// Higher for textures with more points. 0 if the texture is small.
int EGameTexture::GetMemoryImportance() // 0x00429010
{
    if (m_sizeScore != -1)
        return m_sizeScore;
    m_sizeScore = 0;
    unsigned int width, height;
    g_game->m_renderer->GetTextureSize(m_data[0], (int *)&width, (int *)&height);
    unsigned int side = Min(width, height);
    if (side >= 512)
        m_sizeScore = 25;
    else if (side >= 256)
        m_sizeScore = 20;
    else if (side >= 128)
        m_sizeScore = 15;
    else if (side >= 64)
        m_sizeScore = 10;
    return m_sizeScore;
}

void EGameTexture::WriteToTempPackFile(EStream *out) // 0x004290d0
{
    for (int i = 0; i < GetFrameCount(); i++) {
        g_game->m_renderer->WriteTextureToPackFile(m_data[i], out, m_palette);
        g_game->m_renderer->DeleteTexture((unsigned int)m_data[i], false);
    }
}

// Reads the frames into the textures that WriteAndRelease released.
void EGameTexture::ReadFromTempPackFile(EFileReader *in) // 0x00429160
{
    for (int i = 0; i < GetFrameCount(); i++) {
        unsigned int *palette = 0;
        g_game->m_renderer->ReadTextureFromPackFile(in, &palette, &m_data[i]);
        if (palette)
            m_palette = palette;
    }
}

void EGameTexture::WriteToPackFile(EStream *out) // 0x004291f0
{
    out->Transfer(this, sizeof(*this), 1);
    if (m_name)
        out->StreamString_2b((char *)m_name, 0x104);
    if (m_anim) {
        m_anim->Transfer(out);
    }
    for (int i = 0; i < GetFrameCount(); i++)
        g_game->m_renderer->WriteTextureToPackFile(m_data[i], out, m_palette);
}

void EGameTexture::ReadFromPackFile(EFileReader *in) // 0x004292d0
{
    int i;
    {
        void *handle = m_handle;
        in->Transfer(this, sizeof(*this), 1);
        m_handle = handle;
    }
    if (m_name) {
        char name[0x104];
        in->StreamString_2b(name, 0x104);
        m_name = StrDup(name, 0x17);
    }
    if (m_anim) {
        m_anim = new EAnimTexture[1];
        m_anim->Transfer(in);
        if (strstr(GetName(), "ui_icons") && strstr(GetName(), "flipper")) {
            m_anim->m_frame = 0.0f;
            m_anim->m_playMode = EAnimTexture::STOPPED;
        }
    }
    m_data = (void **)new EFramePointer[GetFrameCount()];
    for (i = 0; i < GetFrameCount(); i++) {
        unsigned int *palette = 0;
        m_data[i] = g_game->m_renderer->ReadTextureFromPackFile(in, &palette, 0);
        if (palette)
            m_palette = palette;
    }
}

// Finds the texture in a file. Uses the smaller copy of a normal map if it is newer.
bool EGameTextureManager::LoadRendererTexture(const char *name, unsigned int flags, void **texture, unsigned int *palette) // 0x00480620
{
    *texture = 0;
    *palette = 0;
    if (g_diagnosticFileFactory->Exists(name, 1) && !strstr(name, "lightmap")) {
        if (g_game->m_compressNormalMaps && strstr(name, "_norm.")) {
            char copyName[0x104];
            if (SplitPath(name, 0, copyName) && g_diagnosticFileFactory->Exists(copyName, 4)) {
                DiagnosticFile *theFile = g_diagnosticFileFactory->Open(name, 0x400, 1);
                DiagnosticFile *copy = g_diagnosticFileFactory->Open(copyName, 0x400, 4);
                __int64 fileTime = theFile ? theFile->GetFiletime() : 0;
                __int64 copyTime = copy ? copy->GetFiletime() : 0;
                theFile->Close();
                copy->Close();
                if (copyTime > fileTime) {
                    int category = flags & 0xff0000;
                    *texture = g_game->m_renderer->LoadTextureFromDDS(g_diagnosticFileFactory->GetFullPath(copyName, 4, 0, 0), category, palette);
                    g_game->m_renderer->FreePalette(*palette);
                    *palette = 0;
                }
            }
        }
        if (!*texture) {
            int textureFlags = (flags & 2) ? 1 : 0;
            textureFlags |= (flags & 0x10) ? 2 : 0;
            textureFlags |= flags & 0xff0000;
            *texture = g_game->m_renderer->LoadTextureFromDDS(name, textureFlags, palette);
        }
        if (*texture)
            return true;
        return false;
    }
    char nPath[0x104];
    strncpy(nPath, name, 0x104);
    char *extension = strrchr(nPath, '.');
    if (!extension)
        return false;
    strncpy(extension + 1, "tga", 4);
    if (DiagnosticFile *pictureFile = g_diagnosticFileFactory->Open(nPath, 0x400, 0)) {
        ETGAFile reader;
        EBitmap *picture = new EBitmap;
        if (!reader.ETGAFile::ReadImage(pictureFile, picture)) {
            pictureFile->Close();
            delete picture;
            picture = 0;
            return false;
        }
        pictureFile->Close();
        *texture = registerBitmap(picture, flags, false, true);
        delete picture;
        picture = 0;
        if (!*texture)
            return false;
        return true;
    }
    return false;
}

bool EGameTextureManager::LoadGameTexture(const char *name, EGameTexture *resource) // 0x00480b50
{
    char dwPath[0x104];
    strncpy(dwPath, name, 0x104);
    char *extension = strrchr(dwPath, '.');
    if (!extension)
        return false;
    strncpy(extension + 1, "atx", 4);
    if (g_diagnosticFileFactory->Exists(dwPath, (g_game->GetRunMode()->m_skipLevelCheck ? 2 : 0) + 1))
        return LoadATXTexture(name, dwPath, resource);
    void *pTexture;
    unsigned int palette;
    if (!LoadRendererTexture(name, resource->m_flags, &pTexture, &palette))
        return false;
    Unused480ce0(name);
    resource->m_name = StrDup(name, 0x17);
    resource->m_data = (void **)new (0x17) EMemStorage[sizeof(void *)];
    resource->m_data[0] = pTexture;
    if (palette) {
        resource->m_palette = (unsigned int *)new (0x17) EMemStorage[sizeof(unsigned int)];
        resource->m_palette[0] = palette;
    }
    return true;
}

void EGameTextureManager::Unused480ce0(const char *) // 0x00480ce0
{
}

// Drops the largest level of the least important textures until "size" bytes are free.
void EGameTextureManager::AutoReduceTextures(unsigned int size) // 0x00483690
{
    if (!g_game->m_limitTextureMemory)
        return;
    while (true) {
        float vUsed, curTotal;
        g_game->GetRetailMemState(&vUsed, &curTotal);
        if (!g_game->m_forceTextureLimit && curTotal - vUsed >= size)
            return;
        EGameTexture *pBest = 0;
        int nBestScore = 0x80000000;
        int i;
        EGameTexture *newResource;
        for (i = 0, newResource = &m_resources->m_data[i]; i <= m_resources->m_lastIndex; i++, newResource++) {
            if (!m_resources->ElementIsUsed(newResource))
                continue;
            if (newResource->GetMemoryImportance() == 0 || newResource->GetVisualImportance() == NEVER_REDUCE)
                continue;
            int score = newResource->GetMemoryImportance() - newResource->GetVisualImportance();
            if (!pBest || score > nBestScore) {
                pBest = newResource;
                nBestScore = score;
            }
        }
        if (!pBest)
            return;
        int reducedBefore = g_game->m_reducedTextures;
        for (i = 0; i < pBest->GetFrameCount(); i++) {
            int oldSize = g_game->m_renderer->GetTextureSize(pBest->m_data[i], 0);
            if (g_game->m_renderer->ReduceTexture(pBest->m_data[i], 1)) {
                pBest->m_sizeScore = -1;
                g_game->m_reducedTextures = g_game->m_reducedTextures + 1;
                int newSize = g_game->m_renderer->GetTextureSize(pBest->m_data[i], 0);
                pBest->m_savedBytes += oldSize - newSize;
            } else
                pBest->m_importance = NEVER_REDUCE;
        }
        if (g_game->m_breakOnTextureLimit && reducedBefore == 0 && g_game->m_reducedTextures)
            g_game->m_scripts.Break(EString(0, "Out of memory, reducing texture at run time: %s", pBest->m_name).GetText(), 0);
    }
}

// Makes a texture with sides that are powers of two.
void *EGameTextureManager::registerBitmap(EBitmap *picture, unsigned int flags, bool raw, bool allLevels) // 0x00483b00
{
    int myWidth = 1;
    int dstWidth = picture->m_width;
    int curRest = dstWidth;
    while (curRest > 1) {
        curRest >>= 1;
        myWidth <<= 1;
    }
    if (myWidth > dstWidth)
        myWidth >>= 1;
    if (!myWidth)
        return 0;
    float fScaleX = (float)dstWidth / myWidth;
    int oldHeight = 1;
    int dwHeight = picture->m_height;
    curRest = dwHeight;
    while (curRest > 1) {
        curRest >>= 1;
        oldHeight <<= 1;
    }
    if (oldHeight > dwHeight)
        oldHeight >>= 1;
    float aScaleY = (float)dwHeight / oldHeight;
    bool oldIsScaled = true;
    int curFormat;
    curFormat = picture->GetFormat();
    int oldTextureFlags = (flags & 2) ? 1 : 0;
    oldTextureFlags |= (flags & 0x10) ? 2 : 0;
    oldTextureFlags |= flags & 0xff0000;
    if (dstWidth == myWidth && dwHeight == oldHeight)
        oldIsScaled = false;
    int nLevels = allLevels ? 0 : 1;
    void *inTexture = g_game->m_renderer->CreateTexture(curFormat, myWidth, oldHeight, nLevels, oldTextureFlags, 0);
    if (!inTexture)
        return 0;
    unsigned char *thePoints = (unsigned char *)picture->m_points;
    int iBytes = picture->Depth() / 8;
    unsigned char *tmpSource = 0;
    unsigned char *oldConverted = 0;
    if (curFormat == 1) {
        oldConverted = (unsigned char *)new (0x17) EMemStorage[dstWidth * dwHeight * 4];
        if (!oldConverted)
            return 0;
        unsigned char *from = thePoints;
        unsigned char *theTo = oldConverted;
        for (int i = 0; i < dstWidth * dwHeight; i++) {
            theTo[0] = from[0];
            theTo[1] = from[1];
            theTo[2] = from[2];
            theTo[3] = 255;
            theTo += 4;
            from += 3;
        }
        tmpSource = oldConverted;
    } else
        tmpSource = thePoints;
    if (oldIsScaled) {
        if (iBytes != 4)
            return 0;
        unsigned char *scaled = (unsigned char *)new (0x17) EMemStorage[myWidth * oldHeight * iBytes];
        if (!scaled)
            return 0;
        resizeBitmap(dstWidth, dwHeight, (EPicturePoint *)tmpSource, myWidth, oldHeight, scaled);
        delete[] (EMemStorage *)tmpSource;
        tmpSource = scaled;
    }
    int thePitch;
    void *theBits = g_game->m_renderer->LockTexture(inTexture, 0, &thePitch, false, 0);
    memcpy(theBits, tmpSource, myWidth * oldHeight * iBytes);
    g_game->m_renderer->CreateSurfaceAliasTexture(inTexture, 0, !raw, 0);
    if (allLevels)
        g_game->m_renderer->FilterTexture(inTexture, false);
    if (oldConverted)
        delete[] (EMemStorage *)oldConverted;
    return inTexture;
}

struct EFloatStorage {
    void *operator new[](size_t size) { return _aligned_malloc(size, 16); }
    void operator delete[](void *block) { _aligned_free(block); }

    float m_value;
};

// Each new point is the average of the points that it covers.
bool EGameTextureManager::resizeBitmap(int width, int height, EPicturePoint *from, int newWidth, int newHeight, unsigned char *to) // 0x00483ef0
{
    float *pSums = (float *)new EFloatStorage[newWidth * newHeight * 4];
    float dScaleX = (float)width / newWidth;
    float scaleY = (float)height / newHeight;
    for (int uY = 0; uY < newHeight; uY++) {
        float dTop = uY * scaleY;
        float fBottom = (uY + 1) * scaleY;
        int theFirstY = floorf(dTop);
        int iEndY = ceilf(fBottom);
        for (int theX = 0; theX < newWidth; theX++) {
            float aLeft = theX * dScaleX;
            float curRight = (theX + 1) * dScaleX;
            int firstX = floorf(aLeft);
            int nEndX = ceilf(curRight);
            float weight = 1.0f / ((iEndY - theFirstY) * (nEndX - firstX));
            EPicturePoint *first = &from[theFirstY * width + firstX];
            float *sum = &pSums[(uY * newWidth + theX) * 4];
            sum[0] = 0.0f;
            sum[1] = 0.0f;
            sum[2] = 0.0f;
            sum[3] = 0.0f;
            for (int uI = firstX; uI < nEndX; uI++) {
                for (int j = theFirstY; j < iEndY; j++) {
                    EPicturePoint *point = &from[j * width + uI];
                    sum[0] += point->m_b * weight;
                    sum[1] += point->m_g * weight;
                    sum[2] += point->m_r * weight;
                    sum[3] += point->m_a * weight;
                }
            }
        }
    }
    for (int k = 0; k < newWidth * newHeight * 4; k++) {
        to[k] = floorf(pSums[k]);
    }
    delete[] (EFloatStorage *)pSums;
    return true;
}

// Physical memory in bytes. On computers with more than 100 MB in use, 64 MB do not count.
void GameApp::GetRetailMemState(float *used, float *total) // 0x00506690
{
    MEMORYSTATUS status;
    GlobalMemoryStatus(&status);
    float inUse = status.dwTotalPhys - status.dwAvailPhys;
    *total = status.dwTotalPhys;
    *used = inUse;
    if (inUse > 100.0 * 1024 * 1024) {
        *used -= 64.0 * 1024 * 1024;
        *total -= 64.0 * 1024 * 1024;
    }
}
