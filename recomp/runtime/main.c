/* Loads your own Psychonauts.exe for its data and runs the translated program. */
#include "shims.h"
#include "window.h"

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

static char arguments[900];

static void *run(void *unused) {
    (void)unused;
    rc_lock();
    Cpu *c = rc_new_cpu(RC_STACK_SIZE);
    /* The game's sound comes from two other DLLs, which are not translated yet. */
    char line[1024];
    snprintf(line, sizeof line, "\"" GUEST_ROOT "\\Psychonauts.exe\" -nosound %s", arguments);
    crt_init(line);
    push32(c, 0);
    rc_call(c, rc_entry);
    rc_log("the game returned %d", (int)c->a.e);
    exit((int)c->a.e);
}

static u32 le32(const u8 *p) { return p[0] | p[1] << 8 | p[2] << 16 | (u32)p[3] << 24; }

static u32 crc32(const u8 *p, size_t size) {
    u32 crc = ~0u;
    while (size--) {
        crc ^= *p++;
        for (int i = 0; i < 8; i++) crc = crc >> 1 ^ (crc & 1 ? 0xEDB88320u : 0);
    }
    return ~crc;
}

/* The translated code only fits the executable it came from. */
static void load(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) { perror(path); exit(1); }
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    rewind(f);
    if (size < 4096) { fprintf(stderr, "can't read %s\n", path); exit(1); }
    u8 *data = malloc((size_t)size);
    if (!data || fread(data, 1, (size_t)size, f) != (size_t)size) { fprintf(stderr, "can't read %s\n", path); exit(1); }
    fclose(f);
    if (crc32(data, (size_t)size) != rc_exe_crc) {
        fprintf(stderr, "%s is not the executable this program was translated from\n", path);
        exit(1);
    }
    u32 pe = le32(data + 0x3C);
    if (pe > (u32)size - 84) { fprintf(stderr, "%s is damaged\n", path); exit(1); }
    u32 image_size = le32(data + pe + 24 + 56), sections = data[pe + 6], opt_size = data[pe + 20] + data[pe + 21] * 256u;
    u32 at = pe + 24 + opt_size;
    if (opt_size < 60 || at > (u32)size || sections > ((u32)size - at) / 40) {
        fprintf(stderr, "%s is damaged\n", path);
        exit(1);
    }
    rc_map(0x400000, image_size);
    rc_load_image(data, 0x400, 0x400000);
    for (u32 i = 0; i < sections; i++, at += 40) {
        u32 virtual_size = le32(data + at + 8), va = le32(data + at + 12), raw = le32(data + at + 16), from = le32(data + at + 20);
        if (raw > virtual_size) raw = virtual_size;
        if (from + raw > (u32)size || va + virtual_size > image_size) { fprintf(stderr, "%s is damaged\n", path); exit(1); }
        rc_load_image(data + from, raw, 0x400000 + va);
    }
    free(data);
}

int main(int argc, char **argv) {
    if (argc < 3) {
        fprintf(stderr, "usage: %s GAME_FOLDER SAVE_FOLDER [game arguments]\n", argv[0]);
        return 2;
    }
    for (int i = 3, n = 0; i < argc; i++) {
        n += snprintf(arguments + n, sizeof arguments - (size_t)n, strchr(argv[i], ' ') ? "\"%s\" " : "%s ", argv[i]);
        if (n >= (int)sizeof arguments) { fprintf(stderr, "too many arguments\n"); return 2; }
    }
    if (!window_start()) return 1;
    path_init(argv[1], argv[2]);
    rc_init();
    char exe[4096];
    if (!path_resolve("Psychonauts.exe", exe, sizeof exe, false)) { fprintf(stderr, "no Psychonauts.exe in %s\n", argv[1]); return 1; }
    load(exe);
    static const RcShim *const lists[] = {crt_shims, kernel_shims, user_shims, misc_shims, input_shims, d3d_shims, NULL};
    rc_bind_imports(lists);

    pthread_attr_t a;
    pthread_t t;
    pthread_attr_init(&a);
    pthread_attr_setstacksize(&a, 256u << 20);
    if (pthread_create(&t, &a, run, NULL)) { perror("pthread_create"); return 1; }
    window_run();
}
