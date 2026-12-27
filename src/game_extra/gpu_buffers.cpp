// Vertex and index buffers of the renderer (Direct3D 9). Vertices are handed out as
// ranges of a buffer. Names are provisional; member offsets come from the original code.
#include "win32.h"
#include "engine.h"
#include "classes.h"
#include "direct3d.h"
#include "pool_elements.h"
#include "render_state.h"

enum {
    BUFFER_SHARED = 1,              // holds the ranges of several owners
    BUFFER_DYNAMIC = 2,
    BUFFER_POINTS = 4,
    BUFFER_APPEND = 8,              // locks do not overwrite data in use
    BUFFER_CATEGORY = 0xff0000,     // for the memory statistics
    SHARED_BUFFER_SIZE = 0x2000,
    MAX_STREAMS = 8
};

enum { LOCK_READ_ONLY = 1 };

extern const int g_vertexSizes[22];         // 0x0071c970
extern const int g_vertexStrides[22];       // 0x0071c9c8
extern const unsigned long g_vertexFormats[22]; // 0x0071ca20, D3DFVF flags

int TranslatePrimitive(int type);

inline int GetVertexSize(int format) { return g_vertexSizes[format]; }
inline int GetVertexStride(int format) { return g_vertexStrides[format]; }
inline int EVertexBuffer::GetVertexSize() const { return ::GetVertexSize(m_format); }
inline int EVertexBuffer::GetVertexStride() const { return ::GetVertexStride(m_format); }

// Timing is compiled out.
inline float StopTimer() { return 0.0f; }

// The points of a texture are stored as they are used.
void ERenderer::ConvertToCard(void *texture, unsigned int level, int face) // 0x0067a9e0
{
}

void ERenderer::ConvertFromCard(void *texture, unsigned int level, int face) // 0x0067a9f0
{
}

// Binds the vertex streams, or none.
void ERenderer::SetStreams(EVertexBuffer **buffers, unsigned int *firsts, int count) // 0x0067adb0
{
    long hr;
    if (count == 0) {
        hr = m_owner->m_device->SetStreamSource(0, 0, 0, 0);
        if (hr < 0)
            ReportDirect3DError(hr);
    } else {
        for (int i = 0; i < count; i++) {
            EVertexBuffer *vB = buffers[i];
            int size = vB->GetVertexSize();
            int nStride = vB->GetVertexStride();
            unsigned int nFirst = firsts[i];
            hr = m_owner->m_device->SetStreamSource(i, vB->m_buffer, nFirst * size, nStride);
            if (hr < 0)
                ReportDirect3DError(hr);
        }
    }
}

unsigned int ERenderer::CreateIndexBuffer(unsigned int count, unsigned int flags) // 0x00682d70
{
    unsigned int uSize = count * 2;
    unsigned long dwUsage = 8;        // D3DUSAGE_WRITEONLY
    int d3dPool = 1;                   // D3DPOOL_MANAGED
    EDirect3DBuffer *pD3DBuffer = 0;
    long hr = m_owner->m_device->CreateIndexBuffer(uSize, dwUsage, 101, d3dPool, &pD3DBuffer, 0); // D3DFMT_INDEX16
    if (hr < 0) {
        ReportDirect3DError(hr);
        return 0;
    }
    m_indexCount += count;
    m_indexBytes += uSize;
    unsigned int dataId = m_indexBuffers->ElementNew();
    EIndexBuffer *pkIB = m_indexBuffers->ElementGet(dataId);
    pkIB->m_count = count;
    pkIB->m_buffer = pD3DBuffer;
    return pkIB->m_dataId;
}

void *ERenderer::LockIndexBuffer(unsigned int id, unsigned int count, unsigned int first, unsigned int flags) // 0x00682e40
{
    EIndexBuffer *indexBuffer = m_indexBuffers->ElementGet(id);
    return indexBuffer->Lock(count, first, flags);
}

void ERenderer::UnlockIndexBuffer(unsigned int id) // 0x00682e80
{
    EIndexBuffer *indexBuffer = m_indexBuffers->ElementGet(id);
    indexBuffer->Unlock();
}

unsigned int ERenderer::GetIndexBufferCount(unsigned int id) // 0x00682eb0
{
    EIndexBuffer *indexBuffer = m_indexBuffers->ElementGet(id);
    return indexBuffer->m_count;
}

