// Starts Direct3D and sets up its device again after it was lost. Names are provisional.
#include <math.h>
#include "win32.h"
#include "engine.h"
#include "classes.h"
#include "direct3d.h"
#include "device_caps.h"
#include "pool_elements.h"
#include "render_state.h"
#include "texture_entry.h"

struct RECT {
    long left, top, right, bottom;
};

struct WINDOWINFO {
    DWORD cbSize;
    RECT rcWindow;
    RECT rcClient;
    DWORD dwStyle;
    DWORD dwExStyle;
    DWORD dwWindowStatus;
    unsigned int cxWindowBorders;
    unsigned int cyWindowBorders;
    WORD atomWindowType;
    WORD wCreatorVersion;
};

extern "C" {
WINBASEAPI long WINAPI GetWindowLongA(HANDLE window, int index);
WINBASEAPI long WINAPI SetWindowLongA(HANDLE window, int index, long value);
WINBASEAPI int WINAPI SetWindowPos(HANDLE window, HANDLE after, int x, int y, int width, int height, unsigned int flags);
WINBASEAPI int WINAPI GetWindowInfo(HANDLE window, WINDOWINFO *info);
WINBASEAPI int WINAPI GetSystemMetrics(int index);
WINBASEAPI int WINAPI AdjustWindowRect(RECT *rect, DWORD style, int menu);
WINBASEAPI HANDLE WINAPI GetDesktopWindow();
}

const char *WINAPI DXGetErrorStringA(long result);
long WINAPI D3DXGetShaderConstantTable(const void *code, EShaderConstantTable **table);

void ShowFatalError(int code);              // 0x004657e0, closes the game
void SetErrorDevice(EDirect3DDevice *device);   // 0x00465670, for the message above

extern EDirect3DTexture *g_screenCopy;      // 0x0078d388
extern EVertexElement *g_vertexElements[];  // 0x007815d0, by vertex stream format
static EVertexElement s_elements[32];       // 0x00791390

enum { SCREEN_WIDTH = 640, SCREEN_HEIGHT = 480 };

struct EShaderSlots {
    void *operator new[](size_t size) { return _aligned_malloc(size, 16); }

    int m_format;
};

void ERenderer::Unused67bc70(int) // 0x0067bc70
{
}

bool ERenderer::Unused67bc80() // 0x0067bc80
{
    return false;
}

bool ERenderer::StartDevice(HANDLE window, int flags) // 0x0067bc90
{
    if (!window)
        window = GetDesktopWindow();
    m_window = window;
    int type = 1;                   // D3DDEVTYPE_HAL
    unsigned int adapter = 0;
    m_caps.Read(m_owner->m_direct3D, adapter, type);
    if (!FindDisplayMode())
        return false;
    SetPresentParameters(flags);
    unsigned long nBehavior = 0x42;  // D3DCREATE_HARDWARE_VERTEXPROCESSING | D3DCREATE_FPU_PRESERVE
    nBehavior |= 4;                  // D3DCREATE_MULTITHREADED
    long nHr = m_owner->m_direct3D->CreateDevice(adapter, type, window, nBehavior, &m_owner->m_present, &m_owner->m_device);
    if (nHr < 0) {
        ReportDirect3DError(nHr);
        nBehavior &= ~0x40;
        nBehavior |= 0x20;           // D3DCREATE_SOFTWARE_VERTEXPROCESSING
        nHr = m_owner->m_direct3D->CreateDevice(adapter, type, window, nBehavior, &m_owner->m_present, &m_owner->m_device);
        if (nHr < 0) {
            ReportDirect3DError(nHr);
            ShowFatalError(0x67);
            return false;
        }
    }
    SetErrorDevice(m_owner->m_device);
    m_caps.ReadDevice(m_owner->m_device);
    m_isLost = false;
    m_freeQueries = 0;
    m_usedQueries = 0;
    PlaceWindow(false);
    m_owner->m_device->CreateTexture(SCREEN_WIDTH, SCREEN_HEIGHT, 1, 1, 21, 0, &g_screenCopy, 0);
    Vector3 gamma(m_gamma, m_gamma, m_gamma);
    SetGamma(gamma, true);
    return true;
}

