// Tunable constant tables that scripts read and write by index.
#include "engine.h"
#include "classes.h"
#include "diagnostic.h"

extern float g_physicsConstants[];   // 0x0077eb50
extern float g_knapsackConstants[];  // 0x00780c08
extern int g_playerDontRun;          // 0x0078bb10
extern int g_playerControlsPaused;   // 0x0078bb14
extern int g_playerHeldInputA;       // 0x0078bb20, 0x7fff while controls are held paused
extern int g_playerHeldInputB;       // 0x0078bb2c

void SetPhysicsConstant(int id, float value)
{
    g_physicsConstants[id] = value;
}

float GetKnapsackConstant(int id)
{
    return g_knapsackConstants[id];
}

void SetKnapsackConstant(int id, float value)
{
    g_knapsackConstants[id] = value;
}

bool SetPlayerDontRun(bool on)
{
    g_playerDontRun = on;
    return true;
}

bool SetPlayerControlsPaused(bool pause, bool flag)
{
    g_playerControlsPaused = pause;
    if (pause && flag) {
        g_playerHeldInputB = 0x7fff;
        g_playerHeldInputA = 0x7fff;
    } else {
        g_playerHeldInputB = 0;
        g_playerHeldInputA = 0;
    }
    return true;
}

double GetScriptTime()
{
    return g_game->GetTime();
}

void ERecordPlayback::StopRecording()
{
    m_stopRecording = true;
}

void ERecordPlayback::StopPlayback()
{
    m_stopPlayback = true;
}

void EFreezeManager::SetInstaThaw()
{
    m_instaThaw = true;
}

int EPhysics::GetCollisionType()
{
    return m_collideType;
}

ELogFile::ELogFile()
{
    m_handle = 0;
    m_open = false;
}

ELogFile::~ELogFile()
{
}

// the mode argument is not used
bool ELogFile::OpenLog(const char *path, int mode) // 0x006aaea0
{
    if (g_fileManagerReady) {
        m_handle = g_diagnosticFileFactory->Open(path, 0x400, 0);
        if (m_handle) {
            m_open = true;
            return true;
        }
    }
    return false;
}

bool ELogFile::Close()
{
    m_open = false;
    if (m_handle) {
        m_handle->Close();
        m_handle = 0;
    }
    return true;
}

unsigned int ELogFile::Read(void *data, unsigned int size, unsigned int count) // 0x006aaf30
{
    DiagnosticFile *file = m_handle;
    return file->Read(data, size * count) / size;
}

unsigned int ELogFile::CloseLog() // 0x006aaf70
{
    return m_handle->GetFilesize();
}

unsigned int ELogFile::ReadLine(char *buf, unsigned int cap) // 0x006aaf90
{
    char *ptr = buf;
    unsigned int count = 0;
    while (count < cap) {
        if (!Read(ptr, 1, 1))
            break;
        if (*ptr == '\r') {
            char lf;
            Read(&lf, 1, 1);
            break;
        }
        if (*ptr == 0 || *ptr == '\n')
            break;
        ptr++;
        count++;
    }
    return count;
}

const char *ELogFile::GetName() // 0x006ab020
{
    const char *name = m_handle->m_name;
    return name;
}

struct EFileBytes {
    void *operator new[](size_t size) { return _aligned_malloc(size, 16); }
    char m_byte;
};

unsigned int ELogFile::WriteToLog(void **out) // 0x006ab040
{
    unsigned int size = CloseLog();
    if (size) {
        char *buf = (char *)new EFileBytes[size];
        *out = buf;
        return Read(buf, 1, size);
    }
    return 0;
}

void SetFileManagerReady(bool ready) // 0x006ab0a0
{
    g_fileManagerReady = ready;
}

EMemFile::EMemFile() // 0x006ab0b0
{
    m_open = false;
    m_data = 0;
    m_size = 0;
}

EMemFile::~EMemFile() // 0x006ab0e0
{
    Close();
}

bool EMemFile::Open(void *data, unsigned int size, bool unknown, bool owned) // 0x006ab100
{
    if (m_data)
        return false;
    m_data = (char *)data;
    m_size = size;
    m_current = (char *)data;
    m_position = 0;
    m_open = unknown;
    m_owned = owned;
    return true;
}

void EMemFile::Close() // 0x006ab160
{
    if (m_data) {
        if (m_owned) {
            void *p = m_data;
            _aligned_free(p);
        }
        m_data = 0;
        m_current = 0;
        m_size = 0;
        m_position = 0;
    }
}

