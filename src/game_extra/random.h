// Random numbers. The generator can write its numbers to a stream, or read them back from one.
#ifndef PSY_RANDOM_H
#define PSY_RANDOM_H

// A stream of random numbers, only its virtual table is known. The names are provisional.
class ERandomStream {
public:
    virtual void Vf0();
    virtual void Release();                                 // 0x04
    virtual unsigned int Read(void *data, unsigned int size); // 0x08
    virtual unsigned int Write(const void *data, unsigned int size); // 0x0c

    unsigned int ReadItems(void *data, unsigned int size, unsigned int count) { return Read(data, size * count); }
    void WriteItems(const void *data, unsigned int size, unsigned int count) { Write(data, size * count); }
};

// Mersenne Twister with 624 values. Class and member names are provisional.
class ERandom {
public:
    enum { COUNT = 624, OFFSET = 397, NOT_SEEDED = COUNT + 1, DEFAULT_SEED = 1234, RANGE = 32767 };

    ERandom();                      // 0x006a3c20
    int GetInt();                   // 0x006a3c70, 0 to 32766
    void StopReading();             // 0x006a3ee0
    void StopWriting();             // 0x006a3f20
    void SetSeed(int seed);         // 0x006a3f60
    int GetSeed();                  // 0x006a3ff0
    float GetFloat() { return (GetInt() * g_inverseRandomMax); }

    static const float g_inverseRandomMax; // 0x0071d678

    int m_seed;                     // 0x000
    int m_state[COUNT];             // 0x004
    int m_index;                    // 0x9c4
    int m_calls;                    // 0x9c8, how many numbers it gave out
    ERandomStream *m_writer;        // 0x9cc
    ERandomStream *m_reader;        // 0x9d0
};

extern ERandom g_random; // 0x00793528

#endif
