// Tests the animation loader with data made here: the changes from version 200 to 201, the
// tracks, and the values between keys. No game files are needed.
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "engine.h"
#include "file_stream.h"
#include "animation_stub.h"

static int g_checks = 0;
static int g_failures = 0;

static void Check(bool cond, const char *expr, int line)
{
    g_checks++;
    if (!cond) {
        fprintf(stderr, "FAIL line %d: %s\n", line, expr);
        g_failures++;
    }
}

#define CHECK(expr) Check((expr), #expr, __LINE__)

static bool Near(float a, float b) { return fabsf(a - b) < 1e-4f; }

static bool Near(const EVec3 &v, float x, float y, float z) { return Near(v.x, x) && Near(v.y, y) && Near(v.z, z); }

static bool Near(const EQuat &q, float x, float y, float z, float w)
{
    return Near(q.x, x) && Near(q.y, y) && Near(q.z, z) && Near(q.w, w);
}

// What the loader needs from parts that are not rebuilt, or that need more of the engine.
GameApp *g_game = 0;
EFileManager *g_diagnosticFileFactory = 0;

DiagnosticFile *OpenMemoryFile(void *, unsigned int, int) { return 0; }
unsigned short ReduceVectorKeys(const EVectorKey *, int, EVectorKey **) { return 0; }
unsigned short ReduceRotationKeys(const ERotationKey *, int, ERotationKey **) { return 0; }
void EPackedQuat::Pack(const EQuat &) {}
EQuat EPackedQuat::Unpack() const { return EIdentityQuat(); }
void DiagnosticFile::Close() {}
void EListBase::Clear() {}
class MeshResourceReader {
public:
    void *ReadResource(EFileReader *reader, int size);
};
void *MeshResourceReader::ReadResource(EFileReader *, int) { return 0; }

// Stands in for the one in quat.cpp, for rotations less than half a turn apart.
EQuat EQuat::Slerp(const EQuat &to, float t, bool) const
{
    float angle = acosf(x * to.x + y * to.y + z * to.z + w * to.w);
    float a = angle < 1e-3f ? 1.0f - t : sinf((1.0f - t) * angle) / sinf(angle);
    float b = angle < 1e-3f ? t : sinf(t * angle) / sinf(angle);
    EQuat result;
    result.x = x * a + to.x * b;
    result.y = y * a + to.y * b;
    result.z = z * a + to.z * b;
    result.w = w * a + to.w * b;
    return result;
}

// A file in memory that can be written and then read.
class TestFile : public DiagnosticFile {
public:
    TestFile() : m_size(0), m_position(0) { m_name = 0; }
    virtual void Close() {}
    virtual unsigned int Read(void *data, unsigned int size)
    {
        CHECK(m_position + size <= m_size);
        memcpy(data, m_bytes + m_position, size);
        m_position += size;
        return size;
    }
    virtual unsigned int Write(const void *data, unsigned int size)
    {
        memcpy(m_bytes + m_size, data, size);
        m_size += size;
        return size;
    }
    virtual unsigned int Seek(int offset, int origin)
    {
        m_position = origin == 0 ? offset : origin == 1 ? m_position + offset : m_size + offset;
        return m_position;
    }
    virtual unsigned int GetFilesize() { return m_size; }

    void Int(int value) { Write(&value, 4); }
    void Short(unsigned short value) { Write(&value, 2); }
    void Byte(unsigned char value) { Write(&value, 1); }
    void Float(float value) { Write(&value, 4); }
    void Vector(float x, float y, float z) { Float(x); Float(y); Float(z); }
    void Name(const char *name)
    {
        Int(strlen(name) + 1);
        Write(name, strlen(name) + 1);
    }
    void Track(int kind, int count)
    {
        Short(kind);
        Short(count);
    }

    unsigned int m_size, m_position;
    char m_bytes[2048];
};

// An animation with only its arrays made: the real constructor needs the animation manager.
struct TestAnimation {
    TestAnimation()
    {
        memset(m_memory, 0, sizeof(m_memory));
        new (&Get().m_sets) TArray<AnimationTrackSet>(9, false);
        new (&Get().m_tracks) TArray<AnimationTrack>(9, false);
        new (&Get().m_payload) TArray<unsigned char>(9, false);
    }
    ~TestAnimation()
    {
        Get().m_sets.Clear();
        Get().m_tracks.Clear();
        Get().m_payload.Clear();
        if (Get().m_sourceName)
            FreeFileName(Get().m_sourceName, 9, 1);
    }
    ESkelAnimShared_495b20 &Get() { return *(ESkelAnimShared_495b20 *)m_memory; }
    bool Load(TestFile &file)
    {
        EFileReader reader(&file, 0);
        return Get().InitFromFile(&reader, file.GetFilesize());
    }

