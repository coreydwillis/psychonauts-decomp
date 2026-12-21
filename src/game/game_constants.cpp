// Tunable constant tables that scripts read and write by index.
#include "engine.h"
#include "classes.h"
#include "diagnostic.h"

extern float g_physicsConstants[];   // 0x0077eb50
extern float g_knapsackConstants[];  // 0x00780c08
extern int g_playerDontRun;          // 0x0078bb10
extern int g_playerControlsPaused;   // 0x0078bb14
extern int g_playerHeldInputA;       // 0x0078bb20, 0x7fff while controls are held paused
extern int g_playerHeldInputB;       // 0x0078bb2c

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

bool SetPlayerControlsPaused(bool pause, bool flag)
{
    g_playerControlsPaused = pause;
    if (pause && flag) {
        g_playerHeldInputB = 0x7fff;
        g_playerHeldInputA = 0x7fff;
    } else {
        g_playerHeldInputB = 0;
        g_playerHeldInputA = 0;
    }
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

// the mode argument is not used
bool EFile::Open(const char *path, int mode) // 0x006aaea0
{
    if (g_fileManagerReady) {
        m_handle = g_diagnosticFileFactory->Open(path, 0x400, 0);
        if (m_handle) {
            m_open = true;
            return true;
        }
    }
    return false;
}

bool EFile::Close()
{
    m_open = false;
    if (m_handle) {
        m_handle->Close();
        m_handle = 0;
    }
    return true;
}

bool GameApp::CamerasEnabled()
{
    return m_camerasEnabled && GetCamera()->GetType() != 0;
}

void ELightmaps::Palettize()
{
}

void EScriptManager::Break(const char *msg, int flags)
{
}
