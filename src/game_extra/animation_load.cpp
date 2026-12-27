// Loads animations and reads their tracks. Files of version 200 are changed to the layout of
// version 201 first. The names of the functions are provisional.
#include <string.h>
#include "engine.h"
#include "classes.h"
#include "file_stream.h"
#include "resource_cache.h"
#include "animation_stub.h"

enum { OLD_VERSION = 200 };

DiagnosticFile *OpenMemoryFile(void *data, unsigned int size, int mode);    // 0x006ab430

inline unsigned short Max(unsigned short a, unsigned short b) { return a > b ? a : b; }

bool ESkelAnimShared_495b20::Init(const char *name) // 0x00495bf0
{
    DiagnosticFile *file = 0;
    m_name = CopyFileName(name, 9);
    int bytes;
    int len = strlen(name);
    if (len == 0)
        goto failed;
    if (!file) {
        file = g_diagnosticFileFactory->Open(name, 0x400, 0);
        if (!file)
            goto failed;
    }
    bytes = file->GetFilesize();
    {
        EFileReader reader(file, 0);
        if (!InitFromFile(&reader, bytes))
            goto failed;
    }
    if (m_header.m_version == OLD_VERSION) {
        m_field26 = 1;
        if (m_sets[0].m_positions) {
            m_field26 = Max(m_field26, m_sets[0].GetLastPositionTime());
        }
        if (m_sets[0].m_rotations) {
            m_field26 = Max(m_field26, m_sets[0].GetLastRotationTime());
        }
    }
    m_field24 = m_field26;
    file->Close();
    return true;
failed:
    if (file)
        file->Close();
    return false;
}

// Loads only the movement of the root bone.
void ESkelAnimShared_495b20::InitAsStub(const char *name, EFileReader *reader) // 0x00495e60
{
    m_name = CopyFileName(name, 9);
    reader->ReadBytes(&m_field60, 4);
    reader->ReadBytes(&m_field64, 4);
    char source[0x104];
    reader->StreamString_2b(source, sizeof(source));
    m_sourceName = CopyFileName(source, 9);
    ReadHeader(reader);
    bool moves = HasRootMotion();
    if (moves) {
        unsigned short unknown;
        unsigned short keys;
        reader->ReadBytes(&unknown, 2);
        reader->ReadBytes(&keys, 2);
        int size = keys * sizeof(EVectorKey);
        m_payload.SetCount(size, true);
        reader->ReadBytes(m_payload.m_data, size);
        m_tracks.SetCount(1, true);
        AnimationTrack *movement = &m_tracks[0];
        movement->m_count = keys;
        movement->m_capacity = keys;
        movement->m_data = &m_payload[0];
        m_sets.SetCount(1, true);
        memset(&m_sets[0], 0, sizeof(AnimationTrackSet));
        m_sets[0].m_positions = movement;
    }
    CalculateMemUsage();
}

// Not matched yet: only the stack space is different.
bool ESkelAnimShared_495b20::InitFromFile(EFileReader *reader, int size) // 0x00496190
{
    size += reader->GetFile()->Seek(0, 1);
    ReadHeader(reader);
    size -= reader->GetFile()->Seek(0, 1);
    m_payload.SetCount(size, true);
    reader->ReadBytes(m_payload.m_data, size);
    if (!m_sourceName)
        SetSourceName((const char *)m_payload.m_data + 4);    // the name of the first bone
    if (m_header.m_version == OLD_VERSION) {
        ShortenTimes(&m_payload);
        AddTimesToSingleKeys(&m_payload);
        AddUpRootMotion(&m_payload);
    }
    m_payload.Trim();
    {
        EMemReader in((TArray<char> *)&m_payload);
        ReadData(&in);
    }
    CalculateMemUsage();
    return true;
}

int ESkelAnimShared_495b20::GetRefCount() // 0x004964b0
{
    return m_references + (m_blend ? m_blend->GetUsers() : 0);
}

unsigned char ESkelAnimShared_495b20::GetNumJoints() // 0x004964f0
{
    return m_header.m_field4;
}

unsigned int ESkelAnimShared_495b20::GetNumLoadedJoints() // 0x00496510
{
    return m_sets.GetCount();
}

