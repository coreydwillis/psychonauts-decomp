// Direct3D 9 interfaces, up to the methods the engine is known to use.
#ifndef DIRECT3D_H
#define DIRECT3D_H

// IDirect3DVertexBuffer9 and IDirect3DIndexBuffer9
struct EDirect3DBuffer {
    virtual long __stdcall QueryInterface(const void *iid, void **out);
    virtual unsigned long __stdcall AddRef();
    virtual unsigned long __stdcall Release();
    virtual long __stdcall GetDevice(void **device);
    virtual long __stdcall SetPrivateData(const void *guid, const void *data, unsigned long size, unsigned long flags);
    virtual long __stdcall GetPrivateData(const void *guid, void *data, unsigned long *size);
    virtual long __stdcall FreePrivateData(const void *guid);
    virtual unsigned long __stdcall SetPriority(unsigned long priority);
    virtual unsigned long __stdcall GetPriority();
    virtual void __stdcall PreLoad();
    virtual int __stdcall GetType();
    virtual long __stdcall Lock(unsigned int offset, unsigned int size, void **data, unsigned long flags); // 0x2c
    virtual long __stdcall Unlock();    // 0x30
};

#define DEVICE_VF(n) virtual long __stdcall Vf##n();
// D3DSURFACE_DESC
struct ESurfaceDesc {
    int m_format, m_type, m_usage, m_pool, m_sampleType, m_sampleQuality;
    unsigned int m_width, m_height;
};

// D3DVOLUME_DESC
struct EVolumeDesc {
    int m_format, m_type, m_usage, m_pool;
    unsigned int m_width, m_height, m_depth;
};

struct ELockedRect;
struct ELockedBox;

#define DEVICE_UNKNOWN \
    virtual long __stdcall QueryInterface(const void *iid, void **out); \
    virtual unsigned long __stdcall AddRef(); \
    virtual unsigned long __stdcall Release(); \
    void operator delete(void *block) { _aligned_free(block); }

// IDirect3DSurface9
struct EDirect3DSurface {
    DEVICE_UNKNOWN
    DEVICE_VF(3) DEVICE_VF(4) DEVICE_VF(5) DEVICE_VF(6) DEVICE_VF(7) DEVICE_VF(8) DEVICE_VF(9) DEVICE_VF(10)
    DEVICE_VF(11)
    virtual long __stdcall GetDesc(ESurfaceDesc *desc); // 0x30
    virtual long __stdcall LockRect(ELockedRect *locked, const void *rect, unsigned long flags); // 0x34
    virtual long __stdcall UnlockRect(); // 0x38
};

#define DEVICE_TEXTURE \
    DEVICE_UNKNOWN \
    DEVICE_VF(3) DEVICE_VF(4) DEVICE_VF(5) DEVICE_VF(6) DEVICE_VF(7) DEVICE_VF(8) DEVICE_VF(9) DEVICE_VF(10) \
    DEVICE_VF(11) DEVICE_VF(12) \
    virtual unsigned long __stdcall GetLevelCount(); \
    DEVICE_VF(14) DEVICE_VF(15) DEVICE_VF(16)

// IDirect3DTexture9
struct EDirect3DTexture {
    DEVICE_TEXTURE
    virtual long __stdcall GetLevelDesc(unsigned int level, ESurfaceDesc *desc); // 0x44
    virtual long __stdcall GetSurfaceLevel(unsigned int level, EDirect3DSurface **surface); // 0x48
    virtual long __stdcall LockRect(unsigned int level, ELockedRect *locked, const void *rect, unsigned long flags); // 0x4c
    virtual long __stdcall UnlockRect(unsigned int level); // 0x50
};

// IDirect3DCubeTexture9
struct EDirect3DCubeTexture {
    DEVICE_TEXTURE
    virtual long __stdcall GetLevelDesc(unsigned int level, ESurfaceDesc *desc); // 0x44
    virtual long __stdcall GetCubeMapSurface(int face, unsigned int level, EDirect3DSurface **surface); // 0x48
    virtual long __stdcall LockRect(int face, unsigned int level, ELockedRect *locked, const void *rect, unsigned long flags); // 0x4c
    virtual long __stdcall UnlockRect(int face, unsigned int level); // 0x50
};

// IDirect3DVolumeTexture9
struct EDirect3DVolumeTexture {
    DEVICE_TEXTURE
    virtual long __stdcall GetLevelDesc(unsigned int level, EVolumeDesc *desc); // 0x44
    DEVICE_VF(18)
    virtual long __stdcall LockBox(unsigned int level, ELockedBox *locked, const void *box, unsigned long flags); // 0x4c
    virtual long __stdcall UnlockBox(unsigned int level); // 0x50
};

