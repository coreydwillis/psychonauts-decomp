// Scratch memory that is handed out from a stack, and arrays that live in it. Each thread can
// have its own stack.
#ifndef PSY_MEM_STACK_H
#define PSY_MEM_STACK_H

#include "win32.h"

extern "C" WINBASEAPI void *WINAPI TlsGetValue(DWORD dwTlsIndex);

extern unsigned int g_memStackPages; // 0x0079586c

class EMemStackMark;

class EMemStack {
public:
    EMemStack(unsigned int size);   // 0x006a4ac0
    ~EMemStack();                   // 0x006a4b70
    void *Alloc(unsigned int size, unsigned int align);
    bool Commit(unsigned int size);
    void PopTo(unsigned int size)
    {
        Commit(size);
        m_used = size;
    }

    unsigned int m_reserved;        // 0x00
    unsigned int m_committed;       // 0x04
    unsigned int m_used;            // 0x08
    unsigned int m_pad0c;           // 0x0c
    unsigned char *m_base;          // 0x10
    EMemStackMark *m_marks[32];     // 0x14
    int m_markCount;                // 0x94
};

class EMemStackMark {
public:
    EMemStackMark(EMemStack *stack);
    ~EMemStackMark();

    EMemStack *m_stack;             // 0x00
    int m_slot;                     // 0x04
    unsigned int m_savedTop;        // 0x08
};

// An alignment of 0 picks one that suits the size.
inline void *EMemStack::Alloc(unsigned int size, unsigned int align) // 0x00408ca0
{
    align = align ? align : (size == 1 || size == 2) ? size : 4;
    unsigned int offset = (m_used + align - 1) & ~(align - 1);
    unsigned int top = offset + size;
    if (top > m_committed && !Commit(top)) {
        return 0;
    } else {
        m_used = top;
        return m_base + offset;
    }
}

inline EMemStackMark::EMemStackMark(EMemStack *stack) // 0x00408d40
{
    m_stack = stack;
    unsigned int top = stack->m_used;
    m_savedTop = top;
    m_slot = m_stack->m_markCount;
    m_stack->m_markCount = m_stack->m_markCount + 1;
    m_stack->m_marks[m_slot] = this;
}

inline EMemStackMark::~EMemStackMark() // 0x00408db0
{
    if (m_slot >= 0) {
        m_stack->PopTo(m_savedTop);
        m_stack->m_markCount = m_stack->m_markCount - 1;
        m_stack->m_marks[m_slot] = 0;
    }
}

extern DWORD g_memStackTls;         // 0x00795868, where a thread keeps its stack
extern EMemStack g_mainMemStack;    // 0x00795870, for threads without one

inline EMemStack *GetThreadMemStack()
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

inline void *operator new(size_t size, EMemStack *stack) { return stack->Alloc(size, 1); }

// An array in scratch memory. Nothing else may use the stack while it grows.
template <class T> class TStackArray {
public:
    TStackArray(EMemStack *stack) : m_count(0), m_mark(stack) { m_data = (T *)m_mark.m_stack->Alloc(0, sizeof(T)); }
    int Add(const T &value)
    {
        unsigned int index = m_count;
        T *added = new (m_mark.m_stack) T(value);
        m_count++;
        return index;
    }
    // The new elements are not set.
    __forceinline T *AddMany(unsigned int count)
    {
        unsigned int oldCount = m_count;
        T *added = (T *)m_mark.m_stack->Alloc(count * sizeof(T), 1);
        m_count += count;
        return m_data + oldCount;
    }
    unsigned int GetCount() { return m_count; }
    T &operator[](int i) { return m_data[i]; }

    T *m_data;                      // 0x00
    unsigned int m_count;           // 0x04
    EMemStackMark m_mark;           // 0x08
};

template <class T> class TStackArrayIterator {
public:
    TStackArrayIterator(TStackArray<T> &array) : m_array(array), m_index(0) {}
    bool IsValid() { return m_index < m_array.GetCount(); }
    void Next() { m_index++; }
    T &Get() { return m_array[m_index]; }

    TStackArray<T> &m_array;        // 0x00
    unsigned int m_index;           // 0x04
};

#endif
