// Streams of the resource files. Class names come from the game's type information.
#ifndef PSY_STREAM_H
#define PSY_STREAM_H

#include "engine.h"

class EStream {
public:
    EStream(int flags = 0) : m_flags(flags), m_error(false) {}
    virtual ~EStream() {}
    void operator delete(void *block) { _aligned_free(block); }
    virtual const char *GetName() { return 0; }
    virtual void Read(void *data, unsigned int size) = 0;

    void Transfer(void *data, unsigned int size, int count) { Read(data, size * count); }

    bool IsReading() { return m_flags == 0; }
    bool IsWriting() { return m_flags == 1; }
    void StreamString_4b(char *data, int capacity);
    void StreamString_2b(char *data, int capacity);
#ifdef _M_IX86
    void StreamString_1b(char *data, int capacity); // 0x006a5b60
#endif
    char *ReadAllocatedString(int category);
    void TransferBytes(void *data, unsigned int size) { Read(data, size); }
    void Skip(int size) { Read(0, size); }
    // Writes, or skips the bytes when the stream is read.
    void Put(const void *data, int size)
    {
        if (IsReading())
            Read(0, size);
        else
            Read((void *)data, size);
    }
    template <class T> void Transfer(T *data, int count)
    {
        Read(data, sizeof(T) * count);
    }

    unsigned int m_flags;          // +0x04
    unsigned int m_unknown8;
    bool m_error;                  // +0x0c
};

struct EMemBuf4 {
    char pad0[4];
    char *m_data;                   // 0x04
    int m_size;                     // 0x08
};

struct EMemBuf8 {
    char pad0[8];
    char *m_data;                   // 0x08
    int m_size;                     // 0x0c
};

// Reads from a block of memory.
class EMemReader : public EStream {
public:
    EMemReader(char *data, int size, int mode);         // 0x006a5e70
    EMemReader(EMemBuf4 *buf);                          // 0x006a5f00
    EMemReader(EMemBuf8 *buf);                          // 0x006a5f60
    EMemReader(TArray<char> *data);                     // 0x006a5fc0
    virtual ~EMemReader();                              // 0x006a6030
    virtual void Read(void *data, unsigned int size);   // 0x006a60e0
    void ReadBytes(void *data, int size);               // 0x006a6070, provisional name
    const char *GetCurrent() { return m_data + m_position; }

    char *m_data;                   // 0x10
    int m_size;                     // 0x14
    int m_position;                 // 0x18
    bool m_ownsData;                // 0x1c
};

// Writes at the end of what it has written so far, growing the array when needed. "Read" writes
// here, as in EFileWriter.
class EKeyframeChannelQuatComp : public EStream {
public:
    EKeyframeChannelQuatComp(TArray<unsigned char> *bytes) : EStream(1), m_position(0), m_bytes(bytes) {}
    virtual void Read(void *data, unsigned int size) { GetValue(data, size); }     // 0x00499360
    void GetValue(const void *data, int size)      // 0x00499380
    {
        unsigned int end = size + m_position;
        TArray<unsigned char> *bytes = m_bytes;
        if (end > bytes->GetCount())
            m_bytes->SetCount(end, false);
        memcpy(&(*m_bytes)[m_position], data, size);
        m_position += size;
    }

    void *GetData(unsigned int position) { return &(*m_bytes)[position]; }

    unsigned int m_position;        // 0x10
    TArray<unsigned char> *m_bytes; // 0x14
};

EStream &Transfer(EStream &stream, TArray<EVec3> &array);     // 0x00422970, provisional name

#endif
