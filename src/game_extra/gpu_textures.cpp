// The textures of the renderer, and what it draws on. Names are provisional.
#include "win32.h"
#include "engine.h"
#include "classes.h"
#include "font.h"
#include "direct3d.h"
#include "render_state.h"
#include "sprites.h"
#include "texture_entry.h"

extern Color g_black;               // 0x007952c4
extern long __stdcall D3DXFilterTexture(void *texture, void *palette, unsigned int sourceLevel, unsigned long filter);

template <class T> inline void Swap(T &a, T &b)
{
    T t = a;
    a = b;
    b = t;
}

#define SAFE_RELEASE(p) if (p) { (p)->Release(); (p) = 0; }

static void CheckTarget(EDirect3DSurface *surface); // 0x00689580
static void CheckDepth(EDirect3DSurface *surface);  // 0x00689590

EDirect3DSurface *ERenderer::GetTargetSurface() // 0x0067c830
{
    EDirect3DSurface *surface;
    long hr = m_owner->m_device->GetRenderTarget(0, &surface);
    if (hr < 0) {
        ReportDirect3DError(hr);
        return 0;
    }
    return surface;
}

EDirect3DSurface *ERenderer::GetSecondSurface() // 0x0067c880
{
    return 0;
}

EDirect3DSurface *ERenderer::GetDepthSurface() // 0x0067c890
{
    EDirect3DSurface *surface;
    long hr = m_owner->m_device->GetDepthStencilSurface(&surface);
    if (hr < 0)
        return 0;
    return surface;
}

// Draws on a texture from now on. "face" is only for cube maps.
void ERenderer::SetRenderTarget(void *texture, void *depth, int face) // 0x0067f490
{
    if (texture == SCREEN_TEXTURE && depth == SCREEN_TEXTURE_3) {
        RestoreRenderTarget();
        return;
    }
    if (m_target == SCREEN_TEXTURE) {
        m_owner->m_screenSurface = GetTargetSurface();
        m_owner->m_secondSurface = GetSecondSurface();
        m_owner->m_depthSurface = GetDepthSurface();
    }
    long hr;
    EDirect3DSurface *pSurface = 0;
    if (texture) {
        ETexture *entry = m_textures->ElementGet((unsigned int)texture);
        if (entry->m_type == ETexture::FLAT) {
            EDirect3DTexture *data = (EDirect3DTexture *)entry->m_texture;
            hr = data->GetSurfaceLevel(0, &pSurface);
            if (hr < 0) {
                ReportDirect3DError(hr);
                return;
            }
        } else if (entry->m_type == ETexture::CUBE) {
            EDirect3DCubeTexture *data = (EDirect3DCubeTexture *)entry->m_texture;
            hr = data->GetCubeMapSurface(face, 0, &pSurface);
            if (hr < 0) {
                ReportDirect3DError(hr);
                return;
            }
        } else if (entry->m_type == ETexture::DEPTH)
            pSurface = (EDirect3DSurface *)entry->GetDepthTexture();
    }
    EDirect3DSurface *pDepthSurface = 0;
    if (depth) {
        ETexture *entry = m_textures->ElementGet((unsigned int)depth);
        pDepthSurface = (EDirect3DSurface *)entry->m_texture;
    }
    // Not used by this version.
    bool bSame = false;
    if (!IsRenderTargetTexture(texture) && !IsRenderTargetTexture(m_target) && (depth != 0) == (m_depthTarget != 0)) {
        ETexture *last = m_textures->ElementGet((unsigned int)m_target);
        ETexture *next = m_textures->ElementGet((unsigned int)texture);
        if (next->m_format == last->m_format && next->m_type == last->m_type && next->m_width == last->m_width
            && next->m_height == last->m_height && next->m_flags == last->m_flags)
            bSame = true;
    }
    if ((hr = m_owner->m_device->SetRenderTarget(0, pSurface)) < 0
        || (hr = m_owner->m_device->SetDepthStencilSurface(pDepthSurface)) < 0)
        ReportDirect3DError(hr);
    SAFE_RELEASE(pSurface);
    m_target = texture;
    m_depthTarget = depth;
    GetTextureSize(m_target, (int *)&m_targetWidth, (int *)&m_targetHeight);
    m_targetConstantsSet = false;
}

