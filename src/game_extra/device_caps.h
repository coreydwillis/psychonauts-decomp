// What the graphics card can do. A part of ERenderer. Names are provisional.
#ifndef DEVICE_CAPS_H
#define DEVICE_CAPS_H

struct EDeviceCaps {
    EDeviceCaps();                  // 0x0067d310
    ~EDeviceCaps();                 // 0x0067d330
    void Read(void *direct3D, unsigned int adapter, int type);  // 0x0067d370
    void ReadDevice(void *device);  // 0x0067d6e0

    char pad0[0x1];
    bool m_pixelShadersSupported;   // 0x01
    char pad2[0xc - 0x2];
    unsigned int m_adapter;         // 0x0c
    char *m_description;            // 0x10
    char *m_driver;                 // 0x14
    unsigned int m_vendor;          // 0x18
    unsigned int m_device;          // 0x1c
    unsigned int m_subsystem;       // 0x20
    unsigned int m_revision;        // 0x24
    unsigned int m_vertexShaderConstants;   // 0x28
    bool m_softwareVertexShaders;   // 0x2c
    unsigned int m_pixelShaderVersion;      // 0x30
    unsigned int m_vertexShaderVersion;     // 0x34
    unsigned int m_targets;         // 0x38
    unsigned int m_blendStages;     // 0x3c
    unsigned int m_textures;        // 0x40
    bool m_projectedSupported;      // 0x44
    bool m_occlusionSupported;      // 0x45
    bool m_borderSupported;         // 0x46
    bool m_scissorSupported;        // 0x47
    bool m_pixelShaders2Supported;  // 0x48
    bool m_cubeLevelsSupported;     // 0x49, cube maps may have smaller levels
    bool m_anisotropicMinSupported; // 0x4a
    bool m_anisotropicMagSupported; // 0x4b
    bool m_fogSupported;            // 0x4c
    bool m_filterCopies;            // 0x4d, copies of the screen may be made with a filter
    unsigned int m_fullscreenSamples;       // 0x50, 0: no smooth edges
    unsigned int m_windowedSamples;         // 0x54
};

#endif
