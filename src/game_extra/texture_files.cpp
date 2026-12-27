// Textures in files: DDS files, and the form they have in the packs of the game. Names are
// provisional.
#include "engine.h"
#include "classes.h"
#include "file_stream.h"
#include "render_state.h"
#include "texture_entry.h"
#include "color_reduction.h"

enum { PALETTE_COLORS = 256, DDS_MARK = 0x20534444, DDS_CUBE = 0xfe00 };

// How the points of a DDS file are stored.
struct EPointFormat {
    unsigned int m_size;            // 0x00
    unsigned int m_flags;           // 0x04
    unsigned int m_code;            // 0x08
    unsigned int m_bits;            // 0x0c
    unsigned int m_red;             // 0x10
    unsigned int m_green;           // 0x14
    unsigned int m_blue;            // 0x18
    unsigned int m_alpha;           // 0x1c
};

struct EDDSHeader {
    unsigned int m_size;            // 0x00
    unsigned int m_flags;           // 0x04
    unsigned int m_height;          // 0x08
    unsigned int m_width;           // 0x0c
    unsigned int m_pitch;           // 0x10
    unsigned int m_depth;           // 0x14
    unsigned int m_levels;          // 0x18
    unsigned int m_unused[11];      // 0x1c
    EPointFormat m_points;          // 0x48
    unsigned int m_caps;            // 0x68
    unsigned int m_caps2;           // 0x6c
    unsigned int m_unused2[3];      // 0x70
};

// What SaveTexture writes for each format.
static const EPointFormat g_pointsDXT1 = { sizeof(EPointFormat), 4, '1TXD', 0, 0, 0, 0, 0 };                                  // 0x0071c82c
static const EPointFormat g_pointsDXT3 = { sizeof(EPointFormat), 4, '3TXD', 0, 0, 0, 0, 0 };                                  // 0x0071c84c
static const EPointFormat g_pointsDXT5 = { sizeof(EPointFormat), 4, '5TXD', 0, 0, 0, 0, 0 };                                  // 0x0071c86c
static const EPointFormat g_pointsA8R8G8B8 = { sizeof(EPointFormat), 0x41, 0, 32, 0xff0000, 0xff00, 0xff, 0xff000000 };       // 0x0071c88c
static const EPointFormat g_pointsA1R5G5B5 = { sizeof(EPointFormat), 0x41, 0, 16, 0x7c00, 0x3e0, 0x1f, 0x8000 };              // 0x0071c8ac
// The red mask is wrong in the original, it should be 0xf00 (OB-030).
static const EPointFormat g_pointsA4R4G4B4 = { sizeof(EPointFormat), 0x41, 0, 16, 0xf000, 0xf0, 0xf, 0xf000 };                // 0x0071c8cc
static const EPointFormat g_pointsR8G8B8 = { sizeof(EPointFormat), 0x40, 0, 24, 0xff0000, 0xff00, 0xff, 0 };                  // 0x0071c8ec
static const EPointFormat g_pointsR5G6B5 = { sizeof(EPointFormat), 0x40, 0, 16, 0xf800, 0x7e0, 0x1f, 0 };                     // 0x0071c90c
static const EPointFormat g_pointsA8 = { sizeof(EPointFormat), 2, 0, 8, 0, 0, 0, 0xff };                                      // 0x0071c92c
static const EPointFormat g_pointsP8 = { sizeof(EPointFormat), 0x20, 0, 8, 0, 0, 0, 0 };                                      // 0x0071c94c

struct EColorMemory {
    void *operator new[](size_t size) { return _aligned_malloc(size, 16); }
    void operator delete[](void *block) { _aligned_free(block); }

    unsigned char m_byte;
};

struct EPaletteId {
    void *operator new(size_t size) { return _aligned_malloc(size, 16); }

    unsigned int m_id;
};

int FindTextureFormat(const EDDSHeader *header); // 0x006895a0
int GetFacePadding(unsigned int size);   // 0x00688380

