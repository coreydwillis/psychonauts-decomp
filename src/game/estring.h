// A string that grows.
#ifndef PSY_ESTRING_H
#define PSY_ESTRING_H

#include <stdarg.h>
#include "engine.h"

class EString : public TArray<char> {
public:
    EString() : TArray<char>(0x1a, false) {}
    EString(const char *text) : TArray<char>(0x1a, false) { Set(text, -1); }
    EString(int unused, const char *format, ...);
    void Set(const char *text, int length);
    void Append(const char *text, int length);      // 0x004ea8a0
    void FormatV(const char *format, va_list args);
    int GetLength() { return m_count ? m_count - 1 : 0; }
    const char *GetText() { return (const char *)m_data; }
};

inline void EString::Set(const char *text, int length) // 0x0040ba30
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

#endif
