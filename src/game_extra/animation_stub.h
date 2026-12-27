// An animation that may be only partly in memory. Class and field names are provisional.
#ifndef ANIMATION_STUB_H
#define ANIMATION_STUB_H

#include <new>
#include <string.h>
#include "engine.h"
#include "buffer_owners.h"
#include "resource_cache.h"

struct AnimationHeader {
    unsigned int m_version;
    unsigned char m_field4, m_field5, m_field6, m_field7;
    unsigned int m_field8, m_fieldc, m_field10;
    union {
        unsigned int m_flags;
        struct { unsigned int m_format : 2; unsigned int m_otherFlags : 30; };
    };
};

// The keys of the tracks. Times are frame numbers.
#pragma pack(push, 2)
struct EVectorKey {
    unsigned short m_time;          // 0x00
    EZeroVector3 m_value;           // 0x02
};

struct EIdentityQuat : public EQuat {
    EIdentityQuat() { x = 0.0f; y = 0.0f; z = 0.0f; w = 1.0f; }
};

struct ERotationKey {
    unsigned short m_time;          // 0x00
    EIdentityQuat m_value;          // 0x02
};

struct EPackedQuat {
    EPackedQuat() { m_low = 0; m_high = 0; }
    void Pack(const EQuat &q);      // 0x0069fe90, provisional name
    EQuat Unpack() const;           // 0x006a00a0, provisional name

    int m_low;                      // 0x00
    short m_high;                   // 0x04
};

struct EPackedRotationKey {
    unsigned short m_time;          // 0x00
    EPackedQuat m_value;            // 0x02
};
#pragma pack(pop)

struct AnimationTrack {
    enum { POSITION, ROTATION, SCALE, PACKED_ROTATION };

    EVec3 GetVector(float time, unsigned short *hint);        // 0x00497850
    EVec3 GetLastVector();                                    // 0x00497940
    EQuat GetRotation(float time, unsigned short *hint);        // 0x00497980
    EQuat GetPackedRotation(float time, unsigned short *hint);  // 0x00497a60

    unsigned short GetLastVectorTime() { return ((EVectorKey *)m_data)[m_count - 1].m_time; }
    unsigned short GetLastRotationTime() { return ((ERotationKey *)m_data)[m_count - 1].m_time; }

    unsigned short m_count, m_capacity;
    unsigned char *m_data;
};

// The tracks of one bone.
struct AnimationTrackSet {
    unsigned short GetLastPositionTime() { return m_positions->GetLastVectorTime(); }
    unsigned short GetLastRotationTime() { return m_rotations->GetLastRotationTime(); }
    void CopyPositionKeys(TArray<unsigned char> &to, int size) { memcpy(to.m_data, m_positions->m_data, size); }

    AnimationTrack *m_positions;        // 0x00
    AnimationTrack *m_scales;           // 0x04
    AnimationTrack *m_rotations;        // 0x08
    AnimationTrack *m_packedRotations;  // 0x0c
};

class ESkelAnimShared_495b20 {
public:
    ESkelAnimShared_495b20();
    ~ESkelAnimShared_495b20();
    POOL_ELEMENT_DELETE
    bool Init(const char *name);    // 0x00495bf0
    void InitAsStub(const char *name, class EFileReader *reader);  // 0x00495e60
    void ReloadData(void *data, int size);      // 0x00496730
    bool InitFromFile(EFileReader *reader, int size);       // 0x00496190
    void ReadHeader(EFileReader *reader);
    void ReadData(class EMemReader *in);          // 0x004974c0
    AnimationTrackSet *ReadData_Joint(EMemReader *in);    // 0x004975e0
    void ShortenTimes(TArray<unsigned char> *data);     // 0x00496880
    void AddTimesToSingleKeys(TArray<unsigned char> *data);     // 0x00496c30
    void AddUpRootMotion(TArray<unsigned char> *data);  // 0x00497090
    void ReduceKeys(TArray<unsigned char> *data);   // 0x00497b20
    unsigned char GetNumJoints();                    // 0x004964f0
    unsigned int GetNumLoadedJoints();                 // 0x00496510
    unsigned short GetLoadedDeltaTransLength();                   // 0x00496820
    void SetSourceName(const char *name) { m_sourceName = CopyFileName(name, 9); }
    bool HasRootMotion()
    {
        return m_header.m_format == 1 || m_header.m_format == 2 ? true : false;
    }
    void CalculateMemUsage();
    int GetRefCount();                 // 0x004964b0
    void DiscardData();                  // 0x00496530
    const char *GetName() const { return m_name; }
    void SetFormat(unsigned int format) { m_header.m_flags = (m_header.m_flags & ~3) | format; }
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
    EEventAnim *m_events;        // 0x58, owned
    EBlendAnimShared_48bc10 *m_blend;         // 0x5c, owned
    unsigned int m_field60, m_field64;
    unsigned char m_isPermanent : 1;    // 0x68
    unsigned char m_isReduced : 1;      // only the first frame is in memory
    unsigned char m_isStreamed : 1;
};

#endif
