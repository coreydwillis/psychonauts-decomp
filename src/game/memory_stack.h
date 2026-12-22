// Scratch memory that is handed out in order and given back all at once. Address space
// for the whole stack is reserved, and pages are added as they are needed. Names are
// provisional.
#ifndef MEMORY_STACK_H
#define MEMORY_STACK_H

class EMemoryStack {
public:
    enum { PAGE_SIZE = 0x1000, MAX_MARKS = 32 };

    void *Alloc(unsigned int size, unsigned int align);
    bool SetCommitted(unsigned int size);
    unsigned int GetUsed() { return m_used; }
    void SetUsed(unsigned int used)
    {
        SetCommitted(used);
        m_used = used;
    }

    unsigned int m_reserved;        // 0x00
    unsigned int m_committed;       // 0x04
    unsigned int m_used;            // 0x08
    int m_c;                        // 0x0c
    char *m_base;                   // 0x10
    class EMemoryMark *m_marks[MAX_MARKS];  // 0x14
    int m_markCount;                // 0x94
};

// Gives back everything that was handed out during its lifetime.
class EMemoryMark {
public:
    EMemoryMark(EMemoryStack *stack);
    ~EMemoryMark();

    EMemoryStack *m_stack;          // 0x00
    int m_index;                    // 0x04
    unsigned int m_used;            // 0x08
};

#endif
