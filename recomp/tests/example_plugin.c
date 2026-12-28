/* A small plugin for test_plugin.c, and a place to start for a real one. */
#include "plugin.h"

#include <string.h>

static const RecompHost *host;
static uint32_t frames;

/* The test keeps notes for both sides at this address. */
#define NOTE(i) (((uint32_t *)(void *)(host->memory + 0x500000))[i])
enum { USUAL, OTHER, STOPPED, SUM, HALF, WIDTH, HEIGHT, KEY, DOUBLE_IT, HALVE_IT, ADD_TO, METHOD, METHOD_HALF, BEFORE };

static void frame(int can_call_game) {
    int width, height;
    host->picture_size(&width, &height);
    float x = (float)width, y = (float)height;
    if (!can_call_game) {
        /* All white. */
        const RecompCorner corners[] = {{0, 0, 255, 255, 255, 255}, {2 * x, 0, 255, 255, 255, 255}, {0, 2 * y, 255, 255, 255, 255}};
        host->draw(corners, 3);
        NOTE(OTHER)++;
        return;
    }
    NOTE(USUAL) = ++frames;
    /* The left half in red. */
    const RecompCorner left[] = {{0, 0, 255, 0, 0, 255}, {x / 2, 0, 255, 0, 0, 255}, {x / 2, y, 255, 0, 0, 255},
                                 {0, 0, 255, 0, 0, 255}, {x / 2, y, 255, 0, 0, 255}, {0, y, 255, 0, 0, 255}};
    host->draw(left, 6);

    uint32_t text = host->allocate(16), arguments[] = {text, 21};
    strcpy((char *)host->memory + text, "note");
    NOTE(SUM) = host->call(NOTE(DOUBLE_IT), 2, arguments);
    NOTE(HALF) = (uint32_t)(host->call_number(NOTE(HALVE_IT), 1, arguments + 1) * 10);
    NOTE(METHOD) = host->call_method(NOTE(ADD_TO), 40, 1, (uint32_t[]){2});
    NOTE(METHOD_HALF) = (uint32_t)(host->call_method_number(NOTE(ADD_TO), 40, 1, (uint32_t[]){3}) * 10);
    host->release(text);

    uint8_t keys[256];
    host->picture_size(&width, &height);    /* again, as the game may have shown another picture meanwhile */
    host->keys(keys);
    NOTE(WIDTH) = (uint32_t)width;
    NOTE(HEIGHT) = (uint32_t)height;
    NOTE(KEY) = keys[0x1E];
    /* Then the top half in green that lets half through. */
    const RecompCorner top[] = {
        {0, 0, 0, 255, 0, 128}, {x, 0, 0, 255, 0, 128}, {x, y / 2, 0, 255, 0, 128},
        {0, 0, 0, 255, 0, 128}, {x, y / 2, 0, 255, 0, 128}, {0, y / 2, 0, 255, 0, 128}};
    host->draw(top, 6);
}
static void stop(void) { NOTE(STOPPED)++; }
static int hides_file(const char *name) { return strstr(name, "hidden") != NULL; }
static int keeps_file(const char *name) { return strstr(name, "kept") != NULL; }
static int can_save(int slot) { return slot > 3; }
/* No glow. It counts the sprite managers. */
static int before(uint32_t function, uint32_t object) {
    if (function == RECOMP_PREPARE_SPRITES) NOTE(BEFORE) += object;
    return function == RECOMP_DRAW_GLOW;
}
static void keyboard(uint8_t down[256]) { down[0x1E] = 0; }
/* Leaves the buttons and takes the movement. */
static uint32_t mouse(void *events, uint32_t size, uint32_t count) {
    uint8_t *event = events;
    uint32_t kept = 0;
    for (uint32_t i = 0; i < count; i++) {
        uint32_t what;
        memcpy(&what, event + i * size, 4);
        if (what >= 12) memmove(event + kept++ * size, event + i * size, size);
    }
    return kept;
}

const RecompPlugin *recomp_plugin(const RecompHost *h) {
    static const RecompPlugin plugin = {.version = RECOMP_PLUGIN_VERSION, .frame = frame, .stop = stop,
                                        .hides_file = hides_file, .keeps_file = keeps_file, .can_save = can_save,
                                        .keyboard = keyboard, .mouse = mouse, .before = before};
    host = h;
    return h->version == RECOMP_PLUGIN_VERSION ? &plugin : NULL;
}