// Gives back everything that does not survive a reset, resets the device and makes it again.
void ERenderer::ResetDevice(int flags) // 0x0067bed0
{
    int i;
    ETexture *drawTexture;
    long hr = 0;
    SetPresentParameters(flags);
    for (i = 0; i <= m_textures->m_lastIndex; i++) {
        drawTexture = &m_textures->m_data[i];
        if (m_textures->ElementIsUsed(drawTexture))
            drawTexture->OnDeviceLost();
    }
    if (g_screenCopy) {
        hr = g_screenCopy->Release();
        g_screenCopy = 0;
    }
    while (m_freeQueries) {
        EQueryEntry *query = m_freeQueries;
        m_freeQueries = query->m_next;
        delete query;
    }
    m_usedQueries = 0;
    for (i = 0; i <= m_vertexBuffers->m_lastIndex; i++) {
        EVertexBuffer *buffer = &m_vertexBuffers->m_data[i];
        if (m_vertexBuffers->ElementIsUsed(buffer))
            buffer->OnDeviceLost();
    }
    EvictResources();
    if (m_owner->m_device->Reset(&m_owner->m_present) < 0)
        return;
    m_isLost = false;
    for (i = 0; i <= m_textures->m_lastIndex; i++) {
        drawTexture = &m_textures->m_data[i];
        if (m_textures->ElementIsUsed(drawTexture))
            drawTexture->OnDeviceReset();
    }
    m_owner->m_device->CreateTexture(SCREEN_WIDTH, SCREEN_HEIGHT, 1, 1, 21, 0, &g_screenCopy, 0);
    for (i = 0; i <= m_vertexBuffers->m_lastIndex; i++) {
        EVertexBuffer *buffer = &m_vertexBuffers->m_data[i];
        if (m_vertexBuffers->ElementIsUsed(buffer))
            buffer->OnDeviceReset();
    }
    PlaceWindow(true);
    if (true) {
        // Another value first, so that the card gets the old one again.
        Vector3 gamma = m_gammaColor;
        SetGamma(Vector3(1.0f, 0.0f, 0.0f), true);
        SetGamma(gamma, true);
    }
}

enum { WAIT_FOR_SCREEN = 1, SMOOTH_EDGES = 2 };

void ERenderer::SetPresentParameters(int flags) // 0x0067c1f0
{
    memset(&m_owner->m_present, 0, sizeof(m_owner->m_present));
    m_owner->m_present.m_windowed = !m_isFullscreen;
    m_owner->m_present.m_format = 21;           // D3DFMT_A8R8G8B8
    m_owner->m_present.m_width = m_viewportWidth;
    m_owner->m_present.m_height = m_viewportHeight;
    m_owner->m_present.m_autoDepth = 1;
    m_owner->m_present.m_depthFormat = 75;      // D3DFMT_D24S8
    m_owner->m_present.m_swapEffect = 2;        // D3DSWAPEFFECT_FLIP
    if (flags & WAIT_FOR_SCREEN)
        m_owner->m_present.m_interval = 0;      // D3DPRESENT_INTERVAL_DEFAULT
    else
        m_owner->m_present.m_interval = 0x80000000;     // D3DPRESENT_INTERVAL_IMMEDIATE
    if (m_isFullscreen)
        m_owner->m_present.m_refreshRate = m_refreshRate;
    if (flags & SMOOTH_EDGES) {
        if (m_isFullscreen) {
            if (m_caps.m_fullscreenSamples) {
                m_owner->m_present.m_samples = m_caps.m_fullscreenSamples;
                m_owner->m_present.m_swapEffect = 1;    // D3DSWAPEFFECT_DISCARD
            }
        } else if (m_caps.m_windowedSamples) {
            m_owner->m_present.m_samples = m_caps.m_windowedSamples;
            m_owner->m_present.m_swapEffect = 1;
        }
    }
}