// A header-inline helper of the streams.
inline EStream &Transfer(EStream &stream, const unsigned short &value) // 0x00484810
{
    if (stream.IsReading())
        stream.Read(0, sizeof(value));
    else
        stream.Read((void *)&value, sizeof(value));
    return stream;
}

inline EStream &Transfer(EStream &stream, const unsigned int &value) // 0x00484970
{
    if (stream.IsReading())
        stream.Read(0, sizeof(value));
    else
        stream.Read((void *)&value, sizeof(value));
    return stream;
}

template <class T> class EBackpatch {
public:
    void Begin(EFileStream *stream)
    {
        m_stream = stream;
        m_position = m_stream->GetFile()->Seek(0, 1);
        T placeholder = (T)-1;
        Transfer(*m_stream, placeholder);
    }
    unsigned int GetSize()
    {
        return m_stream->GetFile()->Seek(0, 1) - m_position - sizeof(T);
    }
    void End(const T &value)
    {
        unsigned int current = m_stream->GetFile()->Seek(0, 1);
        m_stream->GetFile()->Seek(m_position, 0);
        Transfer(*m_stream, value);
        m_stream->GetFile()->Seek(current, 0);
        m_stream = 0;
        m_position = 0;
    }

    EFileStream *m_stream;          // 0x00
    unsigned int m_position;        // 0x04
};

template void EBackpatch<unsigned short>::Begin(EFileStream *stream); // 0x004847b0
template void EBackpatch<unsigned short>::End(const unsigned short &value); // 0x00484860
template void EBackpatch<unsigned int>::Begin(EFileStream *stream); // 0x00484910
template unsigned int EBackpatch<unsigned int>::GetSize(); // 0x004849c0
template void EBackpatch<unsigned int>::End(const unsigned int &value); // 0x00484a00

// Makes a texture of 256 colors from one of 32 bits per point. False if it would not be smaller.
bool ERenderer::PalettizeTexture(void *texture, void **reduced, unsigned int *palette) // 0x00685e20
{
    unsigned int myWidth, iHeight;
    GetTextureSize(texture, (int *)&myWidth, (int *)&iHeight);
    unsigned int tmpPoints = myWidth * iHeight;
    unsigned int newSize = tmpPoints * 3;
    unsigned int theReducedSize = tmpPoints;
    if (newSize <= theReducedSize + PALETTE_COLORS * 4)
        return false;
    unsigned char *sPicture = (unsigned char *)new EColorMemory[newSize];
    unsigned char *vFrom = (unsigned char *)LockTexture(texture, 0, 0, true, 0);
    unsigned char *theTo = sPicture;
    for (unsigned int myI = 0; myI < tmpPoints; myI++) {
        unsigned char uB = *vFrom++;
        unsigned char g = *vFrom++;
        unsigned char nR = *vFrom++;
        unsigned char a = *vFrom++;
        *theTo++ = nR;
        *theTo++ = g;
        *theTo++ = uB;
    }
    CreateSurfaceAliasTexture(texture, 0, true, 0);
    InitColorReduction(sPicture, newSize, 1);
    LearnColors();
    FinishColors();
    unsigned char *newColors = (unsigned char *)new EColorMemory[PALETTE_COLORS * 3];
    WritePalette(newColors);
    BuildColorIndex();
    unsigned int hLevels = GetTextureLevelCount(texture);
    *reduced = CreateTexture(14, myWidth, iHeight, hLevels, 0, 0);
    for (unsigned int nLevel = 0; nLevel < hLevels; nLevel++) {
        unsigned int count = (myWidth >> nLevel) * (iHeight >> nLevel);
        vFrom = (unsigned char *)LockTexture(texture, nLevel, 0, true, 0);
        theTo = (unsigned char *)LockTexture(*reduced, nLevel, 0, false, 0);
        for (unsigned int j = 0; j < count; j++) {
            unsigned char myB = *vFrom++;
            unsigned char g = *vFrom++;
            unsigned char iR = *vFrom++;
            unsigned char a = *vFrom++;
            unsigned char index = FindColor(iR, g, myB);
            *theTo++ = index;
        }
        CreateSurfaceAliasTexture(texture, nLevel, true, 0);
        CreateSurfaceAliasTexture(*reduced, nLevel, true, 0);
    }
    *palette = CreatePalette();
    unsigned int *eEntry = LockPalette(*palette);
    vFrom = newColors;
    for (unsigned int newK = 0; newK < PALETTE_COLORS; newK++) {
        unsigned char b = *vFrom++;
        unsigned char g = *vFrom++;
        unsigned char r = *vFrom++;
        unsigned char a = 255;
        *eEntry++ = (a << 24) | (r << 16) | (g << 8) | b;
    }
    UnlockPalette(*palette);
    delete[] (EColorMemory *)sPicture;
    delete[] (EColorMemory *)newColors;
    return true;
}