void ERenderer::DeleteIndexBuffer(unsigned int id) // 0x00682ee0
{
    ERendererLock deviceLock;
    EIndexBuffer *pIB = m_indexBuffers->ElementGet(id);
    m_indexCount -= pIB->m_count;
    m_indexBytes -= pIB->m_count * 2;
    EDirect3DBuffer *d3dBuffer = pIB->m_buffer;
    if (d3dBuffer) {
        d3dBuffer->Release();
        d3dBuffer = 0;
    }
    m_indexBuffers->ElementDelete(pIB);
}

// Sharing a buffer between owners is switched off: the flag is cleared first.
unsigned int ERenderer::CreateVertexBuffer(int format, unsigned int count, unsigned int flags, const char *name) // 0x00682f90
{
    ERendererLock renderLock;
    int k;
    EVertexBuffer *checkVertexBuffer;
    EVertexBuffer *pkBuffer = 0;
    flags &= ~BUFFER_SHARED;
    if (flags & BUFFER_SHARED) {
        k = 0;
        for (checkVertexBuffer = &m_vertexBuffers->m_data[k]; k <= m_vertexBuffers->m_lastIndex; k++, checkVertexBuffer++) {
            if (!m_vertexBuffers->ElementIsUsed(checkVertexBuffer) || checkVertexBuffer->m_flags != flags || checkVertexBuffer->m_format != format
                || checkVertexBuffer->m_used + count > checkVertexBuffer->m_capacity)
                continue;
            pkBuffer = checkVertexBuffer;
            break;
        }
    }
    unsigned int uBufferCount;
    if (flags & BUFFER_SHARED)
        uBufferCount = count > SHARED_BUFFER_SIZE ? count : SHARED_BUFFER_SIZE;
    else
        uBufferCount = count;
    unsigned int nBufferHandle = CreateVertexPool(format, uBufferCount, flags);
    if (!nBufferHandle)
        return 0;
    pkBuffer = m_vertexBuffers->ElementGet(nBufferHandle);
    unsigned int hId = m_ranges->ElementNew();
    EVertexRange *verts = m_ranges->ElementGet(hId);
    verts->m_format = format;
    verts->m_flags = flags;
    verts->m_count = count;
    if (pkBuffer) {
        verts->m_bufferId = pkBuffer->m_dataId;
        verts->m_first = pkBuffer->m_used;
        pkBuffer->m_users++;
        pkBuffer->m_used += count;
        m_vertexCount += count;
    }
    return verts->m_dataId;
}

void *ERenderer::LockVertexBuffer(unsigned int id, unsigned int count, unsigned int first, unsigned int flags) // 0x00683160
{
    EVertexRange *range = m_ranges->ElementGet(id);
    return range->Lock(count, first, flags);
}

void ERenderer::UnlockVertexBuffer(unsigned int id) // 0x006831a0
{
    EVertexRange *range = m_ranges->ElementGet(id);
    range->Unlock();
}

unsigned int ERenderer::GetVertexBufferCount(unsigned int id) // 0x006831d0
{
    EVertexRange *range = m_ranges->ElementGet(id);
    return range->m_count;
}

unsigned int ERenderer::GetVertexBufferFlags(unsigned int id) // 0x00683200
{
    EVertexRange *range = m_ranges->ElementGet(id);
    return range->m_flags;
}

void ERenderer::DrawUnindexedVertexBuffer(unsigned int id, int type, unsigned int count, unsigned int first) // 0x00683230
{
    DrawUnindexedVertexBuffers(type, 1, &id, count, first);
}

void ERenderer::DrawIndexedVertexBuffer(unsigned int id, unsigned int indexBuffer, int type, unsigned int count, // 0x00683260
    unsigned int first)
{
    DrawIndexedVertexBuffers(type, 1, &id, indexBuffer, count, first);
}

void ERenderer::DrawUnindexedVertexBuffers(int type, int streams, unsigned int *ids, unsigned int count, unsigned int first) // 0x00683290
{
    static unsigned int s_firsts[MAX_STREAMS];      // 0x0079156c
    static EVertexBuffer *s_buffers[MAX_STREAMS];   // 0x0079158c
    for (int i = 0; i < streams; i++) {
        EVertexRange *range = m_ranges->ElementGet(ids[i]);
        s_buffers[i] = m_vertexBuffers->ElementGet(range->m_bufferId);
        s_firsts[i] = range->m_first + first;
    }
    DrawVertexPools(type, streams, s_buffers, count, s_firsts, 0, 0, 0);
}

