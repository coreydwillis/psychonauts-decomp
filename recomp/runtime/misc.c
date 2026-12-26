/* Gamepad, sound, video, store and shell imports. Sound reports that it is missing, and videos are
 * one black frame. */
#include "shims.h"
#include "window.h"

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

SHIM(m_XInputGetState) {
    WindowGamepad g;
    if (!ARG(1) || !window_gamepad_state(ARG(0), &g)) RET_STD(2, 1167);  /* ERROR_DEVICE_NOT_CONNECTED */
    u32 out = ARG(1);
    wr32(c, out + 0, g.packet);
    wr16(c, out + 4, g.buttons);
    wr8(c, out + 6, g.left_trigger);
    wr8(c, out + 7, g.right_trigger);
    wr16(c, out + 8, (u16)g.lx);
    wr16(c, out + 10, (u16)g.ly);
    wr16(c, out + 12, (u16)g.rx);
    wr16(c, out + 14, (u16)g.ry);
    RET_STD(2, 0);
}
SHIM(m_XInputSetState) {
    if (!ARG(1)) RET_STD(2, 1167);
    u16 left = rd16(c, ARG(1)), right = rd16(c, ARG(1) + 2);
    RET_STD(2, window_gamepad_rumble(ARG(0), left, right) ? 0 : 1167);
}
SHIM(m_DirectSoundCreate) { if (ARG(1)) wr32(c, ARG(1), 0); RET_STD(3, 0x88780078u); }  /* DSERR_NODRIVER */

SHIM(m_ret0) { RET_STD(0, 0); }
SHIM(m_ret1) { RET_STD(1, 0); }
SHIM(m_ret2) { RET_STD(2, 0); }

/* Videos are not decoded yet. The game uses what BinkOpen returns without checking it, so a video it
 * can't open crashes it. Give it one that ends after a single black frame. */
enum { BINK_WIDTH, BINK_HEIGHT, BINK_FRAMES, BINK_FRAME, BINK_RATE = 5, BINK_RATE_DIVISOR, BINK_BYTES = 0x100 };
SHIM(m_BinkOpen) {
    u32 video = gmalloc(BINK_BYTES), *v = GPTR(u32, video);     /* no sound tracks, at 0xF0 */
    memset(v, 0, BINK_BYTES);
    v[BINK_WIDTH] = 640;
    v[BINK_HEIGHT] = 480;
    v[BINK_FRAMES] = v[BINK_FRAME] = 1;
    v[BINK_RATE] = 30;
    v[BINK_RATE_DIVISOR] = 1;
    RET_STD(2, video);
}
SHIM(m_BinkCopyToBuffer) {
    u32 *to = ARGP(u32, 1);
    for (u32 i = 0; i < ARG(2) / 4 * ARG(3); i++) to[i] = 0xFF000000u;
    RET_STD(7, 0);
}
SHIM(m_BinkSetVolume) { RET_STD(3, 0); }
SHIM(m_BinkClose) { gfree(ARG(0)); RET_STD(1, 0); }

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
    {"XINPUT1_3", "ord_2", m_XInputGetState}, {"XINPUT1_3", "ord_3", m_XInputSetState},
    {"DSOUND", "ord_1", m_DirectSoundCreate},
    {"BINKW32", "_BinkSetSoundSystem@8", m_ret2}, {"BINKW32", "_BinkOpenDirectSound@4", m_ret1},
    {"BINKW32", "_BinkOpen@8", m_BinkOpen}, {"BINKW32", "_BinkGetTrackID@8", m_ret2},
    {"BINKW32", "_BinkSetVolume@12", m_BinkSetVolume}, {"BINKW32", "_BinkWait@4", m_ret1},
    {"BINKW32", "_BinkDoFrame@4", m_ret1}, {"BINKW32", "_BinkCopyToBuffer@28", m_BinkCopyToBuffer},
    {"BINKW32", "_BinkSetSoundTrack@8", m_ret2}, {"BINKW32", "_BinkClose@4", m_BinkClose},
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