// Reads a DDS file and closes it.
void *ERenderer::LoadTextureFromDDSStream(DiagnosticFile *file, const char *name, int flags, unsigned int *palette) // 0x006874d0
{
    unsigned int nMark;
    file->Read(&nMark, sizeof(nMark));
    if (nMark != DDS_MARK) {
        file->Close();
        return 0;
    }
    EDDSHeader header;
    file->Read(&header, sizeof(header));
    if (header.m_size != sizeof(header)) {
        file->Close();
        return 0;
    }
    unsigned int width = header.m_width;
    unsigned int iHeight = header.m_height;
    unsigned int tLevels = header.m_levels;
    bool theIsCube = (header.m_caps2 & DDS_CUBE) != 0;
    if (tLevels == 0)
        tLevels = 1;
    int nFormat = FindTextureFormat(&header);
    if (nFormat == -1) {
        file->Close();
        return 0;
    }
    if (((width - 1) & width) || ((iHeight - 1) & iHeight)) {
        flags |= ETexture::IN_SYSTEM_MEMORY;
        if (tLevels > 1)
            tLevels = 1;
    }
    void *theTexture;
    if (theIsCube) {
        if (!m_caps.m_cubeLevelsSupported)
            tLevels = 1;
        theTexture = CreateCubeTexture(nFormat, width, tLevels, flags);
    } else
        theTexture = CreateTexture(nFormat, width, iHeight, tLevels, flags, 0);
    if (!theTexture) {
        file->Close();
        return 0;
    }
    if (nFormat == 14) {
        unsigned int id = CreatePalette();
        if (!id) {
            file->Close();
            return 0;
        }
        unsigned int *colors = LockPalette(id);
        for (int i = 0; i < PALETTE_COLORS; i++) {
            unsigned int srcValue;
            file->Read(&srcValue, sizeof(srcValue));
            unsigned int a = (srcValue & 0xff000000) >> 24;
            unsigned int uB = (srcValue & 0xff0000) >> 16;
            unsigned int g = (srcValue & 0xff00) >> 8;
            unsigned int r = srcValue & 0xff;
            colors[i] = (a << 24) + (r << 16) + (g << 8) + uB;
        }
        UnlockPalette(id);
        if (palette)
            *palette = id;
        else
            FreePalette(id);
    }
    if (!theIsCube) {
        if (!loadAllMipSurfaces(theTexture, -1, file, true, 0)) {
            file->Close();
            return 0;
        }
    } else {
        if (!loadAllMipSurfaces(theTexture, 0, file, true, 0)) {
            file->Close();
            return 0;
        }
        if (!loadAllMipSurfaces(theTexture, 1, file, true, 0)) {
            file->Close();
            return 0;
        }
        if (!loadAllMipSurfaces(theTexture, 2, file, true, 0)) {
            file->Close();
            return 0;
        }
        if (!loadAllMipSurfaces(theTexture, 3, file, true, 0)) {
            file->Close();
            return 0;
        }
        if (!loadAllMipSurfaces(theTexture, 4, file, true, 0)) {
            file->Close();
            return 0;
        }
        if (!loadAllMipSurfaces(theTexture, 5, file, true, 0)) {
            file->Close();
            return 0;
        }
    }
    file->Close();
    return theTexture;
}