void ERenderer::DrawIndexedVertexBuffers(int type, int streams, unsigned int *ids, unsigned int indexBufferId, // 0x00683330
    unsigned int count, unsigned int first)
{
    static unsigned int s_firsts[MAX_STREAMS];      // 0x007915ac
    static EVertexBuffer *s_buffers[MAX_STREAMS];   // 0x007915cc
    for (int i = 0; i < streams; i++) {
        EVertexRange *range = m_ranges->ElementGet(ids[i]);
        s_buffers[i] = m_vertexBuffers->ElementGet(range->m_bufferId);
        s_firsts[i] = range->m_first;
    }
    EIndexBuffer *indexBuffer = m_indexBuffers->ElementGet(indexBufferId);
    DrawVertexPools(type, streams, s_buffers, 0, s_firsts, indexBuffer, count, first);
}

void ERenderer::DeleteVertexBuffer(unsigned int id) // 0x006833e0
{
    ERendererLock deviceLock;
    EVertexRange *range = m_ranges->ElementGet(id);
    SetStreams(0, 0, 0);
    if (range->m_bufferId) {
        EVertexBuffer *buffer = m_vertexBuffers->ElementGet(range->m_bufferId);
        buffer->m_users--;
        if (buffer->m_users) {
            buffer->m_hasHoles = true;
        } else if (buffer->m_flags & BUFFER_SHARED) {
            buffer->m_used = 0;
            buffer->m_hasHoles = false;
        } else {
            buffer->Free();
        }
        m_vertexCount -= range->m_count;
    }
    g_renderer->m_ranges->ElementDelete(range);
}

unsigned int ERenderer::CreateVertexPool(int format, unsigned int count, unsigned int flags) // 0x006834b0
{
    ERendererLock deviceLock;
    unsigned int uiBytes = count * GetVertexSize(format);
    unsigned int uBlockSize = RoundUp(uiBytes, 0x1000);
    unsigned long dwFVF = g_vertexFormats[format];
    int uPoolType = 1;                   // D3DPOOL_MANAGED
    unsigned long uUsage = 0;
    if (flags & BUFFER_POINTS)
        uUsage |= 0x40;              // D3DUSAGE_POINTS
    if (flags & BUFFER_DYNAMIC) {
        uPoolType = 0;                   // D3DPOOL_DEFAULT
        uUsage |= 0x208;             // D3DUSAGE_DYNAMIC | D3DUSAGE_WRITEONLY
    }
    EDirect3DBuffer *pkBuffer = 0;
    long ret = m_owner->m_device->CreateVertexBuffer(uiBytes, uUsage, dwFVF, uPoolType, &pkBuffer, 0);
    if (ret < 0) {
        ReportDirect3DError(ret);
        return 0;
    }
    int category = 0;
    if (flags & BUFFER_CATEGORY)
        category = (flags & BUFFER_CATEGORY) >> 16;
    m_vertexBytes[category] += uiBytes;
    m_vertexCapacity += count;
    m_wastedBytes += uBlockSize - uiBytes;
    unsigned int newId = m_vertexBuffers->ElementNew();
    EVertexBuffer *vB = m_vertexBuffers->ElementGet(newId);
    vB->m_format = format;
    vB->m_flags = flags;
    vB->m_capacity = count;
    vB->m_buffer = pkBuffer;
    return vB->m_dataId;
}

// Draws with the index buffer if there is one. The first index is not used (OB-007).
void ERenderer::DrawVertexPools(int type, int streams, EVertexBuffer **buffers, unsigned int vertexCount, // 0x00683680
    unsigned int *firsts, EIndexBuffer *indexBuffer, unsigned int indexCount, unsigned int firstIndex)
{
    setDefaultShaderConstants();
    int primitive = TranslatePrimitive(type);
    unsigned int dwPrims = GetPrimitiveCount(type, indexBuffer ? indexCount : vertexCount);
    SetStreams(buffers, firsts, streams);
    if (!m_vertexShader)
        return;
    EPoolElement0x18_67d140 *shader = m_vertexShaders->ElementGet(m_vertexShader);
    long hr = m_owner->m_device->SetVertexDeclaration(shader->m_declaration);
    if (hr < 0)
        ReportDirect3DError(hr);
    if (indexBuffer) {
        hr = m_owner->m_device->SetIndices(indexBuffer->m_buffer);
        if (hr < 0)
            ReportDirect3DError(hr);
        hr = m_owner->m_device->DrawIndexedPrimitive(primitive, firsts[0], 0, buffers[0]->m_capacity - firsts[0], 0, dwPrims);
        if (hr < 0)
            ReportDirect3DError(hr);
    } else {
        hr = m_owner->m_device->DrawPrimitive(primitive, 0, dwPrims);
        if (hr < 0)
            ReportDirect3DError(hr);
    }
    m_drawTime += StopTimer();
    m_drawCalls++;
}