// Keeps only the movement of the root bone.
// Not matched yet: the original calls Clear for the tracks and the payload, here it is inlined.
void ESkelAnimShared_495b20::DiscardData() // 0x00496530
{
    if (m_isReduced)
        return;
    m_isReduced = true;
    bool hasRoot = HasRootMotion();
    if (hasRoot && m_sets[0].m_positions) {
        TArray<unsigned char> root(9, false);
        int count = m_sets[0].m_positions->m_count;
        int size = count * sizeof(EVectorKey);
        root.SetCount(size, true);
        m_sets[0].CopyPositionKeys(root, size);
        SwapArrays(&root, &m_payload);
        m_tracks.SetCount(1, true);
        AnimationTrack *movement = &m_tracks[0];
        movement->m_capacity = count;
        movement->m_count = count;
        movement->m_data = &m_payload[0];
        m_sets.SetCount(1, true);
        memset(&m_sets[0], 0, m_sets.GetCapacity() * sizeof(AnimationTrackSet));
        m_sets[0].m_positions = movement;
    } else {
        m_sets.Clear();
        m_tracks.Clear();
        m_payload.Clear();
    }
    CalculateMemUsage();
}

void ESkelAnimShared_495b20::ReloadData(void *data, int size) // 0x00496730
{
    m_isStreamed = false;
    m_isReduced = false;
    m_sets.Clear();
    DiagnosticFile *file = OpenMemoryFile(data, size, 0);
    EFileReader input(file, 0);
    InitFromFile(&input, size);
    file->Close();
}

unsigned short ESkelAnimShared_495b20::GetLoadedDeltaTransLength() // 0x00496820
{
    if (m_sets.GetCount() < 1)
        return 0;
    AnimationTrack *positions = m_sets[0].m_positions;
    if (!positions)
        return 0;
    return positions->GetLastVectorTime();
}

// The first step from version 200: times have 16 bits instead of 32.
void ShortenTrackTimes(ESkelAnimShared_495b20 *anim, EKeyframeChannelQuatComp *out, EMemReader *in);
void ShortenTimes(ESkelAnimShared_495b20 *anim, EKeyframeChannelQuatComp *out, EMemReader *in);

void ESkelAnimShared_495b20::ShortenTimes(TArray<unsigned char> *data) // 0x00496880
{
    TArray<unsigned char> bytes(9, false);
    EMemReader reader((TArray<char> *)data);
    EKeyframeChannelQuatComp writer(&bytes);
    ::ShortenTimes(this, &writer, &reader);
    SwapArrays(&bytes, data);
}

// Copies a bone with its tracks and its children.
void ShortenTimes(ESkelAnimShared_495b20 *anim, EKeyframeChannelQuatComp *out, EMemReader *in) // 0x00496920
{
    int curLength;
    in->ReadBytes(&curLength, 4);
    out->TransferBytes(&curLength, 4);
    out->Put(in->GetCurrent(), curLength);
    in->Skip(curLength);
    unsigned short tracks;
    in->ReadBytes(&tracks, 2);
    out->TransferBytes(&tracks, 2);
    for (unsigned short i = 0; i < tracks; i++)
        ShortenTrackTimes(anim, out, in);
    unsigned short children;
    in->ReadBytes(&children, 2);
    out->TransferBytes(&children, 2);
    for (unsigned short j = 0; j < children; j++)
        ShortenTimes(anim, out, in);
}

void ShortenTrackTimes(ESkelAnimShared_495b20 *anim, EKeyframeChannelQuatComp *out, EMemReader *in) // 0x00496a70
{
    int total = 0;
    unsigned short kind;
    in->ReadBytes(&kind, 2);
    out->TransferBytes(&kind, 2);
    int bytes;
    switch (kind) {
    case AnimationTrack::POSITION:
        bytes = sizeof(EVec3);
        break;
    case AnimationTrack::SCALE:
        bytes = sizeof(EVec3);
        break;
    case AnimationTrack::ROTATION:
        bytes = sizeof(EQuat);
        break;
    case AnimationTrack::PACKED_ROTATION:
        bytes = sizeof(EPackedQuat);
        break;
    }
    unsigned short count;
    in->ReadBytes(&count, 2);
    if (count == 0) {
        out->TransferBytes(&count, 2);
        out->Put(in->GetCurrent(), bytes);
        in->Skip(bytes);
    } else {
        out->TransferBytes(&count, 2);
        while (count) {
            int time;
            in->ReadBytes(&time, 4);
            unsigned short time16 = time;
            out->TransferBytes(&time16, 2);
            out->Put(in->GetCurrent(), bytes);
            in->Skip(bytes);
            count--;
        }
    }
}

