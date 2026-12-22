// The random number generator, a Mersenne Twister.
#include "random.h"

static int s_twist[2] = { 0, 0x9908b0df };  // 0x00781d38

ERandom::ERandom() // 0x006a3c20
{
    m_seed = 1;
    m_index = NOT_SEEDED;
    m_calls = 0;
    m_writer = 0;
    m_reader = 0;
}

// The shifts are signed, unlike in the published generator, so its numbers are different.
int ERandom::GetInt() // 0x006a3c70
{
    int y = 0;
    if (m_index >= COUNT) {
        int k = 0;
        if (m_index == NOT_SEEDED)
            SetSeed(DEFAULT_SEED);
        for (k = 0; k < COUNT - OFFSET; k++) {
            y = (m_state[k] & 0x80000000) | (m_state[k + 1] & 0x7fffffff);
            m_state[k] = m_state[k + OFFSET] ^ (y >> 1) ^ s_twist[y & 1];
        }
        for (; k < COUNT - 1; k++) {
            y = (m_state[k] & 0x80000000) | (m_state[k + 1] & 0x7fffffff);
            m_state[k] = m_state[k + (OFFSET - COUNT)] ^ (y >> 1) ^ s_twist[y & 1];
        }
        y = (m_state[COUNT - 1] & 0x80000000) | (m_state[0] & 0x7fffffff);
        m_state[COUNT - 1] = m_state[OFFSET - 1] ^ (y >> 1) ^ s_twist[y & 1];
        m_index = 0;
    }
    y = m_state[m_index];
    m_index++;
    y ^= y >> 11;
    y ^= (y << 7) & 0x9d2c5680;
    y ^= (y << 15) & 0xefc60000;
    y ^= y >> 18;       // the shift copies the sign, so this clears the top bit: y is never negative
    m_calls++;
    int number = y % RANGE;
    if (m_reader) {
        // The recorded number is read but not used: the generator repeats the same numbers when it
        // starts from the same seed. A check of the two may have been left out of this version.
        int recorded = 0;
        unsigned int got = m_reader->ReadItems(&recorded, sizeof(recorded), 1) / sizeof(recorded);
    } else if (m_writer)
        m_writer->WriteItems(&number, sizeof(number), 1);
    return number;
}

void ERandom::StopReading() // 0x006a3ee0
{
    if (m_reader) {
        m_reader->Release();
        m_reader = 0;
    }
}

void ERandom::StopWriting() // 0x006a3f20
{
    if (m_writer) {
        m_writer->Release();
        m_writer = 0;
    }
}

void ERandom::SetSeed(int seed) // 0x006a3f60
{
    m_state[0] = seed;
    for (m_index = 1; m_index < COUNT; m_index++)
        m_state[m_index] = m_state[m_index - 1] * 69069;
    m_seed = seed;
    m_calls = 0;
}

int ERandom::GetSeed() // 0x006a3ff0
{
    return m_seed;
}
