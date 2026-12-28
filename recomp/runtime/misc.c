/* Gamepad, DirectSound, store and shell imports. DirectSound, which only the videos would use, reports that it is
 * missing. */
#include "hooks.h"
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

/* A with B and X with Y, for controllers with Nintendo's letters. */
static u16 swap_letters(u16 buttons) {
    static int on = -1;
    if (on < 0) { const char *set = getenv("PSY_CTRL_SWAP_ABXY"); on = set && *set == '1'; }
    if (!on) return buttons;
    return (u16)((buttons & 0x0FFF) | (buttons & 0x5000) << 1 | (buttons & 0xA000) >> 1);
}
SHIM(m_XInputGetState) {
    WindowGamepad g;
    if (!ARG(1)) RET_STD(2, 1167);  /* ERROR_DEVICE_NOT_CONNECTED */
    bool connected = window_gamepad_state(ARG(0), &g);
    if (!connected) g = (WindowGamepad){0};
    g.buttons = swap_letters(g.buttons);
    plugin_gamepad(ARG(0), connected, &g);
    if (!connected) RET_STD(2, 1167);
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