// "formats" ends with -1 and has one entry per stream.
unsigned int ERenderer::CreateVertexShader(EShaderCode *code, int *formats) // 0x0067c370
{
    EVertexElement myEnd = { 0xff, 0, 17, 0, 0, 0 };      // D3DDECL_END
    int uStream = 0;
    int theCount = 0;
    while (formats[uStream] != -1) {
        EVertexElement *element = g_vertexElements[formats[uStream]];
        while (element->m_type != 17) {
            s_elements[theCount] = *element;
            s_elements[theCount].m_stream = uStream;
            theCount++;
            element++;
        }
        uStream++;
    }
    s_elements[theCount] = myEnd;
    theCount++;
    void *myDeclaration;
    void *myShader;
    long hr = m_owner->m_device->CreateVertexDeclaration(s_elements, &myDeclaration);
    if (hr < 0) {
        ReportDirect3DError(hr);
        return 0;
    }
    hr = m_owner->m_device->CreateVertexShader(code->GetData(), &myShader);
    if (hr < 0)
        return 0;
    unsigned int nId = m_vertexShaders->ElementNew();
    EPoolElement0x18_67d140 *pEntry = m_vertexShaders->ElementGet(nId);
    pEntry->m_shader = myShader;
    pEntry->m_formats = (int *)new EShaderSlots[uStream];
    memcpy(pEntry->m_formats, formats, uStream * sizeof(int));
    pEntry->m_declaration = myDeclaration;
    pEntry->m_streams = uStream;
    m_shaderBytes += code->GetSize();
    return nId;
}

struct EShaderBytes {
    void *operator new[](size_t size) { return _aligned_malloc(size, 16); }
    void operator delete[](void *block) { _aligned_free(block); }

    char m_byte;
};

// "constants" may be 0, then they are read from the shader.
unsigned int ERenderer::CreatePixelShader(EShaderCode *code, EShaderConstantTable *constants) // 0x0067c570
{
    EDirect3DPixelShader *theShader;
    long hr = m_owner->m_device->CreatePixelShader(code->GetData(), &theShader);
    if (hr < 0)
        return 0;
    EShaderConstantTable *pTable = constants;
    if (!pTable) {
        unsigned int size;
        theShader->GetFunction(0, &size);
        void *function = new EShaderBytes[size];
        theShader->GetFunction(function, &size);
        long result = D3DXGetShaderConstantTable(function, &pTable);
        delete[] (EShaderBytes *)function;
        if (result < 0)
            pTable = 0;
        constants = pTable;
    }
    unsigned int myId = m_pixelShaders->ElementNew();
    EPoolElement0x4c_67d1e0 *pEntry = m_pixelShaders->ElementGet(myId);
    pEntry->m_shader = theShader;
    pEntry->m_constants = constants;
    memset(pEntry->m_handles, 0, sizeof(pEntry->m_handles));
    if (pTable) {
        EShaderConstantTableInfo info;
        pTable->GetDesc(&info);
        for (unsigned int i = 0; i < info.m_constants; i++) {
            if (i == 16)
                break;
            const char *handle = pTable->GetConstant(0, i);
            if (handle)
                pEntry->m_handles[i] = handle;
        }
    }
    m_shaderBytes += code->GetSize();
    return myId;
}

// Looks for the wanted size and refresh rate, or the closest rate, or 640 by 480.
bool ERenderer::FindDisplayMode() // 0x0067c8d0
{
    if (m_isFullscreen) {
        int nFormat = 22;            // D3DFMT_X8R8G8B8
        unsigned int nCount = m_owner->m_direct3D->GetAdapterModeCount(m_caps.m_adapter, nFormat);
        unsigned int uFound = nCount;
        EDisplayMode spriteMode;
        for (unsigned int nI = 0; nI < nCount; nI++) {
            m_owner->m_direct3D->EnumAdapterModes(m_caps.m_adapter, nFormat, nI, &spriteMode);
            if (spriteMode.m_width == m_viewportWidth && spriteMode.m_height == m_viewportHeight && spriteMode.m_refreshRate == m_refreshRate)
                return true;
            else if (spriteMode.m_width == m_viewportWidth && spriteMode.m_height == m_viewportHeight && spriteMode.m_refreshRate == 0)
                uFound = nI;
        }
        if (uFound < nCount) {
            m_refreshRate = 0;
            return true;
        }
        unsigned int myBestRate = 0;
        unsigned int theBestDifference = 9999;
        for (unsigned int nJ = 0; nJ < nCount; nJ++) {
            m_owner->m_direct3D->EnumAdapterModes(m_caps.m_adapter, nFormat, nJ, &spriteMode);
            if (spriteMode.m_width == m_viewportWidth && spriteMode.m_height == m_viewportHeight) {
                unsigned int difference = 0;
                if (spriteMode.m_refreshRate > m_refreshRate)
                    difference = spriteMode.m_refreshRate - m_refreshRate;
                else
                    difference = m_refreshRate - spriteMode.m_refreshRate;
                if (difference < theBestDifference) {
                    theBestDifference = difference;
                    myBestRate = spriteMode.m_refreshRate;
                }
            }
        }
        if (myBestRate > 0) {
            m_refreshRate = myBestRate;
            return true;
        }
        for (unsigned int k = 0; k < nCount; k++) {
            m_owner->m_direct3D->EnumAdapterModes(m_caps.m_adapter, nFormat, k, &spriteMode);
            if (spriteMode.m_width == SCREEN_WIDTH && spriteMode.m_height == SCREEN_HEIGHT) {
                m_viewportWidth = SCREEN_WIDTH;
                m_viewportHeight = SCREEN_HEIGHT;
                m_refreshRate = spriteMode.m_refreshRate;
                return true;
            }
        }
        ShowFatalError(0x68);
        return false;
    }
    long hr = m_owner->m_direct3D->GetAdapterDisplayMode(m_caps.m_adapter, &m_owner->m_desktopMode);
    if (hr < 0) {
        ReportDirect3DError(hr);
        ShowFatalError(0x69);
        return false;
    }
    return true;
}

