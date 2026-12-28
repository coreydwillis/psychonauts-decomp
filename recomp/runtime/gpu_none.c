/* Draws nothing. Useful for checking startup and scripts without a graphics driver. */
#include "d3d9.h"

#include <stdlib.h>

static u32 draws;

bool gpu_open(const Object *b) { rc_log("no drawing: %ux%u", b->texture->width, b->texture->height); return true; }
void gpu_resize(int w, int h) { (void)w, (void)h; }
void gpu_draw(const State *s, const Draw *d) { (void)s, (void)d; draws++; }
void gpu_clear(const State *s, u32 f, u32 k, float z, u32 st, int n, const s32 *r) { (void)s, (void)f, (void)k, (void)z, (void)st, (void)n, (void)r; }
void gpu_copy(Object *a, const s32 *ar, Object *b, const s32 *br, bool l) { (void)a, (void)ar, (void)b, (void)br, (void)l; }
void gpu_add_shader(Object *o) { (void)o; }
bool gpu_read(Object *s, void *out, u32 pitch) { memset(out, 0, (size_t)pitch * s->texture->height); return true; }
void gpu_gamma(const u16 *ramp) { (void)ramp; }
void gpu_overlay_start(void) {}
void gpu_overlay(const RecompCorner *corners, u32 count) { (void)corners, (void)count; }
void gpu_present(Object *b) {
    (void)b;
    if (gpu_frame % 60 == 0) rc_log("frame %u, %u draws", gpu_frame, draws);
    draws = 0;
    const char *limit = getenv("RECOMP_FRAMES");
    if (limit && gpu_frame >= (u32)atoi(limit)) exit(0);
}
void gpu_release(Object *o) { (void)o; }
