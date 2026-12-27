// Named settings, and the text files they are kept in.
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "engine.h"
#include "classes.h"
#include "input_names.h"

enum { LINE_LENGTH = 0x400, NUM_INPUTS = 0x140 };

extern const char *g_actionSettings[];      // 0x00782d20

static const char *g_settingNames[] = {     // 0x0077f5e0
    "InvertCamVert", "InvertCamHoriz", "InvertFPCam", "SmartCamera", "CameraAltitudeDampening", "EnableRumble",
    "ShowGoalPopups", "MouseSensitivity", "JoystickDeadzone",
    "ScreenWidth", "ScreenHeight", "FullScreen", "VSync", "FSAA", "FSFX", "AdvancedShading", "Shadows", "GammaCorrection",
    "MasterVolume", "FXVolume", "MusicVolume", "VoiceVolume", "ShowSubtitles", "HardwareAccel", "UseEAX", "PacketSize",
    "MusicPacketSize", "PreloadVoice"
};

void EGameSetting::SetFromASCII(const char *text) // 0x00517d30
{
    if (stricmp(text, "") == 0 && m_type != INPUT)
        return;
    switch (m_type) {
    case BOOLEAN:
        if (stricmp(text, "true") == 0)
            SetBool(true);
        else if (stricmp(text, "false") == 0)
            SetBool(false);
        break;
    case INTEGER:
        SetInt(atoi(text));
        break;
    case NUMBER:
        SetFloat((float)atof(text));
        break;
    case INPUT:
        if (stricmp(text, "") == 0) {
            SetInput(0);
            break;
        }
        for (unsigned int i = 0; i < NUM_INPUTS; i++) {
            const char *name = GetInputName(i);
            if (name) {
                // the file has the names without the slashes around some of them
                if (stricmp(text, name) == 0 || (*name == '/' && strncmp(text, name + 1, strlen(text)) == 0 && strlen(name) == strlen(text) + 2)) {
                    SetInput(i);
                    break;
                }
            }
        }
        break;
    }
}

void EGameSetting::GetAsASCII(char *line) // 0x00517f90
{
    strncpy(line, m_name, strlen(m_name) + 1);
    if (m_second)
        strncat(line, "_Alt", 4);
    strncat(line, "=", 1);
    char text[LINE_LENGTH];
    switch (m_type) {
    case BOOLEAN:
        if (m_value.m_bool)
            strncat(line, "true", 4);
        else
            strncat(line, "false", 5);
        break;
    case INTEGER:
        itoa(m_value.m_int, text, 10);
        strncat(line, text, strlen(text));
        break;
    case NUMBER:
        sprintf_safe(text, sizeof(text), "%f", m_value.m_float);
        strncat(line, text, strlen(text));
        break;
    case INPUT: {
        const char *name = GetInputName(m_value.m_int);
        if (name) {
            bool starts = *name == '/';
            bool ends = name[strlen(name) - 1] == '/';
            if (starts && ends)
                strncat(line, name + 1, strlen(name) - 2);
            else
                strncat(line, name, strlen(name));
        }
        break;
    }
    }
    strncat(line, "\n", 1);
}

void EGameSettingsList::ReadSettingsFromFile(FILE *file) // 0x00518390
{
    char line[LINE_LENGTH];
    while (fgets(line, sizeof(line), file)) {
        char *stop = strchr(line, '\r');
        if (stop)
            *stop = 0;
        stop = strchr(line, '\n');
        if (stop)
            *stop = 0;
        char *assign = strchr(line, '=');
        if (assign) {
            char curName[LINE_LENGTH];
            int chars = assign - line;
            strncpy(curName, line, chars + 1);
            curName[chars] = 0;
            bool bSecond = false;
            char *suffix = strstr(curName, "_Alt");
            if (suffix) {
                bSecond = true;
                *suffix = 0;
            }
            char data[LINE_LENGTH];
            strncpy(data, assign + 1, strlen(assign + 1) + 1);
            EGameSetting *curSetting = FindSetting(curName, bSecond);
            if (curSetting)
                curSetting->SetFromASCII(data);
        }
    }
}

void EGameSettingsList::WriteSettingsToFile(FILE *file) // 0x00518570
{
    fprintf(file, "%s%s%s", "[", m_section, "]\n");
    for (TArrayIterator<EGameSetting *> it(m_settings); it.IsValid(); it.Next()) {
        char line[LINE_LENGTH];
        it.Get()->GetAsASCII(line);
        fwrite(line, 1, strlen(line), file);
    }
    fprintf(file, "\n");
}

