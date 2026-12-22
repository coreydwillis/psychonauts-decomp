// Streams on an open file. The class names are confirmed by RTTI.
#ifndef FILE_STREAM_H
#define FILE_STREAM_H

#include "diagnostic.h"
#include "stream.h"

class EFileStream : public EStream {
public:
    EFileStream(DiagnosticFile *file, int mode, int flags = 0) : EStream(flags), m_file(file), m_owned(mode == 1) {}
    ~EFileStream()                  // 0x0040adf0
    {
        if (m_owned)
            Close();
    }
    const char *GetName();
    DiagnosticFile *GetFile() { return m_file; }
    void Close()                    // 0x00498370
    {
        if (m_file)
            m_file->Close();
        m_file = 0;
    }

    DiagnosticFile *m_file;         // +0x10
    bool m_owned;                  // +0x14
};

class EFileReader : public EFileStream {
public:
    EFileReader(DiagnosticFile *file, int mode) : EFileStream(file, mode) {}
    void Read(void *data, unsigned int size);
    void ReadBytes(void *data, unsigned int size);
};

// "Read" writes here, so that the same code can be used for both directions.
class EFileWriter : public EFileStream {
public:
    EFileWriter(DiagnosticFile *file, int mode) : EFileStream(file, mode, 1) {}
    void Read(void *data, unsigned int size);
};

#endif
