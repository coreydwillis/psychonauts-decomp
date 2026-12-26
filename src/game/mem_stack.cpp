// Page-committed linear scratch-memory stack and RAII scope mark
// reconstructed from the supported Steam PE32 (EMemStack.cpp).
#include "win32.h"
#include "engine.h"
#include "estring.h"
#include "mem_stack.h"

#define MEM_COMMIT     0x1000
#define MEM_RESERVE    0x2000
#define MEM_DECOMMIT   0x4000
#define PAGE_READWRITE 0x04
#define FORMAT_MESSAGE_ALLOCATE_BUFFER 0x0100
#define FORMAT_MESSAGE_IGNORE_INSERTS  0x0200
#define FORMAT_MESSAGE_FROM_SYSTEM     0x1000

extern "C" {
WINBASEAPI void *WINAPI VirtualAlloc(void *lpAddress, SIZE_T dwSize, DWORD flAllocationType, DWORD flProtect);
WINBASEAPI int WINAPI VirtualFree(void *lpAddress, SIZE_T dwSize, DWORD dwFreeType);
WINBASEAPI DWORD WINAPI GetLastError(void);
WINBASEAPI DWORD WINAPI FormatMessageA(DWORD dwFlags, const void *lpSource, DWORD dwMessageId, DWORD dwLanguageId, char *lpBuffer, DWORD nSize, void *Arguments);
WINBASEAPI void *WINAPI LocalFree(void *hMem);
WINBASEAPI void WINAPI OutputDebugStringA(const char *lpOutputString);
}

extern int g_debugOutputDepth;      // 0x00795760
extern EString g_debugOutputBuf;    // 0x0079585c

void DebugOutputBuffer(bool enable) // 0x006a49d0
{
    if (enable) {
        g_debugOutputDepth++;
    } else {
        g_debugOutputDepth--;
        if (g_debugOutputBuf.GetLength()) {
            OutputDebugStringA(g_debugOutputBuf.GetText());
            g_debugOutputBuf.Clear();
        }
    }
}

void DebugOutputString(const char *text) // 0x006a4a90
{
    if (!g_debugOutputDepth) {
        OutputDebugStringA(text);
    } else {
        g_debugOutputBuf.Append(text, -1);
    }
}

EMemStack::EMemStack(unsigned int size) // 0x006a4ac0
{
    m_reserved = (size + 0xfff) & 0xfffff000;
    m_committed = 0;
    m_used = 0;
    m_pad0c = 0;
    m_base = 0;
    m_markCount = 0;
    m_base = (unsigned char *)VirtualAlloc(0, m_reserved, MEM_RESERVE, PAGE_READWRITE);
    if (!m_base) {
        char *msg;
        FormatMessageA(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
            0, GetLastError(), 0x400, (char *)&msg, 0, 0);
        LocalFree(msg);
    }
}

EMemStack::~EMemStack() // 0x006a4b70
{
}

bool EMemStack::Commit(unsigned int size) // 0x006a4b80
{
    unsigned int aligned = (size + 0xfff) & 0xfffff000;
    if (aligned <= m_committed) {
        if (aligned + 0x1000 < m_committed) {
            int freed = VirtualFree(m_base + aligned, m_committed - aligned, MEM_DECOMMIT);
            g_memStackPages -= (m_committed - aligned) >> 12;
            m_committed = aligned;
        }
        return true;
    } else {
        if (aligned > m_reserved)
            return false;
        void *mem = VirtualAlloc(m_base + m_committed, aligned - m_committed, MEM_COMMIT, PAGE_READWRITE);
        if (mem != 0) {
            g_memStackPages += (aligned - m_committed) >> 12;
            m_committed = aligned;
            return true;
        } else {
            return false;
        }
    }
}

class ELogStream {
public:
    ELogStream();                   // 0x006a4c70
    ~ELogStream();                  // 0x006a4cb0
    void Close();                   // 0x006a4e80

