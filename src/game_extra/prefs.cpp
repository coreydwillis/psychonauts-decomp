#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "classes.h"
#include "diagnostic.h"
#include "estring.h"

struct EPrefsDebugChannel {
    bool m_enabled;
    char pad1[7];
};

extern EPrefsDebugChannel g_prefsDebugChannels[]; // 0x007957b8
extern bool g_cacheShaders;                       // 0x007817cf

static inline void SetPrefsDebugChannel(int index, bool enabled) {
    g_prefsDebugChannels[index].m_enabled = enabled;
}

static inline char *PrefsAlloc(size_t size) {
    void *p = _aligned_malloc(size, 16);
    return (char *)p;
}

static inline void PrefsFree(void *ptr) {
    void *p = ptr;
    _aligned_free(p);
}

struct EPrefsGameApp {
    char pad0[0x2c];
    int m_debugInfoMode;       // +0x2c
    char pad30[0x3f - 0x30];
    bool m_showTargets;        // +0x3f
    char pad40[0x99 - 0x40];
    bool m_deadLsoBreak;       // +0x99
    char pad9a[0xb7 - 0x9a];
    bool m_simpleDebugCombo;   // +0xb7
    bool m_rumblePack;         // +0xb8
    bool m_rumblePackDefault;  // +0xb9
    bool m_subtitles;          // +0xba
    char padbb[1];
    bool m_compressBumpmaps;   // +0xbc
    bool m_autoReduceTextures; // +0xbd
    bool m_autoReduceBreak;    // +0xbe
    char padbf[0xc4 - 0xbf];
    bool m_buildText;          // +0xc4
    char padc5[0xd6 - 0xc5];
    bool m_noHud;              // +0xd6
    bool m_attractMode;        // +0xd7
    char padd8[0xde - 0xd8];
    bool m_printMemDump;       // +0xde
    char paddf[0xe7 - 0xdf];
    bool m_firstHalfDemo;      // +0xe7

    void SetLanguage(int lang); // 0x004fa120
};

extern EPrefsGameApp *g_prefsApp; // 0x0078bc20

struct EPrefsFileManager : public EFileManager {
    void AddReadPath(const char *path, bool prepend); // 0x006a8b00
};

int GetSystemLanguage_prefs(); // 0x004f8f00

class EPrefs {
public:
    bool m_sound;              // +0x00
    bool m_debugServer;        // +0x01
    bool m_mainMenu;           // +0x02
    bool m_ingameMenu;         // +0x03
    bool m_demoBuild;          // +0x04
    bool m_oxmBuild;           // +0x05
    bool m_startLog;           // +0x06
    bool m_scriptDebug;        // +0x07
    bool m_textureDebug;       // +0x08
    bool m_animDebug;          // +0x09
    bool m_renderingCutscene;  // +0x0a
    bool m_waitForConnect;     // +0x0b
    bool m_manageSounds;       // +0x0c
    bool m_pad0d;              // +0x0d
    bool m_breakOnRawString;   // +0x0e
    bool m_dvdEnvironment;     // +0x0f
    bool m_productionLoading;  // +0x10
    bool m_debugSoundStreams;  // +0x11

    void ReadPrefs();          // 0x004f7e90
};

