// A stream that reads from a block of memory.
#include <string.h>
#include "engine.h"
#include "stream.h"

EMemReader::EMemReader(char *data, int size, int mode) // 0x006a5e70
    : m_data(data), m_size(size), m_position(0), m_ownsData(mode == 1)
{
}

EMemReader::EMemReader(EMemBuf4 *buf) // 0x006a5f00
    : m_data(buf->m_data), m_size(buf->m_size), m_position(0), m_ownsData(false)
{
}

EMemReader::EMemReader(EMemBuf8 *buf) // 0x006a5f60
    : m_data(buf->m_data), m_size(buf->m_size), m_position(0), m_ownsData(false)
{
}

EMemReader::EMemReader(TArray<char> *data) // 0x006a5fc0
    : m_data(&(*data)[0]), m_size(data->GetCount()), m_position(0), m_ownsData(false)
{
}

EMemReader::~EMemReader() // 0x006a6030
{
    if (m_ownsData)
        delete[] (EMemStorage *)m_data;
}

// OB-019 (docs/original-bugs.md): a read past the end moves the position to the end, but
// still copies the full size.
void EMemReader::ReadBytes(void *data, int size) // 0x006a6070
{
    int left = m_size - m_position;
    int count = size < left ? size : left;
    if (data)
        memcpy(data, m_data + m_position, size);
    m_position += count;
}

void EMemReader::Read(void *data, unsigned int size) // 0x006a60e0
{
    ReadBytes(data, size);
}

EStream &Transfer(EStream &stream, TArray<Vector3> &array) // 0x00422970
{
    int count;
    if (stream.IsReading()) {
        stream.Read(&count, 4);
        array.SetCount(count, true);
    } else {
        count = array.GetCount();
        stream.Read(&count, 4);
    }
    stream.TransferBytes(&array[0], count * sizeof(Vector3));
    return stream;
}