void ERenderer::ReleaseUnusedVertexPools() // 0x00683840
{
    int i = 0;
    EVertexBuffer *buffer;
    for (buffer = &m_vertexBuffers->m_data[i]; i <= m_vertexBuffers->m_lastIndex; i++, buffer++) {
        if (!m_vertexBuffers->ElementIsUsed(buffer))
            continue;
        if (buffer->m_flags & (BUFFER_DYNAMIC | BUFFER_APPEND))
            continue;
        if (!buffer->m_used)
            buffer->Free();
    }
}

unsigned int ERenderer::GetPrimitiveCount(int type, unsigned int vertices) // 0x006838c0
{
    switch (type) {
    case 0: return vertices;            // points
    case 1: return vertices / 2;        // lines
    case 2: return vertices - 1;        // line strip
    case 3: return vertices / 3;        // triangles
    case 4: return vertices - 2;        // triangle strip
    case 5: return vertices - 2;        // triangle fan
    case 6: return vertices / 4;        // quads
    case 7: return vertices / 2 - 1;    // quad strip
    }
    return 0;
}

void *EVertexRange::Lock(unsigned int count, unsigned int first, unsigned int flags) // 0x00683950
{
    if (!count)
        count = m_count;
    EVertexBuffer *buffer = g_renderer->m_vertexBuffers->ElementGet(m_bufferId);
    return buffer->Lock(count, m_first + first, flags);
}

void EVertexRange::Unlock() // 0x006839a0
{
    EVertexBuffer *buffer = g_renderer->m_vertexBuffers->ElementGet(m_bufferId);
    buffer->Unlock();
}

// OB-005: a failed lock still counts, and returns an uninitialized pointer. See docs/original-bugs.md.
void *EIndexBuffer::Lock(unsigned int count, unsigned int first, unsigned int flags) // 0x006839f0
{
    ERendererLock deviceLock;
    if (!count)
        count = m_count;
    EDirect3DBuffer *d3dBuffer = m_buffer;
    unsigned int iStart = first * 2;
    unsigned int numBytes = count * 2;
    unsigned long iD3dFlags = 0;
    if (flags & LOCK_READ_ONLY)
        iD3dFlags |= 0x10;          // D3DLOCK_READONLY
    void *pData;
    long hr = d3dBuffer->Lock(iStart, numBytes, &pData, iD3dFlags);
    if (hr < 0)
        ReportDirect3DError(hr);
    m_locks++;
    return pData;
}

void EIndexBuffer::Unlock() // 0x00683aa0
{
    ERendererLock deviceLock;
    EDirect3DBuffer *d3dBuffer = m_buffer;
    long hr = d3dBuffer->Unlock();
    if (hr < 0)
        ReportDirect3DError(hr);
    m_locks--;
}

void *EVertexBuffer::Lock(unsigned int count, unsigned int first, unsigned int flags) // 0x00683b00
{
    ERendererLock deviceLock;
    EDirect3DBuffer *d3dBuffer = m_buffer;
    unsigned int iStart = first * ::GetVertexSize(m_format);
    unsigned int numBytes = count * ::GetVertexSize(m_format);
    unsigned long iD3dFlags = 0;
    if (flags & LOCK_READ_ONLY)
        iD3dFlags |= 0x10;          // D3DLOCK_READONLY
    if (m_flags & BUFFER_APPEND)
        iD3dFlags |= 0x1000;        // D3DLOCK_NOOVERWRITE
    if ((m_flags & BUFFER_DYNAMIC) && !(flags & LOCK_READ_ONLY))
        iD3dFlags |= 0x2000;        // D3DLOCK_DISCARD
    void *pData;
    long hr = d3dBuffer->Lock(iStart, numBytes, &pData, iD3dFlags);
    if (hr < 0) {
        ReportDirect3DError(hr);
        return 0;
    }
    m_locks++;
    g_renderer->m_lockTime += StopTimer();
    return pData;
}