// Draws on the screen again.
void ERenderer::RestoreRenderTarget() // 0x0067f770
{
    if (m_target != SCREEN_TEXTURE) {
        if (m_owner->m_screenSurface)
            CheckTarget(m_owner->m_screenSurface);
        if (m_owner->m_secondSurface)
            CheckTarget(m_owner->m_secondSurface);
        if (m_owner->m_depthSurface)
            CheckDepth(m_owner->m_depthSurface);
        long hr;
        if ((hr = m_owner->m_device->SetRenderTarget(0, m_owner->m_screenSurface)) < 0
            || (hr = m_owner->m_device->SetDepthStencilSurface(m_owner->m_depthSurface)) < 0)
            ReportDirect3DError(hr);
        SAFE_RELEASE(m_owner->m_screenSurface);
        SAFE_RELEASE(m_owner->m_secondSurface);
        SAFE_RELEASE(m_owner->m_depthSurface);
    }
    m_target = SCREEN_TEXTURE;
    m_depthTarget = SCREEN_TEXTURE_3;
    m_targetWidth = m_viewportWidth;
    m_targetHeight = m_viewportHeight;
    m_targetConstantsSet = false;
}

bool ERenderer::BeginScene() // 0x0067e5e0
{
    long hr = m_owner->m_device->BeginScene();
    if (hr < 0) {
        ReportDirect3DError(hr);
        return false;
    }
    m_inScene = true;
    return true;
}

void ERenderer::EndScene() // 0x0067e630
{
    long hr = m_owner->m_device->EndScene();
    if (hr < 0)
        ReportDirect3DError(hr);
    m_inScene = false;
}

void ERenderer::ClearRenderTarget(const Color &color, bool target, bool depth, bool stencil, float depthValue) // 0x0067f980
{
    unsigned long flags = 0;
    if (target)
        flags |= 1;               // D3DCLEAR_TARGET
    if (depth)
        flags |= 2;               // D3DCLEAR_ZBUFFER
    if (stencil)
        flags |= 4;               // D3DCLEAR_STENCIL
    unsigned long dwColor = ColorToInt(color);
    long hr = m_owner->m_device->Clear(0, 0, flags, dwColor, depthValue, 0);
    if (hr < 0)
        ReportDirect3DError(hr);
}

void ERenderer::Unused67fa20(EPixelRect, int) // 0x0067fa20
{
}

bool ERenderer::SetScissorsRegion() // 0x0067fa30
{
    return false;
}

void ERenderer::PersistDisplay() // 0x0067fa40
{
}

int ERenderer::GetVBlankCount() // 0x0067fb30
{
    return 0;
}

void ERenderer::Unused67fb40() // 0x0067fb40
{
}

int ERenderer::GetScreenWidth() // 0x0067fb50
{
    return 640;
}

int ERenderer::GetScreenHeight() // 0x0067fb60
{
    return 480;
}

int ERenderer::GetFrameRate() // 0x0067fb70
{
    return 60;
}

// "existing" is 0 or the id of a texture that gets new data.
void *ERenderer::CreateTexture(int format, unsigned int width, unsigned int height, int levels, int flags, int existing) // 0x006846c0
{
    ERendererLock curLock;
    flags &= ~ETexture::IN_SYSTEM_MEMORY;
    unsigned long dwUsage = 0;
    int d3dPool = 1;                // D3DPOOL_MANAGED
    if (flags & ETexture::DYNAMIC) {
        dwUsage |= 0x200;           // D3DUSAGE_DYNAMIC
        d3dPool = 0;                // D3DPOOL_DEFAULT
    }
    if (flags & ETexture::TARGET) {
        dwUsage |= 1;               // D3DUSAGE_RENDERTARGET
        d3dPool = 0;
    }
    unsigned long dwD3dFormat = (flags & ETexture::IN_SYSTEM_MEMORY) ? TranslateFormat2(format) : TranslateFormat(format);
    EDirect3DTexture *curD3DTexture;
    long hr = m_owner->m_device->CreateTexture(width, height, levels, dwUsage, dwD3dFormat, d3dPool, &curD3DTexture, 0);
    if (hr < 0) {
        ReportDirect3DError(hr);
        return 0;
    }
    unsigned int id = existing ? existing : m_textures->ElementNew();
    ETexture *curEntry = m_textures->ElementGet(id);
    curEntry->m_format = format;
    curEntry->m_type = ETexture::FLAT;
    curEntry->m_flags = flags;
    curEntry->m_width = width;
    curEntry->m_height = height;
    curEntry->m_levels = levels;
    curEntry->m_texture = curD3DTexture;
    curEntry->m_locked = new ELockedRect;
    if (curEntry->m_flags & ETexture::IN_SYSTEM_MEMORY)
        m_systemTextureBytes += GetTextureSize((void *)id, -1);
    else {
        unsigned int category = ((unsigned int)flags & ETexture::CATEGORY) >> 16;
        m_textureBytes[category] += GetTextureSize((void *)id, -1);
    }
    return (void *)id;
}

