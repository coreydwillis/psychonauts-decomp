// A growable string, streams over an array of bytes, and arrays of physics objects
// waiting for an update. Class and function names are provisional.
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "engine.h"
#include "classes.h"

class EString : public TArray<char> {
public:
    void Set(const char *text, int length);
    void FormatV(const char *format, va_list args);
};

void EString::Set(const char *text, int length) // 0x0040ba30
{
    if (!text || !*text) {
        Clear();
    } else {
        if (length < 0)
            length = strlen(text);
        SetCount(length + 1, true);
        strncpy((char *)m_data, text, length);
        (*this)[length] = 0;
    }
}

void EString::FormatV(const char *format, va_list args) // 0x006a6ad0
{
    if (m_capacity < 0x80)
        SetCount(0x80, false);
    int length = -1;
    while (true) {
        length = _vsnprintf((char *)m_data, m_capacity - 1, format, args);
        if (length >= 0)
            break;
        SetCount(m_capacity * 3 / 2, false);
    }
    m_count = length + 1;
}

typedef TArray<unsigned char> EByteArray;

// Writes at the end of what it has written so far, growing the array when needed.
class EByteArrayWriter {
public:
    virtual void Write(const void *data, int size); // 0x00499380

    char pad4[0xc];
    unsigned int m_position;    // 0x10
    EByteArray *m_bytes;        // 0x14
};

void EByteArrayWriter::Write(const void *data, int size) // 0x00499380
{
    unsigned int end = size + m_position;
    EByteArray *bytes = m_bytes;
    if (end > bytes->GetCount())
        m_bytes->SetCount(end, false);
    memcpy(&(*m_bytes)[m_position], data, size);
    m_position += size;
}

class EByteSource {
public:
    virtual void Unknown0();
    virtual void Unknown4();
    virtual void Read(void *data, int size);
    virtual void Unknownc();
    virtual void Unknown10();
    virtual int GetSize();
    void ReadAll(EByteArray &bytes);
};

void EByteSource::ReadAll(EByteArray &bytes) // 0x006a9760
{
    int size = GetSize();
    bytes.SetCount(size, false);
    Read(&bytes[0], size);
}

// EPhysics has virtual functions, but engine.h does not declare them yet.
struct EPhysicsVirtuals {
    virtual void Unknown0();
    virtual void Unknown4();
    virtual void Unknown8();
    virtual void Unknownc();
    virtual void Unknown10();
    virtual void Unknown14();
    virtual void Unknown18();
    virtual void Unknown1c();
    virtual void Unknown20();
    virtual void Unknown24();
    virtual void Update(float dt);
};

typedef TArray<EPhysics *> EPhysicsArray;
extern EPhysicsArray g_updatedPhysics; // 0x00786ad8

template <class T> class TArrayIterator {
public:
    TArrayIterator(TArray<T> &array) : m_array(array), m_index(0) {}
    bool IsValid() { return m_array.IsValid(m_index); }
    void Next() { m_index++; }
    T &Get() { return m_array[m_index]; }

    TArray<T> &m_array;
    int m_index;
};

// Updates every waiting object, then empties the list.
void UpdateWaitingPhysics() // 0x00467e50
{
    float dt = g_game->m_frameSecs;
    for (TArrayIterator<EPhysics *> it(g_updatedPhysics); it.IsValid(); it.Next()) {
        it.Get()->SetMode(0x200000, false);
        ((EPhysicsVirtuals *)it.Get())->Update(dt);
    }
    g_updatedPhysics.SetCount(0, false);
}