// The second step: a track that has only a value gets one key for it.
void AddTimeToSingleKey(ESkelAnimShared_495b20 *anim, EKeyframeChannelQuatComp *out, EMemReader *in);
void AddTimesToSingleKeys(ESkelAnimShared_495b20 *anim, EKeyframeChannelQuatComp *out, EMemReader *in);

void ESkelAnimShared_495b20::AddTimesToSingleKeys(TArray<unsigned char> *data) // 0x00496c30
{
    if (m_header.m_field8 + m_header.m_fieldc + m_header.m_field10 == 0)
        return;
    TArray<unsigned char> bytes(9, false);
    EMemReader reader((TArray<char> *)data);
    EKeyframeChannelQuatComp writer(&bytes);
    ::AddTimesToSingleKeys(this, &writer, &reader);
    SwapArrays(&bytes, data);
}

void AddTimesToSingleKeys(ESkelAnimShared_495b20 *anim, EKeyframeChannelQuatComp *out, EMemReader *in) // 0x00496cf0
{
    int curLength;
    in->ReadBytes(&curLength, 4);
    out->TransferBytes(&curLength, 4);
    out->Put(in->GetCurrent(), curLength);
    in->Skip(curLength);
    unsigned short tracks;
    in->ReadBytes(&tracks, 2);
    out->TransferBytes(&tracks, 2);
    for (unsigned short i = 0; i < tracks; i++)
        AddTimeToSingleKey(anim, out, in);
    unsigned short children;
    in->ReadBytes(&children, 2);
    out->TransferBytes(&children, 2);
    for (unsigned short j = 0; j < children; j++)
        AddTimesToSingleKeys(anim, out, in);
}

void AddTimeToSingleKey(ESkelAnimShared_495b20 *anim, EKeyframeChannelQuatComp *out, EMemReader *in) // 0x00496e40
{
    int unused = 0;
    unsigned short kind;
    in->ReadBytes(&kind, 2);
    out->TransferBytes(&kind, 2);
    int keySize;
    unsigned int *numLeft = 0;
    switch (kind) {
    case AnimationTrack::POSITION:
        keySize = sizeof(EVectorKey);
        numLeft = &anim->m_header.m_field8;
        break;
    case AnimationTrack::SCALE:
        keySize = sizeof(EVectorKey);
        numLeft = &anim->m_header.m_field10;
        break;
    case AnimationTrack::ROTATION:
        keySize = sizeof(ERotationKey);
        numLeft = &anim->m_header.m_fieldc;
        break;
    case AnimationTrack::PACKED_ROTATION:
        keySize = sizeof(EPackedRotationKey);
        numLeft = 0;
        break;
    }
    unsigned short count;
    in->ReadBytes(&count, 2);
    if (count == 0) {
        count = 1;
        out->TransferBytes(&count, 2);
        EVectorKey posKey;
        ERotationKey quatKey;
        EPackedRotationKey packedKey;
        posKey.m_time = 0;
        out->TransferBytes(&posKey.m_time, 2);
        int bytes = keySize - 2;
        out->Put(in->GetCurrent(), bytes);
        in->Skip(bytes);
        (*numLeft)--;
    } else {
        out->TransferBytes(&count, 2);
        int size = count * keySize;
        out->Put(in->GetCurrent(), size);
        in->Skip(size);
    }
}

// The third step: the keys of the root bone had the distance from the key before, and get the
// distance from the start.
void AddUpTrack(ESkelAnimShared_495b20 *anim, EKeyframeChannelQuatComp *out, EMemReader *in, bool isRoot);
void AddUpRootMotion(ESkelAnimShared_495b20 *anim, EKeyframeChannelQuatComp *out, EMemReader *in, bool isRoot);

void ESkelAnimShared_495b20::AddUpRootMotion(TArray<unsigned char> *data) // 0x00497090
{
    if (m_header.m_format == 0)
        return;
    TArray<unsigned char> bytes(9, false);
    EMemReader reader((TArray<char> *)data);
    EKeyframeChannelQuatComp writer(&bytes);
    ::AddUpRootMotion(this, &writer, &reader, true);
    SwapArrays(&bytes, data);
}

