// Pool elements that more than one file uses. Element types that are not identified
// are named by their size, and by their constructor where several share a size.
#ifndef POOL_ELEMENTS_H
#define POOL_ELEMENTS_H

#include "engine.h"
#include "direct3d.h"

struct EZeroVector : public EVec3 {
    EZeroVector() { z = 0.0f; y = 0.0f; x = 0.0f; }
};

// Vertices of one buffer that belong together. Vertex data is asked for by the id of its range.
struct EVertexBuffer_683950 {
    EVertexBuffer_683950() { memset(this, 0, sizeof(*this)); }
    ~EVertexBuffer_683950() {}
    POOL_ELEMENT_DELETE
    void *Lock(unsigned int count, unsigned int first, unsigned int flags);
    void Unlock();

    unsigned int m_dataId;          // 0x00
    int m_format;                   // 0x04
    unsigned int m_flags;           // 0x08
    unsigned int m_count;           // 0x0c
    unsigned int m_bufferId;        // 0x10
    unsigned int m_first;           // 0x14
};
typedef EVertexBuffer_683950 EVertexRange;

struct EIndexBuffer_683b00 {
    EIndexBuffer_683b00() { memset(this, 0, sizeof(*this)); }
    ~EIndexBuffer_683b00() {}
    POOL_ELEMENT_DELETE
    void *Lock(unsigned int count, unsigned int first, unsigned int flags);
    void Unlock();
    void Free();
    void OnDeviceLost();
    void OnDeviceReset();
    int GetVertexSize() const;
    int GetVertexStride() const;

    unsigned int m_dataId;          // 0x00
    int m_format;                   // 0x04
    unsigned int m_flags;           // 0x08
    unsigned int m_capacity;        // 0x0c, vertices
    unsigned int m_used;            // 0x10
    int m_users;                    // 0x14, ranges
    int m_locks;                    // 0x18
    bool m_hasHoles;                // 0x1c, some of its ranges were released
    EDirect3DBuffer *m_buffer;      // 0x20
};
typedef EIndexBuffer_683b00 EVertexBuffer;

struct EPoolElement0x14 {
    EPoolElement0x14() { memset(this, 0, sizeof(*this)); }
    ~EPoolElement0x14() {}
    POOL_ELEMENT_DELETE
    void *Lock(unsigned int count, unsigned int first, unsigned int flags);
    void Unlock();

    unsigned int m_dataId;          // 0x00
    unsigned int m_count;           // 0x04, 16-bit indices
    int m_8;                        // 0x08
    int m_locks;                    // 0x0c
    EDirect3DBuffer *m_buffer;      // 0x10
};
typedef EPoolElement0x14 EIndexBuffer;

// A vertex shader, and the layout of the vertices it takes.
struct EPoolElement0x4c_67d1e0 {
    EPoolElement0x4c_67d1e0();      // 0x0067d1e0
    ~EPoolElement0x4c_67d1e0();     // 0x0067d210
    POOL_ELEMENT_DELETE

    unsigned int m_dataId;          // 0x00
    void *m_shader;                 // 0x04, pixel shader
    struct EShaderConstantTable *m_constants;   // 0x08
    const char *m_handles[16];      // 0x0c, of the constants
};

struct EPoolElement0x18_67d140 {
    EPoolElement0x18_67d140();      // 0x0067d140
    ~EPoolElement0x18_67d140();     // 0x0067d170
    POOL_ELEMENT_DELETE

    unsigned int m_dataId;          // 0x00
    void *m_shader;                 // 0x04
    char pad8[4];
    int *m_formats;                 // 0x0c, one per stream, and -1
    void *m_declaration;            // 0x10
    int m_streams;                  // 0x14
};

// A shared block of memory.
struct EPalette {
    EPalette() { memset(this, 0, sizeof(*this)); }
    ~EPalette() {}
    POOL_ELEMENT_DELETE

    unsigned int m_dataId;          // 0x00
    int m_users;                    // 0x04
    void *m_data;                   // 0x08
};

struct EWaveBank {
    EWaveBank();
    ~EWaveBank();
    POOL_ELEMENT_DELETE

