/* Gamepad, sound, video, store and shell imports. Sound and video report that they are missing. */
#include "shims.h"

#include <stdio.h>
#include <stdlib.h>

#define SHIM(name) static void name(Cpu *c)

u32 com_table(const ComMethod *methods, int count) {
    u32 table = gmalloc(4 * (u32)count);
    for (int i = 0; i < count; i++) {
        if (!methods[i].name) rc_fatal(NULL, "gap in a COM table");
        *GPTR(u32, table + 4 * (u32)i) = rc_host_function(methods[i].name, methods[i].fn);
    }
    return table;
}

SHIM(m_XInputGetState) { RET_STD(2, 1167); }   /* ERROR_DEVICE_NOT_CONNECTED */
SHIM(m_DirectSoundCreate) { if (ARG(1)) wr32(c, ARG(1), 0); RET_STD(3, 0x88780078u); }  /* DSERR_NODRIVER */

SHIM(m_ret0) { RET_STD(0, 0); }
SHIM(m_ret1) { RET_STD(1, 0); }
SHIM(m_ret2) { RET_STD(2, 0); }
SHIM(m_ret3) { RET_STD(3, 0); }
SHIM(m_ret7) { RET_STD(7, 0); }

SHIM(m_SHGetFolderPathA) { strcpy(ARGP(char, 4), "C:\\Users\\Player"); RET_STD(5, 0); }
SHIM(m_CoCreateInstance) { if (ARG(4)) wr32(c, ARG(4), 0); RET_STD(5, E_NOINTERFACE); }
SHIM(m_CoSetProxyBlanket) { RET_STD(8, E_FAIL); }
SHIM(m_VariantInit) { wr64(c, ARG(0), 0); wr64(c, ARG(0) + 8, 0); RET_STD(1, 0); }
SHIM(m_SysAllocString) {
    /* A BSTR has its length in bytes before the text. */
    u32 from = ARG(0), n = 0;
    if (!from) RET_STD(1, 0);
    while (rd16(c, from + 2 * n)) n++;
    u32 to = gmalloc(2 * n + 6);
    wr32(c, to, 2 * n);
    memcpy(GPTR(u8, to + 4), GPTR(u8, from), 2 * n + 2);
    RET_STD(1, to + 4);
}
SHIM(m_SysFreeString) { if (ARG(0)) gfree(ARG(0) - 4); RET_STD(1, 0); }
SHIM(m_SysStringLen) { RET_STD(1, ARG(0) ? rd32(c, ARG(0) - 4) / 2 : 0); }

const RcShim misc_shims[] = {
    {"XINPUT1_3", "ord_2", m_XInputGetState}, {"XINPUT1_3", "ord_3", m_XInputGetState},
    {"DSOUND", "ord_1", m_DirectSoundCreate},
    {"BINKW32", "_BinkSetSoundSystem@8", m_ret2}, {"BINKW32", "_BinkOpenDirectSound@4", m_ret1},
    {"BINKW32", "_BinkOpen@8", m_ret2}, {"BINKW32", "_BinkGetTrackID@8", m_ret2},
    {"BINKW32", "_BinkSetVolume@12", m_ret3}, {"BINKW32", "_BinkWait@4", m_ret1},
    {"BINKW32", "_BinkDoFrame@4", m_ret1}, {"BINKW32", "_BinkCopyToBuffer@28", m_ret7},
    {"BINKW32", "_BinkSetSoundTrack@8", m_ret2}, {"BINKW32", "_BinkClose@4", m_ret1},
    {"BINKW32", "_BinkNextFrame@4", m_ret1},
    {"STEAM_API", "SteamAPI_Init", m_ret0}, {"STEAM_API", "SteamAPI_Shutdown", m_ret0},
    {"STEAM_API", "SteamAPI_RunCallbacks", m_ret0}, {"STEAM_API", "SteamAPI_RegisterCallback", m_ret0},
    {"STEAM_API", "SteamAPI_UnregisterCallback", m_ret0}, {"STEAM_API", "SteamAPI_WriteMiniDump", m_ret0},
    {"STEAM_API", "SteamRemoteStorage", m_ret0}, {"STEAM_API", "SteamFriends", m_ret0},
    {"STEAM_API", "SteamUserStats", m_ret0},
    {"SHELL32", "SHGetFolderPathA", m_SHGetFolderPathA},
    {"OLE32", "CoInitialize", m_ret1}, {"OLE32", "CoUninitialize", m_ret0},
    {"OLE32", "CoCreateInstance", m_CoCreateInstance}, {"OLE32", "CoSetProxyBlanket", m_CoSetProxyBlanket},
    {"OLEAUT32", "VariantInit", m_VariantInit}, {"OLEAUT32", "VariantClear", m_VariantInit},
    {"OLEAUT32", "SysAllocString", m_SysAllocString}, {"OLEAUT32", "SysFreeString", m_SysFreeString},
    {"OLEAUT32", "SysStringLen", m_SysStringLen},
    {0, 0, 0}};
