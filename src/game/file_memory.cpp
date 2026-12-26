// File string allocation helpers; names other than StrDup are provisional.
#include "engine.h"

char *StrDup(const char *s, int category)
{
    if (!s)
        return 0;
    int len = strlen(s);
    char *p = (char *)MemAlloc(len + 1, category);
    memcpy(p, s, len + 1);
    return p;
}

// 0x006a6dd0: category 0x1a copy used by the resource cache; name provisional.
char *CopyResourceName(const char *s)
{
    return StrDup(s, 0x1a);
}

// 0x006a6df0: one-argument free beside FreeFileName; name provisional.
void FreeResourceName(void *block)
{
    MemFree(block);
}

char *CopyFileName(const char *s, int category)
{
    return StrDup(s, category);
}

void FreeFileName(char *block, int category, int flags)
{
    MemFree(block);
}

#ifdef _MSC_VER
extern "C" __declspec(dllimport) int __stdcall MultiByteToWideChar(
    unsigned int CodePage, unsigned long dwFlags,
    const char *lpMultiByteStr, int cbMultiByte,
    unsigned short *lpWideCharStr, int cchWideChar);

void AsciiToWide(unsigned short *dst, const char *src) // 0x006a6cc0
{
    int len = strlen(src);
    MultiByteToWideChar(0, 0, src, -1, dst, len);
    dst[len] = 0;
}
#endif

void ReplaceChar(char *str, char from, char to) // 0x006a6d20
{
    if (!str)
        return;
    for (char *p = str; *p; p++) {
        if (*p == from)
            *p = to;
    }
}