void EVertexBuffer::Unlock() // 0x00683c30
{
    ERendererLock deviceLock;
    EDirect3DBuffer *d3dBuffer = m_buffer;
    long hr = d3dBuffer->Unlock();
    if (hr < 0)
        ReportDirect3DError(hr);
    m_locks--;
}

void EVertexBuffer::Free() // 0x00683c90
{
    ERendererLock deviceLock;
    unsigned int uSize = m_capacity * ::GetVertexSize(m_format);
    unsigned int nPagedSize = RoundUp(uSize, 0x1000);
    int category = (m_flags & BUFFER_CATEGORY) >> 16;
    g_renderer->m_vertexBytes[category] -= uSize;
    g_renderer->m_vertexCapacity -= m_capacity;
    g_renderer->m_wastedBytes -= nPagedSize - uSize;
    g_renderer->m_vertexBuffers->ElementDelete(this);
    EDirect3DBuffer *d3dBuffer = m_buffer;
    if (d3dBuffer) {
        d3dBuffer->Release();
        d3dBuffer = 0;
    }
}

// Dynamic buffers do not survive a lost device.
void EVertexBuffer::OnDeviceLost() // 0x00683da0
{
    if (!(m_flags & BUFFER_DYNAMIC))
        return;
    m_buffer->Release();
    m_buffer = 0;
}

// Ignores the CreateVertexBuffer result on device reset (OB-008).
void EVertexBuffer::OnDeviceReset() // 0x00683de0
{
    if (!(m_flags & BUFFER_DYNAMIC))
        return;
    long hr = g_renderer->m_owner->m_device->CreateVertexBuffer(m_capacity * ::GetVertexSize(m_format), 0x208,
        g_vertexFormats[m_format], 0, &m_buffer, 0);
}

int TranslatePrimitive(int type) // 0x00689420
{
    switch (type) {
    case 0: return 1;               // D3DPT_POINTLIST
    case 1: return 2;               // D3DPT_LINELIST
    case 2: return 3;               // D3DPT_LINESTRIP
    case 3: return 4;               // D3DPT_TRIANGLELIST
    case 4: return 5;               // D3DPT_TRIANGLESTRIP
    case 5: return 6;               // D3DPT_TRIANGLEFAN
    }
    return 0;
}

enum { PALETTE_SIZE = 0x400 };      // 256 colors

unsigned int ERenderer::CreatePalette() // 0x00689720
{
    unsigned int nId = m_palettes->ElementNew();
    EPalette *block = m_palettes->ElementGet(nId);
    block->m_data = new (0) EMemStorage[PALETTE_SIZE];
    return nId;
}

unsigned int *ERenderer::LockPalette(unsigned int id) // 0x00689770
{
    ERendererLock deviceLock;
    EPalette *theBlock = m_palettes->ElementGet(id);
    void *pData = theBlock->m_data;
    theBlock->m_users++;
    return (unsigned int *)pData;
}

void ERenderer::UnlockPalette(unsigned int id) // 0x006897d0
{
    ERendererLock deviceLock;
    EPalette *theBlock = m_palettes->ElementGet(id);
    theBlock->m_users--;
}

void ERenderer::FreePalette(unsigned int id) // 0x00689820
{
    EPalette *block = m_palettes->ElementGet(id);
    delete[] (EMemStorage *)block->m_data;
    block->m_data = 0;
    m_palettes->ElementDelete(block);
}

// Splits "count" vertices into buffers of 64 K. The original returns before it does anything.
void ERenderer::Unused67fa50(int format, unsigned int count) // 0x0067fa50
{
    return;
    EBufferList *list = &m_bufferLists[format];
    list->m_capacity = count;
    list->m_buffers = Max(count >> 16, 1u);
    for (unsigned int i = 0; i < list->m_buffers; i++) {
        unsigned int size = Min(count, 0x10000u);
        count -= size;
        unsigned int curId = CreateVertexPool(format, size, 8);
        EIndexBuffer_683b00 *buffer = m_vertexBuffers->ElementGet(curId);
        if (i == 0)
            list->m_dataId = buffer->m_dataId;
    }
    list->m_used = 0;
}