// D3DVERTEXELEMENT9
struct EVertexElement {
    unsigned short m_stream, m_offset;
    unsigned char m_type, m_method, m_usage, m_usageIndex;
};

// D3DDISPLAYMODE
struct EDisplayMode {
    unsigned int m_width, m_height, m_refreshRate;
    int m_format;
};

// D3DPRESENT_PARAMETERS
struct EPresentParameters {
    unsigned int m_width;           // 0x00
    unsigned int m_height;          // 0x04
    int m_format;                   // 0x08
    unsigned int m_backBuffers;     // 0x0c
    unsigned int m_samples;         // 0x10
    unsigned long m_sampleQuality;  // 0x14
    int m_swapEffect;               // 0x18
    void *m_window;                 // 0x1c
    int m_windowed;                 // 0x20
    int m_autoDepth;                // 0x24
    int m_depthFormat;              // 0x28
    unsigned long m_flags;          // 0x2c
    unsigned int m_refreshRate;     // 0x30
    unsigned int m_interval;        // 0x34
};

// IDirect3DQuery9
struct EDirect3DQuery {
    DEVICE_UNKNOWN
    DEVICE_VF(3) DEVICE_VF(4) DEVICE_VF(5)
    virtual long __stdcall Issue(unsigned long flags); // 0x18
    virtual long __stdcall GetData(void *data, unsigned long size, unsigned long flags); // 0x1c
};

// IDirect3DPixelShader9
struct EDirect3DPixelShader {
    DEVICE_UNKNOWN
    DEVICE_VF(3)
    virtual long __stdcall GetFunction(void *code, unsigned int *size); // 0x10
};

// ID3DXBuffer
struct EShaderCode {
    DEVICE_UNKNOWN
    virtual void *__stdcall GetData();  // 0x0c
    virtual unsigned long __stdcall GetSize();  // 0x10
};

// D3DXCONSTANTTABLE_DESC
struct EShaderConstantTableInfo {
    const char *m_creator;
    unsigned long m_version;
    unsigned int m_constants;
};

// ID3DXConstantTable
struct EShaderConstantTable {
    DEVICE_UNKNOWN
    DEVICE_VF(3) DEVICE_VF(4)
    virtual long __stdcall GetDesc(EShaderConstantTableInfo *info); // 0x14
    DEVICE_VF(6) DEVICE_VF(7)
    virtual const char *__stdcall GetConstant(const char *parent, unsigned int index); // 0x20
    DEVICE_VF(9) DEVICE_VF(10) DEVICE_VF(11) DEVICE_VF(12) DEVICE_VF(13) DEVICE_VF(14) DEVICE_VF(15)
    DEVICE_VF(16) DEVICE_VF(17) DEVICE_VF(18) DEVICE_VF(19)
    virtual long __stdcall SetVectorArray(void *device, const char *handle, const void *data, unsigned int count); // 0x50
};

struct EQueryEntry {
    EQueryEntry() : m_0(-1), m_query(0), m_next(0) {}
    ~EQueryEntry()                  // 0x0067c1a0
    {
        if (m_query) {
            m_query->Release();
            m_query = 0;
        }
    }
    void *operator new(size_t size) { return _aligned_malloc(size, 16); }
    void operator delete(void *block) { _aligned_free(block); }

    int m_0;                        // 0x00
    EDirect3DQuery *m_query;        // 0x04
    EQueryEntry *m_next;            // 0x08
};

// D3DADAPTER_IDENTIFIER9
struct EAdapterIdentifier {
    char m_driver[512];             // 0x000
    char m_description[512];        // 0x200
    char m_deviceName[32];          // 0x400
    unsigned long m_driverVersion[2];   // 0x420
    unsigned long m_vendor;         // 0x428
    unsigned long m_device;         // 0x42c
    unsigned long m_subsystem;      // 0x430
    unsigned long m_revision;       // 0x434
    unsigned long m_id[4];          // 0x438
    unsigned long m_whqlLevel;      // 0x448
};

// D3DCAPS9
struct EDirect3DCaps {
    unsigned long pad0[0x20 / 4];
    unsigned long m_miscCaps;       // 0x20
    unsigned long m_rasterCaps;     // 0x24
    unsigned long pad28[(0x3c - 0x28) / 4];
    unsigned long m_textureCaps;    // 0x3c
    unsigned long m_textureFilterCaps;  // 0x40
    unsigned long pad44[(0x4c - 0x44) / 4];
    unsigned long m_textureAddressCaps; // 0x4c
    unsigned long pad50[(0x94 - 0x50) / 4];
    unsigned long m_blendStages;    // 0x94
    unsigned long m_textures;       // 0x98
    unsigned long pad9c[(0xc4 - 0x9c) / 4];
    unsigned long m_vertexShaderVersion;    // 0xc4
    unsigned long m_vertexShaderConstants;  // 0xc8
    unsigned long m_pixelShaderVersion;     // 0xcc
    unsigned long padd0[(0xf0 - 0xd0) / 4];
    unsigned long m_targets;        // 0xf0
    unsigned long m_stretchFilterCaps;      // 0xf4
    unsigned long padf8[(0x130 - 0xf8) / 4];
};

