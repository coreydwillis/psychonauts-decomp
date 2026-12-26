// The mean of a changing value over three spans of time, with its variance. A new value counts
// for more the longer it lasted.
#include <math.h>
#include "engine.h"
#include "mean_history.h"

static double s_noWeights[NUM_SPANS];       // 0x0078d338
static EDecayTable s_decay;                 // 0x0078d350

EMeanHistory::EMeanHistory() // 0x00679f20
{
    memset(this, 0, sizeof(*this));
    Add(0.0f, 0.0f);
}

EMeanHistory2::EMeanHistory2() // 0x00679f60
{
    memset(this, 0, sizeof(*this));
    Add(Vector2(0.0f, 0.0f), 0.0f);
}

EMeanHistory3::EMeanHistory3() // 0x00679ff0
{
    memset(this, 0, sizeof(*this));
    Add(Vector3(0.0f, 0.0f, 0.0f), 0.0f);
}

void EMeanHistory::Add(float value, float dt) // 0x0067a0a0
{
    double *weights = s_decay.GetWeights(dt);
    m_mean[0] = value;
    m_square[0] = OuterProduct1(value, value);
    for (unsigned int i = 1; i < NUM_SPANS; i++) {
        float decay = (float)weights[i];
        float inv = 1.0f - decay;
        m_mean[i] = m_mean[i] * decay + m_mean[0] * inv;
        m_square[i] = m_square[i] * decay + m_square[0] * inv;
    }
}

void EMeanHistory2::Add(const Vector2 &value, float dt) // 0x0067a160
{
    double *weights = s_decay.GetWeights(dt);
    m_mean[0] = value;
    m_square[0] = OuterProduct2(value, value);
    for (unsigned int i = 1; i < NUM_SPANS; i++) {
        float decay = (float)weights[i];
        float inv = 1.0f - decay;
        m_mean[i] = m_mean[i] * decay + m_mean[0] * inv;
        m_square[i] = m_square[i] * decay + m_square[0] * inv;
    }
}

void EMeanHistory3::Add(const Vector3 &value, float dt) // 0x0067a310
{
    double *weights = s_decay.GetWeights(dt);
    (Vector3 &)m_mean[0] = value;
    m_square[0] = OuterProduct3(value, value);
    for (unsigned int i = 1; i < NUM_SPANS; i++) {
        float decay = (float)weights[i];
        float inv = 1.0f - decay;
        (Vector3 &)m_mean[i] = m_mean[i] * decay + m_mean[0] * inv;
        m_square[i] = m_square[i] * decay + m_square[0] * inv;
    }
}

float EMeanHistory::GetVariance(int span) // 0x0067a480
{
    float m = m_mean[span];
    float variance = m_square[span] - Square(m);
    return variance;
}

EMatrix2 EMeanHistory2::GetCovariance(int span) // 0x0067a4c0
{
    EMatrix2 result = m_square[span];
    result.SubtractOuterProduct(m_mean[span]);
    return result;
}

EMatrix3 EMeanHistory3::GetCovariance(int span) // 0x0067a530
{
    EMatrix3 result = m_square[span];
    result.SubtractOuterProduct(m_mean[span]);
    return result;
}

EDecayTable::EDecayTable() // 0x0067a580
{
    m_dt = -1.0;
    m_spans[0] = 0.0;
    m_spans[1] = 1.0;
    m_spans[2] = 2.5;
}

double *EDecayTable::GetWeights(double dt) // 0x0067a5c0
{
    if (dt == 0.0)
        return s_noWeights;
    else if (m_dt != dt) {
        m_dt = dt;
        double scale = -2.3025850929940455 * dt;     // the logarithm of a tenth
        for (unsigned int i = 0; i < NUM_SPANS; i++) {
            if (m_spans[i] == 0.0)
                m_weights[i] = 0.0;
            else
                m_weights[i] = exp(scale / m_spans[i]);
        }
    }
    return m_weights;
}
