// The mean of a changing value, and how far it strays from that, over three spans of time.
// Class names are provisional.
#ifndef PSY_MEAN_HISTORY_H
#define PSY_MEAN_HISTORY_H

#include "engine.h"
#include "matrix2.h"
#include "matrix3.h"

enum { NUM_SPANS = 3 };

// How much of the old mean is left after a step of time.
class EDecayTable {
public:
    EDecayTable();                          // 0x0067a580
    double *GetWeights(double dt);          // 0x0067a5c0

    double m_dt;                    // 0x00, the step that the weights are for
    double m_spans[NUM_SPANS];      // 0x08, the time after which a tenth is left
    double m_weights[NUM_SPANS];    // 0x20
};

// for a number
class EMeanHistory {
public:
    EMeanHistory();                         // 0x00679f20
    void Add(float value, float dt);        // 0x0067a0a0
    float GetVariance(int span);            // 0x0067a480

    float m_mean[NUM_SPANS];        // 0x00
    float m_square[NUM_SPANS];      // 0x0c
};

// for a point in the plane
class EMeanHistory2 {
public:
    EMeanHistory2();                        // 0x00679f60
    void Add(const Vector2 &value, float dt);   // 0x0067a160
    EMatrix2 GetCovariance(int span);       // 0x0067a4c0

    Vector2 m_mean[NUM_SPANS];      // 0x00
    EMatrix2 m_square[NUM_SPANS];   // 0x18
};

// for a point in space
class EMeanHistory3 {
public:
    EMeanHistory3();                        // 0x00679ff0
    void Add(const Vector3 &value, float dt);   // 0x0067a310
    Vector3 GetMean(int span) { return m_mean[span]; }
    EMatrix3 GetCovariance(int span);       // 0x0067a530

    EZeroVector3 m_mean[NUM_SPANS]; // 0x00
    EMatrix3 m_square[NUM_SPANS];   // 0x24
};

#endif
