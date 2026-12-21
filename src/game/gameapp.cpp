// Out-of-line GameApp accessors for the cameras and render channels.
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
