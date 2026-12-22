// Direct3D 9 render state setters of the renderer, and the engine's blend and
// compare modes translated to Direct3D's. Names are provisional.
#include "engine.h"
#include "direct3d.h"

// Engine modes to Direct3D's. Unknown modes give 0.
unsigned long TranslateBlendOp(int op) // 0x00688e80
{
    switch (op) {
    case 1: return 1;               // D3DBLENDOP_ADD
    case 2: return 3;               // D3DBLENDOP_REVSUBTRACT
    default: return 0;
    }
}

unsigned long TranslateBlend(int blend) // 0x00688eb0
{
    switch (blend) {
    case 1: return 2;               // D3DBLEND_ONE
    case 2: return 1;               // D3DBLEND_ZERO
    case 3: return 3;               // D3DBLEND_SRCCOLOR
    case 4: return 9;               // D3DBLEND_DESTCOLOR
    case 5: return 5;               // D3DBLEND_SRCALPHA
    case 6: return 7;               // D3DBLEND_DESTALPHA
    case 7: return 6;               // D3DBLEND_INVSRCALPHA
    case 8: return 8;               // D3DBLEND_INVDESTALPHA
    default: return 0;
    }
}

unsigned long TranslateCompare(int compare) // 0x00688f40
{
    switch (compare) {
    case 1: return 1;               // D3DCMP_NEVER
    case 2: return 2;               // D3DCMP_LESS
    case 3: return 3;               // D3DCMP_EQUAL
    case 4: return 4;               // D3DCMP_LESSEQUAL
    case 5: return 5;               // D3DCMP_GREATER
    case 6: return 6;               // D3DCMP_NOTEQUAL
    case 7: return 7;               // D3DCMP_GREATEREQUAL
    case 8: return 8;               // D3DCMP_ALWAYS
    default: return 0;
    }
}

unsigned long TranslateStencilOp(int op) // 0x00688fd0
{
    switch (op) {
    case 1: return 1;               // D3DSTENCILOP_KEEP
    case 2: return 2;               // D3DSTENCILOP_ZERO
    case 3: return 3;               // D3DSTENCILOP_REPLACE
    case 4: return 4;               // D3DSTENCILOP_INCRSAT
    case 5: return 5;               // D3DSTENCILOP_DECRSAT
    case 6: return 6;               // D3DSTENCILOP_INVERT
    case 7: return 7;               // D3DSTENCILOP_INCR
    case 8: return 8;               // D3DSTENCILOP_DECR
    default: return 0;
    }
}

struct EDisplay {
    char pad0[4];
    EDirect3DDevice *m_device;      // 0x04
};

class ERenderStates {
public:
    void SetDepthCompare(int compare);
    void SetAlphaCompare(int compare);
    void SetBlendOp(int op);
    void SetSourceBlend(int blend);
    void SetDestBlend(int blend);
    void SetStencilCompare(int compare);
    void SetStencilPass(int op);
    void SetStencilFail(int op);
    void SetStencilDepthFail(int op);

    char pad0[0x24];
    EDisplay *m_display;            // 0x24
    char pad28[0x350 - 0x28];
    int m_depthCompare;             // 0x350
    char pad354[0x358 - 0x354];
    int m_alphaCompare;             // 0x358
    char pad35c[0x38c - 0x35c];
    int m_blendOp;                  // 0x38c
    int m_sourceBlend;              // 0x390
    int m_destBlend;                // 0x394
    char pad398[0x39c - 0x398];
    int m_stencilCompare;           // 0x39c
    int m_stencilPass;              // 0x3a0
    int m_stencilFail;              // 0x3a4
    int m_stencilDepthFail;         // 0x3a8
};

void ERenderStates::SetDepthCompare(int compare) // 0x00680740
{
    m_display->m_device->SetRenderState(0x17, TranslateCompare(compare)); // D3DRS_ZFUNC
    m_depthCompare = compare;
}

void ERenderStates::SetAlphaCompare(int compare) // 0x00680830
{
    m_display->m_device->SetRenderState(0x19, TranslateCompare(compare)); // D3DRS_ALPHAFUNC
    m_alphaCompare = compare;
}

void ERenderStates::SetBlendOp(int op) // 0x00680c50
{
    m_display->m_device->SetRenderState(0xab, TranslateBlendOp(op)); // D3DRS_BLENDOP
    m_blendOp = op;
}

void ERenderStates::SetSourceBlend(int blend) // 0x00680ca0
{
    m_display->m_device->SetRenderState(0x13, TranslateBlend(blend)); // D3DRS_SRCBLEND
    m_sourceBlend = blend;
}

void ERenderStates::SetDestBlend(int blend) // 0x00680cf0
{
    m_display->m_device->SetRenderState(0x14, TranslateBlend(blend)); // D3DRS_DESTBLEND
    m_destBlend = blend;
}

void ERenderStates::SetStencilCompare(int compare) // 0x00680d80
{
    m_display->m_device->SetRenderState(0x38, TranslateCompare(compare)); // D3DRS_STENCILFUNC
    m_stencilCompare = compare;
}

void ERenderStates::SetStencilPass(int op) // 0x00680dd0
{
    m_display->m_device->SetRenderState(0x37, TranslateStencilOp(op)); // D3DRS_STENCILPASS
    m_stencilPass = op;
}

void ERenderStates::SetStencilFail(int op) // 0x00680e20
{
    m_display->m_device->SetRenderState(0x35, TranslateStencilOp(op)); // D3DRS_STENCILFAIL
    m_stencilFail = op;
}

void ERenderStates::SetStencilDepthFail(int op) // 0x00680e70
{
    m_display->m_device->SetRenderState(0x36, TranslateStencilOp(op)); // D3DRS_STENCILZFAIL
    m_stencilDepthFail = op;
}
