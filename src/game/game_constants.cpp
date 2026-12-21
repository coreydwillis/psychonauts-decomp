// Tunable constant tables that scripts read and write by index.
#include "engine.h"
#include "classes.h"

extern float g_physicsConstants[];   // 0x0077eb50
extern float g_knapsackConstants[];  // 0x00780c08
extern int g_playerDontRun;          // 0x0078bb10

void SetPhysicsConstant(int id, float value)
{
    g_physicsConstants[id] = value;
}

float GetKnapsackConstant(int id)
{
    return g_knapsackConstants[id];
}

void SetKnapsackConstant(int id, float value)
{
    g_knapsackConstants[id] = value;
}

bool SetPlayerDontRun(bool on)
{
    g_playerDontRun = on;
    return true;
}

double GetScriptTime()
{
    return g_game->GetTime();
}

void EInputRecorder::StopRecording()
{
    m_stopRecording = true;
}

void EInputRecorder::StopPlayback()
{
    m_stopPlayback = true;
}

void EFreezeManager::SetInstaThaw()
{
    m_instaThaw = true;
}

int EPhysics::GetMode()
{
    return m_collideType;
}

EFile::EFile()
{
    m_handle = 0;
    m_open = false;
}

EFile::~EFile()
{
}

void ELightmaps::Palettize()
{
}

void EScriptManager::Break(const char *msg, int flags)
{
}
