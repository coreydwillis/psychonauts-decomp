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
    void ReadString(char *data, int capacity);
    void ReadString2b(char *data, int capacity);
    char *ReadAllocatedString(int category);
    void TransferBytes(void *data, unsigned int size) { Read(data, size); }
    template <class T> void Transfer(T *data, int count)
    {
        Read(data, sizeof(T) * count);
    }

    unsigned int m_flags;          // +0x04
    unsigned int m_unknown8;
    bool m_error;                  // +0x0c
};

// Reads from a block of memory.
class EMemReader : public EStream {
public:
    EMemReader(TArray<char> *data);                     // 0x006a5fc0
    virtual ~EMemReader();                              // 0x006a6030
    virtual void Read(void *data, unsigned int size);   // 0x006a60e0
    void ReadBytes(void *data, int size);               // 0x006a6070, provisional name

    char *m_data;                   // 0x10
    int m_size;                     // 0x14
    int m_position;                 // 0x18
    bool m_ownsData;                // 0x1c
};

EStream &Transfer(EStream &stream, TArray<Vector3> &array);     // 0x00422970, provisional name

#endif