void *ERenderer::CreateCubeTexture(int format, unsigned int size, int levels, int flags) // 0x006848c0
{
    ERendererLock curLock;
    unsigned long dwD3dFormat = TranslateFormat(format);
    EDirect3DCubeTexture *curD3DTexture;
    long hr = m_owner->m_device->CreateCubeTexture(size, levels, 0, dwD3dFormat, 1, &curD3DTexture, 0);
    if (hr < 0) {
        ReportDirect3DError(hr);
        return 0;
    }
    unsigned int id = m_textures->ElementNew();
    ETexture *pEntry = m_textures->ElementGet(id);
    pEntry->m_format = format;
    pEntry->m_type = ETexture::CUBE;
    pEntry->m_width = size;
    pEntry->m_height = size;
    pEntry->m_levels = levels;
    pEntry->m_texture = curD3DTexture;
    pEntry->m_locked = new ELockedRect;
    pEntry->m_flags = flags;
    if (pEntry->m_flags & ETexture::IN_SYSTEM_MEMORY)
        m_systemTextureBytes += GetTextureSize((void *)id, -1);
    else {
        unsigned int category = ((unsigned int)flags & ETexture::CATEGORY) >> 16;
        m_textureBytes[category] += GetTextureSize((void *)id, -1);
    }
    return (void *)id;
}

void *ERenderer::CreateVolumeTexture(int format, unsigned int width, unsigned int height, unsigned int depth, int levels, int flags) // 0x00684a30
{
    ERendererLock curLock;
    unsigned long dwD3dFormat = TranslateFormat(format);
    EDirect3DVolumeTexture *curD3DTexture;
    long hr = m_owner->m_device->CreateVolumeTexture(width, height, depth, levels, 0, dwD3dFormat, 1, &curD3DTexture, 0);
    if (hr < 0) {
        ReportDirect3DError(hr);
        return 0;
    }
    unsigned int id = m_textures->ElementNew();
    ETexture *pEntry = m_textures->ElementGet(id);
    pEntry->m_format = format;
    pEntry->m_type = ETexture::VOLUME;
    pEntry->m_width = width;
    pEntry->m_height = height;
    pEntry->m_levels = levels;
    pEntry->m_texture = curD3DTexture;
    // An ELockedBox is needed here: LockTexture writes four bytes past this one. Nothing in the
    // game makes volume textures.
    pEntry->m_locked = new ELockedRect;
    pEntry->m_flags = flags;
    if (pEntry->m_flags & ETexture::IN_SYSTEM_MEMORY)
        m_systemTextureBytes += GetTextureSize((void *)id, -1);
    else {
        unsigned int category = ((unsigned int)flags & ETexture::CATEGORY) >> 16;
        m_textureBytes[category] += GetTextureSize((void *)id, -1);
    }
    return (void *)id;
}

void *ERenderer::CreateDepthBuffer(unsigned int width, unsigned int height, int bits) // 0x00684bb0
{
    ERendererLock srcLock;
    int nFlags = 0;
    unsigned long d3dFormat = bits == 16 ? 80 : 75;     // D3DFMT_D16, D3DFMT_D24S8
    EDirect3DSurface *curD3DSurface;
    long nHr = m_owner->m_device->CreateDepthStencilSurface(width, height, d3dFormat, 0, 0, 0, &curD3DSurface, 0);
    if (nHr < 0) {
        ReportDirect3DError(nHr);
        return 0;
    }
    unsigned int id = m_textures->ElementNew();
    ETexture *pEntry = m_textures->ElementGet(id);
    pEntry->m_format = -1;
    pEntry->m_type = ETexture::DEPTH;
    pEntry->m_flags = nFlags;
    pEntry->m_width = width;
    pEntry->m_height = height;
    pEntry->m_levels = 0;
    pEntry->m_texture = curD3DSurface;
    pEntry->m_locked = 0;
    if (pEntry->m_flags & ETexture::IN_SYSTEM_MEMORY)
        m_systemTextureBytes += GetTextureSize((void *)id, -1);
    else
        m_textureBytes[0] += GetTextureSize((void *)id, -1);
    return (void *)id;
}

