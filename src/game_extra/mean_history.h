// The mean of a changing value, and how far it strays from that, over three spans of time.
// Class names are provisional.
#ifndef PSY_MEAN_HISTORY_H
#define PSY_MEAN_HISTORY_H

#include "engine.h"
#include "matrix2.h"
#include "matrix3.h"

enum { NUM_SPANS = 3 };

// How much of the old mean is left after a step of time.
class EHistoryManager {
public:
    EHistoryManager();                          // 0x0067a580
    double *GetDecayConstants(double dt);          // 0x0067a5c0

    double m_dt;                    // 0x00, the step that the weights are for
    double m_spans[NUM_SPANS];      // 0x08, the time after which a tenth is left
    double m_weights[NUM_SPANS];    // 0x20
};

// for a number
class EHistoryVec1 {
public:
    EHistoryVec1();                         // 0x00679f20
    void Set(float value, float dt);        // 0x0067a0a0
    float GetVariance(int span);            // 0x0067a480

    float m_mean[NUM_SPANS];        // 0x00
    float m_square[NUM_SPANS];      // 0x0c
};

// for a point in the plane
class EHistoryVec2 {
public:
    EHistoryVec2();                        // 0x00679f60
    void Set(const EVec2 &value, float dt);   // 0x0067a160
    EMat2 GetCovariance(int span);       // 0x0067a4c0

    EVec2 m_mean[NUM_SPANS];      // 0x00
    EMat2 m_square[NUM_SPANS];   // 0x18
};

// for a point in space
class EHistoryVec3 {
public:
    EHistoryVec3();                        // 0x00679ff0
    void Set(const EVec3 &value, float dt);   // 0x0067a310
    EVec3 GetMean(int span) { return m_mean[span]; }
    EMat3 GetCovariance(int span);       // 0x0067a530

    EZeroVector3 m_mean[NUM_SPANS]; // 0x00
    EMat3 m_square[NUM_SPANS];   // 0x24
};

#endif
