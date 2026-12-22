// Page-committed linear scratch-memory stack and RAII scope mark
// reconstructed from the supported Steam PE32 (EMemStack.cpp).
#include "win32.h"
#include "mem_stack.h"

#define MEM_COMMIT     0x1000
#define MEM_DECOMMIT   0x4000
#define PAGE_READWRITE 0x04

extern "C" {
WINBASEAPI void *WINAPI VirtualAlloc(void *lpAddress, SIZE_T dwSize, DWORD flAllocationType, DWORD flProtect);
WINBASEAPI int WINAPI VirtualFree(void *lpAddress, SIZE_T dwSize, DWORD dwFreeType);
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