// Another texture with the settings of this one.
void *ERenderer::CreateSimilarTexture(void *texture, int type, unsigned int width, unsigned int height) // 0x00684d10
{
    ETexture *source = m_textures->ElementGet((unsigned int)texture);
    if (type == ETexture::FLAT)
        return CreateTexture(source->m_format, width, height, source->m_levels, source->m_flags, 0);
    else if (type == ETexture::DEPTH)
        return CreateDepthBuffer(width, height, 32);
    unsigned int id = m_textures->ElementNew();
    ETexture *entry = m_textures->ElementGet(id);
    entry->m_format = 0;
    entry->m_type = type;
    entry->m_flags = 0x14;
    entry->m_width = width;
    entry->m_height = height;
    entry->m_levels = source->m_levels;
    entry->m_texture = source->CreateSurfaceAlias(type, width, height);
    entry->m_locked = 0;
    if (entry->m_flags & ETexture::IN_SYSTEM_MEMORY)
        m_systemTextureBytes += GetTextureSize((void *)id, -1);
    else
        m_textureBytes[0] += GetTextureSize((void *)id, -1);
    return (void *)id;
}

// Returns the points of a texture. UnlockTexture must follow.
void *ERenderer::LockTexture(void *texture, unsigned int level, int *pitch, bool convert, int face) // 0x00684e50
{
    ERendererLock curLock;
    int nPitch;
    void *bits;
    long hr;
    if (texture == SCREEN_TEXTURE_2) {
        // OB-029: the picture is never locked, and the caller does not check for 0. The rest of
        // this block is never reached.
        return 0;
        EDirect3DSurface *pSurface = (EDirect3DSurface *)CopyScreen();
        if (!pSurface)
            return 0;
        ELockedRect rect;
        hr = pSurface->LockRect(&rect, 0, 0);
        bits = rect.m_bits;
        nPitch = rect.m_pitch;
        m_screenLocked = true;
    } else if (texture == SCREEN_TEXTURE) {
    } else {
        ETexture *entry = m_textures->ElementGet((unsigned int)texture);
        switch (entry->m_type) {
        case ETexture::FLAT: {
            EDirect3DTexture *pTexture = (EDirect3DTexture *)entry->m_texture;
            ELockedRect *curRect = (ELockedRect *)entry->m_locked;
            hr = pTexture->LockRect(level, curRect, 0, 0);
            bits = curRect->m_bits;
            nPitch = curRect->m_pitch;
            break;
        }
        case ETexture::CUBE: {
            EDirect3DCubeTexture *pTexture = (EDirect3DCubeTexture *)entry->m_texture;
            ELockedRect *myRect = (ELockedRect *)entry->m_locked;
            hr = pTexture->LockRect(face, level, myRect, 0, 0);
            bits = myRect->m_bits;
            nPitch = myRect->m_pitch;
            break;
        }
        case ETexture::VOLUME: {
            EDirect3DVolumeTexture *pTexture = (EDirect3DVolumeTexture *)entry->m_texture;
            ELockedBox *pBox = (ELockedBox *)entry->m_locked;
            hr = pTexture->LockBox(level, pBox, 0, 0);
            bits = pBox->m_bits;
            nPitch = pBox->m_slicePitch;
            break;
        }
        }
        if (hr >= 0)
            entry->m_lockCount++;
        if (convert && !(entry->m_flags & ETexture::IN_SYSTEM_MEMORY) && !IsCompressedFormat(entry->m_format))
            ConvertFromCard(texture, level, face);
    }
    if (hr < 0) {
        ReportDirect3DError(hr);
        return 0;
    }
    if (pitch)
        *pitch = nPitch;
    return bits;
}

