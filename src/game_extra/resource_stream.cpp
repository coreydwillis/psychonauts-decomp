// File-backed resource input; stream class names are confirmed by RTTI.
#include "diagnostic.h"
#include "engine.h"
#include "stream.h"
#include "file_stream.h"
#include <string.h>

void EStream::ReadString(char *data, int capacity)
{
    int length;
    if (IsWriting()) {
        int size = strlen(data);
        length = size + 1;
    }
    Read(&length, 4);
    if (length && length < capacity) {
        Transfer(data, length);
    } else {
        Transfer((char *)0, length);
        if (IsReading())
            *data = 0;
    }
}

void EStream::ReadString2b(char *data, int capacity)
{
    unsigned short length;
    if (IsWriting()) {
        int size = strlen(data);
        length = size + 1;
    }
    Read(&length, 2);
    if (length && length < capacity) {
        Transfer(data, length);
    } else {
        Transfer((char *)0, length);
        if (IsReading())
            *data = 0;
    }
}

const char *EFileStream::GetName()
{
    const char *name = m_file->m_name;
    return name;
}

void EFileReader::Read(void *data, unsigned int size)
{
    ReadBytes(data, size);
}

void EFileReader::ReadBytes(void *data, unsigned int size)
{
    if (data) {
        if (m_file->Read(data, size) != size)
            m_error = true;
    } else {
        m_file->Seek(size, 1);
    }
}

class MeshResourceReader {
public:
    void *LoadFile(const char *name, int flags);
    void *ReadResource(EFileReader *reader, int flags);
};

void *MeshResourceReader::LoadFile(const char *name, int flags)
{
    DiagnosticFile *file = g_diagnosticFileFactory->Open(name, 0x400, 0);
    if (!file)
        return 0;
    EFileReader reader(file, 1);
    return ReadResource(&reader, flags);
}

ResourceListPool *AllocateResourceListPool(ResourceListPool **head,
                                         unsigned int count, unsigned int stride)
{
#if defined(_MSC_VER) && defined(_M_IX86)
    void *pool = _aligned_malloc(count * stride + 8, 16);
#else
    void *pool = _aligned_malloc(count * stride + sizeof(ResourceListPool), 16);
#endif
    ResourceListPool *memory = (ResourceListPool *)pool;
    memory->m_next = *head;
    *head = memory;
    return memory;
}

void ResourceListPool::Release()
{
    ResourceListPool *pool = this;
    while (pool) {
        ResourceListPool *block = pool;
        ResourceListPool *next = pool->m_next;
        MemFree(block);
        pool = next;
    }
}


void *ResourceList::PopFront()
{
    ResourceListNode *first = m_first;
    void *data = first->m_data;
    m_first = first->m_next;
    if (m_first)
        m_first->m_prev = 0;
    else
        m_last = 0;
    ReleaseNode(first);
    return data;
}

ResourceListNode *ResourceList::GetFromBack(unsigned int index)
{
    if (index >= m_count)
        return 0;
    ResourceListNode *node = m_last;
    while (index--)
        node = node->m_prev;
    return node;
}

ResourceListNode *ResourceList::AllocateNode(ResourceListNode *next, ResourceListNode *prev)
{
    if (!m_free) {
        ResourceListPool *pool = AllocateResourceListPool(&m_pool, m_growth, sizeof(ResourceListNode));
        ResourceListNode *freeNode = (ResourceListNode *)(pool + 1);
        freeNode += m_growth - 1;
        for (int i = m_growth - 1; i >= 0; --i, --freeNode) {
            freeNode->m_prev = m_free;
            m_free = freeNode;
        }
    }
    ResourceListNode *node = m_free;
    m_free = m_free->m_prev;
    node->m_next = next;
    node->m_prev = prev;
    ++m_count;
    node->m_data = 0;
    return node;
}

void ResourceList::ReleaseNode(ResourceListNode *node)
{
    node->m_prev = m_free;
    m_free = node;
    --m_count;
    if (!m_count)
        Clear();
}

ResourceListNode *ResourceList::PushBack(void *data)
{
    ResourceListNode *node = AllocateNode(0, m_last);
    node->m_data = data;
    if (m_last)
        m_last->m_next = node;
    else
        m_first = node;
    m_last = node;
    return node;
}

ResourceListNode *ResourceList::PushFront(void *data)
{
    ResourceListNode *node = AllocateNode(m_first, 0);
    node->m_data = data;
    if (m_first)
        m_first->m_prev = node;
    else
        m_last = node;
    m_first = node;
    return node;
}

