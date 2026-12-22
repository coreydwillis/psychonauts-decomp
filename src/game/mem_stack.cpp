// Page-committed linear scratch-memory stack and RAII scope mark
// reconstructed from the supported Steam PE32 (EMemStack.cpp).
#include "win32.h"

#define MEM_COMMIT     0x1000
#define MEM_DECOMMIT   0x4000
#define PAGE_READWRITE 0x04

extern "C" {
WINBASEAPI void *WINAPI VirtualAlloc(void *lpAddress, SIZE_T dwSize, DWORD flAllocationType, DWORD flProtect);
WINBASEAPI int WINAPI VirtualFree(void *lpAddress, SIZE_T dwSize, DWORD dwFreeType);
}

extern unsigned int g_memStackPages; // 0x0079586c

class EMemStackMark;

class EMemStack {
public:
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
void *EMemStack::Alloc(unsigned int size, unsigned int align) // 0x00408ca0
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

EMemStackMark::EMemStackMark(EMemStack *stack) // 0x00408d40
{
    m_stack = stack;
    unsigned int top = stack->m_used;
    m_savedTop = top;
    m_slot = m_stack->m_markCount;
    m_stack->m_markCount = m_stack->m_markCount + 1;
    m_stack->m_marks[m_slot] = this;
}

EMemStackMark::~EMemStackMark() // 0x00408db0
{
    if (m_slot >= 0) {
        m_stack->PopTo(m_savedTop);
        m_stack->m_markCount = m_stack->m_markCount - 1;
        m_stack->m_marks[m_slot] = 0;
    }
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