void EPrefs::ReadPrefs() {
    // Local variable names choose VC++ 2008 /Od symbol-table buckets so stack
    // offsets match 0x004f7e90 (-0x08 file, -0x0c path, -0x10 lang, -0x140 val,
    // -0x158 memFile, -0x15c size, -0x160 buf, -0x290 key, -0x3c0 line).
    ELogFile v6;
    const char *v14 = "../psychonauts.ini";
    int v3 = GetSystemLanguage_prefs();
    if (v6.OpenLog(v14, 0)) {
        char *v18;
        unsigned int v16 = v6.CloseLog();
        v18 = PrefsAlloc(v16);
        v6.Read(v18, 1, v16);
        v6.Close();

        EMemFile v15;
        if (!v15.Open(v18, v16, false, true)) {
            PrefsFree(v18);
            return;
        }

        char v4[300];
        char v10[300];
        char v1[300];
        while (v15.ReadString(v4, 300)) {
            if (!isalpha(v4[0]))
                continue;
            sscanf(v4, "%s %s", v10, v1);
            if (_stricmp(v10, "sound") == 0) {
                m_sound = (v1[0] != '0');
                continue;
            }
            if (_stricmp(v10, "debug_server") == 0) {
                m_debugServer = (v1[0] != '0');
                continue;
            }
            if (_stricmp(v10, "main_menu") == 0) {
                m_mainMenu = (v1[0] != '0');
                continue;
            }
            if (_stricmp(v10, "ingame_menu") == 0) {
                m_ingameMenu = (v1[0] != '0');
                continue;
            }
            if (_stricmp(v10, "demo_build") == 0) {
                m_demoBuild = (v1[0] != '0');
                continue;
            }
            if (_stricmp(v10, "start_log") == 0) {
                m_startLog = (v1[0] != '0');
                continue;
            }
            if (_stricmp(v10, "wait_for_connect") == 0) {
                m_waitForConnect = (v1[0] != '0');
                continue;
            }
            if (_stricmp(v10, "manage_sounds") == 0) {
                m_manageSounds = (v1[0] != '0');
                continue;
            }
            if (_stricmp(v10, "dvd_environment") == 0) {
                m_dvdEnvironment = (v1[0] != '0');
                continue;
            }
            if (_stricmp(v10, "production_loading") == 0) {
                m_productionLoading = (v1[0] != '0');
                continue;
            }
            if (_stricmp(v10, "oxm_build") == 0) {
                m_oxmBuild = (v1[0] != '0');
                continue;
            }
            if (_stricmp(v10, "simple_debug_combo") == 0) {
                g_prefsApp->m_simpleDebugCombo = (v1[0] != '0');
                continue;
            }
            if (_stricmp(v10, "dead_lso_break") == 0) {
                g_prefsApp->m_deadLsoBreak = (v1[0] != '0');
                continue;
            }
            if (_stricmp(v10, "rumble_pack") == 0) {
                g_prefsApp->m_rumblePack = (v1[0] != '0');
                continue;
            }
            g_prefsApp->m_rumblePackDefault = g_prefsApp->m_rumblePack;
            if (_stricmp(v10, "compress_bumpmaps") == 0) {
                g_prefsApp->m_compressBumpmaps = (v1[0] != '0');
                continue;
            }
            if (_stricmp(v10, "auto_reduce_textures") == 0) {
                g_prefsApp->m_autoReduceTextures = (v1[0] != '0');
                continue;
            }
            if (_stricmp(v10, "auto_reduce_break") == 0) {
                g_prefsApp->m_autoReduceBreak = (v1[0] != '0');
                continue;
            }
            if (_stricmp(v10, "showtargets") == 0) {
                g_prefsApp->m_showTargets = (v1[0] != '0');
                continue;
            }
            if (_stricmp(v10, "buildtext") == 0) {
                g_prefsApp->m_buildText = (v1[0] != '0');
                continue;
            }
            if (_stricmp(v10, "attractmode") == 0) {
                g_prefsApp->m_attractMode = (v1[0] != '0');
                continue;
            }
            if (_stricmp(v10, "no_hud") == 0) {
                g_prefsApp->m_noHud = (v1[0] != '0');
                continue;
            }
            if (_stricmp(v10, "print_memdump") == 0) {
                g_prefsApp->m_printMemDump = (v1[0] != '0');
                continue;
            }
            if (_stricmp(v10, "break_on_rawstring") == 0) {
                m_breakOnRawString = (v1[0] != '0');
                continue;
            }
            if (_stricmp(v10, "debug_sound_streams") == 0) {
                m_debugSoundStreams = (v1[0] != '0');
                continue;
            }
            if (_stricmp(v10, "showperformanceinfo") == 0 && v1[0] != '0') {
                g_prefsApp->m_debugInfoMode = 1;
                continue;
            }
            if (_stricmp(v10, "showmemoryinfo") == 0 && v1[0] != '0') {
                g_prefsApp->m_debugInfoMode = 3;
                continue;
            }
            if (_stricmp(v10, "showmemoryinfodeltas") == 0 && v1[0] != '0') {
                g_prefsApp->m_debugInfoMode = 4;
                continue;
            }
            if (_stricmp(v10, "showplayerinfo") == 0 && v1[0] != '0') {
                g_prefsApp->m_debugInfoMode = 7;
                continue;
            }
            if (_stricmp(v10, "showcamerainfo") == 0 && v1[0] != '0') {
                g_prefsApp->m_debugInfoMode = 8;
                continue;
            }
            if (_stricmp(v10, "cacheshaders") == 0) {
                g_cacheShaders = (v1[0] != '0');
                continue;
            }
            if (_stricmp(v10, "rendering_cutscene") == 0) {
                m_renderingCutscene = (v1[0] != '0');
                continue;
            }
            if (_stricmp(v10, "subtitles") == 0) {
                g_prefsApp->m_subtitles = (v1[0] != '0');
                continue;
            }
            if (_stricmp(v10, "first_half_demo") == 0) {
                g_prefsApp->m_firstHalfDemo = (v1[0] != '0');
                continue;
            }
            if (_stricmp(v10, "TT_Localization") == 0) {
                SetPrefsDebugChannel(6, v1[0] != '0');
                continue;
            }
            if (_stricmp(v10, "TT_Physics") == 0) {
                SetPrefsDebugChannel(7, v1[0] != '0');
                continue;
            }
            if (_stricmp(v10, "TT_Anim") == 0) {
                SetPrefsDebugChannel(8, v1[0] != '0');
                continue;
            }
            if (_stricmp(v10, "TT_Render") == 0) {
                SetPrefsDebugChannel(9, v1[0] != '0');
                continue;
            }
            if (_stricmp(v10, "TT_Script") == 0) {
                SetPrefsDebugChannel(10, v1[0] != '0');
                continue;
            }
            if (_stricmp(v10, "TT_Action") == 0) {
                SetPrefsDebugChannel(11, v1[0] != '0');
                continue;
            }
            if (_stricmp(v10, "TT_Camera") == 0) {
                SetPrefsDebugChannel(12, v1[0] != '0');
                continue;
            }
            if (_stricmp(v10, "TT_Sound") == 0) {
                SetPrefsDebugChannel(13, v1[0] != '0');
                continue;
            }
            if (_stricmp(v10, "TT_Mesh") == 0) {
                SetPrefsDebugChannel(14, v1[0] != '0');
                continue;
            }
            if (_stricmp(v10, "TT_dubois") == 0) {
                SetPrefsDebugChannel(15, v1[0] != '0');
                continue;
            }
            if (_stricmp(v10, "TT_Jon") == 0) {
                SetPrefsDebugChannel(16, v1[0] != '0');
                continue;
            }
            if (_stricmp(v10, "TT_Lance") == 0) {
                SetPrefsDebugChannel(17, v1[0] != '0');
                continue;
            }
            if (_stricmp(v10, "TT_Wavey") == 0) {
                SetPrefsDebugChannel(18, v1[0] != '0');
                continue;
            }
            if (_stricmp(v10, "TT_Wilson") == 0) {
                SetPrefsDebugChannel(19, v1[0] != '0');
                continue;
            }
            if (_stricmp(v10, "script_debug") == 0) {
                m_scriptDebug = (v1[0] != '0');
                continue;
            }
            if (_stricmp(v10, "texture_debug") == 0) {
                m_textureDebug = (v1[0] != '0');
                continue;
            }
            if (_stricmp(v10, "anim_debug") == 0) {
                m_animDebug = (v1[0] != '0');
                continue;
            }
            if (strcmp(v10, "language") == 0) {
                if (_stricmp(v1, "french") == 0) {
                    v3 = 1;
                } else if (_stricmp(v1, "german") == 0) {
                    v3 = 2;
                } else if (_stricmp(v1, "english") == 0) {
                    v3 = 0;
                } else if (_stricmp(v1, "nonsense") == 0) {
                    v3 = 0;
                }
                continue;
            }
            if (strcmp(v10, "prepend_resource_dir") == 0) {
                EString dir(0, "D:/%s", v1);
                if (g_diagnosticFileFactory->Exists(dir.GetText(), 9)) {
                    ((EPrefsFileManager *)g_diagnosticFileFactory)->AddReadPath(dir.GetText(), true);
                }
                continue;
            }
            if (strcmp(v10, "mesh_debug") == 0) {
                SetPrefsDebugChannel(14, v1[0] != '0');
                continue;
            }
        }
    }

    g_prefsApp->SetLanguage(v3);
    m_mainMenu = true;
    if (!m_dvdEnvironment) {
        DiagnosticFile *fp = g_diagnosticFileFactory->Open("Levels/CAKC.plb", 0x400, 0);
        if (!fp) {
            m_dvdEnvironment = true;
        } else {
            fp->Close();
        }
    }
}
