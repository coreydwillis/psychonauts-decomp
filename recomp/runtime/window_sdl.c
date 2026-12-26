/* The game's window, keyboard and mouse through SDL3.
 *
 * macOS only allows windows and events on the main thread, so the main thread does nothing but
 * collect events, and the game's thread picks them up from a queue. */
#include "window.h"
#include "window_sdl.h"

#include <stdio.h>
#include <stdlib.h>

enum { QUEUE = 512 };
typedef enum { E_KEY, E_MOVE, E_BUTTON, E_POST, E_FOCUS } EventKind;
typedef struct { EventKind kind; int a, b; } Event;

SDL_Window *sdl_window;
static SDL_Mutex *lock;
static Event queue[QUEUE];
static unsigned queue_in, queue_out;
static SDL_AtomicInt focused;
static float wheel_rest, move_rest[2];

/* SDL3 gamepads mapped onto XInput slots 0..3. */
static SDL_Gamepad *pad_handle[4];
static SDL_JoystickID pad_id[4];
static bool pad_connected[4];
static WindowGamepad pad_state[4];
static uint16_t pad_rumble_left[4], pad_rumble_right[4];
static bool pad_rumble_dirty[4];

static int gamepad_slot(SDL_JoystickID id) {
    for (int i = 0; i < 4; i++) if (pad_handle[i] && pad_id[i] == id) return i;
    return -1;
}

static uint16_t gamepad_button_mask(uint8_t button) {
    switch (button) {
    case SDL_GAMEPAD_BUTTON_DPAD_UP:        return 0x0001;
    case SDL_GAMEPAD_BUTTON_DPAD_DOWN:      return 0x0002;
    case SDL_GAMEPAD_BUTTON_DPAD_LEFT:      return 0x0004;
    case SDL_GAMEPAD_BUTTON_DPAD_RIGHT:     return 0x0008;
    case SDL_GAMEPAD_BUTTON_START:          return 0x0010;
    case SDL_GAMEPAD_BUTTON_BACK:           return 0x0020;
    case SDL_GAMEPAD_BUTTON_LEFT_STICK:     return 0x0040;
    case SDL_GAMEPAD_BUTTON_RIGHT_STICK:    return 0x0080;
    case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER:  return 0x0100;
    case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER: return 0x0200;
    case SDL_GAMEPAD_BUTTON_SOUTH:          return 0x1000;
    case SDL_GAMEPAD_BUTTON_EAST:           return 0x2000;
    case SDL_GAMEPAD_BUTTON_WEST:           return 0x4000;
    case SDL_GAMEPAD_BUTTON_NORTH:          return 0x8000;
    default: return 0;
    }
}

static int16_t invert_y(int16_t v) { return v == -32768 ? 32767 : (int16_t)-v; }

static void gamepad_add(SDL_JoystickID id) {
    if (gamepad_slot(id) >= 0) return;
    int slot = -1;
    for (int i = 0; i < 4; i++) if (!pad_handle[i]) { slot = i; break; }
    if (slot < 0) return;
    SDL_Gamepad *pad = SDL_OpenGamepad(id);
    if (!pad) return;
    pad_handle[slot] = pad;
    pad_id[slot] = id;
    SDL_LockMutex(lock);
    pad_connected[slot] = true;
    pad_state[slot] = (WindowGamepad){.packet = 1};
    pad_rumble_dirty[slot] = false;
    SDL_UnlockMutex(lock);
}

static void gamepad_remove(SDL_JoystickID id) {
    int slot = gamepad_slot(id);
    if (slot < 0) return;
    SDL_CloseGamepad(pad_handle[slot]);
    pad_handle[slot] = NULL;
    pad_id[slot] = 0;
    SDL_LockMutex(lock);
    pad_connected[slot] = false;
    pad_state[slot] = (WindowGamepad){0};
    pad_rumble_dirty[slot] = false;
    SDL_UnlockMutex(lock);
}