    double m_memory[(sizeof(ESkelAnimShared_495b20) + sizeof(double) - 1) / sizeof(double)];
};

// The header of version 200. "single" is the number of tracks of each kind with only a value.
static void WriteOldHeader(TestFile &file, int bones, int positions, int rotations, int scales,
                           int singlePositions, int singleRotations, int singleScales, int format)
{
    file.Int(0);
    file.Int(200);
    for (int i = 0; i < 7; i++)
        file.Int(0);
    file.Int(bones);
    file.Int(positions);
    file.Int(rotations);
    file.Int(scales);
    for (int j = 0; j < 3; j++)
        file.Int(0);
    file.Int(singlePositions);
    file.Int(singleRotations);
    file.Int(singleScales);
    file.Int(format);
}

// Two bones. The root moves by the distance from the key before.
static void WriteOldAnimation(TestFile &file, int format)
{
    WriteOldHeader(file, 2, 2, 2, 1, 0, 1, 1, format);
    file.Name("root");
    file.Short(3);
    file.Track(AnimationTrack::POSITION, 3);
    file.Int(0);
    file.Vector(1.0f, 2.0f, 3.0f);
    file.Int(10);
    file.Vector(4.0f, 5.0f, 0.0f);
    file.Int(30);
    file.Vector(0.0f, 1.0f, 2.0f);
    file.Track(AnimationTrack::ROTATION, 0);
    file.Vector(0.0f, 1.0f, 0.0f);
    file.Float(0.0f);
    file.Track(AnimationTrack::SCALE, 0);
    file.Vector(2.0f, 3.0f, 4.0f);
    file.Short(1);
    file.Name("child");
    file.Short(2);
    file.Track(AnimationTrack::POSITION, 2);
    file.Int(5);
    file.Vector(1.0f, 1.0f, 1.0f);
    file.Int(15);
    file.Vector(3.0f, 5.0f, 7.0f);
    file.Track(AnimationTrack::ROTATION, 2);
    file.Int(0);
    file.Vector(0.0f, 0.0f, 0.0f);
    file.Float(1.0f);
    file.Int(20);
    file.Vector(0.0f, 0.0f, 1.0f);
    file.Float(0.0f);
    file.Short(0);
}

static void TestOldVersion()
{
    TestFile file;
    WriteOldAnimation(file, 2);
    TestAnimation test;
    ESkelAnimShared_495b20 &anim = test.Get();
    CHECK(test.Load(file));
    CHECK(strcmp(anim.m_sourceName, "root") == 0);
    CHECK(anim.GetNumJoints() == 2);
    CHECK(anim.GetNumLoadedJoints() == 2);
    CHECK(anim.m_tracks.GetCount() == 5);
    CHECK(anim.GetLoadedDeltaTransLength() == 30);

    // the times are shorter, and the distances of the root are added up
    AnimationTrackSet &root = anim.m_sets[0];
    CHECK(root.m_positions->m_count == 3);
    CHECK(Near(root.m_positions->GetVector(0.0f, 0), 1.0f, 2.0f, 3.0f));
    CHECK(Near(root.m_positions->GetVector(10.0f, 0), 5.0f, 7.0f, 3.0f));
    CHECK(Near(root.m_positions->GetVector(30.0f, 0), 5.0f, 8.0f, 5.0f));
    CHECK(Near(root.m_positions->GetVector(20.0f, 0), 5.0f, 7.5f, 4.0f));
    CHECK(Near(root.m_positions->GetLastVector(), 5.0f, 8.0f, 5.0f));

    // a track with only a value has one key at the start
    CHECK(root.m_rotations->m_count == 1);
    CHECK(root.m_rotations->GetLastRotationTime() == 0);
    CHECK(Near(root.m_rotations->GetRotation(0.0f, 0), 0.0f, 1.0f, 0.0f, 0.0f));
    CHECK(Near(root.m_rotations->GetRotation(50.0f, 0), 0.0f, 1.0f, 0.0f, 0.0f));
    CHECK(root.m_scales->m_count == 1);
    CHECK(Near(root.m_scales->GetVector(7.0f, 0), 2.0f, 3.0f, 4.0f));
    CHECK(root.m_packedRotations == 0);
    CHECK(anim.m_header.m_field8 == 0 && anim.m_header.m_fieldc == 0 && anim.m_header.m_field10 == 0);

    // other bones keep their positions
    AnimationTrackSet &child = anim.m_sets[1];
    CHECK(child.m_scales == 0);
    CHECK(child.m_positions->m_count == 2);
    CHECK(Near(child.m_positions->GetVector(5.0f, 0), 1.0f, 1.0f, 1.0f));
    CHECK(Near(child.m_positions->GetVector(15.0f, 0), 3.0f, 5.0f, 7.0f));
    CHECK(Near(child.m_positions->GetVector(10.0f, 0), 2.0f, 3.0f, 4.0f));
    float half = sqrtf(0.5f);
    CHECK(Near(child.m_rotations->GetRotation(10.0f, 0), 0.0f, 0.0f, half, half));
}

