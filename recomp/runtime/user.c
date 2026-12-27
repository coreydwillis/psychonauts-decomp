/* USER32: one window, its messages, and the pieces the game asks about. */
#include "shims.h"
#include "window.h"

#include <stdio.h>
#include <stdlib.h>

#define SHIM(name) static void name(Cpu *c)
#define HWND 0x00010002u
#define DESKTOP 0x00010001u

static u32 window_proc, window_style, class_procs[16], class_count;
static char class_names[16][64];
static bool window_exists;
static int client_width = 1280, client_height = 720;

typedef struct { u32 message, wparam, lparam; } Message;
static Message queue[256];
static u32 queue_in, queue_out;

void window_post(u32 message, u32 wparam, u32 lparam) {
    if (queue_in - queue_out < 256) queue[queue_in++ % 256] = (Message){message, wparam, lparam};
}
void window_client_size(int *w, int *h) { *w = client_width; *h = client_height; }
void window_set_client_size(int w, int h) {
    if (window_exists && (w != client_width || h != client_height)) window_resize(w, h);
    client_width = w;
    client_height = h;
}

static u32 send(Cpu *c, u32 message, u32 wparam, u32 lparam) {
    u32 argv[4] = {HWND, message, wparam, lparam};
    return window_proc ? rc_invoke(c, window_proc, 4, argv) : 0;
}
static u32 packed_size(void) { return (u32)client_height << 16 | (u32)client_width; }