struct EDirect3DDevice;

// IDirect3D9
struct EDirect3D {
    DEVICE_UNKNOWN
    DEVICE_VF(3) DEVICE_VF(4)
    virtual long __stdcall GetAdapterIdentifier(unsigned int adapter, unsigned long flags,
        EAdapterIdentifier *identifier); // 0x14
    virtual unsigned int __stdcall GetAdapterModeCount(unsigned int adapter, int format); // 0x18
    virtual long __stdcall EnumAdapterModes(unsigned int adapter, int format, unsigned int index,
        EDisplayMode *mode);        // 0x1c
    virtual long __stdcall GetAdapterDisplayMode(unsigned int adapter, EDisplayMode *mode); // 0x20
    DEVICE_VF(9) DEVICE_VF(10)
    virtual long __stdcall CheckDeviceMultiSampleType(unsigned int adapter, int type, int format, int windowed,
        unsigned int samples, unsigned long *quality); // 0x2c
    DEVICE_VF(12) DEVICE_VF(13)
    virtual long __stdcall GetDeviceCaps(unsigned int adapter, int type, EDirect3DCaps *caps); // 0x38
    DEVICE_VF(15)
    virtual long __stdcall CreateDevice(unsigned int adapter, int type, void *window, unsigned long behavior,
        EPresentParameters *parameters, EDirect3DDevice **device); // 0x40
};

// IDirect3DDevice9
struct EDirect3DDevice {
    DEVICE_VF(0) DEVICE_VF(1) DEVICE_VF(2)
    virtual long __stdcall TestCooperativeLevel(); // 0x0c
    virtual unsigned int __stdcall GetAvailableTextureMem(); // 0x10
    virtual long __stdcall EvictManagedResources(); // 0x14

    DEVICE_VF(6) DEVICE_VF(7) DEVICE_VF(8) DEVICE_VF(9) DEVICE_VF(10) DEVICE_VF(11)
    DEVICE_VF(12) DEVICE_VF(13) DEVICE_VF(14) DEVICE_VF(15)
    virtual long __stdcall Reset(EPresentParameters *parameters); // 0x40
    DEVICE_VF(17)
    virtual long __stdcall GetBackBuffer(unsigned int swapChain, unsigned int index, int type,
        EDirect3DSurface **surface); // 0x48
    DEVICE_VF(19) DEVICE_VF(20)
    virtual void __stdcall SetGammaRamp(unsigned int swapChain, unsigned long flags, const void *ramp); // 0x54
    DEVICE_VF(22)
    virtual long __stdcall CreateTexture(unsigned int width, unsigned int height, unsigned int levels,
        unsigned long usage, unsigned long format, int pool,
        EDirect3DTexture **texture, void **shared); // 0x5c

    virtual long __stdcall CreateVolumeTexture(unsigned int width, unsigned int height, unsigned int depth,
        unsigned int levels, unsigned long usage, unsigned long format, int pool,
        EDirect3DVolumeTexture **texture, void **shared); // 0x60
    virtual long __stdcall CreateCubeTexture(unsigned int size, unsigned int levels, unsigned long usage,
        unsigned long format, int pool,
        EDirect3DCubeTexture **texture, void **shared); // 0x64
    virtual long __stdcall CreateVertexBuffer(unsigned int size, unsigned long usage, unsigned long format,
        int pool, EDirect3DBuffer **buffer, void **shared); // 0x68
    virtual long __stdcall CreateIndexBuffer(unsigned int size, unsigned long usage, int format,
        int pool, EDirect3DBuffer **buffer, void **shared); // 0x6c
    DEVICE_VF(28)
    virtual long __stdcall CreateDepthStencilSurface(unsigned int width, unsigned int height,
        unsigned long format, int sampleType, unsigned long sampleQuality, int discard,
        EDirect3DSurface **surface, void **shared); // 0x74