void AddUpRootMotion(ESkelAnimShared_495b20 *anim, EKeyframeChannelQuatComp *out, EMemReader *in, bool isRoot) // 0x00497150
{
    int curLength;
    in->ReadBytes(&curLength, 4);
    out->TransferBytes(&curLength, 4);
    out->Put(in->GetCurrent(), curLength);
    in->Skip(curLength);
    unsigned short tracks;
    in->ReadBytes(&tracks, 2);
    out->TransferBytes(&tracks, 2);
    for (unsigned short i = 0; i < tracks; i++)
        AddUpTrack(anim, out, in, isRoot);
    unsigned short children;
    in->ReadBytes(&children, 2);
    out->TransferBytes(&children, 2);
    for (unsigned short j = 0; j < children; j++)
        AddUpRootMotion(anim, out, in, false);
}

void AddUpTrack(ESkelAnimShared_495b20 *anim, EKeyframeChannelQuatComp *out, EMemReader *in, bool isRoot) // 0x004972a0
{
    int unused = 0;
    unsigned short type;
    in->ReadBytes(&type, 2);
    out->TransferBytes(&type, 2);
    if (type == AnimationTrack::POSITION && isRoot) {
        int format = anim->m_header.m_format;
        unsigned short count;
        in->ReadBytes(&count, 2);
        out->TransferBytes(&count, 2);
        EVec3 current(0.0f, 0.0f, 0.0f);
        for (unsigned short k = 0; k < count; k++) {
            EVectorKey key;
            in->TransferBytes(&key, sizeof(key));
            switch (format) {
            case 1:
            case 3:
                current.y = 0.0f;
                current += key.m_value;
                *(EVec3 *)&key.m_value = current;
                break;
            case 2:
                current += key.m_value;
                *(EVec3 *)&key.m_value = current;
                break;
            }
            out->TransferBytes(&key, sizeof(key));
        }
    } else {
        int fKeySize;
        switch (type) {
        case AnimationTrack::POSITION:
        case AnimationTrack::SCALE:
            fKeySize = sizeof(EVectorKey);
            break;
        case AnimationTrack::ROTATION:
            fKeySize = sizeof(ERotationKey);
            break;
        case AnimationTrack::PACKED_ROTATION:
            fKeySize = sizeof(EPackedRotationKey);
            break;
        }
        unsigned short keys;
        in->ReadBytes(&keys, 2);
        out->TransferBytes(&keys, 2);
        int size = keys * fKeySize;
        out->Put(in->GetCurrent(), size);
        in->Skip(size);
    }
}

// Leaves out keys that the others give anyway, and packs rotations. The game never calls it.
int ReduceTrackKeys(ESkelAnimShared_495b20 *anim, EKeyframeChannelQuatComp *out, EMemReader *in);
void ReduceKeys(ESkelAnimShared_495b20 *anim, EKeyframeChannelQuatComp *out, EMemReader *in);
unsigned short ReduceVectorKeys(const EVectorKey *keys, int count, EVectorKey **reduced);           // 0x00498930
unsigned short ReduceRotationKeys(const ERotationKey *keys, int count, ERotationKey **reduced);     // 0x004983b0

void ESkelAnimShared_495b20::ReduceKeys(TArray<unsigned char> *data) // 0x00497b20
{
    if (!g_game->m_packRotationKeys && !g_game->m_reduceKeys)
        return;
    TArray<unsigned char> bytes(9, false);
    EMemReader reader((TArray<char> *)data);
    EKeyframeChannelQuatComp writer(&bytes);
    ::ReduceKeys(this, &writer, &reader);
    SwapArrays(&bytes, data);
}

void ReduceKeys(ESkelAnimShared_495b20 *anim, EKeyframeChannelQuatComp *out, EMemReader *in) // 0x00497bf0
{
    int len;
    in->ReadBytes(&len, 4);
    out->TransferBytes(&len, 4);
    out->Put(in->GetCurrent(), len);
    in->Skip(len);
    unsigned short count;
    in->ReadBytes(&count, 2);
    int start = out->m_position;
    out->TransferBytes(&count, 2);
    int countAdded = 0;
    for (unsigned short i = 0; i < count; i++)
        countAdded += ReduceTrackKeys(anim, out, in);
    *(unsigned short *)out->GetData(start) += countAdded;
    unsigned short bonesBelow;
    in->ReadBytes(&bonesBelow, 2);
    out->TransferBytes(&bonesBelow, 2);
    for (unsigned short j = 0; j < bonesBelow; j++)
        ReduceKeys(anim, out, in);
}

