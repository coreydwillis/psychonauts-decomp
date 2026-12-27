// Native diagnostic path. Provisional names and partial layouts: diagnostic.h.
#include <stdio.h>
#include <string.h>
#include "diagnostic.h"

DiagnosticSink *g_diagnosticSink;

bool DiagnosticStream::Write(const char *text)
{
    if (!m_enabled)
        return false;
    const char *name = m_name;
    DiagnosticFile *file = g_diagnosticFileFactory->Open(name, 0x800, 4);
    if (file) {
        file->Seek(0, 2);
        file->Write(text, 1, strlen(text));
        file->Close();
        return true;
    } else {
        return false;
    }
}

void NativeDiagnostic(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    if (g_diagnosticSink)
        g_diagnosticSink->VPrintf(format, args);
    va_end(args);
}

void DiagnosticSink::Write(const char *text)
{
    if (!text || !*text)
        return;
    unsigned char enabled = m_stream.m_enabled;
    if (enabled) {
        m_stream.Write(text);
        m_stream.Write("\n");
    }
}

void DiagnosticSink::VPrintf(const char *format, va_list args)
{
    char buffer[1024];
    _vsnprintf(buffer, 1023, format, args);
    buffer[1023] = 0;
    Write(buffer);
}

DiagnosticSink *GetDiagnosticSink()
{
    return g_diagnosticSink;
}

void ScriptError(const char *fmt, ...)
{
    if (g_diagnosticSink)
        g_diagnosticSink->Write(fmt);
}

void DiagnosticSink::Printf(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    VPrintf(format, args);
    va_end(args);
}

#ifdef _M_IX86
void StartDiagnosticLog() // 0x004022a0
{
    if (g_diagnosticSink)
        g_diagnosticSink->StartLog();
}

void StopDiagnosticLog() // 0x004022c0
{
    if (g_diagnosticSink)
        g_diagnosticSink->StopLog();
}

void InitDiagnosticSink(int a, int b) // 0x00402340
{
    if (!g_diagnosticSink) {
        g_diagnosticSink = new DiagnosticSink();
        g_diagnosticSink->Init(a, b);
    }
}

void ShutdownDiagnosticSink() // 0x004023a0
{
    if (g_diagnosticSink) {
        delete g_diagnosticSink;
        g_diagnosticSink = 0;
    }
}

void DiagnosticSink::Init(int a, int b) // 0x004024a0
{
    m_34 = a;
    m_18 = b;
    Write("Console Initialized");
}

void DiagnosticSink::StartLog() // 0x00402660
{
    unsigned char enabled = m_stream.m_enabled;
    if (enabled) {
        Write("Log already open");
    } else {
        m_stream.Open("log.txt");
        Write("Log started");
    }
}

void DiagnosticSink::StopLog() // 0x004026b0
{
    unsigned char enabled = m_stream.m_enabled;
    if (!enabled) {
        Write("Log not open");
    } else {
        Write("Log stopped");
        m_stream.Close();
    }
}
#endif