// Gives the window the size of the picture. If "keepVisible" is set, a window that starts left
// of or above the screen is moved.
void ERenderer::PlaceWindow(bool keepVisible) // 0x0067cc00
{
    if (!m_isFullscreen) {
        WINDOWINFO theInfo = { 0 };
        SetWindowLongA(m_window, -16, GetWindowLongA(m_window, -16) | 0xc00000);    // GWL_STYLE, WS_CAPTION
        SetWindowLongA(m_window, -20, GetWindowLongA(m_window, -20) & ~8);          // GWL_EXSTYLE, WS_EX_TOPMOST
        SetWindowPos(m_window, (HANDLE)-2, 0, 0, 0, 0, 0x33);   // HWND_NOTOPMOST
        GetWindowInfo(m_window, &theInfo);
        RECT curRect = theInfo.rcClient;
        if (keepVisible && (curRect.left <= 0 || curRect.top <= 0)) {
            int border = GetSystemMetrics(8);       // SM_CYDLGFRAME
            int caption = GetSystemMetrics(4);      // SM_CYCAPTION
            if (curRect.left <= 0)
                curRect.left = border;
            if (curRect.top <= 0)
                curRect.top = caption;
        }
        curRect.right = curRect.left + m_viewportWidth;
        curRect.bottom = curRect.top + m_viewportHeight;
        AdjustWindowRect(&curRect, theInfo.dwStyle, 0);
        SetWindowPos(m_window, 0, curRect.left, curRect.top, curRect.right - curRect.left, curRect.bottom - curRect.top, 4);  // SWP_NOZORDER
    }
}

static const float MIN_GAMMA = 0.25f;       // 0x0071c670
static const float MAX_GAMMA = 2.5f;        // 0x0071c674

inline float ClampGamma(float value)
{
    if (value > MAX_GAMMA)
        return MAX_GAMMA;
    else if (value < MIN_GAMMA)
        return MIN_GAMMA;
    else
        return value;
}

struct EGammaRamp {
    unsigned short m_red[256];
    unsigned short m_green[256];
    unsigned short m_blue[256];
};

// Without "force", the card only gets a new value.
void ERenderer::SetGamma(Vector3 gamma, bool force) // 0x0067cd70
{
    gamma.x = ClampGamma(gamma.x);
    gamma.y = ClampGamma(gamma.y);
    gamma.z = ClampGamma(gamma.z);
    if (!force && gamma == m_gammaColor)
        return;
    m_gammaColor = gamma;
    EGammaRamp ramp;
    for (int i = 0; i < 256; i++) {
        float value = i / 256.0;
        ramp.m_red[i] = (unsigned short)(powf(value, 1.0f / gamma.x) * 65535.0);
        ramp.m_green[i] = (unsigned short)(powf(value, 1.0f / gamma.y) * 65535.0);
        ramp.m_blue[i] = (unsigned short)(powf(value, 1.0f / gamma.z) * 65535.0);
    }
    m_owner->m_device->SetGammaRamp(0, 1, &ramp);       // D3DSGR_CALIBRATE
}