void ERenderer::CreateSurfaceAliasTexture(void *texture, unsigned int level, bool convert, int face) // 0x006850a0
{
    ERendererLock lock;
    long hr;
    if (texture == SCREEN_TEXTURE_2) {
        // CopyScreen returns a texture, not a surface (OB-029).
        EDirect3DSurface *pSurface = (EDirect3DSurface *)CopyScreen();
        hr = pSurface->UnlockRect();
        m_screenLocked = false;
    } else if (texture == SCREEN_TEXTURE) {
    } else {
        ETexture *entry = m_textures->ElementGet((unsigned int)texture);
        if (convert && !(entry->m_flags & ETexture::IN_SYSTEM_MEMORY) && !IsCompressedFormat(entry->m_format))
            ConvertToCard(texture, level, face);
        switch (entry->m_type) {
        case ETexture::FLAT: {
            EDirect3DTexture *pTexture = (EDirect3DTexture *)entry->m_texture;
            hr = pTexture->UnlockRect(level);
            break;
        }
        case ETexture::CUBE: {
            EDirect3DCubeTexture *pTexture = (EDirect3DCubeTexture *)entry->m_texture;
            hr = pTexture->UnlockRect(face, level);
            break;
        }
        case ETexture::VOLUME: {
            EDirect3DVolumeTexture *pTexture = (EDirect3DVolumeTexture *)entry->m_texture;
            hr = pTexture->UnlockBox(level);
            break;
        }
        }
        if (hr >= 0)
            entry->m_lockCount--;
    }
    if (hr < 0)
        ReportDirect3DError(hr);
}

void ERenderer::DeleteTexture(unsigned int id, bool destroy) // 0x00685200
{
    ERendererLock curLock;
    ETexture *pEntry = m_textures->ElementTryToGet(id);
    if (!pEntry)
        return;
    if (pEntry->m_flags & ETexture::IN_SYSTEM_MEMORY)
        m_systemTextureBytes -= GetTextureSize((void *)id, -1);
    else {
        unsigned int category = (pEntry->m_flags & ETexture::CATEGORY) >> 16;
        m_textureBytes[category] -= GetTextureSize((void *)id, -1);
    }
    SetTextureStages(0, 0);
    switch (pEntry->m_type) {
    case ETexture::FLAT: {
        EDirect3DTexture *pTexture = (EDirect3DTexture *)pEntry->m_texture;
        if (pEntry->m_flags & ETexture::OWN_DATA) {
            delete pTexture;
            pTexture = 0;
        } else
            pTexture->Release();
        break;
    }
    case ETexture::CUBE: {
        EDirect3DCubeTexture *pCube = (EDirect3DCubeTexture *)pEntry->m_texture;
        if (pEntry->m_flags & ETexture::OWN_DATA) {
            delete pCube;
            pCube = 0;
        } else
            pCube->Release();
        break;
    }
    case ETexture::VOLUME: {
        EDirect3DVolumeTexture *pVolume = (EDirect3DVolumeTexture *)pEntry->m_texture;
        if (pEntry->m_flags & ETexture::OWN_DATA) {
            delete pVolume;
            pVolume = 0;
        } else
            pVolume->Release();
        break;
    }
    case ETexture::DEPTH: {
        EDirect3DSurface *pSurface = (EDirect3DSurface *)pEntry->m_texture;
        if (pEntry->m_flags & ETexture::OWN_DATA) {
            delete pSurface;
            pSurface = 0;
        } else
            pSurface->Release();
        break;
    }
    }
    pEntry->m_texture = 0;
    delete pEntry->m_locked;
    pEntry->m_locked = 0;
    if (destroy)
        m_textures->ElementDelete(pEntry);
}

int ERenderer::GetTextureType(void *texture) // 0x006858e0
{
    if (texture == SCREEN_TEXTURE || texture == SCREEN_TEXTURE_2)
        return ETexture::FLAT;
    if (texture == SCREEN_TEXTURE_3)
        return ETexture::DEPTH;
    ETexture *entry = m_textures->ElementGet((unsigned int)texture);
    return entry->m_type;
}

int ERenderer::GetTextureFormat(void *texture) // 0x00685930
{
    if (IsRenderTargetTexture(texture))
        return 0;
    ETexture *entry = m_textures->ElementGet((unsigned int)texture);
    return entry->m_format;
}