void *ERenderer::LoadTextureFromDDS(const char *name, int flags, unsigned int *palette) // 0x00687930
{
    DiagnosticFile *file = g_diagnosticFileFactory->Open(name, 0x400, 0);
    if (!file)
        return 0;
    return LoadTextureFromDDSStream(file, name, flags, palette);
}

// Writes a DDS file.
bool ERenderer::SaveTextureAsDDS(void *texture, unsigned int palette, const char *path) // 0x00687990
{
    unsigned int width, iHeight;
    GetTextureSize(texture, (int *)&width, (int *)&iHeight);
    int dwType = GetTextureType(texture);
    int iFormat = GetTextureFormat(texture);
    unsigned int uSize = GetTextureSize(texture, 0);
    unsigned int myLevels = GetTextureLevelCount(texture);
    int pitch;
    void *newData = LockTexture(texture, 0, &pitch, false, 0);
    CreateSurfaceAliasTexture(texture, 0, false, 0);
    EFileWriter drawOut(g_diagnosticFileFactory->Open(path, 0xb00, 4), 1);
    if (!drawOut.GetFile())
        return false;
    unsigned int nMark = DDS_MARK;
    drawOut.Transfer(&nMark, sizeof(nMark), 1);
    EDDSHeader header;
    memset(&header, 0, sizeof(header));
    header.m_size = sizeof(header);
    header.m_flags = 0x1007;        // the uSize, the caps and the point iFormat are valid
    header.m_width = width;
    header.m_height = iHeight;
    header.m_caps = 0x1000;
    if (myLevels > 1) {
        header.m_flags |= 0x20000;
        header.m_caps |= 0x400008;
        header.m_levels = myLevels;
    }
    if (dwType == ETexture::CUBE) {
        header.m_caps |= 8;
        header.m_caps2 = DDS_CUBE;
    }
    switch (iFormat) {
    case 9:
        header.m_points = g_pointsDXT1;
        header.m_flags |= 0x80000;
        header.m_pitch = uSize;
        break;
    case 10:
        header.m_points = g_pointsDXT3;
        header.m_flags |= 0x80000;
        header.m_pitch = uSize;
        break;
    case 11:
        header.m_points = g_pointsDXT5;
        header.m_flags |= 0x80000;
        header.m_pitch = uSize;
        break;
    case 0:
        header.m_points = g_pointsA8R8G8B8;
        header.m_flags |= 8;
        header.m_pitch = pitch;
        break;
    case 3:
        header.m_points = g_pointsA1R5G5B5;
        header.m_flags |= 8;
        header.m_pitch = pitch;
        break;
    case 2:
        header.m_points = g_pointsA4R4G4B4;
        header.m_flags |= 8;
        header.m_pitch = pitch;
        break;
    case 1:
        header.m_points = g_pointsR8G8B8;
        header.m_flags |= 8;
        header.m_pitch = pitch;
        break;
    case 5:
        header.m_points = g_pointsR5G6B5;
        header.m_flags |= 8;
        header.m_pitch = pitch;
        break;
    case 6: case 7: case 8:
        header.m_points = g_pointsA8;
        header.m_flags |= 8;
        header.m_pitch = pitch;
        break;
    case 14:
        header.m_points = g_pointsP8;
        header.m_flags |= 8;
        header.m_pitch = pitch;
        break;
    default:
        return false;
    }
    drawOut.Transfer(&header, sizeof(header), 1);
    if (iFormat == 14) {
        unsigned int *colors = LockPalette(palette);
        for (int i = 0; i < PALETTE_COLORS; i++) {
            unsigned int a = (colors[i] & 0xff000000) >> 24;
            unsigned int rB = (colors[i] & 0xff0000) >> 16;
            unsigned int g = (colors[i] & 0xff00) >> 8;
            unsigned int nR = colors[i] & 0xff;
            unsigned int dwValue = (a << 24) + (nR << 16) + (g << 8) + rB;
            drawOut.Transfer(&dwValue, sizeof(dwValue), 1);
        }
        UnlockPalette(palette);
    }
    if (dwType == ETexture::FLAT) {
        if (!saveAllMipSurfaces(texture, -1, &drawOut, true))
            return false;
    } else {
        if (!saveAllMipSurfaces(texture, 0, &drawOut, true))
            return false;
        if (!saveAllMipSurfaces(texture, 1, &drawOut, true))
            return false;
        if (!saveAllMipSurfaces(texture, 2, &drawOut, true))
            return false;
        if (!saveAllMipSurfaces(texture, 3, &drawOut, true))
            return false;
        if (!saveAllMipSurfaces(texture, 4, &drawOut, true))
            return false;
        if (!saveAllMipSurfaces(texture, 5, &drawOut, true))
            return false;
    }
    drawOut.Close();
    return true;
}