    DEVICE_VF(30) DEVICE_VF(31) DEVICE_VF(32) DEVICE_VF(33)
    virtual long __stdcall StretchRect(EDirect3DSurface *from, const void *fromRect, EDirect3DSurface *to,
        const void *toRect, int filter); // 0x88
    DEVICE_VF(35)
    DEVICE_VF(36)
    virtual long __stdcall SetRenderTarget(unsigned int index, EDirect3DSurface *surface); // 0x94
    virtual long __stdcall GetRenderTarget(unsigned int index, EDirect3DSurface **surface); // 0x98
    virtual long __stdcall SetDepthStencilSurface(EDirect3DSurface *surface); // 0x9c
    virtual long __stdcall GetDepthStencilSurface(EDirect3DSurface **surface); // 0xa0
    virtual long __stdcall BeginScene(); // 0xa4
    virtual long __stdcall EndScene(); // 0xa8
    virtual long __stdcall Clear(unsigned long count, const void *rects, unsigned long flags,
        unsigned long color, float depth, unsigned long stencil); // 0xac
    DEVICE_VF(44) DEVICE_VF(45) DEVICE_VF(46) DEVICE_VF(47)
    DEVICE_VF(48) DEVICE_VF(49) DEVICE_VF(50) DEVICE_VF(51) DEVICE_VF(52) DEVICE_VF(53)
    DEVICE_VF(54) DEVICE_VF(55) DEVICE_VF(56)
    virtual long __stdcall SetRenderState(unsigned int state, unsigned long value); // 0xe4
    DEVICE_VF(58) DEVICE_VF(59)
    DEVICE_VF(60) DEVICE_VF(61) DEVICE_VF(62) DEVICE_VF(63) DEVICE_VF(64)
    virtual long __stdcall SetTexture(unsigned int stage, void *texture); // 0x104

    DEVICE_VF(66)
    virtual long __stdcall SetTextureStageState(unsigned int stage, unsigned int state, unsigned long value); // 0x10c
    DEVICE_VF(68)
    virtual long __stdcall SetSamplerState(unsigned int sampler, unsigned int state, unsigned long value); // 0x114
    DEVICE_VF(70) DEVICE_VF(71)
    DEVICE_VF(72) DEVICE_VF(73) DEVICE_VF(74) DEVICE_VF(75) DEVICE_VF(76) DEVICE_VF(77)
    DEVICE_VF(78) DEVICE_VF(79) DEVICE_VF(80)
    virtual long __stdcall DrawPrimitive(int type, unsigned int first, unsigned int count); // 0x144
    virtual long __stdcall DrawIndexedPrimitive(int type, int baseVertex, unsigned int minVertex,
        unsigned int vertexCount, unsigned int firstIndex, unsigned int count); // 0x148
    DEVICE_VF(83) DEVICE_VF(84) DEVICE_VF(85)
    virtual long __stdcall CreateVertexDeclaration(const EVertexElement *elements, void **declaration); // 0x158
    virtual long __stdcall SetVertexDeclaration(void *declaration); // 0x15c
    DEVICE_VF(88) DEVICE_VF(89)
    DEVICE_VF(90)
    virtual long __stdcall CreateVertexShader(const void *code, void **shader); // 0x16c
    virtual long __stdcall SetVertexShader(void *shader); // 0x170
    DEVICE_VF(93)
    virtual long __stdcall SetVertexShaderConstantF(unsigned int first, const float *data, unsigned int count); // 0x178
    DEVICE_VF(95)
    DEVICE_VF(96) DEVICE_VF(97) DEVICE_VF(98) DEVICE_VF(99)
    virtual long __stdcall SetStreamSource(unsigned int stream, EDirect3DBuffer *buffer, unsigned int offset,
        unsigned int stride);       // 0x190
    DEVICE_VF(101) DEVICE_VF(102) DEVICE_VF(103)
    virtual long __stdcall SetIndices(EDirect3DBuffer *buffer); // 0x1a0
    DEVICE_VF(105)
    virtual long __stdcall CreatePixelShader(const void *code, EDirect3DPixelShader **shader); // 0x1a8
    virtual long __stdcall SetPixelShader(void *shader); // 0x1ac
    DEVICE_VF(108)
    virtual long __stdcall SetPixelShaderConstantF(unsigned int first, const float *data, unsigned int count); // 0x1b4
    DEVICE_VF(110) DEVICE_VF(111) DEVICE_VF(112) DEVICE_VF(113) DEVICE_VF(114) DEVICE_VF(115) DEVICE_VF(116)
    DEVICE_VF(117)
    virtual long __stdcall CreateQuery(int type, EDirect3DQuery **query); // 0x1d8
};
#undef DEVICE_VF

struct EDeviceOwner {
    EDirect3D *m_direct3D;          // 0x00
    EDirect3DDevice *m_device;      // 0x04
    char pad8[0x138 - 8];
    EDisplayMode m_desktopMode;     // 0x138
    EPresentParameters m_present;   // 0x148
    EDirect3DSurface *m_screenSurface;  // 0x180, while something else is drawn on
    EDirect3DSurface *m_secondSurface;  // 0x184, always 0
    EDirect3DSurface *m_depthSurface;   // 0x188
};

#endif
