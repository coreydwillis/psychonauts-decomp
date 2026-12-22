// Scratch memory. Function names are provisional.
#include "memory_stack.h"

extern "C" __declspec(dllimport) void *__stdcall VirtualAlloc(void *address, unsigned long size, unsigned long type, unsigned long protect);
extern "C" __declspec(dllimport) int __stdcall VirtualFree(void *address, unsigned long size, unsigned long type);

extern unsigned int g_stackPages;   // 0x0079586c, provisional name

// An alignment of 0 picks one that suits the size.
void *EMemoryStack::Alloc(unsigned int size, unsigned int align) // 0x00408ca0
{
    align = align ? align : (size == 1 || size == 2) ? size : 4;
    unsigned int offset = (m_used + align - 1) & ~(align - 1);
    unsigned int top = offset + size;
    if (top > m_committed && !SetCommitted(top)) {
        return 0;
    } else {
        m_used = top;
        return m_base + offset;
    }
}

EMemoryMark::EMemoryMark(EMemoryStack *stack) // 0x00408d40
{
    m_stack = stack;
    m_used = stack->GetUsed();
    m_index = m_stack->m_markCount;
    m_stack->m_markCount++;
    m_stack->m_marks[m_index] = this;
}

EMemoryMark::~EMemoryMark() // 0x00408db0
{
    if (m_index >= 0) {
        m_stack->SetUsed(m_used);
        m_stack->m_markCount--;
        m_stack->m_marks[m_index] = 0;
    }
}

// Adds or removes pages. One spare page is kept to avoid doing so too often.
bool EMemoryStack::SetCommitted(unsigned int size) // 0x006a4b80
{
    unsigned int rounded = (size + PAGE_SIZE - 1) & ~(PAGE_SIZE - 1);
    if (rounded <= m_committed) {
        if (rounded + PAGE_SIZE < m_committed) {
            int released = VirtualFree(m_base + rounded, m_committed - rounded, 0x4000);
            g_stackPages -= (m_committed - rounded) / PAGE_SIZE;
            m_committed = rounded;
        }
        return true;
    } else {
        if (rounded > m_reserved)
            return false;
        void *page = VirtualAlloc(m_base + m_committed, rounded - m_committed, 0x1000, 4);
        if (page) {
            g_stackPages += (rounded - m_committed) / PAGE_SIZE;
            m_committed = rounded;
            return true;
        } else {
            return false;
        }
    }
}