// Formats 1 and 3 leave out the height, format 0 changes nothing.
static void TestRootFormats()
{
    TestFile file1;
    WriteOldAnimation(file1, 1);
    TestAnimation test1;
    CHECK(test1.Load(file1));
    CHECK(Near(test1.Get().m_sets[0].m_positions->GetVector(10.0f, 0), 5.0f, 5.0f, 3.0f));
    CHECK(Near(test1.Get().m_sets[0].m_positions->GetLastVector(), 5.0f, 1.0f, 5.0f));

    TestFile file0;
    WriteOldAnimation(file0, 0);
    TestAnimation test0;
    CHECK(test0.Load(file0));
    CHECK(Near(test0.Get().m_sets[0].m_positions->GetLastVector(), 0.0f, 1.0f, 2.0f));
}

static void TestNewVersion()
{
    TestFile file;
    file.Int(0);
    file.Int(201);
    file.Short(0);
    file.Short(12);
    file.Byte(0);
    file.Byte(1);
    file.Byte(1);
    file.Byte(0);
    file.Byte(0);
    file.Byte(0);
    file.Name("bone");
    file.Short(1);
    file.Track(AnimationTrack::POSITION, 3);
    file.Short(2);
    file.Vector(1.0f, 0.0f, 0.0f);
    file.Short(4);
    file.Vector(3.0f, 0.0f, 0.0f);
    file.Short(12);
    file.Vector(3.0f, 8.0f, 0.0f);
    file.Short(0);

    TestAnimation test;
    ESkelAnimShared_495b20 &anim = test.Get();
    CHECK(test.Load(file));
    CHECK(anim.m_field26 == 12);
    CHECK(anim.GetNumLoadedJoints() == 1);
    CHECK(anim.GetLoadedDeltaTransLength() == 12);
    AnimationTrack *track = anim.m_sets[0].m_positions;

    // before the first key and after the last one
    CHECK(Near(track->GetVector(0.0f, 0), 1.0f, 0.0f, 0.0f));
    CHECK(Near(track->GetVector(12.0f, 0), 3.0f, 8.0f, 0.0f));
    CHECK(Near(track->GetVector(99.0f, 0), 3.0f, 8.0f, 0.0f));

    // the hint is the key before the time, also when the time goes back
    unsigned short hint = 0;
    CHECK(Near(track->GetVector(6.0f, &hint), 3.0f, 2.0f, 0.0f));
    CHECK(hint == 1);
    CHECK(Near(track->GetVector(8.0f, &hint), 3.0f, 4.0f, 0.0f));
    CHECK(hint == 1);
    CHECK(Near(track->GetVector(3.0f, &hint), 2.0f, 0.0f, 0.0f));
    CHECK(hint == 0);
    CHECK(Near(track->GetVector(20.0f, &hint), 3.0f, 8.0f, 0.0f));
    CHECK(hint == 2);
    hint = 100;
    CHECK(Near(track->GetVector(3.0f, &hint), 2.0f, 0.0f, 0.0f));
    CHECK(hint == 0);
}

int main()
{
    TestOldVersion();
    TestRootFormats();
    TestNewVersion();
    if (g_failures) {
        fprintf(stderr, "animation_load_test: %d of %d checks failed\n", g_failures, g_checks);
        return 1;
    }
    printf("animation_load_test: %d checks passed\n", g_checks);
    return 0;
}
