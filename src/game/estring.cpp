// A growable string and streams over an array of bytes. Class and function names are
// provisional.
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "engine.h"
#include "classes.h"
#include "estring.h"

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

EString::EString(int unused, const char *format, ...) // 0x0040a7c0
    : TArray<char>(0x1a, false)
{
    va_list args;
    va_start(args, format);
    FormatV(format, args);
}

// Not matched yet: the original has more unused stack.
void EString::Append(const char *text, int length) // 0x004ea8a0
{
    if (length < 0)
        length = strlen(text);
    if (m_count)
        m_count = m_count - 1;
    int first = AddNew(length + 1);
    strncpy(&(*this)[first], text, length);
    (*this)[m_count - 1] = 0;
}
