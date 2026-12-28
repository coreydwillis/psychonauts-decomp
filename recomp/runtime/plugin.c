/* Loads the library that RECOMP_PLUGIN names and passes things between it and the game. */
#include "d3d9.h"
#include "hooks.h"
#include "plugin.h"
#include "shims.h"
#include "window.h"

#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>

#define TEXT_(x) #x
#define TEXT(x) TEXT_(x)
enum { ROOM = 128 << 10 };      /* stack the game's functions may need */

static const RecompPlugin *plugin;
static Cpu *main_cpu, *running;
static u32 stack_low, stack_high;
static int picture_width, picture_height;

/* The functions listed as QUESTIONS in translate.py. */
static bool answer(Cpu *c, u32 va) {
    if (!plugin) return false;
    if (va != 0x00553C40) return plugin->before && plugin->before(va, c->c.e);
    if (!plugin->can_save || plugin->can_save((int)rd32(c, c->sp.e + 4))) return false;
    c->a.e = 0;
    return true;
}

static void log_line(const char *line) { rc_log("%s", line); }
static void choose(u32 choices) { rc_choices = choices; }
static Cpu *game(void) {
    if (!running || rc_cpu() != running) rc_fatal(rc_cpu(), "the plugin used the game outside frame(1)");
    return running;
}
static u32 call(u32 va, int count, const u32 *arguments) { return rc_invoke(game(), va, count, arguments); }
static double call_number(u32 va, int count, const u32 *arguments) {
    Cpu *c = game();
    rc_invoke(c, va, count, arguments);
    return fpop(c);
}
static u32 call_method(u32 va, u32 object, int count, const u32 *arguments) {
    game()->c.e = object;
    return call(va, count, arguments);
}
static double call_method_number(u32 va, u32 object, int count, const u32 *arguments) {
    game()->c.e = object;
    return call_number(va, count, arguments);
}
static u32 allocate(u32 size) { game(); return gmalloc(size); }
static void release(u32 va) { game(); gfree(va); }
static void picture_size(int *width, int *height) { *width = picture_width; *height = picture_height; }
static void draw(const RecompCorner *corners, u32 count) { gpu_overlay(corners, count); }
static int focused(void) { return window_focused(); }

static RecompHost host = {
    .version = RECOMP_PLUGIN_VERSION, .log = log_line, .choose = choose, .call = call, .call_number = call_number,
    .allocate = allocate, .release = release, .picture_size = picture_size, .draw = draw, .focused = focused,
    .keys = input_keys, .call_method = call_method, .call_method_number = call_method_number};

bool plugin_load(const char *game_folder, const char *save_folder) {
    const char *file = getenv("RECOMP_PLUGIN");
    if (!file || !*file) return true;
    void *library = dlopen(file, RTLD_NOW | RTLD_LOCAL);
    if (!library) { rc_log("can't load the plugin: %s", dlerror()); return false; }
    const RecompPlugin *(*start)(const RecompHost *);
    *(void **)&start = dlsym(library, "recomp_plugin");
    if (!start) { rc_log("%s has no recomp_plugin()", file); return false; }
    host.program = rc_exe_crc;
    host.memory = rc_mem;
    host.game_folder = game_folder;
    host.save_folder = save_folder;
    plugin = start(&host);
    if (!plugin || plugin->version != RECOMP_PLUGIN_VERSION) {
        rc_log("%s doesn't work with this build of the game: it needs another version", file);
        plugin = NULL;
        return false;
    }
    rc_answer = answer;
    /* Launchers look for the second half of this in the program, to know which plugins it can load. */
    rc_log("plugin: %s, RECOMP_PLUGIN_VERSION=" TEXT(RECOMP_PLUGIN_VERSION), file);
    return true;
}

void plugin_main_thread(Cpu *c) {
    main_cpu = c;
    stack_high = rd32(c, c->fs + 4);
    stack_low = rd32(c, c->fs + 8);
}

void plugin_frame(Cpu *c, u32 width, u32 height) {
    if (!plugin || !plugin->frame) return;
    int outer_width = picture_width, outer_height = picture_height;     /* of the frame(1) this may interrupt */
    picture_width = (int)width;
    picture_height = (int)height;
    gpu_overlay_start();
    /* The game's scripts have small stacks of their own, and play videos from there. */
    bool usual = c == main_cpu && !running && c->sp.e < stack_high && c->sp.e >= stack_low + ROOM;
    if (usual) running = c;
    plugin->frame(usual);
    if (usual) running = NULL;
    picture_width = outer_width;
    picture_height = outer_height;
}
void plugin_stop(void) {
    const RecompPlugin *p = plugin;
    plugin = NULL;
    if (p && p->stop) p->stop();
}
bool plugin_hides_file(const char *name) { return plugin && plugin->hides_file && name && plugin->hides_file(name); }
bool plugin_keeps_file(const char *name) { return plugin && plugin->keeps_file && name && plugin->keeps_file(name); }
void plugin_keyboard(u8 *keys) { if (plugin && plugin->keyboard) plugin->keyboard(keys); }
u32 plugin_mouse(void *events, u32 size, u32 count) {
    return plugin && plugin->mouse && count ? plugin->mouse(events, size, count) : count;
}
void plugin_gamepad(u32 index, bool connected, WindowGamepad *pad) {
    if (!plugin || !plugin->gamepad) return;
    RecompGamepad g = {pad->buttons, pad->left_trigger, pad->right_trigger, pad->lx, pad->ly, pad->rx, pad->ry};
    plugin->gamepad(index, connected, &pad->packet, &g);
    *pad = (WindowGamepad){pad->packet, g.buttons, g.left_trigger, g.right_trigger, g.lx, g.ly, g.rx, g.ry};
}
