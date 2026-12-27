// What the files of the renderer share. Names are provisional.
#ifndef RENDER_STATE_H
#define RENDER_STATE_H

#include "win32.h"

struct ERenderer;
struct ESurfaceDesc;
struct EVolumeDesc;

extern ERenderer *g_renderer;               // 0x007914a8
extern CRITICAL_SECTION g_rendererLock;     // 0x00791490

void ReportDirect3DError(long result);      // 0x00688e70

class ERendererLock {
public:
    ERendererLock() { EnterCriticalSection(&g_rendererLock); }
    ~ERendererLock() { LeaveCriticalSection(&g_rendererLock); }
};

inline unsigned int RoundUp(unsigned int size, unsigned int unit)
{
    return (size & (unit - 1)) ? size / unit * unit + unit : size;
}

unsigned long TranslateFormat(int format);  // 0x00689060
unsigned long TranslateFormat2(int format); // 0x00689130
int TextureFormatBytesPerPixel(int format);           // 0x00686e30
bool IsCompressedFormat(int format);        // 0x00686e90

void GetTextureDesc(void *texture, unsigned int level, ESurfaceDesc *desc);             // 0x00689490
void GetCubeTextureDesc(void *texture, unsigned int level, int face, ESurfaceDesc *desc);   // 0x006894c0
void GetVolumeTextureDesc(void *texture, unsigned int level, EVolumeDesc *desc);        // 0x00689520
void GetSurfaceDesc(void *surface, ESurfaceDesc *desc);                                 // 0x00689550

#endif