// The number of points of one level, or of all of them if "level" is -1. It is used as the
// number of bytes.
int ERenderer::GetTextureSize(void *texture, int level) // 0x00685a20
{
    if (IsRenderTargetTexture(texture))
        return GetScreenWidth() * GetScreenHeight() * 4;
    ETexture *entry = m_textures->ElementGet((unsigned int)texture);
    if (entry->m_flags & ETexture::OWN_DATA)
        return 0;
    if (level == -1) {
        int levels = GetTextureLevelCount(texture);
        unsigned int size = 0;
        for (int uI = 0; uI < levels; uI++)
            size += GetTextureSize(texture, uI);
        unsigned int uRounded = RoundUp(size, 0x1000);
        return uRounded;
    }
    switch (entry->m_type) {
    case ETexture::FLAT: {
        ESurfaceDesc desc;
        GetTextureDesc(entry->m_texture, level, &desc);
        return desc.m_width * desc.m_height;
    }
    case ETexture::CUBE: {
        ESurfaceDesc desc;
        GetCubeTextureDesc(entry->m_texture, level, 0, &desc);
        return desc.m_width * desc.m_height;
    }
    case ETexture::VOLUME: {
        EVolumeDesc desc;
        GetVolumeTextureDesc(entry->m_texture, level, &desc);
        return desc.m_width * desc.m_height;
    }
    case ETexture::DEPTH: {
        ESurfaceDesc desc;
        GetSurfaceDesc(entry->m_texture, &desc);
        return desc.m_width * desc.m_height;
    }
    }
    return 0;
}

unsigned int ERenderer::GetTextureLevelCount(void *texture) // 0x00685bf0
{
    if (IsRenderTargetTexture(texture))
        return 0;
    ETexture *entry = m_textures->ElementGet((unsigned int)texture);
    switch (entry->m_type) {
    case ETexture::FLAT: {
        EDirect3DTexture *pTexture = (EDirect3DTexture *)entry->m_texture;
        return pTexture->GetLevelCount();
    }
    case ETexture::CUBE: {
        EDirect3DCubeTexture *pCube = (EDirect3DCubeTexture *)entry->m_texture;
        return pCube->GetLevelCount();
    }
    case ETexture::VOLUME: {
        EDirect3DVolumeTexture *pVolume = (EDirect3DVolumeTexture *)entry->m_texture;
        return pVolume->GetLevelCount();
    }
    case ETexture::DEPTH: {
        EDirect3DSurface *pSurface = (EDirect3DSurface *)entry->m_texture;
        return 1;
    }
    }
    return 0;
}

void ERenderer::BumpEnvMatSet(unsigned int stage, float m00, float m01, float m10, float m11) // 0x00685cb0
{
    m_owner->m_device->SetTextureStageState(stage, 7, *(unsigned long *)&m00);  // D3DTSS_BUMPENVMAT00
    m_owner->m_device->SetTextureStageState(stage, 8, *(unsigned long *)&m01);
    m_owner->m_device->SetTextureStageState(stage, 9, *(unsigned long *)&m10);
    m_owner->m_device->SetTextureStageState(stage, 10, *(unsigned long *)&m11);
}

// Makes the smaller levels of a texture from its first one.
void ERenderer::FilterTexture(void *texture, bool smooth) // 0x00685d60
{
    unsigned long dwFilter = smooth ? 4 : 5;    // D3DX_FILTER_TRIANGLE, D3DX_FILTER_BOX
    ETexture *pEntry = m_textures->ElementGet((unsigned int)texture);
    long hr;
    switch (pEntry->m_type) {
    case ETexture::FLAT: {
        EDirect3DTexture *pTexture = (EDirect3DTexture *)pEntry->m_texture;
        hr = D3DXFilterTexture(pTexture, 0, 0, dwFilter);
        break;
    }
    case ETexture::CUBE: {
        EDirect3DCubeTexture *pCube = (EDirect3DCubeTexture *)pEntry->m_texture;
        hr = D3DXFilterTexture(pCube, 0, 0, dwFilter);
        break;
    }
    case ETexture::VOLUME: {
        EDirect3DVolumeTexture *pVolume = (EDirect3DVolumeTexture *)pEntry->m_texture;
        hr = D3DXFilterTexture(pVolume, 0, 0, dwFilter);
        // The original has no "break" here, so a failure is not reported. Nothing in the game
        // makes volume textures.
    }
    default:
        return;
    }
    if (hr < 0)
        ReportDirect3DError(hr);
}