void *ResourceList::PopBack()
{
    ResourceListNode *last = m_last;
    void *data = last->m_data;
    m_last = last->m_prev;
    if (m_last)
        m_last->m_next = 0;
    else
        m_first = 0;
    ReleaseNode(last);
    return data;
}

ResourceListNode *ResourceList::InsertAfter(ResourceListNode *position, void *data)
{
    if (!position) {
        return PushBack(data);
    }
    ResourceListNode *previous = position;
    ResourceListNode *node = AllocateNode(previous->m_next, previous);
    node->m_data = data;
    if (previous->m_next)
        previous->m_next->m_prev = node;
    else
        m_last = node;
    previous->m_next = node;
    return node;
}

ResourceListNode *ResourceList::InsertBefore(ResourceListNode *position, void *data)
{
    if (!position) {
        return PushFront(data);
    }
    ResourceListNode *previous = position;
    ResourceListNode *node = AllocateNode(previous, previous->m_prev);
    node->m_data = data;
    if (previous->m_prev)
        previous->m_prev->m_next = node;
    else
        m_first = node;
    previous->m_prev = node;
    return node;
}

void ResourceList::RemoveNode(ResourceListNode *position)
{
    ResourceListNode *node = position;
    if (node == m_last)
        m_last = node->m_prev;
    else
        node->m_next->m_prev = node->m_prev;
    if (node == m_first)
        m_first = node->m_next;
    else
        node->m_prev->m_next = node->m_next;
    ReleaseNode(node);
}

// Copy payload pointers, preserving source order and pre-insertion traversal.
void ResourceList::AppendList(const ResourceList *source)
{
    ResourceListNode *node = source->m_first;
    ResourceListNode *position = node;
    while (position) {
        ResourceListNode *current = position;
        position = position->m_next;
        PushBack(current->m_data);
    }
}

void ResourceList::PrependList(const ResourceList *source)
{
    ResourceListNode *node = source->m_last;
    ResourceListNode *position = node;
    while (position) {
        ResourceListNode *current = position;
        position = position->m_prev;
        PushFront(current->m_data);
    }
}

void ResourceList::RefillNodes()
{
    if (!m_free) {
        ResourceListPool *pool = AllocateResourceListPool(&m_pool, m_growth, sizeof(ResourceListNode));
        ResourceListNode *freeNode = (ResourceListNode *)(pool + 1);
        freeNode += m_growth - 1;
        for (int i = m_growth - 1; i >= 0; --i, --freeNode) {
            freeNode->m_prev = m_free;
            m_free = freeNode;
        }
    }
}

// The category is forwarded into MemAlloc, whose RTM inline body ignores it.
char *EStream::ReadAllocatedString(int category)
{
    int length;
    char *data;
    Read(&length, 4);
    if (length <= 1) {
        Transfer((char *)0, length);
        return 0;
    } else {
        data = (char *)MemAlloc(length, category);
        Transfer(data, length);
        return data;
    }
}

// searches toward the front, starting before start or at the back
ResourceListNode *ResourceList::FindFromBack(void *data, ResourceListNode *start) // 0x006a5670
{
    ResourceListNode *node = start;
    if (!node)
        node = m_last;
    else
        node = node->m_prev;
    for (; node; node = node->m_prev) {
        if (node->m_data == data)
            return node;
    }
    return 0;
}

#ifdef _M_IX86
int ResourceList::FindNodeIndex(ResourceListNode *node) // 0x006a56d0
{
    ResourceListNode *m = node;
    ResourceListNode *z = m_last;
    int a = 0;
    while (z) {
        if (m == z)
            return a;
        a++;
        z = z->m_prev;
    }
    return -1;
}

void ResourceList::BubbleSort(int (*cmp)(void *, void *)) // 0x006a5720
{
    bool a = true;
    while (a) {
        a = false;
        ResourceListNode *m = m_last;
        int f = 0;
        while (m && m->m_prev) {
            if (cmp(m->m_data, m->m_prev->m_data) == 1) {
                a = true;
                void *z = m->m_data;
                m->m_data = m->m_prev->m_data;
                m->m_prev->m_data = z;
            }
            m = m->m_prev;
        }
    }
}

EStream *StreamTransferRecurse(EStream *s, void *p) // 0x006a59e0
{
    if (s->IsReading())
        return s;
    return StreamTransferRecurse(s, p);
}

void EStream::ReadString1b(char *data, int capacity) // 0x006a5b60
{
    unsigned char length;
    if (IsWriting()) {
        int size = strlen(data);
        length = (unsigned char)(size + 1);
    }
    Read(&length, 1);
    if (length && length < capacity) {
        Transfer(data, length);
    } else {
        Transfer((char *)0, length);
        if (IsReading())
            *data = 0;
    }
}
#endif