    unsigned int m_dataId;          // 0x00
    void *m_buffer;                 // 0x04, owned
    int m_8;                        // 0x08
    char padc[0x10 - 0xc];
};

struct ESoundBank {
    ESoundBank();
    ~ESoundBank();
    POOL_ELEMENT_DELETE
    void *ConvertNameToISACTContentHandle(const char *name);

    unsigned int m_dataId;          // 0x00
    void *m_handle;                 // 0x04, released through g_soundDevice
    void *m_buffer;                 // 0x08, owned
    char padc;
    bool m_d;                       // 0x0d
    char pade[0x10 - 0xe];
};

struct ESoundCue {
    ESoundCue();
    ~ESoundCue();
    POOL_ELEMENT_DELETE

    unsigned int m_dataId;          // 0x00
    int m_4;                        // 0x04
    int m_8;                        // 0x08, times it is playing
    int m_c;                        // 0x0c
    int m_10;                       // 0x10, cue length
    bool m_14;                      // 0x14
    int m_18;                       // 0x18, category
    int m_1c;                       // 0x1c
    void *m_buffer20;               // 0x20, owned
    void *m_buffer24;               // 0x24, owned
};

// Something that sounds are played on, such as an entity.
struct ESoundSource {
    ESoundSource();
    ~ESoundSource();
    POOL_ELEMENT_DELETE
    bool IsRelative() const { return (m_flags & RELATIVE) != 0; }
    bool IsPositional() const { return (m_flags & RELATIVE) == 0; }
    bool HasMoved() const { return (m_flags & MOVED) != 0; }
    void SetRelative(bool relative) { if (relative) m_flags |= RELATIVE; else m_flags &= ~RELATIVE; }
    const EVec3 &GetPosition() const { return m_position; }
    void *GetOwner() const { return m_owner; }
    void *SetOwner(void *owner);
    void SetPosition(const EVec3 &position, const EVec3 &listener, bool force);
    int RemoveSound();
    int EndUpdate();

    enum { RELATIVE = 4, MOVED = 8 };   // bits of m_flags
    unsigned int m_dataId;          // 0x00
    unsigned int m_flags;           // 0x04
    EZeroVector m_position;         // 0x08
    float m_distanceSq;             // 0x14, to the listener
    void *m_owner;                  // 0x18
    int m_playing;                  // 0x1c, sounds
    bool m_muted;                   // 0x20
    bool m_outOfRange;              // 0x21
    char pad22[2];
};

// A sound that is playing.
struct EChannel {
    EChannel();
    ~EChannel();
    POOL_ELEMENT_DELETE
    bool IsActive() const { return (m_flags & ACTIVE) != 0; }
    bool IsRelative() const { return (m_flags & RELATIVE) != 0; }
    bool IsPaused() const { return (m_flags & PAUSED) != 0; }
    ESoundCue *GetSound() { return m_sound; }
    ESoundSource *GetInstance() { return m_instance; }
    void *GetEntity() { return m_entity; }
    void Startup();
    void Shutdown();
    bool Prepare(ESoundCue *sound);
    void SetInstance(ESoundSource *instance);
    void SetSoundSource(bool now);
    bool Stop(const EVec3 &listener);
    void Finish();
    void FlushPosition();
    void Set2d();
    void Set3d();
    void Pause();
    void Resume();

    enum { ACTIVE = 2, RELATIVE = 4, STARTING = 8, PAUSED = 0x10 };     // bits of m_flags
    unsigned int m_dataId;          // 0x00
    unsigned int m_flags;           // 0x04
    int m_frame;                    // 0x08, when it started
    void *m_voice;                  // 0x0c, kept when the element is reused
    ESoundCue *m_sound;   // 0x10
    ESoundSource *m_instance;    // 0x14
    void *m_entity;                 // 0x18
};

// Pauses a sound while its instance is too far away.
struct ELoopingSound {
    ELoopingSound();
    void Pause();
    void Resume();
    void Update();

    unsigned int m_dataId;          // 0x00
    float m_rangeSq;                // 0x04
    ESoundSource *m_instance;    // 0x08
    unsigned int m_playingId;       // 0x0c
    ESoundCue *m_sound;   // 0x10
};

#endif