// Removes the largest levels of a texture. Its id stays the same.
bool ERenderer::ReduceTexture(void *texture, unsigned int count) // 0x006861d0
{
    if (IsRenderTargetTexture(texture) || GetTextureType(texture) != ETexture::FLAT)
        return false;
    unsigned int dwWidth, uHeight;
    GetTextureSize(texture, (int *)&dwWidth, (int *)&uHeight);
    unsigned int levels = GetTextureLevelCount(texture);
    count = Min(count, levels - 1);
    if (count == 0)
        return false;
    void *smaller = CreateTexture(GetTextureFormat(texture), dwWidth >> count, uHeight >> count, levels - count, GetTextureFlags(texture), 0);
    for (unsigned int uI = 0; uI < levels - count; uI++) {
        void *pFrom = LockTexture(texture, uI + count, 0, false, 0);
        void *to = LockTexture(smaller, uI, 0, false, 0);
        memcpy(to, pFrom, GetTextureSize(smaller, uI));
        CreateSurfaceAliasTexture(texture, uI + count, false, 0);
        CreateSurfaceAliasTexture(smaller, uI, false, 0);
    }
    unsigned int iIndex = (unsigned int)texture & 0xffff;
    unsigned int smallerIndex = (unsigned int)smaller & 0xffff;
    Swap(m_textures->m_data[iIndex], m_textures->m_data[smallerIndex]);
    m_textures->m_data[iIndex].m_dataId = (unsigned int)texture;
    m_textures->m_data[smallerIndex].m_dataId = (unsigned int)smaller;
    DeleteTexture((unsigned int)smaller, true);
    return true;
}

bool ERenderer::ContainsAlpha(void *texture) // 0x006863f0
{
    switch (GetTextureFormat(texture)) {
    case 0: case 11:
        return true;
    }
    return ContainsBinaryAlpha(texture);
}

// The answer is kept in the flags of the texture.
bool ERenderer::ContainsBinaryAlpha(void *texture) // 0x00686430
{
    ETexture *entry = m_textures->ElementGet((unsigned int)texture);
    if (entry->m_flags & ETexture::POINTS_CHECKED)
        return (entry->m_flags & ETexture::TRANSPARENT_POINTS) != 0;
    entry->m_flags |= ETexture::POINTS_CHECKED;
    if (entry->m_format == 3) {
        entry->m_flags |= ETexture::TRANSPARENT_POINTS;
        return true;
    }
    if (entry->m_format == 9) {
        // DXT1: a block has transparent points if its first color is not the larger one, and
        // one of its 16 points has the value 3.
        unsigned int width, iHeight;
        GetTextureSize(texture, (int *)&width, (int *)&iHeight);
        int dwBlocks = width * iHeight / 16;
        EColorBlock *theBlock = (EColorBlock *)LockTexture(texture, 0, 0, false, 0);
        for (int uI = 0; uI < dwBlocks; uI++) {
            if (theBlock->m_color0 < theBlock->m_color1) {
                unsigned int points = (theBlock->m_points0 << 16) + theBlock->m_points1;
                for (unsigned int j = 0; j < 32; j += 2) {
                    if ((points & (3 << j)) == (3 << j)) {
                        CreateSurfaceAliasTexture(texture, 0, true, 0);
                        entry->m_flags |= ETexture::TRANSPARENT_POINTS;
                        return true;
                    }
                }
            }
            theBlock++;
        }
        CreateSurfaceAliasTexture(texture, 0, true, 0);
    }
    return false;
}

void *ETexture::CreateSurfaceAlias(int type, unsigned int width, unsigned int height) // 0x00686c60
{
    void *data = 0;
    return data;
}

// Textures that Direct3D does not keep are released before the device is reset, and made
// again after it.
void ETexture::GetDepthBufferAlias() // 0x00686ca0
{
    if ((m_flags & (DYNAMIC | TARGET)) || m_type == DEPTH) {
        if (m_texture) {
            long hr = ((EDirect3DTexture *)m_texture)->Release();
            m_texture = 0;
        }
    }
}

void ETexture::PreReset() // 0x00686cf0
{
    long hr;
    if (m_flags & (DYNAMIC | TARGET)) {
        unsigned long dwUsage = 0;
        if (m_flags & DYNAMIC)
            dwUsage |= 0x200;       // D3DUSAGE_DYNAMIC
        if (m_flags & TARGET)
            dwUsage |= 1;           // D3DUSAGE_RENDERTARGET
        hr = g_renderer->m_owner->m_device->CreateTexture(m_width, m_height, m_levels, dwUsage, TranslateFormat(m_format), 0, (EDirect3DTexture **)&m_texture, 0);
        if (m_flags & TARGET) {
            g_renderer->SetRenderTarget((void *)m_dataId, 0, 0);
            g_renderer->ClearRenderTarget(g_black, true, false, false, 1.0f);
            g_renderer->RestoreRenderTarget();
        }
    } else if (m_type == DEPTH)
        hr = g_renderer->m_owner->m_device->CreateDepthStencilSurface(m_width, m_height, 75, 0, 0, 0, (EDirect3DSurface **)&m_texture, 0);
}

