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

// IDirect3DSurface9
struct EDirect3DSurface {
    virtual long __stdcall QueryInterface(const void *iid, void **out);
    virtual unsigned long __stdcall AddRef();
    virtual unsigned long __stdcall Release();
};

#define DEVICE_VF(n) virtual long __stdcall Vf##n();
// IDirect3DTexture9
struct EDirect3DTexture {
    virtual long __stdcall QueryInterface(const void *iid, void **out);
    virtual unsigned long __stdcall AddRef();
    virtual unsigned long __stdcall Release();
    DEVICE_VF(3) DEVICE_VF(4) DEVICE_VF(5) DEVICE_VF(6) DEVICE_VF(7) DEVICE_VF(8) DEVICE_VF(9) DEVICE_VF(10)
    DEVICE_VF(11) DEVICE_VF(12) DEVICE_VF(13) DEVICE_VF(14) DEVICE_VF(15) DEVICE_VF(16) DEVICE_VF(17)
    virtual long __stdcall GetSurfaceLevel(unsigned int level, EDirect3DSurface **surface); // 0x48
};

// IDirect3DDevice9
struct EDirect3DDevice {
    DEVICE_VF(0) DEVICE_VF(1) DEVICE_VF(2) DEVICE_VF(3) DEVICE_VF(4) DEVICE_VF(5)
    DEVICE_VF(6) DEVICE_VF(7) DEVICE_VF(8) DEVICE_VF(9) DEVICE_VF(10) DEVICE_VF(11)
    DEVICE_VF(12) DEVICE_VF(13) DEVICE_VF(14) DEVICE_VF(15) DEVICE_VF(16) DEVICE_VF(17)

    virtual long __stdcall GetBackBuffer(unsigned int swapChain, unsigned int index, int type,
        EDirect3DSurface **surface); // 0x48
    DEVICE_VF(19) DEVICE_VF(20) DEVICE_VF(21) DEVICE_VF(22) DEVICE_VF(23)
    DEVICE_VF(24) DEVICE_VF(25)
    virtual long __stdcall CreateVertexBuffer(unsigned int size, unsigned long usage, unsigned long format,
        int pool, EDirect3DBuffer **buffer, void **shared); // 0x68
    virtual long __stdcall CreateIndexBuffer(unsigned int size, unsigned long usage, int format,
        int pool, EDirect3DBuffer **buffer, void **shared); // 0x6c
    DEVICE_VF(28) DEVICE_VF(29)
    DEVICE_VF(30) DEVICE_VF(31) DEVICE_VF(32) DEVICE_VF(33)
    virtual long __stdcall StretchRect(EDirect3DSurface *from, const void *fromRect, EDirect3DSurface *to,
        const void *toRect, int filter); // 0x88
    DEVICE_VF(35)
    DEVICE_VF(36) DEVICE_VF(37) DEVICE_VF(38) DEVICE_VF(39) DEVICE_VF(40) DEVICE_VF(41)
    DEVICE_VF(42) DEVICE_VF(43) DEVICE_VF(44) DEVICE_VF(45) DEVICE_VF(46) DEVICE_VF(47)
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
    DEVICE_VF(83) DEVICE_VF(84) DEVICE_VF(85) DEVICE_VF(86)
    virtual long __stdcall SetVertexDeclaration(void *declaration); // 0x15c
    DEVICE_VF(88) DEVICE_VF(89)
    DEVICE_VF(90) DEVICE_VF(91)
    virtual long __stdcall SetVertexShader(void *shader); // 0x170
    DEVICE_VF(93)
    virtual long __stdcall SetVertexShaderConstantF(unsigned int first, const float *data, unsigned int count); // 0x178
    DEVICE_VF(95)
    DEVICE_VF(96) DEVICE_VF(97) DEVICE_VF(98) DEVICE_VF(99)
    virtual long __stdcall SetStreamSource(unsigned int stream, EDirect3DBuffer *buffer, unsigned int offset,
        unsigned int stride);       // 0x190
    DEVICE_VF(101) DEVICE_VF(102) DEVICE_VF(103)
    virtual long __stdcall SetIndices(EDirect3DBuffer *buffer); // 0x1a0
    DEVICE_VF(105) DEVICE_VF(106)
    virtual long __stdcall SetPixelShader(void *shader); // 0x1ac
    DEVICE_VF(108)
    virtual long __stdcall SetPixelShaderConstantF(unsigned int first, const float *data, unsigned int count); // 0x1b4
};
#undef DEVICE_VF

struct EDeviceOwner {
    int m_0;                        // 0x00
    EDirect3DDevice *m_device;      // 0x04
};

#endif