// Returns how many tracks it added.
int ReduceTrackKeys(ESkelAnimShared_495b20 *anim, EKeyframeChannelQuatComp *out, EMemReader *in) // 0x00497d70
{
    int added = 0;
    unsigned short type;
    in->ReadBytes(&type, 2);
    switch (type) {
    case AnimationTrack::POSITION:
    case AnimationTrack::SCALE: {
        out->TransferBytes(&type, 2);
        unsigned short count;
        in->ReadBytes(&count, 2);
        if (!g_game->m_reduceKeys) {
            out->TransferBytes(&count, 2);
            int size = count == 0 ? sizeof(EVec3) : count * sizeof(EVectorKey);
            out->Put(in->GetCurrent(), size);
            in->Skip(size);
        } else if (count == 0) {
            out->TransferBytes(&count, 2);
            const int size = sizeof(EVec3);
            out->Put(in->GetCurrent(), size);
            in->Skip(size);
        } else {
            int size = count * sizeof(EVectorKey);
            const EVectorKey *first = (const EVectorKey *)in->GetCurrent();
            EVectorKey *result = 0;
            unsigned short numReduced = ReduceVectorKeys(first, count, &result);
            if (numReduced > 0 && result) {
                int newSize = numReduced * sizeof(EVectorKey);
                out->TransferBytes(&numReduced, 2);
                out->TransferBytes(result, newSize);
                if (result) {
                    delete[] (EMemStorage *)result;
                    result = 0;
                }
            } else {
                int oldSize = count * sizeof(EVectorKey);
                out->TransferBytes(&count, 2);
                out->Put(in->GetCurrent(), oldSize);
            }
            in->Skip(size);
        }
        break;
    }
    case AnimationTrack::ROTATION: {
        unsigned short count;
        in->ReadBytes(&count, 2);
        if (count == 0) {
            out->TransferBytes(&type, 2);
            out->TransferBytes(&count, 2);
            const int size = sizeof(EQuat);
            out->Put(in->GetCurrent(), size);
            in->Skip(size);
        } else {
            int size = count * sizeof(ERotationKey);
            int newSize = size;
            const ERotationKey *newKeys = (const ERotationKey *)in->GetCurrent();
            ERotationKey *result = 0;
            unsigned short numReduced = 0;
            if (g_game->m_reduceKeys)
                numReduced = ReduceRotationKeys(newKeys, count, &result);
            if (numReduced > 0 && result) {
                newSize = numReduced * sizeof(ERotationKey);
                count = numReduced;
                out->TransferBytes(&type, 2);
                out->TransferBytes(&count, 2);
                out->TransferBytes(result, newSize);
                in->Skip(size);
                newKeys = result;
            } else {
                out->TransferBytes(&type, 2);
                out->TransferBytes(&count, 2);
                out->TransferBytes((void *)newKeys, newSize);
                in->Skip(size);
            }
            if (g_game->m_packRotationKeys) {
                type = AnimationTrack::PACKED_ROTATION;
                out->TransferBytes(&type, 2);
                out->TransferBytes(&count, 2);
                for (unsigned short i = 0; i < count; i++) {
                    ERotationKey rotationKey = newKeys[i];
                    EPackedRotationKey packed;
                    packed.m_time = rotationKey.m_time;
                    packed.m_value.Pack(rotationKey.m_value);
                    out->TransferBytes(&packed, sizeof(packed));
                }
                added++;
            }
            if (result) {
                delete[] (EMemStorage *)result;
                result = 0;
            }
        }
        break;
    }
    }
    return added;
}

void ESkelAnimShared_495b20::ReadData(EMemReader *in) // 0x004974c0
{
    m_sets.MakeRoom(m_header.m_field4);
    memset(&m_sets[0], 0, m_sets.GetCapacity() * sizeof(AnimationTrackSet));
    int tracks = m_header.m_field5 + m_header.m_field6 + m_header.m_field7;
    m_tracks.Clear();
    m_tracks.MakeRoom(tracks);
    AnimationTrackSet *root = &m_sets[0];
    ReadData_Joint(in);
}

