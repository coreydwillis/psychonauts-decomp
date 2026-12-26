#include "window.h"

#include <unistd.h>

bool window_start(void) { return true; }
void window_run(void) { for (;;) pause(); }
void window_open(const char *title, int width, int height) { (void)title, (void)width, (void)height; }
void window_resize(int width, int height) { (void)width, (void)height; }
void window_pump(void) {}
bool window_focused(void) { return true; }
void window_screen_size(int *w, int *h) { *w = 1920; *h = 1080; }
bool window_gamepad_state(unsigned index, WindowGamepad *out) { (void)index, (void)out; return false; }
bool window_gamepad_rumble(unsigned index, uint16_t left, uint16_t right) { (void)index, (void)left, (void)right; return false; }
