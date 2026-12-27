/* DirectInput 8: a keyboard and a mouse, fed by the window. */
#include "hooks.h"
#include "shims.h"
#include "window.h"

#define METHOD(name) static void name(Cpu *c)
enum { NOT_ACQUIRED = 0x8007000C, NOT_REGISTERED = 0x80040154, KEYBOARD = 0, MOUSE = 1, EVENTS = 64 };

static u8 keys[256];
static u32 guest_object[2];
static bool acquired[2];

/* Buffered mouse events, as DIDEVICEOBJECTDATA wants them. */
static struct { u32 offset, data, time; } events[EVENTS];
static u32 event_first, event_end;
static int mouse_state[3];
static u8 mouse_buttons[8];

void input_key(u8 scan, bool down) { keys[scan] = down ? 0x80 : 0; }
static void event(u32 offset, u32 data) {
    if (event_end - event_first == EVENTS) event_first++;
    events[event_end++ % EVENTS] = (typeof(events[0])){offset, data, clock_ms()};
}
void input_mouse_move(int axis, int amount) { mouse_state[axis] += amount; event(4 * (u32)axis, (u32)amount); }
void input_mouse_button(int button, bool down) { mouse_buttons[button] = down ? 0x80 : 0; event(12 + (u32)button, mouse_buttons[button]); }
void input_release_all(void) {
    memset(keys, 0, sizeof keys);
    for (int i = 0; i < 8; i++) if (mouse_buttons[i]) input_mouse_button(i, false);
}

void input_keys(u8 down[256]) { memcpy(down, keys, sizeof keys); }

static int device(Cpu *c) { return ARG(0) == guest_object[MOUSE] ? MOUSE : KEYBOARD; }

METHOD(i_QueryInterface) { wr32(c, ARG(2), 0); RET_STD(3, E_NOINTERFACE); }
METHOD(i_AddRef) { RET_STD(1, 2); }
METHOD(i_Release) { RET_STD(1, 1); }        /* the devices live as long as the game */
METHOD(i_ok1) { RET_STD(1, 0); }
METHOD(i_ok2) { RET_STD(2, 0); }
METHOD(i_ok3) { RET_STD(3, 0); }
METHOD(i_Acquire) {
    int d = device(c);
    u32 again = acquired[d];
    acquired[d] = true;
    RET_STD(1, again);                      /* 1 is S_FALSE: already acquired */
}
METHOD(i_Unacquire) { acquired[device(c)] = false; RET_STD(1, 0); }
METHOD(i_GetDeviceState) {
    int d = device(c);
    if (!acquired[d]) RET_STD(3, NOT_ACQUIRED);
    u8 *to = ARGP(u8, 2);
    u32 size = ARG(1);
    memset(to, 0, size);
    if (d == KEYBOARD) {
        memcpy(to, keys, size < 256 ? size : 256);
        if (size == 256) plugin_keyboard(to);
    }
    else if (size >= 16) {
        memcpy(to, mouse_state, 12);
        memcpy(to + 12, mouse_buttons, size >= 20 ? 8 : 4);
        memset(mouse_state, 0, sizeof mouse_state);
    }
    RET_STD(3, 0);
}
METHOD(i_GetDeviceData) {
    u32 size = ARG(1), out = ARG(2), room = rd32(c, ARG(3)), n = 0;
    bool peek = ARG(4) & 1;
    if (!acquired[device(c)]) RET_STD(5, NOT_ACQUIRED);
    if (device(c) == MOUSE) {
        for (; n < room && event_first + n != event_end; n++, out += size) {
            u32 at = event_first + n;
            if (!ARG(2)) continue;
            wr32(c, out, events[at % EVENTS].offset);
            wr32(c, out + 4, events[at % EVENTS].data);
            wr32(c, out + 8, events[at % EVENTS].time);
            wr32(c, out + 12, at + 1);
            if (size >= 20) wr32(c, out + 16, 0);
        }
        if (!peek) {
            event_first += n;
            if (ARG(2)) n = plugin_mouse(ARGP(u8, 2), size, n);
        }
    }
    wr32(c, ARG(3), n);
    RET_STD(5, 0);
}

static void missing(Cpu *c) { rc_fatal(c, "a DirectInput method that is not written"); }

static const ComMethod device_methods[] = {
    {"QueryInterface", i_QueryInterface}, {"AddRef", i_AddRef}, {"Release", i_Release},
    {"GetCapabilities", missing}, {"EnumObjects", missing}, {"GetProperty", missing},
    {"SetProperty", i_ok3}, {"Acquire", i_Acquire}, {"Unacquire", i_Unacquire},
    {"GetDeviceState", i_GetDeviceState}, {"GetDeviceData", i_GetDeviceData},
    {"SetDataFormat", i_ok2}, {"SetEventNotification", missing}, {"SetCooperativeLevel", i_ok3},
    {"GetObjectInfo", missing}, {"GetDeviceInfo", missing}, {"RunControlPanel", missing},
    {"Initialize", missing}, {"CreateEffect", missing}, {"EnumEffects", missing},
    {"GetEffectInfo", missing}, {"GetForceFeedbackState", missing}, {"SendForceFeedbackCommand", missing},
    {"EnumCreatedEffectObjects", missing}, {"Escape", missing}, {"Poll", i_ok1},
    {"SendDeviceData", missing}, {"EnumEffectsInFile", missing}, {"WriteEffectToFile", missing},
    {"BuildActionMap", missing}, {"SetActionMap", missing}, {"GetImageInfo", missing}};

METHOD(i_CreateDevice) {
    /* GUID_SysMouse is 6F1D2B60-..., GUID_SysKeyboard is 6F1D2B61-... */
    u32 which = rd32(c, ARG(1));
    if (which != 0x6F1D2B60 && which != 0x6F1D2B61) { wr32(c, ARG(2), 0); RET_STD(4, NOT_REGISTERED); }
    int d = which == 0x6F1D2B60 ? MOUSE : KEYBOARD;
    if (!guest_object[d]) {
        guest_object[d] = gmalloc(8);
        wr32(c, guest_object[d], com_table(device_methods, sizeof device_methods / sizeof *device_methods));
    }
    wr32(c, ARG(2), guest_object[d]);
    RET_STD(4, 0);
}
METHOD(i_EnumDevices) { RET_STD(5, 0); }    /* no joysticks */

static const ComMethod input_methods[] = {
    {"QueryInterface", i_QueryInterface}, {"AddRef", i_AddRef}, {"Release", i_Release},
    {"CreateDevice", i_CreateDevice}, {"EnumDevices", i_EnumDevices}, {"GetDeviceStatus", missing},
    {"RunControlPanel", missing}, {"Initialize", missing}, {"FindDevice", missing},
    {"EnumDevicesBySemantics", missing}, {"ConfigureDevices", missing}};

METHOD(DirectInput8Create) {
    static u32 object;
    if (!object) {
        object = gmalloc(8);
        wr32(c, object, com_table(input_methods, sizeof input_methods / sizeof *input_methods));
    }
    wr32(c, ARG(3), object);
    RET_STD(5, 0);
}

const RcShim input_shims[] = {{"DINPUT8", "DirectInput8Create", DirectInput8Create}, {0, 0, 0}};
