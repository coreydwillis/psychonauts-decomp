/* Loads your own Psychonauts.exe and runs the translated program. */
#include "hooks.h"
#include "shims.h"
#include "window.h"

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

static char arguments[900];
static bool sound;

static void *run(void *unused) {
    (void)unused;
    rc_lock();
    Cpu *c = rc_new_cpu(RC_STACK_SIZE);
    plugin_main_thread(c);
    char line[1024];
    snprintf(line, sizeof line, "\"" GUEST_ROOT "\\Psychonauts.exe\" %s%s", sound ? "" : "-nosound ", arguments);
    crt_init(line);
    module_start(c);
    push32(c, 0);
    rc_call(c, rc_entry);
    rc_log("the game returned %d", (int)c->a.e);
    plugin_stop();
    exit((int)c->a.e);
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
    if (!module_load_game()) return 1;
    sound = module_load_sound();
    if (!sound) rc_log("the game runs without sound: this program was built without the game's sound files, or they changed");
    static const RcShim *const lists[] = {crt_shims, kernel_shims, user_shims, misc_shims, input_shims, d3d_shims, sound_shims,
                                         music_shims, video_shims, NULL};
    rc_bind_imports(lists);
    if (!plugin_load(argv[1], argv[2])) return 1;

    pthread_attr_t a;
    pthread_t t;
    pthread_attr_init(&a);
    pthread_attr_setstacksize(&a, 256u << 20);
    if (pthread_create(&t, &a, run, NULL)) { perror("pthread_create"); return 1; }
    window_run();
}
