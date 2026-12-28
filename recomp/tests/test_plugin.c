/* Loads example_plugin.c the way the game does and checks what each side sees of the other.
 * It needs a display and a graphics card or a software one, but no game files. */
#include "hooks.h"
#include "no_guest.h"
#include "window.h"

#include <SDL3/SDL.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

enum { WIDTH = 64, HEIGHT = 32, NOTES = 0x500000 };
static Cpu *c;
static u32 scratch, device, back, plain;
static bool interrupt;
static u32 note(u32 i) { return rd32(c, NOTES + 4 * i); }

static u32 import(const RcShim *list, const char *name, int argc, const u32 *argv) {
    for (const RcShim *s = list; s->name; s++)
        if (!strcmp(s->name, name)) return rc_invoke(c, rc_host_function(name, s->fn), argc, argv);
    rc_fatal(c, "no %s", name);
}
#define IMPORT(list, name, ...) import(list, name, sizeof (u32[]){__VA_ARGS__} / 4, (u32[]){__VA_ARGS__})
#define CALL(object, slot, ...) \
    rc_invoke(c, rd32(c, rd32(c, object) + 4 * (slot)), sizeof (u32[]){object, ##__VA_ARGS__} / 4, (u32[]){object, ##__VA_ARGS__})
static u32 guest(const void *data, size_t size) {
    u32 va = gmalloc((u32)size);
    memcpy(GPTR(u8, va), data, size);
    return va;
}

static u32 read_picture(void) {
    EXPECT(!CALL(device, 32, back, plain), "GetRenderTargetData failed");
    CALL(plain, 13, scratch, 0, 0);
    EXPECT(rd32(c, scratch) == WIDTH * 4, "an unexpected pitch");
    return rd32(c, scratch + 4);
}
static void pixel(u32 picture, int x, int y, u32 want) {
    u32 got = rd32(c, picture + (u32)(y * WIDTH + x) * 4) & 0xFFFFFF;
    for (int i = 0; i < 24; i += 8)
        if (abs((int)(got >> i & 255) - (int)(want >> i & 255)) > 2) { EXPECT(false, "pixel %d,%d is %06x, not %06x", x, y, got, want); return; }
}

/* Stand-ins for three of the game's functions. The last is a method, which takes its argument off the stack. */
static void double_it(Cpu *c) {
    if (interrupt) {
        /* A picture while the plugin is in the middle of its own, as from the loading screen. */
        interrupt = false;
        CALL(device, 17, 0, 0, 0, 0);
        EXPECT(note(1) == 1, "%u frames without the game", note(1));
        u32 at = read_picture();
        pixel(at, 8, 28, 0xFFFFFF);
        pixel(at, 48, 28, 0xFFFFFF);
        CALL(plain, 14);
        CALL(device, 43, 0, 0, 1, 0xFF0000FF, 0, 0);
    }
    EXPECT(!strcmp(gstr(rd32(c, c->sp.e + 4)), "note"), "the plugin's text didn't arrive");
    RET_C(2 * rd32(c, c->sp.e + 8));
}
static void halve_it(Cpu *c) { RET_FP(rd32(c, c->sp.e + 4) / 2.0); }
static void add_to(Cpu *c) {
    u32 sum = c->c.e + rd32(c, c->sp.e + 4);
    if (sum == 43) fpush(c, sum / 2.0);
    RET_STD(1, sum);
}

static void test(void) {
    wr32(c, NOTES + 4 * 8, rc_host_function("double_it", double_it));
    wr32(c, NOTES + 4 * 9, rc_host_function("halve_it", halve_it));

    wr32(c, NOTES + 4 * 10, rc_host_function("add_to", add_to));

    /* Input: the plugin sees key A and takes it from the game, and leaves only the button of the mouse. */
    u32 dinput = (IMPORT(input_shims, "DirectInput8Create", 0, 0x800, 0, scratch, 0), rd32(c, scratch));
    u32 keyboard = (CALL(dinput, 3, guest((u32[]){0x6F1D2B61, 0, 0, 0}, 16), scratch, 0), rd32(c, scratch));
    u32 mouse = (CALL(dinput, 3, guest((u32[]){0x6F1D2B60, 0, 0, 0}, 16), scratch, 0), rd32(c, scratch));
    CALL(keyboard, 7);
    CALL(mouse, 7);
    input_key(0x1E, true);
    input_key(0x1F, true);
    input_mouse_move(0, 5);
    input_mouse_button(0, true);
    u32 state = gmalloc(256);
    CALL(keyboard, 9, 256, state);
    EXPECT(!rd8(c, state + 0x1E) && rd8(c, state + 0x1F) == 0x80, "the wrong keys got through");
    wr32(c, scratch, 12);
    CALL(mouse, 10, 20, state, scratch, 0);
    EXPECT(rd32(c, scratch) == 1 && rd32(c, state) == 12, "%u mouse events, the first of kind %u", rd32(c, scratch), rd32(c, state));

    EXPECT(IMPORT(kernel_shims, "GetFileAttributesA", guest("C:\\Psychonauts", 16)) == 0x10, "the game folder is gone");
    EXPECT(IMPORT(kernel_shims, "GetFileAttributesA", guest("C:\\Psychonauts\\hidden\\..", 25)) == ~0u, "a hidden file was found");

    /* A hidden file can't be opened or listed either. */
    FILE *made[2] = {fopen("plugin_shown.txt", "w"), fopen("plugin_hidden.txt", "w")};
    for (int i = 0; i < 2; i++) if (made[i]) fclose(made[i]); else EXPECT(false, "the test can't write files");
    static const char shown[] = "C:\\Psychonauts\\plugin_shown.txt", hidden[] = "C:\\Psychonauts\\plugin_hidden.txt";
    u32 file = IMPORT(kernel_shims, "CreateFileA", guest(shown, sizeof shown), 0x80000000u, 1, 0, 3, 0, 0);
    EXPECT(file != ~0u, "CreateFileA didn't open a file");
    IMPORT(kernel_shims, "CloseHandle", file);
    EXPECT(IMPORT(kernel_shims, "CreateFileA", guest(hidden, sizeof hidden), 0x80000000u, 1, 0, 3, 0, 0) == ~0u,
           "CreateFileA opened a hidden file");
    file = IMPORT(crt_shims, "fopen", guest(shown, sizeof shown), guest("rb", 3));
    EXPECT(file, "fopen didn't open a file");
    if (file) IMPORT(crt_shims, "fclose", file);
    EXPECT(!IMPORT(crt_shims, "fopen", guest(hidden, sizeof hidden), guest("rb", 3)), "fopen opened a hidden file");
    u32 found = gmalloc(320), find = IMPORT(kernel_shims, "FindFirstFileA", guest("C:\\Psychonauts\\plugin_*.txt", 28), found);
    EXPECT(find != ~0u && !strcmp(gstr(found + 44), "plugin_shown.txt"), "the wrong file was listed");
    EXPECT(!IMPORT(kernel_shims, "FindNextFileA", find, found), "a hidden file was listed");
    IMPORT(kernel_shims, "FindClose", find);

    /* The game can write to a kept file, but nothing of it stays. */
    static const char kept[] = "C:\\Psychonauts\\plugin_kept.txt";
    u32 name = guest(kept, sizeof kept), text = guest("new", 4);
    FILE *f = fopen("plugin_kept.txt", "w");
    if (f) { fputs("old", f); fclose(f); }
    file = IMPORT(kernel_shims, "CreateFileA", name, 0x40000000u, 0, 0, 2, 0, 0);
    EXPECT(file != ~0u && IMPORT(kernel_shims, "WriteFile", file, text, 3, scratch, 0) && rd32(c, scratch) == 3, "a kept file can't be written");
    EXPECT(IMPORT(kernel_shims, "SetEndOfFile", file), "a kept file can't be cut");
    IMPORT(kernel_shims, "CloseHandle", file);
    file = IMPORT(crt_shims, "fopen", name, guest("wb", 3));
    EXPECT(file && IMPORT(crt_shims, "fwrite", text, 1, 3, file) == 3, "a kept file can't be written with fwrite");
    if (file) IMPORT(crt_shims, "fclose", file);
    /* Opened for reading too, it has what it had. */
    file = IMPORT(kernel_shims, "CreateFileA", name, 0xC0000000u, 0, 0, 3, 0, 0);
    EXPECT(file != ~0u && IMPORT(kernel_shims, "ReadFile", file, scratch, 3, scratch + 8, 0) && !strncmp(gstr(scratch), "old", 3), "a kept file was empty");
    EXPECT(IMPORT(kernel_shims, "WriteFile", file, text, 3, scratch, 0), "a kept file can't be changed");
    IMPORT(kernel_shims, "CloseHandle", file);
    file = IMPORT(crt_shims, "fopen", name, guest("r+b", 4));
    EXPECT(file && IMPORT(crt_shims, "fread", scratch, 1, 3, file) == 3 && !strncmp(gstr(scratch), "old", 3), "a kept file was empty with fopen");
    if (file) IMPORT(crt_shims, "fclose", file);
    EXPECT(IMPORT(kernel_shims, "DeleteFileA", name) == 1, "deleting a kept file failed");
    EXPECT(IMPORT(crt_shims, "remove", name) == ~0u, "a kept file was removed");
    EXPECT(IMPORT(crt_shims, "rename", guest(shown, sizeof shown), name) == ~0u, "a kept file was replaced");
    char left[8] = "";
    f = fopen("plugin_kept.txt", "r");
    EXPECT(f && fgets(left, sizeof left, f) && !strcmp(left, "old"), "a kept file holds \"%s\"", left);
    if (f) fclose(f);
    remove("plugin_kept.txt");
    EXPECT(IMPORT(kernel_shims, "CreateFileA", name, 0x40000000u, 0, 0, 2, 0, 0) == ~0u && !IMPORT(crt_shims, "fopen", name, guest("wb", 3)),
           "a kept file that isn't there was made");

    /* The game asks whether it can save in a slot. */
    u32 before = c->sp.e;
    push32(c, 3);
    push32(c, 0);   /* where to return to */
    c->a.e = 7;
    EXPECT(rc_answer(c, 0x00553C40) && !c->a.e, "saving in slot 3 wasn't refused");
    wr32(c, c->sp.e + 4, 4);
    EXPECT(!rc_answer(c, 0x00553C40) && !rc_answer(c, 0x00401000), "the plugin answered for the game");

    /* Some drawing can be left out, and the plugin is told whose it is. */
    c->c.e = 77;
    EXPECT(rc_answer(c, 0x00511E40), "the glow wasn't left out");
    EXPECT(!rc_answer(c, 0x0047D010) && note(13) == 77, "the plugin heard of sprite manager %u", note(13));
    c->sp.e = before;
    remove("plugin_shown.txt");
    remove("plugin_hidden.txt");

    /* A controller with A and B swapped, and X and Y. */
    SDL_VirtualJoystickDesc pad;
    SDL_INIT_INTERFACE(&pad);
    pad.type = SDL_JOYSTICK_TYPE_GAMEPAD;
    pad.naxes = SDL_GAMEPAD_AXIS_COUNT;
    pad.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
    SDL_Joystick *joystick = SDL_OpenJoystick(SDL_AttachVirtualJoystick(&pad));
    EXPECT(joystick, "no controller: %s", SDL_GetError());
    u16 buttons = 0;
    for (int i = 0; i < 100 && buttons != 0x6010; i++) {
        SDL_Delay(20);
        if (IMPORT(misc_shims, "ord_2", 0, scratch)) continue;      /* XInputGetState */
        buttons = rd16(c, scratch + 4);
        SDL_SetJoystickVirtualButton(joystick, SDL_GAMEPAD_BUTTON_SOUTH, true);
        SDL_SetJoystickVirtualButton(joystick, SDL_GAMEPAD_BUTTON_NORTH, true);
        SDL_SetJoystickVirtualButton(joystick, SDL_GAMEPAD_BUTTON_START, true);
    }
    EXPECT(buttons == 0x6010, "the buttons are %04x", buttons);

    /* A picture: blue, with the plugin's triangles over it. */
    window_open("Plugin test", WIDTH, HEIGHT);
    u32 d3d = IMPORT(d3d_shims, "Direct3DCreate9", 32);
    u32 parameters = guest((u32[14]){WIDTH, HEIGHT, 22, 1, 0, 0, 1, 1, 1}, 56);
    if (CALL(d3d, 16, 0, 1, 1, 0x40, parameters, scratch)) { puts("no device"); failures++; return; }
    device = rd32(c, scratch);
    back = (CALL(device, 18, 0, 0, 0, scratch), rd32(c, scratch));
    plain = (CALL(device, 36, WIDTH, HEIGHT, 22, 2, scratch, 0), rd32(c, scratch));
    CALL(device, 43, 0, 0, 1, 0xFF0000FF, 0, 0);
    input_key(0x1E, true);   /* again, as the new window let go of every key */
    CALL(device, 17, 0, 0, 0, 0);
    EXPECT(note(0) == 1 && !note(1), "%u frames with the game and %u without", note(0), note(1));
    EXPECT(note(3) == 42 && note(4) == 105, "the calls returned %u and %u", note(3), note(4));
    EXPECT(note(11) == 42 && note(12) == 215, "the methods returned %u and %u", note(11), note(12));
    EXPECT(note(5) == WIDTH && note(6) == HEIGHT, "the picture is %u by %u", note(5), note(6));
    EXPECT(note(7) == 0x80, "the plugin didn't see the key");
    EXPECT(!c->top, "a call left something on the x87 stack");

    /* The second time, another picture comes in between. Each gets only its own triangles. */
    for (int i = 0; i < 2; i++) {
        if (i) {
            CALL(device, 43, 0, 0, 1, 0xFF0000FF, 0, 0);
            interrupt = true;
            CALL(device, 17, 0, 0, 0, 0);
            EXPECT(note(0) == 2 && !interrupt, "the picture in between didn't come");
        }
        u32 at = read_picture();
        pixel(at, 8, 4, 0x7F8000);
        pixel(at, 48, 4, 0x00807F);
        pixel(at, 8, 28, 0xFF0000);
        pixel(at, 48, 28, 0x0000FF);
        CALL(plain, 14);
    }

    /* A picture that a script shows from its own small stack. */
    u32 usual = c->sp.e, stack = gmalloc(24 << 10);
    c->sp.e = stack + (24 << 10) - 64;
    CALL(device, 17, 0, 0, 0, 0);
    c->sp.e = usual;
    EXPECT(note(0) == 2 && note(1) == 2, "the plugin used a script's stack");

    plugin_stop();
    plugin_stop();
    EXPECT(note(2) == 1, "stopped %u times", note(2));
}

static void *run(void *unused) {
    (void)unused;
    rc_lock();
    c = rc_new_cpu(RC_STACK_SIZE);
    plugin_main_thread(c);
    scratch = gmalloc(64);
    test();
    puts(failures ? "failed" : "ok");
    fflush(NULL);
    _Exit(failures != 0);   /* the main thread is still in the window's event loop */
}

int main(void) {
    setenv("PSY_CTRL_SWAP_ABXY", "1", 1);
    if (!window_start()) return 1;
    rc_init();
    rc_map(NOTES, 0x1000);
    path_init(".", ".");
    if (!plugin_load(".", "")) return 1;
    pthread_t t;
    if (pthread_create(&t, NULL, run, NULL)) return 1;
    window_run();
}
