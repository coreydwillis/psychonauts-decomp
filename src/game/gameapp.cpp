// Out-of-line GameApp methods: camera and render-channel accessors, music cue pausing.
#include "engine.h"
#include "classes.h"
#include <string.h>

// Which channel draws the texture: the name of the file tells it.
int GameApp::FindTextureChannel(const char *name) // 0x0050e6c0
{
    if (strstr(name, "_ch1."))
        return 1;
    if (strstr(name, "_ch2."))
        return 2;
    if (strstr(name, "_ch3."))
        return 3;
    if (strstr(name, "_ch4."))
        return 4;
    return -1;
}

void GameApp::SetChannelSize(int channel, void *texture) // 0x0050e750
{
    ERenderChannel *target = g_game->GetChannel(channel);
    if (texture) {
        g_game->m_renderer->GetTextureSize(texture, &target->m_width, &target->m_height);
    } else {
        target->m_width = 128;
        target->m_height = 128;
    }
}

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

void SendScriptMessage(EScriptObject *to, const char *msg, EScriptObject *from, int delay, const char *fmt, ...);

// Switches to another control handler. One that refuses sends control back to 0.
bool GameApp::SetControlHandler(int id, int flags) // 0x00502170
{
    if (id == GetCurrentControlHandlerId())
        return true;
    if (m_actionItems)
        m_actionItems->Deactivate();
    m_actionItems = (EActionItems *)GetControlHandler(id);
    if (m_actionItems) {
        bool activated = m_actionItems->Activate(flags);
        if (!activated)
            SetControlHandler(0, 0);
        else
            SendScriptMessage(GetPlayerControl()->GetScriptObject(), "ControlHandlerChanged", 0, 0, "i", id);
        return activated;
    } else {
        return false;
    }
}

// the action items handler doubles as the current control handler
int GameApp::GetCurrentControlHandlerId() // 0x005022c0
{
    if (m_actionItems)
        return m_actionItems->GetId();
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

// 0x004fa490. Channel 0 is the main view: its camera is marked moved, and
// it is reset when a type 0 camera arrives or leaves.
void GameApp::SetChannelCamera(ECamera *cam, int channel)
{
    int oldType = m_channels[channel].m_camera ? m_channels[channel].m_camera->GetType() : -1;
    m_channels[channel].m_camera = cam;
    int newType = cam ? cam->GetType() : -1;
    if (channel == 0) {
        GetCamera()->SetMoved();
        if (oldType == 0 || newType == 0)
            ResetMainCamera();
    }
}

// 0x004ffc00. Each sky box loads into its own domain, named by its index;
// an index already in use is refused.
bool GameApp::SetSkyBox(const char *name, int index)
{
    char str[50];
    SafeSnprintf(str, 50, "SkyBox%i", index);
    if (m_skyBoxes->FindDomain(str))
        return false;
    EDomain *domain = m_skyBoxes->CreateChild(str, 0);
    bool loaded = domain->Load(name, 2);
    if (loaded) {
        ShowSkyBox(index);
        m_9035_4 = true;
    }
    return loaded;
}

// 0x005064a0. A handler that refuses activation sends control back to
// the default handler.
void GameApp::PushControlHandler(int id)
{
    EControlHandler *handler = GetControlHandler(id);
    if (m_activeHandler == handler)
        return;
    if (m_activeHandler)
        m_activeHandler->Deactivate();
    m_activeHandler = handler;
    if (m_activeHandler) {
        bool activated = m_activeHandler->Activate(0);
        if (!activated)
            SetControlHandler(-1, 0);
    }
}

// 0x0050e5b0. With camera set, camera 8 rides on the target (type 1) or,
// with no target, goes back to following the player (type 2).
void GameApp::SetClairvoyanceTarget(EEntity *ent, bool camera)
{
    m_clairvoyanceTarget = ent;
    if (camera) {
        if (ent) {
            SetCameraTypeByIndex(8, 1);
            ECamera *cam = GetCameraByIndex(8);
            cam->AttachTo((EMeshEntity *)m_clairvoyanceTarget, Vector3(0.0f, 0.0f, 0.0f), g_identityQuat, true);
        } else {
            SetCameraTypeByIndex(8, 2);
            ECamera *cam2 = GetCameraByIndex(8);
            cam2->SetPrimaryTarget(g_game->GetPlayerControl(), false);
        }
    }
}

// Both motors get a curve that has ended.
void GameApp::StopRumble() // 0x00503e10
{
    m_rumbleLeftStart = m_time / 2.0;
    m_rumbleLeftEnd = m_time + 2.0;
    m_rumbleLeftKeys[0].Set(0.0f, 0.0f);
    m_rumbleLeftKeys[1].Set(0.0f, 0.0f);
    m_rumbleLeftKeys[2].Set(0.0f, 0.0f);
    m_rumbleLeftKeys[3].Set(0.01f, 0.0f);
    m_rumbleRightStart = GetSeconds() / 2.0;
    m_rumbleRightEnd = GetSeconds() + 2.0;
    m_rumbleRightKeys[0].Set(0.0f, 0.0f);
    m_rumbleRightKeys[1].Set(0.0f, 0.0f);
    m_rumbleRightKeys[2].Set(0.0f, 0.0f);
    m_rumbleRightKeys[3].Set(0.01f, 0.0f);
    m_rumbleLeftInvLength = 1.0f;
    m_rumbleRightInvLength = 1.0f;
    Vf34(1.0f);
}

extern int g_savedGameState;                // 0x0078be1c, provisional name
extern bool g_gameStateOverridden;          // 0x0078be20, provisional name

void GameApp::OverrideGameState(bool on) // 0x005065b0
{
    if (on == g_gameStateOverridden)
        return;
    if (on) {
        g_savedGameState = m_gameState;
        m_gameState = 0;
    } else
        m_gameState = g_savedGameState;
    g_gameStateOverridden = on;
}

bool GameApp::IsHandlerActive(int id) // 0x00506540
{
    if (m_actionItems && m_actionItems->GetId() == id)
        return true;
    if (m_activeHandler && m_activeHandler->GetId() == id)
        return true;
    return false;
}

void GameApp::SetFlag9e04(unsigned int flag, bool on) // 0x00508b20
{
    if (on)
        m_9e04 |= flag;
    else
        m_9e04 &= ~flag;
}

void GameApp::ClearLevelStrings() // 0x00504ac0
{
    m_scripts.RunText("Global.StringTable.Level = {}", 0, 0, 0);
}
