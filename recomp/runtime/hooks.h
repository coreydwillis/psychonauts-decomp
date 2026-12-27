/* Where the runtime asks the plugin. All do nothing without one. */
#ifndef PSY_RECOMP_HOOKS_H
#define PSY_RECOMP_HOOKS_H

#include <stdbool.h>
#include "runtime.h"
#include "window.h"

/* False if RECOMP_PLUGIN names a library that can't be used. */
bool plugin_load(const char *game_folder, const char *save_folder);
void plugin_main_thread(Cpu *c);
void plugin_frame(Cpu *c, u32 width, u32 height);
void plugin_stop(void);
bool plugin_hides_file(const char *name);
bool plugin_keeps_file(const char *name);
void plugin_keyboard(u8 *keys);
u32 plugin_mouse(void *events, u32 size, u32 count);
void plugin_gamepad(u32 index, bool connected, WindowGamepad *pad);

#endif
