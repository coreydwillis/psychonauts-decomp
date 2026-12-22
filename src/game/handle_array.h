// An array of values that are found by a handle. The handle holds the index of the value and a
// number that tells it from the ones that had the index before. All names are provisional.
#ifndef PSY_HANDLE_ARRAY_H
#define PSY_HANDLE_ARRAY_H

#include "engine.h"

template <class T> struct THandleSlot {
    T m_value;                      // 0x00
    // Bit 0 is set while the slot is free. The others are the next free slot, or the number of
    // the handle.
    unsigned short m_state;         // 0x04
};

template <class T> class THandleArray : public TArray<THandleSlot<T> > {
public:
    enum { NONE = 0x7fff, FIRST_NUMBER = 0x4000, FIXED_SIZE = false, UNCHECKED = false, KEEP_MEMORY = false };

    THandleArray(int category) : TArray<THandleSlot<T> >(category, false)       // 0x00488ca0
    {
        m_used = 0;
        m_firstFree = NONE;
        m_nextNumber = FIRST_NUMBER;
    }
    void *Alloc(unsigned int *handle)       // 0x00488b80
    {
        int pos;
        if (m_firstFree == NONE) {
            if (this->m_count >= this->m_capacity && FIXED_SIZE)
                return 0;
            else if (this->GetCount() >= NONE)
                return 0;
            pos = this->AddRaw(sizeof(THandleSlot<T>), 1, false);
        } else {
            pos = m_firstFree;
            m_firstFree = ((THandleSlot<T> *)this->m_data)[pos].m_state >> 1 & 0x7fff;
        }
        THandleSlot<T> *slot = &((THandleSlot<T> *)this->m_data)[pos];
        unsigned short serial = m_nextNumber++;
        slot->m_state = (serial & 0x7fff) << 1;
        m_used++;
        *handle = ((serial & 0x7fff) << 16) | (pos & 0x7fff);
        return slot;
    }
    void Free(unsigned int handle)          // 0x00488940
    {
        unsigned short pos = handle & 0x7fff;
        THandleSlot<T> *slot = &((THandleSlot<T> *)this->m_data)[pos];
        slot->m_state = (m_firstFree & 0x7fff) << 1 | 1;
        m_firstFree = pos;
        m_used--;
    }
    bool IsUsed(unsigned int handle)        // 0x004889a0
    {
        if (UNCHECKED)
            return true;
        unsigned short pos = handle & 0x7fff;
        unsigned short serial = (handle >> 16) & 0x7fff;
        if (pos >= this->GetCount())
            return false;
        THandleSlot<T> *slot = &((THandleSlot<T> *)this->m_data)[pos];
        if (slot->m_state & 1)
            return false;
        if ((unsigned short)(slot->m_state >> 1 & 0x7fff) != serial)
            return false;
        return true;
    }
    T &GetValue(unsigned int handle) { return (*this)[(unsigned short)(handle & 0x7fff)].m_value; }
    void RemoveAll()
    {
        if (KEEP_MEMORY)
            this->m_count = 0;
        else
            this->Reserve(sizeof(THandleSlot<T>), 0);
        m_firstFree = NONE;
        m_used = 0;
    }

    unsigned short m_used;          // 0x0c
    unsigned short m_firstFree;     // 0x0e
    unsigned short m_nextNumber;    // 0x10
};

template <class T> void *operator new(size_t size, THandleArray<T> &array, unsigned int *handle) // 0x00488b60
{
    return array.Alloc(handle);
}

template <class T> class THandleArrayIterator {
public:
    THandleArrayIterator(THandleArray<T> &array) : m_array(array), m_index(-1) { THandleArrayIterator &first = ++*this; }
    bool IsValid() { return m_index < m_array.GetCount(); }
    THandleArrayIterator &operator++()      // 0x00488a30
    {
        while (true) {
            m_index++;
            if (m_index >= m_array.m_count) {
                m_index = m_array.m_count;
                break;
            }
            if (!(((THandleSlot<T> *)m_array.m_data)[m_index].m_state & 1))
                break;
        }
        return *this;
    }
    T &Get() { return m_array[m_index].m_value; }

    THandleArray<T> &m_array;       // 0x00
    unsigned int m_index;           // 0x04
};

#endif
