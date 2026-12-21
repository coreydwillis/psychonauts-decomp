// Out-of-line GameApp methods: camera and render-channel accessors, music cue pausing.
#include "engine.h"
#include "classes.h"
#include <string.h>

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

void GameApp::SetCameraType(ECamera *cam, unsigned int type) // 0x004fa400
{
    int oldType = cam->m_type;
    cam->SetType(type);
    if (!oldType || !type)
        RefreshCameraState();
}

void GameApp::SetCurrentCamera(unsigned int index, unsigned int channel) // 0x004fa440
{
    ECamera *cam = GetCameraByIndex(index);
    if (cam == m_channels[channel].m_camera)
        return;
    SetChannelCamera(cam, channel);
}

void GameApp::ReturnToStartMenu() // 0x004fa390
{
    m_returnToStartMenu = true;
    g_game->m_sound->StopAll();
}

// the reset happens on the next frame
void GameApp::ResetLevel(const char *name, bool keepState) // 0x004ffa40
{
    if (name)
        strncpy(m_resetLevelName, name, 300);
    m_resetPending = true;
    m_levelChangePending = true;
    m_resetKeepState = keepState;
}

EControlHandler *GameApp::GetControlHandler(int id) // 0x00502250
{
    if (id == -1)
        return 0;
    for (unsigned int i = 0; i < 20; i++) {
        if (m_controlHandlers[i]->GetId() == id)
            return m_controlHandlers[i];
    }
    return 0;
}

// the action items handler doubles as the current control handler
int GameApp::GetCurrentControlHandlerId() // 0x005022c0
{
    if (m_actionItems)
        return m_actionItems->GetMode();
    else
        return -1;
}

void GameApp::UpdateDomainSleep() // 0x004ff9c0
{
    ELevel *level = m_levels->GetLevel();
    level->GetMeshAnims()->UpdateDomainSleep();
}

// seconds played: the saved total plus this session
float GameApp::GetGameTimePlayed() // 0x00506da0
{
    float played = 0.0f;
    const char *key = "stats.fTimePlayed";
    g_game->GetPlayerControl()->GetScriptObject()->GetFloatField(key, &played);
    float total = (float)(GetTime() - m_sessionStart) + played;
    return total;
}