int TextureFormatBytesPerPixel(int format) // 0x00686e30
{
    switch (format) {
    case 0: case 1: case 13:
        return 4;
    case 2: case 3: case 4: case 5: case 12:
        return 2;
    case 6: case 7: case 8: case 14:
        return 1;
    case 9: case 10: case 11:
    default:
        return 0;
    }
}

bool IsCompressedFormat(int format) // 0x00686e90
{
    return format >= 9 && format <= 11;
}

// The direction of a point of a cube map. "u" and "v" are from 0 to 1.
EVec3 GetCubemapNormal(int face, float u, float v) // 0x00686ef0
{
    u = u * 2.0f - 1.0;
    v = v * 2.0f - 1.0;
    EVec3 direction = g_zeroVector;
    switch (face) {
    case 0:
        direction.x = 1.0f;
        direction.y = -v;
        direction.z = -u;
        break;
    case 1:
        direction.x = -1.0f;
        direction.y = -v;
        direction.z = u;
        break;
    case 2:
        direction.x = u;
        direction.y = 1.0f;
        direction.z = v;
        break;
    case 3:
        direction.x = u;
        direction.y = -1.0f;
        direction.z = -v;
        break;
    case 4:
        direction.x = u;
        direction.y = -v;
        direction.z = 1.0f;
        break;
    case 5:
        direction.x = -u;
        direction.y = -v;
        direction.z = -1.0f;
        break;
    }
    direction.Normalize();
    return direction;
}

unsigned long TranslateFormat(int format) // 0x00689060
{
    switch (format) {
    case 0: return 21;              // D3DFMT_A8R8G8B8
    case 1: return 22;              // D3DFMT_X8R8G8B8
    case 2: return 26;              // D3DFMT_A4R4G4B4
    case 3: return 25;              // D3DFMT_A1R5G5B5
    case 4: return 24;              // D3DFMT_X1R5G5B5
    case 5: return 23;              // D3DFMT_R5G6B5
    case 6: return 50;              // D3DFMT_L8
    case 7: return 50;
    case 8: return 50;
    case 9: return '1TXD';          // D3DFMT_DXT1
    case 10: return '3TXD';         // D3DFMT_DXT3
    case 11: return '5TXD';         // D3DFMT_DXT5
    case 12: return 60;             // D3DFMT_V8U8
    case 13: return 64;             // D3DFMT_V16U16
    case 14: return 50;
    default: return 0;
    }
}

unsigned long TranslateFormat2(int format) // 0x00689130
{
    return TranslateFormat(format);
}

void GetTextureDesc(void *texture, unsigned int level, ESurfaceDesc *desc) // 0x00689490
{
    EDirect3DTexture *pTexture = (EDirect3DTexture *)texture;
    pTexture->GetLevelDesc(level, desc);
}

void GetCubeTextureDesc(void *texture, unsigned int level, int face, ESurfaceDesc *desc) // 0x006894c0
{
    EDirect3DCubeTexture *pTexture = (EDirect3DCubeTexture *)texture;
    EDirect3DSurface *pSurface;
    pTexture->GetCubeMapSurface(face, level, &pSurface);
    pSurface->GetDesc(desc);
    SAFE_RELEASE(pSurface);
}

void GetVolumeTextureDesc(void *texture, unsigned int level, EVolumeDesc *desc) // 0x00689520
{
    EDirect3DVolumeTexture *pTexture = (EDirect3DVolumeTexture *)texture;
    pTexture->GetLevelDesc(level, desc);
}

void GetSurfaceDesc(void *surface, ESurfaceDesc *desc) // 0x00689550
{
    EDirect3DSurface *pSurface = (EDirect3DSurface *)surface;
    pSurface->GetDesc(desc);
}

static void CheckTarget(EDirect3DSurface *surface) // 0x00689580
{
}

static void CheckDepth(EDirect3DSurface *surface) // 0x00689590
{
}
