// Native file-manager dispatch; EFileManager name is verified by RTTI.
// Method/helper/record names and unresolved handle meanings are provisional.
#include "diagnostic.h"

struct PackedFileSlot {
    char opaque0[8];             // original vtable/other state, preserved
    void *m_first;               // +0x08
    void *m_second;              // +0x0c
    unsigned int m_position;     // +0x10; reset on acquisition

    bool IsUsed() { return m_first != 0 || m_second != 0; }

    // Partial views of EPackageFile::EPackageFileAccessor methods. The actual
    // vtable remains opaque above; these declarations do not model lifetime.
    void Close();
    unsigned int Read(void *data, unsigned int size);
    unsigned int Seek(unsigned int offset, int origin);
    unsigned int Size();
};

struct PackageReadSource {
    char opaque0[0x20];
    DiagnosticFile *m_file;
};

struct PackageReadEntry {
    char opaque0[8];
    unsigned int m_offset;
    unsigned int m_size;
};

// 0x006aabb0. Unsigned wrap and past-end subtraction are native behavior.
unsigned int ReadPackedData(PackageReadSource *package, PackageReadEntry *entry,
                           unsigned int position, void *data, unsigned int size)
{
    DiagnosticFile *file = package->m_file;
    if (position + size > entry->m_size)
        size = entry->m_size - position;
    file->Seek(entry->m_offset + position, 0);
    return file->Read(data, size);
}

void PackedFileSlot::Close()
{
    m_first = 0;
    m_second = 0;
}

unsigned int PackedFileSlot::Read(void *data, unsigned int size)
{
    unsigned int result = ReadPackedData((PackageReadSource *)m_first,
        (PackageReadEntry *)m_second, m_position, data, size);
    m_position += result;
    return result;
}

unsigned int PackedFileSlot::Seek(unsigned int offset, int origin)
{
    if (origin == 1) {
        m_position += offset;
        return m_position;
    } else if (origin == 0) {
        m_position = offset;
        return m_position;
    }
    return 0xffffffff;
}

unsigned int PackedFileSlot::Size()
{
    return ((PackageReadEntry *)m_second)->m_size;
}

extern PackedFileSlot g_packedFileSlots[4]; // 0x00795c80; initialization unresolved
DiagnosticFile *OpenNativeFile(const char *name, unsigned int options); // 0x006a8180

DiagnosticFile *AcquirePackedFile(void *first, void *second)
{
    for (unsigned int i = 0; i < 4; i++) {
        PackedFileSlot *file = &g_packedFileSlots[i];
        if (!file->IsUsed()) {
            PackedFileSlot *result = &g_packedFileSlots[i];
            result->m_first = first;
            result->m_second = second;
            result->m_position = 0;
            return (DiagnosticFile *)result;
        }
    }
    return 0;
}

DiagnosticFile *EFileManager::Open(const char *name, unsigned int options, int mode)
{
    if (!name)
        return 0;
    if (options & 0xffff80ff)
        return 0;
    if (mode == 0) {
        if (m_entryCount == 0)
            mode = 9;
        else
            mode = options & 0xb00 ? 4 : 1;
    }
    // Local spellings preserve RTM stack allocation, not original names:
    // resolvedPath/second are opaque resolver outputs; first is its path result.
    void *resolvedPath = 0;
    void *second = 0;
    const char *first = GetFullPath(name, mode, &resolvedPath, &second);
    if (resolvedPath && second) {
        return AcquirePackedFile(resolvedPath, second);
    } else {
        if (!first)
            return 0;
        return OpenNativeFile(first, options);
    }
}

// 0x006a9730. Forwards an error code to the optional callback at +0x38.
void EFileManager::HandleError(int code)
{
    if (m_errorCallback)
        m_errorCallback(code);
}

#ifdef _M_IX86
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern bool NativePathExists(const char *path); // 0x006a8490
extern bool NativeDeleteFile(const char *path); // 0x006a8160
extern bool NativeCopyFile(const char *src, const char *dst); // 0x006a7b60

const char *EFileManager::hack_remove_workresource(const char *path) // 0x006a8c30
{
    if (_strnicmp(path, "workresource", 12) == 0 && (path[12] == '/' || path[12] == '\\')) {
        path += 13;
    } else if (path[0] == '/' || path[0] == '\\') {
        path += 1;
    }
    return path;
}

bool EFileManager::Exists(const char *name, int mode) // 0x006a9210
{
    void *z = 0;
    void *m = 0;
    const char *a = GetFullPath(name, mode, &z, &m);
    if (z && m)
        return true;
    if (!a)
        return false;
    if (mode == 1 || mode == 2)
        return true;
    return NativePathExists(a);
}

bool EFileManager::Delete(const char *name, int mode) // 0x006a9280
{
    const char *path = GetFullPath(name, mode, 0, 0);
    return NativeDeleteFile(path);
}

bool EFileManager::Copy(const char *src, int srcMode, const char *dst, int dstMode) // 0x006a92c0
{
    const char *a = GetFullPath(src, srcMode, 0, 0);
    const char *z = GetFullPath(dst, dstMode, 0, 0);
    return NativeCopyFile(a, z);
}

