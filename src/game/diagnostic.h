// Partial layouts/names reconstructed from the hash-gated Steam executable.
// Diagnostic names are provisional; EFileManager identity is RTTI confirmed.
// Full sizes/inheritance are unresolved; do not allocate these partial objects.
#ifndef DIAGNOSTIC_H
#define DIAGNOSTIC_H

#include <stdarg.h>
#include "portable.h"

// Partial interfaces from the stream writer's dispatch; original names and
// ignored return types are unknown. Open's two numeric options are untranslated.
class DiagnosticFile {
public:
    // RTTI EFile; keep this name distinct from script_lua.cpp's file wrapper.
    virtual ~DiagnosticFile() {}
    void operator delete(void *block) { _aligned_free(block); }
    virtual void Close();
    virtual unsigned int Read(void *data, unsigned int size) = 0; // slot +8
    virtual unsigned int Write(const void *data, unsigned int size) = 0; // raw EAX observed by writer flush
    virtual unsigned int Seek(int offset, int origin) = 0; // raw EAX saved by buffered writer
    virtual unsigned int Size() = 0; // slot +0x14, forwarded by buffered files
    virtual __int64 Vf18() { return 0; } // EDX:EAX; meaning unresolved
    virtual bool Vf1c(unsigned int a, unsigned int b) { return false; }

    // Inferred inline byte-count forwarding; its original declaration is lost.
    void Read(void *data, unsigned int size, unsigned int count)
    {
        Read(data, size * count);
    }

    void Write(const void *data, unsigned int size, unsigned int count)
    {
        Write(data, size * count);
    }

    char *m_name; // +4; owned string, original member name unknown
};

// EFileManager identity is confirmed by RTTI and its static-object constructor.
// The layout below covers only fields used by Open; do not allocate instances.
class EFileManager {
public:
    virtual DiagnosticFile *Open(const char *name, unsigned int options, int mode);
    virtual void Vf04(void *unknown);
    virtual void Vf08();

    const char *ResolvePath(const char *name, int mode, void **first, void **second);
    void ReportError(int code); // 0x006a9730
    bool FileExists(const char *name, int mode); // 0x006a9210
#ifdef _M_IX86
    const char *StripPrefix(const char *path); // 0x006a8c30
    bool DeleteFile(const char *name, int mode); // 0x006a9280
    bool CopyFile(const char *src, int srcMode, const char *dst, int dstMode); // 0x006a92c0
#endif

    const char *m_04;                // +0x04
    const char *m_08;                // +0x08
    char *m_0c;                      // +0x0c
    const char *m_10;                // +0x10
    char pad14[8];                   // +0x14 (EString header)
    const char *m_1c;                // +0x1c (EString data)
    unsigned int m_category : 5;
    unsigned int m_entryCount : 27; // packed array count at +0x20
    char pad24[0x38 - 0x24];
    void (*m_errorCallback)(int code); // +0x38; called on disc read errors
    char m_resolvedPath[260];        // +0x3c
};

typedef EFileManager DiagnosticFileFactory; // preserve existing source spelling

// Reference pointer initially targets 0x00795a38. Storage/initialization of that
// object is not reconstructed; keep this global external, without a zero stub.
extern EFileManager *g_diagnosticFileFactory; // 0x00781d90
extern bool g_fileManagerReady; // 0x00781e78, provisional name: EFile::Open checks it first

class DiagnosticStream {
public:
#ifdef _M_IX86
    bool Open(const char *name);  // 0x006a4cd0
    void Close();                 // 0x006a4e80
#endif
    bool Write(const char *text); // native 0x006a4ee0; AL return now observed

    char pad0[4];
    unsigned char m_enabled;      // observed byte at sink +0x20
    char pad5[0x10 - 5];
    const char *m_name;           // +0x10; passed to factory, exact role provisional
    int m_14;                     // +0x14
};

class DiagnosticSink {
public:
#ifdef _M_IX86
    void *operator new(size_t size) { return _aligned_malloc(size, 16); }
    void operator delete(void *block) { _aligned_free(block); }
    DiagnosticSink();             // 0x00402410
    ~DiagnosticSink();            // 0x00402450
    void Init(int a, int b);      // 0x004024a0
    void StartLog();              // 0x00402660
    void StopLog();               // 0x004026b0
#endif
    void Write(const char *text); // 0x004024d0
    void VPrintf(const char *format, va_list args); // 0x00402560
    void Printf(const char *format, ...); // 0x00402530

    char pad0[0x18];
    int m_18;                     // +0x18
    DiagnosticStream m_stream;    // observed receiver at sink +0x1c
    int m_34;                     // +0x34
};

extern DiagnosticSink *g_diagnosticSink; // 0x00781fd8
#ifdef _M_IX86
void StartDiagnosticLog(); // 0x004022a0
void StopDiagnosticLog(); // 0x004022c0
void InitDiagnosticSink(int a, int b); // 0x00402340
void ShutdownDiagnosticSink(); // 0x004023a0
#endif
void NativeDiagnostic(const char *format, ...); // 0x00402300
void ScriptError(const char *format, ...); // 0x004022e0
DiagnosticSink *GetDiagnosticSink(); // 0x00402400

#endif
