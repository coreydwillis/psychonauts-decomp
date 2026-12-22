// An animation that may be only partly in memory. Class and field names are provisional.
#ifndef ANIMATION_STUB_H
#define ANIMATION_STUB_H

#include <new>
#include "engine.h"
#include "buffer_owners.h"

struct AnimationHeader {
    unsigned int m_version;
    unsigned char m_field4, m_field5, m_field6, m_field7;
    unsigned int m_field8, m_fieldc, m_field10;
    union {
        unsigned int m_flags;
        struct { unsigned int m_format : 2; unsigned int m_otherFlags : 30; };
    };
};

struct AnimationTrack {
    unsigned short m_count, m_capacity;
    unsigned char *m_data;
};
struct AnimationTrackSet {
    AnimationTrack *m_track;
    unsigned int unknown4[3];
};

template <class T> class AnimationArray : public TArray<T> {
public:
    void Resize(unsigned int count, bool exact);
};

template <class T> void AnimationArray<T>::Resize(unsigned int count, bool exact)
{
    if (!__is_class(T)) {
        if (exact || count > this->m_capacity)
            this->Reserve(sizeof(T), count + (exact ? 0 : ((count * 3) >> 3) + 16));
        this->m_count = count;
    } else if (count > this->m_count) {
        if (exact || count > this->m_capacity)
            this->Reserve(sizeof(T), count + (exact ? 0 : ((count * 3) >> 3) + 16));
        for (unsigned int i = this->m_count; i < count; ++i)
            new (&((T *)this->m_data)[i]) T;
        this->m_count = count;
    } else if (count < this->m_count) {
        for (unsigned int j = count; j < this->m_count; ++j)
            ((T *)this->m_data)[j].~T();
        this->m_count = count;
        if (exact)
            this->Reserve(sizeof(T), count);
    }
}

class AnimationStub {
public:
    AnimationStub();
    ~AnimationStub();
    POOL_ELEMENT_DELETE
    void ReadHeader(class EFileReader *reader);
    void RecalculateBytes();
    int GetUsers();                 // 0x004964b0
    void Reduce();                  // 0x00496530
    unsigned int GetBytes() const { return m_bytes; }
    int GetReferences() const { return m_references; }
    bool IsPermanent() const { return m_isPermanent; }
    bool IsReduced() const { return m_isReduced; }

    AnimationHeader m_header;       // 0x00
    char *m_name;                   // 0x18
    char *m_sourceName;             // 0x1c
    unsigned int m_bytes;           // 0x20
    unsigned short m_field24, m_field26;
    float m_priority;               // 0x28
    unsigned int m_lastUsed;        // 0x2c, milliseconds
    int m_references;               // 0x30
    TArray<AnimationTrackSet> m_sets;   // 0x34
    TArray<AnimationTrack> m_tracks;    // 0x40
    TArray<unsigned char> m_payload;    // 0x4c
    EOwner_5e5340 *m_events;        // 0x58, owned
    EOwner_48bc10 *m_blend;         // 0x5c, owned
    unsigned int m_field60, m_field64;
    unsigned char m_isPermanent : 1;    // 0x68
    unsigned char m_isReduced : 1;      // only the first frame is in memory
    unsigned char m_isStreamed : 1;
};

#endif