    int m_00;                       // 0x00
    bool m_enabled;                 // 0x04
    char pad5[3];
    EString m_name;                 // 0x08
    int m_14;                       // 0x14
};

ELogStream::ELogStream() // 0x006a4c70
    : m_enabled(false), m_14(0)
{
}

ELogStream::~ELogStream() // 0x006a4cb0
{
}

void ELogStream::Close() // 0x006a4e80
{
    if (!m_enabled)
        return;
    m_name.Clear();
    m_enabled = false;
}

EMemStack *GetThreadMemStackOutOfLine() // 0x004014e0
{
    EMemStack *stack = (EMemStack *)TlsGetValue(g_memStackTls);
    if (stack != &g_mainMemStack) {
        int unused = 0;
    }
    if (stack)
        return stack;
    else
        return &g_mainMemStack;
}

#include <stdarg.h>
#include <stdio.h>

extern "C" __declspec(dllimport) void __stdcall OutputDebugStringA(const char *lpOutputString);

extern int g_debugOutputFlag;           // 0x00795760
extern EString g_debugOutputStr;        // 0x0079585c
extern const char *g_assertFile;        // 0x00795764
extern int g_assertLine;                // 0x00781d40
extern bool g_assertFlag;               // 0x00795774

class EConsoleEx {
public:
    ~EConsoleEx();                                      // 0x006a4310
    void Printf0(const char *fmt, ...);                 // 0x006a4370
    void VPrintfMode(int mode, const char *fmt, va_list args); // 0x006a43a0
    void SetAssertContext(const char *file, int line, bool flag); // 0x006a4660
    void AssertPrintf(const char *fmt, ...);            // 0x006a46a0
    void AssertVPrintf(const char *fmt, va_list args);  // 0x006a46d0
    void HandleAssert(const char *file, int line, const char *msg, bool flag); // 0x006a4750
    void SetCallback(void *cb);                         // 0x006a4950
    void AddListener1(void *p);                         // 0x006a4970
    void AddListener2(void *p);                         // 0x006a4990
    void SetUserData(void *p);                          // 0x006a49b0

    void *m_callback;                   // 0x00
    void *m_userData;                   // 0x04
    ContextListBase m_list1;            // 0x08
    ContextListBase m_list2;            // 0x20
    bool m_locked;                      // 0x38
};

extern EConsoleEx g_consoleEx;          // 0x00795778

EConsoleEx::~EConsoleEx() // 0x006a4310
{
}

void EConsoleEx::Printf0(const char *fmt, ...) // 0x006a4370
{
    va_list args;
    va_start(args, fmt);
    VPrintfMode(0, fmt, args);
    va_end(args);
}

void EConsoleEx::SetAssertContext(const char *file, int line, bool flag) // 0x006a4660
{
    if (m_locked)
        return;
    g_assertFile = file;
    g_assertLine = line;
    g_assertFlag = flag;
}

void EConsoleEx::AssertPrintf(const char *fmt, ...) // 0x006a46a0
{
    va_list args;
    va_start(args, fmt);
    AssertVPrintf(fmt, args);
    va_end(args);
}

void EConsoleEx::AssertVPrintf(const char *fmt, va_list args) // 0x006a46d0
{
    char buf[1024];
    _vsnprintf(buf, 1023, fmt, args);
    buf[1023] = 0;
    HandleAssert(g_assertFile, g_assertLine, buf, g_assertFlag);
}

void ConsoleWarning(const char *msg) // 0x006a4730
{
    g_consoleEx.HandleAssert("C code", -1, msg, false);
}

void EConsoleEx::SetCallback(void *cb) // 0x006a4950
{
    m_callback = cb;
}

void EConsoleEx::AddListener1(void *p) // 0x006a4970
{
    ((ResourceList *)&m_list1)->PushBack(p);
}

void EConsoleEx::AddListener2(void *p) // 0x006a4990
{
    ((ResourceList *)&m_list2)->PushBack(p);
}

void EConsoleEx::SetUserData(void *p) // 0x006a49b0
{
    m_userData = p;
}