static void gamepad_button(SDL_JoystickID id, uint8_t button, bool down) {
    int slot = gamepad_slot(id);
    uint16_t mask = gamepad_button_mask(button);
    if (slot < 0 || !mask) return;
    SDL_LockMutex(lock);
    if (down) pad_state[slot].buttons |= mask;
    else pad_state[slot].buttons &= (uint16_t)~mask;
    pad_state[slot].packet++;
    SDL_UnlockMutex(lock);
}

static void gamepad_axis(SDL_JoystickID id, uint8_t axis, int16_t value) {
    int slot = gamepad_slot(id);
    if (slot < 0) return;
    SDL_LockMutex(lock);
    switch (axis) {
    case SDL_GAMEPAD_AXIS_LEFTX:         pad_state[slot].lx = value; break;
    case SDL_GAMEPAD_AXIS_LEFTY:         pad_state[slot].ly = invert_y(value); break;
    case SDL_GAMEPAD_AXIS_RIGHTX:        pad_state[slot].rx = value; break;
    case SDL_GAMEPAD_AXIS_RIGHTY:        pad_state[slot].ry = invert_y(value); break;
    case SDL_GAMEPAD_AXIS_LEFT_TRIGGER:  pad_state[slot].left_trigger = (uint8_t)(value > 0 ? (value >> 7) : 0); break;
    case SDL_GAMEPAD_AXIS_RIGHT_TRIGGER: pad_state[slot].right_trigger = (uint8_t)(value > 0 ? (value >> 7) : 0); break;
    default: SDL_UnlockMutex(lock); return;
    }
    pad_state[slot].packet++;
    SDL_UnlockMutex(lock);
}

static void gamepad_flush_rumble(void) {
    for (int i = 0; i < 4; i++) {
        uint16_t left = 0, right = 0;
        bool dirty = false;
        SDL_LockMutex(lock);
        if (pad_rumble_dirty[i]) {
            left = pad_rumble_left[i];
            right = pad_rumble_right[i];
            pad_rumble_dirty[i] = false;
            dirty = true;
        }
        SDL_UnlockMutex(lock);
        if (dirty && pad_handle[i]) SDL_RumbleGamepad(pad_handle[i], left, right, 0);
    }
}