// Reads the tracks of a bone and those of its children.
AnimationTrackSet *ESkelAnimShared_495b20::ReadData_Joint(EMemReader *in) // 0x004975e0
{
    int nameLength;
    in->ReadBytes(&nameLength, 4);
    in->Skip(nameLength);
    AnimationTrackSet *bone = new (m_sets, 0) AnimationTrackSet;
    unsigned short tracks;
    in->ReadBytes(&tracks, 2);
    for (unsigned short i = 0; i < tracks; i++) {
        unsigned short kind;
        unsigned short count;
        in->ReadBytes(&kind, 2);
        in->ReadBytes(&count, 2);
        switch (kind) {
        case AnimationTrack::POSITION:
        case AnimationTrack::SCALE: {
            AnimationTrack *track = new (m_tracks, 0) AnimationTrack;
            track->m_data = (unsigned char *)in->GetCurrent();
            in->Skip(count * sizeof(EVectorKey));
            if (kind == AnimationTrack::SCALE)
                bone->m_scales = track;
            else
                bone->m_positions = track;
            track->m_count = count;
            track->m_capacity = count;
            break;
        }
        case AnimationTrack::ROTATION: {
            AnimationTrack *track = new (m_tracks, 0) AnimationTrack;
            track->m_data = (unsigned char *)in->GetCurrent();
            in->Skip(count * sizeof(ERotationKey));
            bone->m_rotations = track;
            track->m_count = count;
            track->m_capacity = count;
            break;
        }
        case AnimationTrack::PACKED_ROTATION: {
            AnimationTrack *track = new (m_tracks, 0) AnimationTrack;
            track->m_data = (unsigned char *)in->GetCurrent();
            in->Skip(count * sizeof(EPackedRotationKey));
            bone->m_packedRotations = track;
            track->m_count = count;
            track->m_capacity = count;
            break;
        }
        }
    }
    unsigned short numChildren;
    in->ReadBytes(&numChildren, 2);
    for (unsigned short j = 0; j < numChildren; j++)
        ReadData_Joint(in);
    return bone;
}

// Finds the keys before and after a time. Returns false if the time is before the first or after
// the last one. "hint" is the place where the last search ended, and may be null.
template <class T> bool FindKeys(float time, const T *keys, unsigned short count, const T **from, const T **to, unsigned short *hint)
{
    unsigned short i = 0;
    if (hint && *hint < count && time >= keys[*hint].m_time)
        i = *hint;
    if (time < keys[i].m_time) {
        *from = &keys[i];
        *to = &keys[i];
        if (hint)
            *hint = i;
        return false;
    }
    for (i = i + 1; i < count; i++) {
        if (time < keys[i].m_time) {
            *from = &keys[i - 1];
            *to = &keys[i];
            if (hint)
                *hint = i - 1;
            return true;
        }
    }
    i = count - 1;
    *from = &keys[i];
    *to = &keys[i];
    if (hint)
        *hint = i;
    return false;
}

inline EVec3 Lerp(const EVec3 &a, const EVec3 &b, float t) { return a * (1.0f - t) + b * t; }

inline EQuat Slerp(const EQuat &a, const EQuat &b, float t) { return a.Slerp(b, t, true); }

EVec3 AnimationTrack::GetVector(float time, unsigned short *hint) // 0x00497850
{
    EZeroVector3 unused;
    const EVectorKey *from;
    const EVectorKey *to;
    if (FindKeys(time, (const EVectorKey *)m_data, m_count, &from, &to, hint)) {
        float t = (time - from->m_time) / (to->m_time - from->m_time);
        return Lerp(from->m_value, to->m_value, t);
    } else {
        return from->m_value;
    }
}

EVec3 AnimationTrack::GetLastVector() // 0x00497940
{
    return ((EVectorKey *)m_data)[m_count - 1].m_value;
}

EQuat AnimationTrack::GetRotation(float time, unsigned short *hint) // 0x00497980
{
    const ERotationKey *from;
    const ERotationKey *to;
    if (FindKeys(time, (const ERotationKey *)m_data, m_count, &from, &to, hint)) {
        float t = (time - from->m_time) / (to->m_time - from->m_time);
        return Slerp(from->m_value, to->m_value, t);
    } else {
        return from->m_value;
    }
}

EQuat AnimationTrack::GetPackedRotation(float time, unsigned short *hint) // 0x00497a60
{
    const EPackedRotationKey *from;
    const EPackedRotationKey *to;
    if (FindKeys(time, (const EPackedRotationKey *)m_data, m_count, &from, &to, hint)) {
        float t = (time - from->m_time) / (to->m_time - from->m_time);
        return Slerp(from->m_value.Unpack(), to->m_value.Unpack(), t);
    } else {
        return from->m_value.Unpack();
    }
}