unsigned int EMemFile::Read(void *data, unsigned int size, unsigned int count) // 0x006ab1c0
{
    if (!m_data)
        return 0;
    unsigned int total = size * count;
    if (m_position + total > m_size)
        total = m_size - m_position;
    memcpy(data, m_current, total);
    m_current += total;
    m_position += total;
    return total;
}

unsigned int EMemFile::Seek(int offset, int origin) // 0x006ab240
{
    if (!m_data)
        return 0;
    switch (origin) {
    case 0:
        if (offset < 0)
            offset = 0;
        if ((unsigned int)offset > m_size)
            offset = m_size;
        m_position = offset;
        break;
    case 2:
        if (offset > 0)
            offset = 0;
        else if (offset < -(int)m_size)
            offset = -(int)m_size;
        m_position = m_size + offset;
        break;
    case 1:
        if (m_position + offset < 0)
            m_position = 0;
        else if (m_position + offset > m_size)
            m_position = m_size;
        else
            m_position += offset;
        break;
    }
    m_current = m_data + m_position;
    return m_position;
}

unsigned int EMemFile::ReadString(char *buf, int cap) // 0x006ab340
{
    if (m_open)
        return 0;
    char *s = m_current;
    unsigned int a = m_position;
    int m = 0;
    while (m_position != m_size && *s != 0 && *s != '\n' && m < cap - 1) {
        if (*s != '\r') {
            buf[m] = *s;
            m++;
        }
        m_position++;
        s++;
    }
    buf[m] = 0;
    if (m_position != m_size && *s == '\n') {
        s++;
        m_position++;
    }
    m_current = s;
    return m_position - a;
}

static inline int ClampSeekPos(int v, int lo, int hi)
{
    if (v < lo)
        return lo;
    else if (v > hi)
        return hi;
    else
        return v;
}

class EAltMemFile : public DiagnosticFile {
public:
    void *operator new(size_t size) { return _aligned_malloc(size, 16); }
    EAltMemFile(void *data, unsigned int size, int mode)
        : m_data((char *)data), m_size(size), m_position(0), m_owned(mode == 1) {}
    virtual ~EAltMemFile() // 0x006ab690
    {
        if (m_owned) {
            void *p = m_data;
            _aligned_free(p);
        }
        m_data = 0;
    }
    virtual unsigned int Read(void *data, unsigned int size); // 0x006ab540
    virtual unsigned int Write(const void *data, unsigned int size) { return 0; } // 0x006ab650
    virtual unsigned int Seek(int offset, int origin); // 0x006ab5b0
    virtual unsigned int GetFilesize() { return m_size; } // 0x006ab660
    virtual __int64 GetFiletime() { return 0; } // 0x006ab680

    char *m_data;                   // 0x08
    unsigned int m_size;            // 0x0c
    unsigned int m_position;        // 0x10
    bool m_owned;                   // 0x14
};

DiagnosticFile *CreateRAMFile(void *data, unsigned int size, int mode) // 0x006ab430
{
    return new EAltMemFile(data, size, mode);
}

DiagnosticFile *CreateRAMFileFromFile(DiagnosticFile *file) // 0x006ab4a0
{
    unsigned int pos = file->Seek(0, 1);
    unsigned int size = file->GetFilesize();
    char *buf = (char *)new EFileBytes[size];
    file->Seek(0, 0);
    file->Read(buf, size);
    file->Seek(pos, 0);
    return CreateRAMFile(buf, size, 1);
}

unsigned int EAltMemFile::Read(void *data, unsigned int size) // 0x006ab540
{
    int left = m_size - m_position;
    int count = (int)size < left ? (int)size : left;
    memcpy(data, m_data + m_position, size);
    m_position += count;
    return count;
}

unsigned int EAltMemFile::Seek(int offset, int origin) // 0x006ab5b0
{
    int target;
    switch (origin) {
    case 0:
        target = offset;
        break;
    case 1:
        target = m_position + offset;
        break;
    case 2:
        target = m_size - offset;
        break;
    default:
        return (unsigned int)-1;
    }
    int limit = m_size;
    if (ClampSeekPos(target, 0, limit) != target)
        return (unsigned int)-1;
    m_position = target;
    return m_position;
}

bool GameApp::CamerasEnabled()
{
    return m_camerasEnabled && GetCamera()->GetType() != 0;
}

void EModelFragManager::Palettize()
{
}

void EScriptVM::Break(const char *msg, int flags)
{
}
