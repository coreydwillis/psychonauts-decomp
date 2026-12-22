// A linked list with room for a fixed number of nodes, which it allocates together.
// The class name is made up.
#ifndef FIXED_LIST_H
#define FIXED_LIST_H

#include "engine.h"

struct EFixedListNode {
    EFixedListNode *m_next;         // 0x00
    void *m_data;                   // 0x04

    void *operator new[](size_t size, int category) { return _aligned_malloc(size, 16); }
    void operator delete[](void *block) { _aligned_free(block); }
};

// An entry of the array of free nodes.
struct EFixedListLink {
    EFixedListNode *m_node;

    void *operator new[](size_t size, int category) { return _aligned_malloc(size, 16); }
    void operator delete[](void *block) { _aligned_free(block); }
};

// Steps through a list. The node may be taken out while the iterator is on it.
template <class T> class TFixedListIterator {
public:
    TFixedListIterator(EFixedListNode *node) : m_node(node) {}
    bool IsDone()
    {
        if (!m_node)
            return true;
        return false;
    }
    T *Get() { return (T *)m_node->m_data; }
    void Next()
    {
        if (!m_node)
            return;
        m_node = m_node->m_next;
    }

    EFixedListNode *m_node;
};

template <class T> class TFixedList {
public:
    TFixedList(int category, unsigned int capacity) : m_nodes(0), m_free(0) { SetCapacity(category, capacity); }
    ~TFixedList()
    {
        if (m_nodes)
            delete[] m_nodes;
        if (m_free)
            delete[] m_free;
    }
    void SetCapacity(int category, unsigned int capacity)
    {
        if (m_nodes)
            delete[] m_nodes;
        m_nodes = new (category) EFixedListNode[capacity];
        if (m_free)
            delete[] m_free;
        m_free = new (category) EFixedListLink[capacity];
        m_capacity = capacity;
        Clear();
    }
    void Clear()
    {
        m_first = 0;
        m_count = 0;
        m_freeCount = m_capacity;
        for (unsigned int i = 0; i < m_capacity; i++)
            m_free[i].m_node = &m_nodes[i];
    }

    // Takes the first node with this data out of the list.
    bool Remove(T *data)
    {
        if (!m_first)
            return false;
        EFixedListNode *node = m_first;
        EFixedListNode *prev = node;
        while (node) {
            if (node->m_data == data) {
                m_count--;
                m_free[m_freeCount].m_node = node;
                m_freeCount++;
                if (node == m_first)
                    m_first = node->m_next;
                else
                    prev->m_next = node->m_next;
                return true;
            }
            prev = node;
            node = node->m_next;
        }
        return false;
    }
    TFixedListIterator<T> Begin() { return TFixedListIterator<T>(m_first); }

    EFixedListNode *m_first;        // 0x00
    EFixedListNode *m_nodes;        // 0x04, owned
    EFixedListLink *m_free;         // 0x08, owned, the nodes that are not in the list
    unsigned int m_count;           // 0x0c
    unsigned int m_freeCount;       // 0x10
    unsigned int m_capacity;        // 0x14
};

#endif
