// Out-of-line GameApp methods: camera and render-channel accessors, music cue pausing.
#include "engine.h"
#include "classes.h"

ECamera *GameApp::GetCameraByIndex(int index)
{
    return &m_cameras[index];
}

ERenderChannel *GameApp::GetChannel(unsigned int index)
{
    return &m_channels[index];
}

ECamera *GameApp::GetCamera()
{
    return GetChannel(0)->m_camera;
}

ECamera *GameApp::GetRenderCamera()
{
    return m_renderCamera;
}

void GameApp::SetRenderCamera(ECamera *cam)
{
    m_renderCamera = cam;
}

void GameApp::StartMusicCue() // 0x004fb380
{
    if (m_soundPauseTime > 0.0) {
        m_musicCuePaused = true;
        g_game->m_sound->PauseCategory(0);
    }
}

void GameApp::StartStinger() // 0x004fb3d0
{
    if (m_soundPauseTime > 0.0) {
        m_stingerPaused = true;
        g_game->m_sound->PauseCategory(6);
    }
}