/* DirectInput scan codes. */
static const uint8_t scan[SDL_SCANCODE_COUNT] = {
    [SDL_SCANCODE_ESCAPE] = 0x01, [SDL_SCANCODE_1] = 0x02, [SDL_SCANCODE_2] = 0x03, [SDL_SCANCODE_3] = 0x04,
    [SDL_SCANCODE_4] = 0x05, [SDL_SCANCODE_5] = 0x06, [SDL_SCANCODE_6] = 0x07, [SDL_SCANCODE_7] = 0x08,
    [SDL_SCANCODE_8] = 0x09, [SDL_SCANCODE_9] = 0x0A, [SDL_SCANCODE_0] = 0x0B, [SDL_SCANCODE_MINUS] = 0x0C,
    [SDL_SCANCODE_EQUALS] = 0x0D, [SDL_SCANCODE_BACKSPACE] = 0x0E, [SDL_SCANCODE_TAB] = 0x0F, [SDL_SCANCODE_Q] = 0x10,
    [SDL_SCANCODE_W] = 0x11, [SDL_SCANCODE_E] = 0x12, [SDL_SCANCODE_R] = 0x13, [SDL_SCANCODE_T] = 0x14,
    [SDL_SCANCODE_Y] = 0x15, [SDL_SCANCODE_U] = 0x16, [SDL_SCANCODE_I] = 0x17, [SDL_SCANCODE_O] = 0x18,
    [SDL_SCANCODE_P] = 0x19, [SDL_SCANCODE_LEFTBRACKET] = 0x1A, [SDL_SCANCODE_RIGHTBRACKET] = 0x1B,
    [SDL_SCANCODE_RETURN] = 0x1C, [SDL_SCANCODE_LCTRL] = 0x1D, [SDL_SCANCODE_A] = 0x1E, [SDL_SCANCODE_S] = 0x1F,
    [SDL_SCANCODE_D] = 0x20, [SDL_SCANCODE_F] = 0x21, [SDL_SCANCODE_G] = 0x22, [SDL_SCANCODE_H] = 0x23,
    [SDL_SCANCODE_J] = 0x24, [SDL_SCANCODE_K] = 0x25, [SDL_SCANCODE_L] = 0x26, [SDL_SCANCODE_SEMICOLON] = 0x27,
    [SDL_SCANCODE_APOSTROPHE] = 0x28, [SDL_SCANCODE_GRAVE] = 0x29, [SDL_SCANCODE_LSHIFT] = 0x2A,
    [SDL_SCANCODE_BACKSLASH] = 0x2B, [SDL_SCANCODE_Z] = 0x2C, [SDL_SCANCODE_X] = 0x2D, [SDL_SCANCODE_C] = 0x2E,
    [SDL_SCANCODE_V] = 0x2F, [SDL_SCANCODE_B] = 0x30, [SDL_SCANCODE_N] = 0x31, [SDL_SCANCODE_M] = 0x32,
    [SDL_SCANCODE_COMMA] = 0x33, [SDL_SCANCODE_PERIOD] = 0x34, [SDL_SCANCODE_SLASH] = 0x35,
    [SDL_SCANCODE_RSHIFT] = 0x36, [SDL_SCANCODE_KP_MULTIPLY] = 0x37, [SDL_SCANCODE_LALT] = 0x38,
    [SDL_SCANCODE_SPACE] = 0x39, [SDL_SCANCODE_CAPSLOCK] = 0x3A, [SDL_SCANCODE_F1] = 0x3B, [SDL_SCANCODE_F2] = 0x3C,
    [SDL_SCANCODE_F3] = 0x3D, [SDL_SCANCODE_F4] = 0x3E, [SDL_SCANCODE_F5] = 0x3F, [SDL_SCANCODE_F6] = 0x40,
    [SDL_SCANCODE_F7] = 0x41, [SDL_SCANCODE_F8] = 0x42, [SDL_SCANCODE_F9] = 0x43, [SDL_SCANCODE_F10] = 0x44,
    [SDL_SCANCODE_NUMLOCKCLEAR] = 0x45, [SDL_SCANCODE_SCROLLLOCK] = 0x46, [SDL_SCANCODE_KP_7] = 0x47,
    [SDL_SCANCODE_KP_8] = 0x48, [SDL_SCANCODE_KP_9] = 0x49, [SDL_SCANCODE_KP_MINUS] = 0x4A, [SDL_SCANCODE_KP_4] = 0x4B,
    [SDL_SCANCODE_KP_5] = 0x4C, [SDL_SCANCODE_KP_6] = 0x4D, [SDL_SCANCODE_KP_PLUS] = 0x4E, [SDL_SCANCODE_KP_1] = 0x4F,
    [SDL_SCANCODE_KP_2] = 0x50, [SDL_SCANCODE_KP_3] = 0x51, [SDL_SCANCODE_KP_0] = 0x52, [SDL_SCANCODE_KP_PERIOD] = 0x53,
    [SDL_SCANCODE_NONUSBACKSLASH] = 0x56, [SDL_SCANCODE_F11] = 0x57, [SDL_SCANCODE_F12] = 0x58,
    [SDL_SCANCODE_KP_ENTER] = 0x9C, [SDL_SCANCODE_RCTRL] = 0x9D, [SDL_SCANCODE_KP_DIVIDE] = 0xB5,
    [SDL_SCANCODE_RALT] = 0xB8, [SDL_SCANCODE_PAUSE] = 0xC5, [SDL_SCANCODE_HOME] = 0xC7, [SDL_SCANCODE_UP] = 0xC8,
    [SDL_SCANCODE_PAGEUP] = 0xC9, [SDL_SCANCODE_LEFT] = 0xCB, [SDL_SCANCODE_RIGHT] = 0xCD, [SDL_SCANCODE_END] = 0xCF,
    [SDL_SCANCODE_DOWN] = 0xD0, [SDL_SCANCODE_PAGEDOWN] = 0xD1, [SDL_SCANCODE_INSERT] = 0xD2,
    [SDL_SCANCODE_DELETE] = 0xD3, [SDL_SCANCODE_LGUI] = 0xDB, [SDL_SCANCODE_RGUI] = 0xDC};