unsigned int MakeFourCC(char a, char b, char c, char d) // 0x006aa170
{
    return ((int)d << 24) | ((int)c << 16) | ((int)b << 8) | (int)a;
}

void SafeStrNCpy(char *dst, int cap, const char *src) // 0x006aa1a0
{
    dst[cap - 1] = 0;
    strncpy(dst, src, cap - 1);
}

int PackageSnprintf(char *dst, int cap, const char *fmt, ...) // 0x006aa1d0
{
    va_list z;
    va_start(z, fmt);
    int a = _vsnprintf(dst, cap - 1, fmt, z);
    va_end(z);
    if (a < 0)
        dst[cap - 1] = 0;
    return a;
}

void FormatPackagePath(char *dst, int cap, const char *dir, const char *name, const char *ext) // 0x006aa350
{
    if (dir)
        PackageSnprintf(dst, cap, "%s/%s.%s", dir, name, ext);
    else
        PackageSnprintf(dst, cap, "%s.%s", name, ext);
    size_t len = strlen(dst);
    for (size_t i = 0; i < len; i++) {
        if (dst[i] == '/')
            dst[i] = '\\';
    }
}

struct PackageEntry {
    unsigned char m_flag0;      // 0x00
    unsigned char m_extOffset;  // 0x01
    unsigned short m_dirId;     // 0x02
    unsigned int m_nameOffset;  // 0x04
    unsigned int m_offset;      // 0x08
    unsigned int m_size;        // 0x0c
};

struct PackageHeader {
    unsigned int m_magic;       // 0x00
    unsigned int m_version;     // 0x04
    unsigned int m_headerSize;  // 0x08
    unsigned int m_entryCount;  // 0x0c
    unsigned int m_dirOffset;   // 0x10
    unsigned int m_dirCount;    // 0x14
    unsigned int m_namesOffset; // 0x18
    unsigned int m_extsOffset;  // 0x1c
    DiagnosticFile *m_file;     // 0x20
    DiagnosticFile *m_rawFile;  // 0x24
};

struct PackageRawHandle {
    char pad0[8];
    void *m_handle;             // 0x08
};

extern PackageHeader *g_activePackage;      // 0x00795c7c
extern char g_activePackageName[260];       // 0x00795b78

extern void SplitPackagePath(const char *path, char *dirOut, char *nameOut, char *extOut); // 0x006aa220
extern void FindPackageDirRange(PackageHeader *pkg, const char *dir, unsigned int *first, unsigned int *last); // 0x006aa780

bool ValidatePackageHeader(PackageHeader *hdr, unsigned int size) // 0x006aa410
{
    if (size < 0x200
        || hdr->m_magic != MakeFourCC('Z', 'P', 'K', 'G')
        || hdr->m_version != 1
        || hdr->m_headerSize > 0x100000
        || hdr->m_entryCount * 16 + 0x200 > hdr->m_headerSize
        || hdr->m_dirOffset > hdr->m_headerSize
        || hdr->m_namesOffset > hdr->m_headerSize
        || hdr->m_extsOffset > hdr->m_headerSize)
        return false;
    return true;
}

#pragma function(memset)
__forceinline void PackageFree(void *p) { _aligned_free(p); }

void ClosePackageFile(PackageHeader *pkg) // 0x006aa6d0
{
    if (!pkg)
        return;
    if (pkg == g_activePackage) {
        g_activePackage = 0;
        g_activePackageName[0] = 0;
    }
    if (pkg->m_file) {
        pkg->m_file->Close();
        pkg->m_file = 0;
    }
    if (pkg->m_rawFile) {
        pkg->m_rawFile->Close();
        pkg->m_rawFile = 0;
    }
    memset(pkg, 0, 0x200);
    void *a = pkg;
    void *z = a;
    _aligned_free(z);
}

PackageEntry *FindFirstPackageEntry(PackageHeader *pkg, const char *dir) // 0x006aaa70
{
    char a[256];
    SplitPackagePath(dir, a, 0, 0);
    unsigned int z;
    unsigned int m;
    FindPackageDirRange(pkg, a, &z, &m);
    if (z != m) {
        PackageEntry *zz = (PackageEntry *)((char *)pkg + 0x200 + z * 16);
        return zz;
    }
    return 0;
}

PackageEntry *GetNextPackageEntry(PackageHeader *pkg, PackageEntry *entry) // 0x006aaaf0
{
    if (entry && entry[1].m_dirId == entry->m_dirId)
        return entry + 1;
    return 0;
}

const char *GetPackageEntryName(PackageHeader *pkg, PackageEntry *entry) // 0x006aab20
{
    const char *name = (const char *)pkg->m_namesOffset + entry->m_nameOffset;
    return name;
}

const char *GetPackageEntryExt(PackageHeader *pkg, PackageEntry *entry) // 0x006aab40
{
    const char *ext = (const char *)pkg->m_extsOffset + entry->m_extOffset;
    return ext;
}

