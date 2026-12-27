// Names of the Windows C library that other systems do not have.
#ifndef PSY_PORTABLE_H
#define PSY_PORTABLE_H

#ifdef _MSC_VER
#include <malloc.h>
#else
#include <stdlib.h>
#include <strings.h>
#ifndef __int64
#define __int64 long long
#endif
#ifndef __cdecl
#define __cdecl
#endif
#define stricmp strcasecmp
#define _stricmp strcasecmp
#ifndef _vsnprintf
#define _vsnprintf vsnprintf
#endif
static inline void *_aligned_malloc(size_t size, size_t alignment)
{
    void *p = 0;
    if (size > 0 && posix_memalign(&p, alignment, size) != 0)
        return 0;
    return p;
}
static inline void _aligned_free(void *ptr)
{
    free(ptr);
}
#endif

#endif