static void put(EventKind kind, int a, int b) {
    SDL_LockMutex(lock);
    if (queue_in - queue_out < QUEUE) queue[queue_in++ % QUEUE] = (Event){kind, a, b};
    SDL_UnlockMutex(lock);
}

/* Hand over whole steps and keep the fraction for later. */
static int whole(float *rest, float add) {
    *rest += add;
    int n = (int)*rest;
    *rest -= (float)n;
    return n;
}

static void focus(bool on) {
    if (SDL_SetAtomicInt(&focused, on) != (int)on) put(E_FOCUS, on, 0);
    SDL_SetWindowRelativeMouseMode(sdl_window, on);
}

static void handle(const SDL_Event *e) {
    static const uint8_t buttons[] = {0, 0, 2, 1, 3, 4};    /* left, right, middle in DirectInput's order */
    switch (e->type) {
    case SDL_EVENT_KEY_DOWN: case SDL_EVENT_KEY_UP:
        /* Windows sends these as characters too, SDL does not. */
        if (e->key.down && (e->key.key == SDLK_RETURN || e->key.key == SDLK_BACKSPACE || e->key.key == SDLK_ESCAPE || e->key.key == SDLK_TAB))
            put(E_POST, 0x102, (int)e->key.key);
        if (e->key.repeat) break;
        if (e->key.down && e->key.scancode == SDL_SCANCODE_RETURN && e->key.mod & SDL_KMOD_ALT)
            SDL_SetWindowFullscreen(sdl_window, !(SDL_GetWindowFlags(sdl_window) & SDL_WINDOW_FULLSCREEN));
        else if (e->key.scancode < SDL_SCANCODE_COUNT && scan[e->key.scancode]) put(E_KEY, scan[e->key.scancode], e->key.down);
        break;
    case SDL_EVENT_TEXT_INPUT:
        for (const char *p = e->text.text; *p; p++) if (!(*p & 0x80)) put(E_POST, 0x102, *p);  /* WM_CHAR */
        break;
    case SDL_EVENT_MOUSE_MOTION: {
        int x = whole(&move_rest[0], e->motion.xrel), y = whole(&move_rest[1], e->motion.yrel);
        if (x) put(E_MOVE, 0, x);
        if (y) put(E_MOVE, 1, y);
        break;
    }
    case SDL_EVENT_MOUSE_WHEEL: {
        int n = whole(&wheel_rest, e->wheel.y * 120);
        if (n) put(E_MOVE, 2, n);
        break;
    }
    case SDL_EVENT_MOUSE_BUTTON_DOWN: case SDL_EVENT_MOUSE_BUTTON_UP:
        if (e->button.button < sizeof buttons && e->button.button) put(E_BUTTON, buttons[e->button.button], e->button.down);
        break;
    case SDL_EVENT_WINDOW_FOCUS_GAINED: focus(true); break;
    case SDL_EVENT_WINDOW_FOCUS_LOST: focus(false); break;
    case SDL_EVENT_WINDOW_CLOSE_REQUESTED: case SDL_EVENT_QUIT:
        fputs("[recomp] asked to close\n", stderr);
        put(E_POST, 0x10, 0); break;    /* WM_CLOSE */
    case SDL_EVENT_GAMEPAD_ADDED:
        gamepad_add(e->gdevice.which);
        break;
    case SDL_EVENT_GAMEPAD_REMOVED:
        gamepad_remove(e->gdevice.which);
        break;
    case SDL_EVENT_GAMEPAD_BUTTON_DOWN: case SDL_EVENT_GAMEPAD_BUTTON_UP:
        gamepad_button(e->gbutton.which, e->gbutton.button, e->gbutton.down);
        break;
    case SDL_EVENT_GAMEPAD_AXIS_MOTION:
        gamepad_axis(e->gaxis.which, e->gaxis.axis, e->gaxis.value);
        break;
    default: break;
    }
}

