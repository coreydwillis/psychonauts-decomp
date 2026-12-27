// The mean of a changing value over three spans of time, with its variance. A new value counts
// for more the longer it lasted.
#include <math.h>
#include "engine.h"
#include "mean_history.h"

static double s_noWeights[NUM_SPANS];       // 0x0078d338
static EHistoryManager s_decay;                 // 0x0078d350

EHistoryVec1::EHistoryVec1() // 0x00679f20
{
    memset(this, 0, sizeof(*this));
    Set(0.0f, 0.0f);
}

EHistoryVec2::EHistoryVec2() // 0x00679f60
{
    memset(this, 0, sizeof(*this));
    Set(EVec2(0.0f, 0.0f), 0.0f);
}

EHistoryVec3::EHistoryVec3() // 0x00679ff0
{
    memset(this, 0, sizeof(*this));
    Set(EVec3(0.0f, 0.0f, 0.0f), 0.0f);
}

void EHistoryVec1::Set(float value, float dt) // 0x0067a0a0
{
    double *weights = s_decay.GetDecayConstants(dt);
    m_mean[0] = value;
    m_square[0] = OuterProduct1(value, value);
    for (unsigned int i = 1; i < NUM_SPANS; i++) {
        float decay = (float)weights[i];
        float inv = 1.0f - decay;
        m_mean[i] = m_mean[i] * decay + m_mean[0] * inv;
        m_square[i] = m_square[i] * decay + m_square[0] * inv;
    }
}

void EHistoryVec2::Set(const EVec2 &value, float dt) // 0x0067a160
{
    double *weights = s_decay.GetDecayConstants(dt);
    m_mean[0] = value;
    m_square[0] = OuterProduct2(value, value);
    for (unsigned int i = 1; i < NUM_SPANS; i++) {
        float decay = (float)weights[i];
        float inv = 1.0f - decay;
        m_mean[i] = m_mean[i] * decay + m_mean[0] * inv;
        m_square[i] = m_square[i] * decay + m_square[0] * inv;
    }
}

void EHistoryVec3::Set(const EVec3 &value, float dt) // 0x0067a310
{
    double *weights = s_decay.GetDecayConstants(dt);
    (EVec3 &)m_mean[0] = value;
    m_square[0] = OuterProduct3(value, value);
    for (unsigned int i = 1; i < NUM_SPANS; i++) {
        float decay = (float)weights[i];
        float inv = 1.0f - decay;
        (EVec3 &)m_mean[i] = m_mean[i] * decay + m_mean[0] * inv;
        m_square[i] = m_square[i] * decay + m_square[0] * inv;
    }
}

float EHistoryVec1::GetVariance(int span) // 0x0067a480
{
    float m = m_mean[span];
    float variance = m_square[span] - Square(m);
    return variance;
}

EMat2 EHistoryVec2::GetCovariance(int span) // 0x0067a4c0
{
    EMat2 result = m_square[span];
    result.CovarianceTranslateToLocal(m_mean[span]);
    return result;
}

EMat3 EHistoryVec3::GetCovariance(int span) // 0x0067a530
{
    EMat3 result = m_square[span];
    result.CovarianceTranslateToLocal(m_mean[span]);
    return result;
}

EHistoryManager::EHistoryManager() // 0x0067a580
{
    m_dt = -1.0;
    m_spans[0] = 0.0;
    m_spans[1] = 1.0;
    m_spans[2] = 2.5;
}

double *EHistoryManager::GetDecayConstants(double dt) // 0x0067a5c0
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