// Reads the points of a texture. If the file has more levels than the texture, "levels" is
// their number and only the first one is kept.
bool ERenderer::loadAllMipSurfaces(void *texture, int face, DiagnosticFile *file, bool convert, unsigned int levels) // 0x00688090
{
    unsigned int width, iHeight, pitch;
    GetTextureSize(texture, (int *)&width, (int *)&iHeight);
    int nType = GetTextureType(texture);
    int nFormat = GetTextureFormat(texture);
    unsigned int uCount = GetTextureLevelCount(texture);
    if (levels)
        uCount = levels;
    for (unsigned int nLevel = 0; nLevel < uCount; nLevel++) {
        char *pData = 0;
        bool isUsed = levels == 0 || nLevel == 0;
        if (isUsed)
            pData = (char *)LockTexture(texture, nLevel, (int *)&pitch, false, face);
        if (IsCompressedFormat(nFormat)) {
            unsigned int size = pitch * Max(iHeight >> 2, 1u);
            if (isUsed)
                file->Read(pData, size);
            else
                file->Seek(size, 1);
        } else {
            unsigned int rowSize = TextureFormatBytesPerPixel(nFormat) * width;
            for (unsigned int y = 0; y < iHeight; y++) {
                if (isUsed) {
                    file->Read(pData, rowSize);
                    pData += pitch;
                } else
                    file->Seek(rowSize, 1);
            }
        }
        if (isUsed)
            CreateSurfaceAliasTexture(texture, nLevel, convert, face);
        width >>= 1;
        iHeight >>= 1;
        pitch >>= 1;
        if (nFormat == 9)
            pitch = Max(pitch, 8u);
        else
            pitch = Max(pitch, 16u);
    }
    return true;
}

// The number of bytes that WriteTexture writes for the points.
unsigned int ERenderer::GetTextureDataSize(void *texture) // 0x006882b0
{
    ETexture *curEntry = m_textures->ElementGet((unsigned int)texture);
    int nType = GetTextureType(texture);
    unsigned int total = 0;
    switch (nType) {
    case ETexture::FLAT:
        total += GetSurfaceDataSize(texture, -1);
        break;
    case ETexture::CUBE: {
        for (unsigned int face = 0; face <= 5; face++) {
            unsigned int padding = GetFacePadding(total);
            total += padding;
            total += GetSurfaceDataSize(texture, face);
        }
        break;
    }
    case ETexture::VOLUME:
        return 0;
    case ETexture::DEPTH:
        return 0;
    default:
        return 0;
    }
    return total;
}

int GetFacePadding(unsigned int size) // 0x00688380
{
    return 0;
}

