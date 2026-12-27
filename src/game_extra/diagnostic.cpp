// Native diagnostic path. Provisional names and partial layouts: diagnostic.h.
#include <stdio.h>
#include <string.h>
#include "diagnostic.h"

DFConsole *g_diagnosticSink;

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
        g_diagnosticSink->AddStringv(format, args);
    va_end(args);
}

void DFConsole::AddString(const char *text)
{
    if (!text || !*text)
        return;
    unsigned char enabled = m_stream.m_enabled;
    if (enabled) {
        m_stream.Write(text);
        m_stream.Write("\n");
    }
}

void DFConsole::AddStringv(const char *format, va_list args)
{
    char buffer[1024];
    _vsnprintf(buffer, 1023, format, args);
    buffer[1023] = 0;
    AddString(buffer);
}

DFConsole *GetDiagnosticSink()
{
    return g_diagnosticSink;
}

void ScriptError(const char *fmt, ...)
{
    if (g_diagnosticSink)
        g_diagnosticSink->AddString(fmt);
}

void DFConsole::AddStringf(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    AddStringv(format, args);
    va_end(args);
}

#ifdef _M_IX86
void StartDiagnosticLog() // 0x004022a0
{
    if (g_diagnosticSink)
        g_diagnosticSink->StartLogFile();
}

void StopDiagnosticLog() // 0x004022c0
{
    if (g_diagnosticSink)
        g_diagnosticSink->StopLogFile();
}

void InitDiagnosticSink(int a, int b) // 0x00402340
{
    if (!g_diagnosticSink) {
        g_diagnosticSink = new DFConsole();
        g_diagnosticSink->Create(a, b);
    }
}

void ShutdownDiagnosticSink() // 0x004023a0
{
    if (g_diagnosticSink) {
        delete g_diagnosticSink;
        g_diagnosticSink = 0;
    }
}

void DFConsole::Create(int a, int b) // 0x004024a0
{
    m_34 = a;
    m_18 = b;
    AddString("Console Initialized");
}

void DFConsole::StartLogFile() // 0x00402660
{
    unsigned char enabled = m_stream.m_enabled;
    if (enabled) {
        AddString("Log already open");
    } else {
        m_stream.Open("log.txt");
        AddString("Log started");
    }
}

void DFConsole::StopLogFile() // 0x004026b0
{
    unsigned char enabled = m_stream.m_enabled;
    if (!enabled) {
        AddString("Log not open");
    } else {
        AddString("Log stopped");
        m_stream.Close();
    }
}
#endif