void ERenderer::EvictResources() // 0x0067d110
{
    m_owner->m_device->EvictManagedResources();
}

unsigned int HashShaderKey(unsigned int key) // 0x0067af10
{
    key += (key << 13);
    key ^= (key >> 7);
    key += (key << 3);
    key ^= (key >> 17);
    key += (key << 5);
    return key;
}

void ERenderer::CheckDeviceLost() // 0x0067cbc0
{
    if (m_owner->m_device->TestCooperativeLevel() == (long)0x88760869)
        SetDisplayMode(m_59c);
}

unsigned int ERenderer::GetAvailableTextureMem() // 0x0067d0e0
{
    return m_owner->m_device->GetAvailableTextureMem();
}

EDeviceCaps::EDeviceCaps() // 0x0067d310
{
    memset(this, 0, sizeof(*this));
}

EDeviceCaps::~EDeviceCaps() // 0x0067d330
{
    StrFree(m_description);
    StrFree(m_driver);
}

void ERenderer::SetDisplayMode(int flags) // 0x0067e140
{
    ResetDevice(flags);
    m_59c = flags;
}

void ERenderer::ClearPools() // 0x0067e170
{
    m_textures->ResetCapacity(false);
    m_palettes->ResetCapacity(false);
    m_ranges->ResetCapacity(false);
    m_indexBuffers->ResetCapacity(false);
    m_vertexBuffers->ResetCapacity(false);
}

void ERenderer::EndFrame(bool b) // 0x0067e680
{
    PreEndFrame();
    PresentFrame(b);
}

void ERenderer::PreEndFrame() // 0x0067e6b0
{
}

void ERenderer::BeginOcclusionQuery() // 0x0067ab90
{
    if (!m_caps.m_occlusionSupported)
        return;
    EQueryEntry *entry = m_freeQueries;
    while (entry && entry->m_0 != -1)
        entry = entry->m_next;
    if (!entry) {
        entry = new EQueryEntry;
        long hr = m_owner->m_device->CreateQuery(9, &entry->m_query);
        if (hr < 0) {
            ReportDirect3DError(hr);
            return;
        }
        entry->m_next = m_freeQueries;
        m_freeQueries = entry;
    }
    entry->m_query->Issue(2);
    m_usedQueries = entry;
}

bool ERenderer::EndOcclusionQuery(int id) // 0x0067acb0
{
    if (!m_caps.m_occlusionSupported)
        return false;
    if (!m_usedQueries)
        return false;
    EQueryEntry *entry = m_usedQueries;
    m_usedQueries = 0;
    entry->m_0 = id;
    entry->m_query->Issue(1);
    return true;
}

unsigned int ERenderer::GetOcclusionQueryResult(int id) // 0x0067ad20
{
    if (!m_caps.m_occlusionSupported)
        return 0;
    EQueryEntry *entry = m_freeQueries;
    while (entry) {
        if (entry->m_0 == id)
            break;
        entry = entry->m_next;
    }
    if (!entry)
        return 0;
    unsigned int result = 0;
    entry->m_query->GetData(&result, 4, 1);
    entry->m_0 = -1;
    return result;
}

unsigned int HashShaderString(const char *str, unsigned int hash) // 0x0067aec0
{
    unsigned int h = hash;
    for (const unsigned char *s = (const unsigned char *)str; *s; s++)
        h = (h ^ *s) * 0x1000193;
    return HashShaderKey(h);
}

struct EAlignedUInt {
    unsigned int m_value;
    void *operator new[](size_t size) { return _aligned_malloc(size, 16); }
};

unsigned int *ERenderer::AllocConstantBuffer(int id, unsigned int count) // 0x0067b860
{
    m_2b8 = (unsigned int *)new EAlignedUInt[count];
    m_2bc = 0;
    m_2c0 = id;
    return m_2b8;
}

void ERenderer::InvalidateState() // 0x006800e0
{
    m_drawState.m_isSet = false;
    for (int i = 0; i < NUM_TEXTURES; i++)
        m_textureStates[i].m_isSet = false;
    m_vertexShader = (unsigned int)-1;
    m_pixelShader = (unsigned int)-1;
    m_targetConstantsSet = false;
    m_vertexConstantsSet->ClearAll();
    m_pixelConstantsSet->ClearAll();
}

struct EDisplaySettings {
    EDisplaySettings();             // 0x00680fa0
    void SetPreset(int preset);     // 0x00680fd0