unsigned int ERenderer::GetSurfaceDataSize(void *texture, int face) // 0x00688390
{
    bool curConvert = false;
    unsigned int total = 0;
    unsigned int myWidth, iHeight;
    GetTextureSize(texture, (int *)&myWidth, (int *)&iHeight);
    int dwType = GetTextureType(texture);
    int iFormat = GetTextureFormat(texture);
    unsigned int uSize = GetTextureSize(texture, 0);
    unsigned int uLevels = GetTextureLevelCount(texture);
    for (unsigned int nLevel = 0; nLevel < uLevels; nLevel++) {
        int pitch;
        char *data = (char *)LockTexture(texture, nLevel, &pitch, curConvert, face);
        if (IsCompressedFormat(iFormat)) {
            total += pitch * Max(iHeight >> 2, 1u);
        } else {
            unsigned int rowSize = TextureFormatBytesPerPixel(iFormat) * myWidth;
            for (unsigned int y = 0; y < iHeight; y++)
                total += pitch;
        }
        CreateSurfaceAliasTexture(texture, nLevel, curConvert, face);
        myWidth >>= 1;
        iHeight >>= 1;
        uSize >>= 2;
    }
    return total;
}

bool ERenderer::saveAllMipSurfaces(void *texture, int face, EStream *out, bool convert) // 0x006884f0
{
    unsigned int nWidth, iHeight;
    GetTextureSize(texture, (int *)&nWidth, (int *)&iHeight);
    int dwType = GetTextureType(texture);
    int iFormat = GetTextureFormat(texture);
    unsigned int uSize = GetTextureSize(texture, 0);
    unsigned int uLevels = GetTextureLevelCount(texture);
    for (unsigned int nLevel = 0; nLevel < uLevels; nLevel++) {
        int pitch;
        char *data = (char *)LockTexture(texture, nLevel, &pitch, convert, face);
        if (IsCompressedFormat(iFormat)) {
            unsigned int bytes = pitch * Max(iHeight >> 2, 1u);
            out->Read(data, bytes);
        } else {
            unsigned int rowSize = TextureFormatBytesPerPixel(iFormat) * nWidth;
            for (unsigned int y = 0; y < iHeight; y++) {
                out->Read(data, rowSize);
                data += pitch;
            }
        }
        CreateSurfaceAliasTexture(texture, nLevel, convert, face);
        nWidth >>= 1;
        iHeight >>= 1;
        uSize >>= 2;
    }
    return true;
}

int ERenderer::WriteTextureDataToPackFile(int, int) // 0x00688670
{
    return 0;
}

// Writes a texture as it is in the packs: its entry, its palette and its points.
bool ERenderer::WriteTextureToPackFile(void *texture, EStream *out, unsigned int *palette) // 0x00688680
{
    ETexture *entry = m_textures->ElementGet((unsigned int)texture);
    out->Transfer(entry, sizeof(*entry), 1);
    int type = GetTextureType(texture);
    int dwFormat = GetTextureFormat(texture);
    if (dwFormat == 14) {
        if (palette) {
            Transfer(*out, (unsigned short)1);
            unsigned int *colors = LockPalette(*palette);
            out->Transfer(colors, sizeof(*colors), PALETTE_COLORS);
            UnlockPalette(*palette);
        } else {
            Transfer(*out, (unsigned short)0);
        }
    }
    switch (type) {
    case ETexture::FLAT:
        saveAllMipSurfaces(texture, -1, out, false);
        break;
    case ETexture::CUBE:
        saveAllMipSurfaces(texture, 1, out, false);
        saveAllMipSurfaces(texture, 3, out, false);
        saveAllMipSurfaces(texture, 5, out, false);
        saveAllMipSurfaces(texture, 0, out, false);
        saveAllMipSurfaces(texture, 2, out, false);
        saveAllMipSurfaces(texture, 4, out, false);
        break;
    case ETexture::VOLUME:
        return false;
    case ETexture::DEPTH:
        return false;
    default:
        return false;
    }
    return true;
}