bool window_start(void) {
    SDL_SetHint(SDL_HINT_MAC_CTRL_CLICK_EMULATE_RIGHT_CLICK, "0");
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) { fprintf(stderr, "SDL: %s\n", SDL_GetError()); return false; }
    lock = SDL_CreateMutex();
    if (!lock) return false;
    int count = 0;
    SDL_JoystickID *ids = SDL_GetGamepads(&count);
    if (ids) {
        for (int i = 0; i < count; i++) gamepad_add(ids[i]);
        SDL_free(ids);
    }
    return true;
}
void window_run(void) {
    /* The time limit matters: a request from SDL_RunOnMainThread() does not always end the wait. */
    for (SDL_Event e;;) {
        if (SDL_WaitEventTimeout(&e, 2)) handle(&e);
        gamepad_flush_rumble();
    }
}

typedef struct { const char *title; int width, height; } Request;
static void open_window(void *data) {
    Request *r = data;
    SDL_WindowFlags flags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;
    const char *fs = getenv("PSY_RECOMP_FULLSCREEN");
    if (fs && fs[0] == '1') flags |= SDL_WINDOW_FULLSCREEN;
    sdl_window = SDL_CreateWindow(r->title, r->width, r->height, flags);
    if (!sdl_window) { fprintf(stderr, "SDL: %s\n", SDL_GetError()); exit(1); }
    SDL_StartTextInput(sdl_window);
    focus(true);    /* a new window is in front; an event says so if it is not */
}
void window_open(const char *title, int width, int height) {
    Request r = {title, width, height};
    SDL_RunOnMainThread(open_window, &r, true);
}
static void size_window(void *data) {
    Request *r = data;
    if (!(SDL_GetWindowFlags(sdl_window) & (SDL_WINDOW_FULLSCREEN | SDL_WINDOW_MAXIMIZED))) SDL_SetWindowSize(sdl_window, r->width, r->height);
}
void window_resize(int width, int height) {
    Request r = {NULL, width, height};
    if (sdl_window) SDL_RunOnMainThread(size_window, &r, true);
}
void window_pump(void) {
    if (!lock) return;
    for (;;) {
        SDL_LockMutex(lock);
        bool any = queue_in != queue_out;
        Event e = queue[queue_out % QUEUE];
        queue_out += any;
        SDL_UnlockMutex(lock);
        if (!any) return;
        switch (e.kind) {
        case E_KEY: input_key((uint8_t)e.a, e.b); break;
        case E_MOVE: input_mouse_move(e.a, e.b); break;
        case E_BUTTON: input_mouse_button(e.a, e.b); break;
        case E_POST: window_post((uint32_t)e.a, (uint32_t)e.b, 0); break;
        case E_FOCUS:
            if (!e.a) input_release_all();
            window_post(0x1C, (uint32_t)e.a, 0);    /* WM_ACTIVATEAPP */
            window_post(0x06, (uint32_t)e.a, 0);    /* WM_ACTIVATE */
            break;
        }
    }
}
bool window_focused(void) { return SDL_GetAtomicInt(&focused); }
static void screen_size(void *data) {
    const SDL_DisplayMode *m = SDL_GetDesktopDisplayMode(SDL_GetPrimaryDisplay());
    int *size = data;
    if (m) { size[0] = m->w; size[1] = m->h; }
}
void window_screen_size(int *w, int *h) {
    int size[2] = {1920, 1080};
    SDL_RunOnMainThread(screen_size, size, true);
    *w = size[0];
    *h = size[1];
}

bool window_gamepad_state(unsigned index, WindowGamepad *out) {
    if (!lock || index >= 4 || !out) return false;
    SDL_LockMutex(lock);
    bool ok = pad_connected[index];
    if (ok) *out = pad_state[index];
    SDL_UnlockMutex(lock);
    return ok;
}

bool window_gamepad_rumble(unsigned index, uint16_t left, uint16_t right) {
    if (!lock || index >= 4) return false;
    SDL_LockMutex(lock);
    bool ok = pad_connected[index];
    if (ok) {
        pad_rumble_left[index] = left;
        pad_rumble_right[index] = right;
        pad_rumble_dirty[index] = true;
    }
    SDL_UnlockMutex(lock);
    return ok;
}