    int m_width;                    // 0x00
    int m_height;                   // 0x04
    int m_refreshRate;              // 0x08
    int m_c;                        // 0x0c
    int m_10;                       // 0x10
};

EDisplaySettings::EDisplaySettings() // 0x00680fa0
{
    memset(this, 0, sizeof(*this));
    SetPreset(1);
}

void EDisplaySettings::SetPreset(int preset) // 0x00680fd0
{
    switch (preset) {
    case 0:
        m_width = 640;
        m_height = 480;
        m_refreshRate = 75;
        break;
    case 1:
        m_width = 800;
        m_height = 600;
        m_refreshRate = 75;
        break;
    case 2:
        m_width = 800;
        m_height = 600;
        m_refreshRate = 75;
        break;
    }
}

// Reads what the card can do.
void EDeviceCaps::Read(void *direct3D, unsigned int adapter, int type) // 0x0067d370
{
    EDirect3D *d3d = (EDirect3D *)direct3D;
    int d3dType = type;
    m_adapter = adapter;
    EAdapterIdentifier sIdentifier;
    if (d3d->GetAdapterIdentifier(adapter, 0, &sIdentifier) >= 0) {
        m_description = StrDup(sIdentifier.m_description, 0x1a);
        m_driver = StrDup(sIdentifier.m_driver, 0x1a);
        m_vendor = sIdentifier.m_vendor;
        m_device = sIdentifier.m_device;
        m_subsystem = sIdentifier.m_subsystem;
        m_revision = sIdentifier.m_revision;
    }
    EDirect3DCaps caps;
    if (d3d->GetDeviceCaps(adapter, d3dType, &caps) >= 0) {
        m_pixelShaderVersion = caps.m_pixelShaderVersion;
        m_vertexShaderVersion = caps.m_vertexShaderVersion;
        m_targets = caps.m_targets;
        m_blendStages = caps.m_blendStages;
        m_textures = caps.m_textures;
        m_projectedSupported = (caps.m_textureCaps & 0x400) != 0;
        m_vertexShaderConstants = caps.m_vertexShaderConstants;
        m_softwareVertexShaders = caps.m_vertexShaderConstants < 196 || caps.m_vertexShaderVersion < 0xfffe0200;
        m_borderSupported = (caps.m_textureAddressCaps & 8) != 0;
        m_scissorSupported = (caps.m_rasterCaps & 0x1000000) != 0;
        m_pixelShaders2Supported = caps.m_pixelShaderVersion >= 0xffff0200;
        m_cubeLevelsSupported = (caps.m_textureCaps & 0x10000) != 0;
        m_anisotropicMinSupported = (caps.m_textureFilterCaps & 0x400) != 0;
        m_anisotropicMagSupported = (caps.m_textureFilterCaps & 0x4000000) != 0;
        m_fogSupported = (caps.m_miscCaps & 0x10000) != 0;
        m_filterCopies = (caps.m_stretchFilterCaps & 0x2000200) == 0x2000200;
        m_fullscreenSamples = 0;
        m_windowedSamples = 0;
        for (unsigned int i = 2; i <= 4; i++) {
            unsigned int samples = i;
            if (d3d->CheckDeviceMultiSampleType(adapter, d3dType, 21, 0, samples, 0) >= 0
                && d3d->CheckDeviceMultiSampleType(adapter, d3dType, 75, 0, samples, 0) >= 0)
                m_fullscreenSamples = samples;
            if (d3d->CheckDeviceMultiSampleType(adapter, d3dType, 21, 1, samples, 0) >= 0
                && d3d->CheckDeviceMultiSampleType(adapter, d3dType, 75, 1, samples, 0) >= 0)
                m_windowedSamples = samples;
        }
    }
}

void EDeviceCaps::ReadDevice(void *device) // 0x0067d6e0
{
    EDirect3DDevice *d3dDevice = (EDirect3DDevice *)device;
    EDirect3DQuery *newQuery;
    if (d3dDevice->CreateQuery(9, &newQuery) >= 0) {       // D3DQUERYTYPE_OCCLUSION
        newQuery->Release();
        m_occlusionSupported = true;
    }
}

void ReportDirect3DError(long result) // 0x00688e70
{
    DXGetErrorStringA(result);
}