// Reads what WriteTexture wrote. "existing" is 0 or the id of a texture that gets the data; the
// result is not valid then.
void *ERenderer::ReadTextureFromPackFile(EFileReader *in, unsigned int **palette, void **existing) // 0x00688820
{
    void *texture;
    ETexture entry;
    in->Transfer(&entry, sizeof(entry), 1);
    if (entry.m_format == 14) {
        unsigned short hasPalette;
        in->ReadBytes(&hasPalette, sizeof(hasPalette));
        if (hasPalette) {
            unsigned int nId = CreatePalette();
            unsigned int *colors = LockPalette(nId);
            in->Transfer(colors, sizeof(*colors), PALETTE_COLORS);
            UnlockPalette(nId);
            *palette = (unsigned int *)new EPaletteId;
            **palette = nId;
        }
    }
    switch (entry.m_type) {
    case ETexture::FLAT:
        if (existing) {
            CreateTexture(entry.m_format, entry.m_width, entry.m_height, entry.m_levels, entry.m_flags, (int)*existing);
            loadAllMipSurfaces(*existing, -1, in->GetFile(), false, 0);
        } else {
            texture = CreateTexture(entry.m_format, entry.m_width, entry.m_height, entry.m_levels, entry.m_flags, 0);
            loadAllMipSurfaces(texture, -1, in->GetFile(), false, 0);
        }
        break;
    case ETexture::CUBE:
        if (m_caps.m_cubeLevelsSupported) {
            texture = CreateCubeTexture(entry.m_format, entry.m_width, entry.m_levels, 0);
            loadAllMipSurfaces(texture, 1, in->GetFile(), false, 0);
            loadAllMipSurfaces(texture, 3, in->GetFile(), false, 0);
            loadAllMipSurfaces(texture, 5, in->GetFile(), false, 0);
            loadAllMipSurfaces(texture, 0, in->GetFile(), false, 0);
            loadAllMipSurfaces(texture, 2, in->GetFile(), false, 0);
            loadAllMipSurfaces(texture, 4, in->GetFile(), false, 0);
        } else {
            texture = CreateCubeTexture(entry.m_format, entry.m_width, 1, 0);
            loadAllMipSurfaces(texture, 1, in->GetFile(), false, entry.m_levels);
            loadAllMipSurfaces(texture, 3, in->GetFile(), false, entry.m_levels);
            loadAllMipSurfaces(texture, 5, in->GetFile(), false, entry.m_levels);
            loadAllMipSurfaces(texture, 0, in->GetFile(), false, entry.m_levels);
            loadAllMipSurfaces(texture, 2, in->GetFile(), false, entry.m_levels);
            loadAllMipSurfaces(texture, 4, in->GetFile(), false, entry.m_levels);
        }
        break;
    case ETexture::VOLUME:
        return 0;
    case ETexture::DEPTH:
        return 0;
    default:
        return 0;
    }
    return texture;
}

// The format of the points of a DDS file, or -1.
int FindTextureFormat(const EDDSHeader *header) // 0x006895a0
{
    switch (header->m_points.m_code) {
    case '1TXD':
        return 9;
    case '2TXD': case '3TXD':
        return 10;
    case '4TXD': case '5TXD':
        return 11;
    }
    if (header->m_points.m_flags == 0x41 && header->m_points.m_bits == 32 && header->m_points.m_alpha == 0xff000000)
        return 0;
    if (header->m_points.m_flags == 0x40 && header->m_points.m_bits == 24)
        return 1;
    if (header->m_points.m_flags == 0x41 && header->m_points.m_bits == 16 && header->m_points.m_alpha == 0x8000)
        return 3;
    if (header->m_points.m_flags == 0x41 && header->m_points.m_bits == 16 && header->m_points.m_alpha == 0xf000)
        return 2;
    if (header->m_points.m_flags == 0x40 && header->m_points.m_bits == 16 && header->m_points.m_green == 0x7e0)
        return 5;
    if (header->m_points.m_flags == 2 && header->m_points.m_bits == 8)
        return 7;
    if (header->m_points.m_flags == 0x80000 && header->m_points.m_bits == 16)
        return 12;
    if (header->m_points.m_flags == 0x20 && header->m_points.m_bits == 8 && header->m_points.m_alpha == 0)
        return 14;
    return -1;
}