char *FormatPackageEntryName(PackageHeader *pkg, PackageEntry *entry, char *dst, int cap) // 0x006aab60
{
    const char *z = (const char *)pkg->m_namesOffset + entry->m_nameOffset;
    const char *a = (const char *)pkg->m_extsOffset + entry->m_extOffset;
    FormatPackagePath(dst, cap, 0, z, a);
    return dst;
}

const char *GetActivePackageName() // 0x006aaca0
{
    if (g_activePackage)
        return g_activePackageName;
    return 0;
}

const char *GetActivePackageEntrySpan(PackageHeader *pkg, PackageEntry *entry, unsigned int *outOffset, unsigned int *outSize) // 0x006aacc0
{
    if (g_activePackage && g_activePackage == pkg) {
        *outOffset = entry->m_offset;
        *outSize = entry->m_size;
        return g_activePackageName;
    }
    return 0;
}

void *GetActivePackageHandle(PackageHeader *pkg) // 0x006aad00
{
    if (!pkg)
        pkg = g_activePackage;
    if (g_activePackage && g_activePackage == pkg && pkg->m_rawFile)
        return ((PackageRawHandle *)pkg->m_rawFile)->m_handle;
    return 0;
}

#include "engine.h"
#include "estring.h"

struct SearchPathEntry {
    SearchPathEntry() : m_path(0x1a, false), m_pkg(0) {}
    ~SearchPathEntry();
    void operator delete(void *p) { _aligned_free(p); }

    EString m_path;                 // 0x00
    PackageHeader *m_pkg;           // 0x0c
};

SearchPathEntry::~SearchPathEntry() // 0x006a8880
{
    ClosePackageFile(m_pkg);
}

template <> struct ArrayClearUsesElementLoop<SearchPathEntry> { enum { value = 1 }; };

template <> void TArray<SearchPathEntry>::Clear() // 0x006a9ab0
{
    if (ArrayClearUsesElementLoop<SearchPathEntry>::value) {
        for (unsigned int i = 0; i < m_count; i++)
            ((SearchPathEntry *)m_data)[i].~SearchPathEntry();
    }
    Reserve(sizeof(SearchPathEntry), 0);
}

class EFileManager_6a8ab0 {
public:
    virtual void Vf00();
    const char *m_04;
    const char *m_08;
    char *m_0c;
    const char *m_10;
    EString m_14;
    TArray<SearchPathEntry> m_20;
    ~EFileManager_6a8ab0();
};

EFileManager_6a8ab0::~EFileManager_6a8ab0() // 0x006a8ab0
{
    free(m_0c);
}

extern PackageEntry *FindPackageEntry(PackageHeader *pkg, const char *name); // 0x006aa840

const char *EFileManager::GetFullPath(const char *name, int mode, void **first, void **second) // 0x006a8ca0
{
    name = hack_remove_workresource(name);
    char cleanName[260];
    int a = 0;
    for (a = 0; name[a] && a < 259; a++) {
        if (name[a] == '/' || name[a] == '\\') {
            if (name[a + 1])
                cleanName[a] = '\\';
            else
                cleanName[a] = 0;
        } else {
            cleanName[a] = name[a];
        }
    }
    cleanName[a] = 0;
    if (cleanName[0] && cleanName[1] == ':')
        mode = 9;

    const char *i = 0;
    switch (mode) {
    case 9:
        strcpy(m_resolvedPath, cleanName);
        return m_resolvedPath;
    case 1:
    case 2:
    case 3:
    {
        bool checkPkg = (mode == 1 || mode == 3);
        bool checkDisk = (mode != 3);
        TArrayIterator<SearchPathEntry> it(*(TArray<SearchPathEntry> *)((char *)this + 0x20));
        for (; it.IsValid(); it.Next()) {
            i = it.Get().m_path.GetText();
            if (checkPkg && it.Get().m_pkg) {
                PackageEntry *entry = FindPackageEntry(it.Get().m_pkg, name);
                if (entry) {
                    if (first && second) {
                        *first = it.Get().m_pkg;
                        *second = entry;
                        strcpy(m_resolvedPath, name);
                        return m_resolvedPath;
                    } else {
                        break;
                    }
                }
            } else if (checkDisk) {
                if (_snprintf(m_resolvedPath, 260, "%s\\%s", i, cleanName) < 0) {
                    goto fail;
                }
                if (NativePathExists(m_resolvedPath))
                    return m_resolvedPath;
            }
        }
        if (!it.IsValid())
            return 0;
        break;
    }
    case 0:
    case 4:
        i = m_1c;
        break;
    case 5:
        i = m_04;
        break;
    case 8:
        i = m_10;
        break;
    case 7:
        i = m_0c;
        break;
    case 6:
        i = m_08;
        break;
    default:
        return 0;
    }

    if (_snprintf(m_resolvedPath, 260, "%s%s%s", i, "\\", cleanName) < 0) {
fail:
        return 0;
    } else {
        return m_resolvedPath;
    }
}
#endif


