// The settings that the renderer gives to the graphics card. Names are provisional.
#ifndef DRAW_STATE_H
#define DRAW_STATE_H

// Of one of the four textures.
struct ETextureState {
    enum EWrap { REPEAT = 1, MIRROR = 2, CLAMP = 3, BORDER = 4 };

    ETextureState();
    ~ETextureState() {}

    bool m_isSet;                   // 0x00, false: the card's settings are not known
    void *m_texture;                // 0x04
    int m_colorOp;                  // 0x08
    int m_colorArg1, m_colorArg2;   // 0x0c
    int m_alphaOp;                  // 0x14
    int m_alphaArg1, m_alphaArg2;   // 0x18
    int m_wrap;                     // 0x20
    int m_filter;                   // 0x24
    int m_mipFilter;                // 0x28
    int m_maxAnisotropy;            // 0x2c
    float m_mipBias;                // 0x30
    int m_borderColor;              // 0x34
    bool m_38, m_39;                // 0x38, not used on this platform, like the next one
    int m_3c;                       // 0x3c
    bool m_projected;               // 0x40
};

// Of everything else.
struct ERenderState {
    enum EBlendMode {
        BLEND_DEPTH_ONLY = 1,       // writes no color
        BLEND_NONE = 2,
        BLEND_ALPHA = 3,
        BLEND_ADD = 4,
        BLEND_ADD_ALPHA = 5,
        BLEND_ADD_DEST_ALPHA = 6,
        BLEND_SUBTRACT = 7,
        BLEND_MULTIPLY = 8,
        BLEND_MULTIPLY_ADD = 9,
        BLEND_MULTIPLY_2X = 10,
        BLEND_ALPHA_ONLY = 11       // writes only the alpha
    };
    enum EStencilMode {
        STENCIL_OFF = 1,
        STENCIL_WRITE = 2,
        STENCIL_EQUAL = 3,
        STENCIL_NOT_EQUAL = 4,
        STENCIL_WRITE_BITS = 5,
        STENCIL_CLEAR_BITS = 6,
        STENCIL_BITS_EQUAL = 7,
        STENCIL_BITS_NOT_EQUAL = 8
    };

    void SetDefaults();
    void convertBlendModeToSubStates();        // 0x0067fb80, sets the fields from 0x54
    void convertStencilModeToSubStates();      // 0x0067fe10, sets the fields from 0x68

    bool m_isSet;                   // 0x00, false: the card's settings are not known
    int m_blendMode;                // 0x04
    int m_stencilMode;              // 0x08
    unsigned char m_stencilValue;   // 0x0c
    int m_shadeMode;                // 0x10
    int m_fillMode;                 // 0x14
    int m_cullMode;                 // 0x18
    bool m_depthTest, m_depthWrite; // 0x1c
    int m_depthCompare;             // 0x20
    unsigned char m_depthBias;      // 0x24
    bool m_alphaTest;               // 0x25
    int m_alphaCompare;             // 0x28
    unsigned char m_alphaReference; // 0x2c
    bool m_pointSprites;            // 0x2d
    float m_pointSize, m_minPointSize;  // 0x30
    float m_pointScaleA, m_pointScaleB, m_pointScaleC;  // 0x38
    bool m_specular, m_fog;         // 0x44
    int m_fogColor;                 // 0x48
    float m_4c;                     // 0x4c
    bool m_halfSize;                // 0x50, the target is drawn at half its size

    int m_colorWrite;               // 0x54
    bool m_blend;                   // 0x58
    int m_blendOp;                  // 0x5c
    int m_sourceBlend, m_destBlend; // 0x60

    bool m_stencil;                 // 0x68
    int m_stencilCompare;           // 0x6c
    int m_stencilPass, m_stencilFail, m_stencilDepthFail;   // 0x70
    unsigned char m_stencilReference, m_stencilMask, m_stencilWriteMask;    // 0x7c
};

#endif
