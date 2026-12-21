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