SHIM(u_RegisterClassExA) {
    u32 w = ARG(0);
    if (class_count == 16) rc_fatal(c, "too many window classes");
    class_procs[class_count] = rd32(c, w + 8);
    u32 name = rd32(c, w + 40);
    snprintf(class_names[class_count], 64, "%s", name > 0xFFFF ? gstr(name) : "");
    RET_STD(1, 0xC000 + class_count++);
}
SHIM(u_CreateWindowExA) {
    u32 cls = ARG(1);
    if (window_exists) { rc_log("a second window was requested; ignored"); RET_STD(12, 0); }
    for (u32 i = 0; i < class_count; i++)
        if (cls == 0xC000 + i || (cls > 0xFFFF && !strcmp(gstr(cls), class_names[i]))) window_proc = class_procs[i];
    window_exists = true;
    window_style = ARG(3);
    if ((s32)ARG(6) > 0 && (s32)ARG(7) > 0) window_set_client_size((int)ARG(6), (int)ARG(7));
    window_open(ARG(2) ? ARGS(2) : "", client_width, client_height);
    u32 create = gmalloc(48);
    for (u32 i = 0; i < 12; i++) wr32(c, create + 4 * i, ARG(11 - (int)i));
    send(c, 0x81, 0, create);   /* WM_NCCREATE */
    send(c, 0x01, 0, create);   /* WM_CREATE */
    gfree(create);
    RET_STD(12, HWND);
}
SHIM(u_ShowWindow) {
    if (ARG(1)) {
        send(c, 0x1C, 1, 0);    /* WM_ACTIVATEAPP */
        send(c, 0x06, 1, 0);    /* WM_ACTIVATE */
        send(c, 0x07, 0, 0);    /* WM_SETFOCUS */
        send(c, 0x05, 0, packed_size());
    }
    RET_STD(2, 0);
}
SHIM(u_DestroyWindow) { if (window_exists) { window_exists = false; send(c, 0x02, 0, 0); } RET_STD(1, 1); }
SHIM(u_PostQuitMessage) { window_post(0x12, ARG(0), 0); RET_STD(1, 0); }
SHIM(u_PeekMessageA) {
    window_pump();
    if (queue_in == queue_out) RET_STD(5, 0);
    Message m = queue[queue_out % 256];
    if (ARG(4) & 1) queue_out++;
    u32 v[7] = {HWND, m.message, m.wparam, m.lparam, clock_ms(), 0, 0};
    memcpy(ARGP(u8, 0), v, sizeof v);
    RET_STD(5, 1);
}
SHIM(u_TranslateMessage) { RET_STD(1, 0); }
SHIM(u_DispatchMessageA) {
    u32 m = ARG(0);
    RET_STD(1, send(c, rd32(c, m + 4), rd32(c, m + 8), rd32(c, m + 12)));
}
SHIM(u_SendMessageA) { RET_STD(4, send(c, ARG(1), ARG(2), ARG(3))); }
SHIM(u_DefWindowProcA) {
    if (ARG(1) == 0x10) { u32 argv[1] = {HWND}; (void)argv; window_post(0x12, 0, 0); } /* WM_CLOSE */
    RET_STD(4, ARG(1) == 0x81);
}
SHIM(u_GetForegroundWindow) { RET_STD(0, window_exists && window_focused() ? HWND : DESKTOP); }
SHIM(u_GetDesktopWindow) { RET_STD(0, DESKTOP); }
SHIM(u_FindWindowA) { RET_STD(2, 0); }
SHIM(u_GetWindowLongA) { RET_STD(2, (s32)ARG(1) == -16 ? window_style : 0); }
SHIM(u_SetWindowLongA) {
    u32 old = window_style;
    if ((s32)ARG(1) == -16) window_style = ARG(2);
    RET_STD(3, old);
}
static void resize(Cpu *c, s32 w, s32 h, u32 flags) {
    if (flags & 1 || w <= 0 || h <= 0 || (w == client_width && h == client_height)) return;
    window_set_client_size(w, h);
    send(c, 0x05, 0, packed_size());
}
SHIM(u_SetWindowPos) { resize(c, (s32)ARG(4), (s32)ARG(5), ARG(6)); RET_STD(7, 1); }
SHIM(u_BeginDeferWindowPos) { RET_STD(1, 1); }
SHIM(u_DeferWindowPos) { resize(c, (s32)ARG(5), (s32)ARG(6), ARG(7)); RET_STD(8, 1); }
SHIM(u_EndDeferWindowPos) { RET_STD(1, 1); }
static void put_rect(Cpu *c, u32 to, int w, int h) {
    wr32(c, to, 0); wr32(c, to + 4, 0); wr32(c, to + 8, (u32)w); wr32(c, to + 12, (u32)h);
}
/* The window has no border as far as the game can tell. */
SHIM(u_GetRect) {
    int w = client_width, h = client_height;
    if (ARG(0) == DESKTOP) window_screen_size(&w, &h);
    put_rect(c, ARG(1), w, h);
    RET_STD(2, 1);
}
SHIM(u_AdjustWindowRect) { RET_STD(3, 1); }
SHIM(u_GetWindowInfo) {
    memset(ARGP(u8, 1) + 4, 0, 56);
    put_rect(c, ARG(1) + 4, client_width, client_height);
    put_rect(c, ARG(1) + 20, client_width, client_height);
    wr32(c, ARG(1) + 36, window_style);
    RET_STD(2, 1);
}
SHIM(u_GetSystemMetrics) {
    int w, h;
    window_screen_size(&w, &h);
    RET_STD(1, ARG(0) == 0 ? w : ARG(0) == 1 ? h : 0);
}
SHIM(u_one1) { RET_STD(1, 1); }
SHIM(u_ValidateRect) { RET_STD(2, 1); }
SHIM(u_LoadStuff2) { RET_STD(2, 0x20000); }
SHIM(u_LoadImageA) { RET_STD(6, 0x20000); }
/* One level of the resource directory: the entry with this id, or the first for id 0. */
static u32 resource_entry(Cpu *c, u32 base, u32 table, u32 id) {
    u32 named = rd16(c, table + 12), ids = rd16(c, table + 14);
    for (u32 i = 0; i < named + ids; i++) {
        u32 at = table + 16 + 8 * i;
        if (!id || (i >= named && rd32(c, at) == id)) return base + (rd32(c, at + 4) & 0x7FFFFFFF);
    }
    return 0;
}
SHIM(u_LoadStringA) {
    /* Strings are stored in blocks of 16, each a length and UTF-16 text. */
    u32 id = ARG(1), room = ARG(3), pe = 0x400000 + rd32(c, 0x40003C);
    u32 base = 0x400000 + rd32(c, pe + 24 + 96 + 16), at = resource_entry(c, base, base, 6), n = 0;
    if (at) at = resource_entry(c, base, at, id / 16 + 1);
    if (at) at = resource_entry(c, base, at, 0);
    if (room) wr8(c, ARG(2), 0);
    if (at && room) {
        at = 0x400000 + rd32(c, at);
        for (u32 i = 0; i < id % 16; i++) at += 2 + 2 * rd16(c, at);
        for (n = 0; n < rd16(c, at) && n < room - 1; n++) wr8(c, ARG(2) + n, (u8)rd16(c, at + 2 + 2 * n));
        wr8(c, ARG(2) + n, 0);
    }
    RET_STD(4, n);
}
SHIM(u_MessageBoxA) {
    rc_log("message box from %08x: %s: %s", rd32(c, c->sp.e), ARG(2) ? ARGS(2) : "", ARG(1) ? ARGS(1) : "");
    RET_STD(4, (ARG(3) & 15) == 4 ? 6 : 1);
}
SHIM(u_MessageBoxW) {
    fputs("[message] ", stderr);
    for (const u16 *p = ARGP(u16, 1); p && *p; p++) fputc(*p < 128 ? *p : '?', stderr);
    fputc('\n', stderr);
    RET_STD(4, 1);
}
SHIM(u_GetKeyboardLayout) { RET_STD(1, 0x04090409); }
SHIM(u_MapVirtualKeyExA) { RET_STD(3, 0); }
SHIM(u_SendInput) { RET_STD(3, ARG(0)); }

#define U(name) {"USER32", #name, u_##name}
const RcShim user_shims[] = {
    U(RegisterClassExA), U(CreateWindowExA), U(ShowWindow), U(DestroyWindow), U(PostQuitMessage),
    U(PeekMessageA), U(TranslateMessage), U(DispatchMessageA), U(SendMessageA), U(DefWindowProcA),
    U(GetForegroundWindow), U(GetDesktopWindow), U(FindWindowA), U(GetWindowLongA), U(SetWindowLongA),
    U(SetWindowPos), U(BeginDeferWindowPos), U(DeferWindowPos), U(EndDeferWindowPos),
    {"USER32", "GetClientRect", u_GetRect}, {"USER32", "GetWindowRect", u_GetRect}, U(AdjustWindowRect),
    U(GetWindowInfo), U(GetSystemMetrics), {"USER32", "SetCursor", u_one1}, {"USER32", "UpdateWindow", u_one1},
    U(ValidateRect), {"USER32", "LoadCursorA", u_LoadStuff2}, {"USER32", "LoadBitmapA", u_LoadStuff2},
    U(LoadImageA), U(LoadStringA), U(MessageBoxA), U(MessageBoxW), U(GetKeyboardLayout),
    U(MapVirtualKeyExA), U(SendInput),
    {0, 0, 0}};