EGlobalSettings::EGlobalSettings(const char *section) : EGameSettingsList(section) // 0x00518680
{
    AddBool(g_settingNames[0], false, false);
    AddBool(g_settingNames[1], false, false);
    AddBool(g_settingNames[2], false, false);
    AddBool(g_settingNames[3], true, false);
    AddBool(g_settingNames[4], true, false);
    AddBool(g_settingNames[5], true, false);
    AddBool(g_settingNames[6], true, false);
    AddFloat(g_settingNames[7], 0.5f, false);
    AddFloat(g_settingNames[8], 0.15f, false);
}

// Inputs are scan codes, then the mouse (0x100) and the gamepad.
EBindingsSettings::EBindingsSettings(const char *section) : EGameSettingsList(section) // 0x005187c0
{
    AddInput(g_actionSettings[0], 0x11, false);
    AddInput(g_actionSettings[1], 0x1f, false);
    AddInput(g_actionSettings[2], 0x1e, false);
    AddInput(g_actionSettings[3], 0x20, false);
    AddInput(g_actionSettings[4], 0x39, false);
    AddInput(g_actionSettings[5], 0x102, false);
    AddInput(g_actionSettings[6], 0x21, false);
    AddInput(g_actionSettings[7], 0x2d, false);
    AddInput(g_actionSettings[8], 0x2a, false);
    AddInput(g_actionSettings[9], 0x103, false);
    AddInput(g_actionSettings[10], 0x10, false);
    AddInput(g_actionSettings[11], 0x12, false);
    AddInput(g_actionSettings[12], 0x02, false);
    AddInput(g_actionSettings[13], 0x03, false);
    AddInput(g_actionSettings[14], 0x2c, false);
    AddInput(g_actionSettings[15], 0x01, false);
    AddInput(g_actionSettings[16], 0x0f, false);
    AddInput(g_actionSettings[17], 0x48, false);
    AddInput(g_actionSettings[18], 0x50, false);
    AddInput(g_actionSettings[19], 0x4b, false);
    AddInput(g_actionSettings[20], 0x4d, false);
    AddInput(g_actionSettings[0], 0xc8, true);
    AddInput(g_actionSettings[1], 0xd0, true);
    AddInput(g_actionSettings[2], 0xcb, true);
    AddInput(g_actionSettings[3], 0xcd, true);
    AddInput(g_actionSettings[4], 0x119, true);
    AddInput(g_actionSettings[5], 0x118, true);
    AddInput(g_actionSettings[6], 0x11b, true);
    AddInput(g_actionSettings[7], 0x11a, true);
    AddInput(g_actionSettings[8], 0x11c, true);
    AddInput(g_actionSettings[9], 0x11d, true);
    AddInput(g_actionSettings[10], 0x11e, true);
    AddInput(g_actionSettings[11], 0x11f, true);
    AddInput(g_actionSettings[12], 0x116, true);
    AddInput(g_actionSettings[13], 0x117, true);
    AddInput(g_actionSettings[14], 0x123, true);
    AddInput(g_actionSettings[15], 0x120, true);
    AddInput(g_actionSettings[16], 0x122, true);
    AddInput(g_actionSettings[17], 0x13d, true);
    AddInput(g_actionSettings[18], 0x13d, true);
    AddInput(g_actionSettings[19], 0x13a, true);
    AddInput(g_actionSettings[20], 0x13a, true);
}

EGraphicsSettings::EGraphicsSettings(const char *section) : EGameSettingsList(section) // 0x005196f0
{
    AddInt(g_settingNames[9], 800, false);
    AddInt(g_settingNames[10], 600, false);
    AddBool(g_settingNames[11], true, false);
    AddBool(g_settingNames[12], true, false);
    AddBool(g_settingNames[13], true, false);
    AddBool(g_settingNames[14], true, false);
    AddBool(g_settingNames[15], true, false);
    AddBool(g_settingNames[16], true, false);
    AddFloat(g_settingNames[17], 1.0f, false);
}

ESoundSettings::ESoundSettings(const char *section) : EGameSettingsList(section) // 0x00519820
{
    AddFloat(g_settingNames[18], 1.0f, false);
    AddFloat(g_settingNames[19], 1.0f, false);
    AddFloat(g_settingNames[20], 1.0f, false);
    AddFloat(g_settingNames[21], 1.0f, false);
    AddBool(g_settingNames[22], false, false);
    AddBool(g_settingNames[23], true, false);
    AddBool(g_settingNames[24], false, false);
    AddInt(g_settingNames[25], 250, false);
    AddInt(g_settingNames[26], 375, false);
    AddBool(g_settingNames[27], true, false);
}
