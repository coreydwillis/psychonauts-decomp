/* The host window. window_none.c has no display; window_sdl.c uses SDL3. */
#ifndef PSY_RECOMP_WINDOW_H
#define PSY_RECOMP_WINDOW_H

#include <stdbool.h>
#include <stdint.h>

bool window_start(void);                /* on the main thread, before the game starts */
void window_run(void);                  /* the main thread stays here */
void window_open(const char *title, int width, int height);
void window_resize(int width, int height);
void window_pump(void);                 /* collect input and system events */
bool window_focused(void);
void window_screen_size(int *w, int *h);

/* From input.c. Keys are DirectInput scan codes, axes are x, y and wheel. */
void input_key(uint8_t scan, bool down);
void input_mouse_move(int axis, int amount);
void input_mouse_button(int button, bool down);
void input_release_all(void);

/* From user.c. */
void window_post(uint32_t message, uint32_t wparam, uint32_t lparam);
void window_client_size(int *w, int *h);
void window_set_client_size(int w, int h);

#endif
