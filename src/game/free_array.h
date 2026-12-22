// An array whose elements keep their place. The places of removed elements are used again: they
// form a list through the last member of each element.
#ifndef PSY_FREE_ARRAY_H
#define PSY_FREE_ARRAY_H

#include "engine.h"

template <class T> class TFreeArray : public EArrayBase {
public:
    enum { END_OF_LIST = -2, IN_USE = -1 };

    TFreeArray(int category);
    int TakePlace();
    void Remove(int index)
    {
        ((T *)m_data)[index].~T();
        ((T *)m_data)[index].m_nextFree = m_firstFree;
        m_firstFree = index;
    }
    T &operator[](int i) { return ((T *)m_data)[i]; }
    void Expect(int count)
    {
        if (m_capacity < (unsigned int)count)
            Reserve(sizeof(T), count);
    }

    int m_firstFree;                // 0x0c
};

// m_data is not set here. That does no harm in the game, whose two scenes are global objects and start as zero.
template <class T> TFreeArray<T>::TFreeArray(int category) : EArrayBase(category, false)
{
    m_firstFree = END_OF_LIST;
}

template <class T> int TFreeArray<T>::TakePlace()
{
    int index;
    if (m_firstFree == END_OF_LIST)
        index = AddRaw(sizeof(T), 1, false);
    else {
        index = m_firstFree;
        m_firstFree = ((T *)m_data)[index].m_nextFree;
    }
    ((T *)m_data)[index].m_nextFree = IN_USE;
    return index;
}

template <class T> void *operator new(size_t size, TFreeArray<T> &array, int *index)
{
    int place = array.TakePlace();
    if (index)
        *index = place;
    return &array[place];
}

#endif
