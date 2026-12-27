/* Shared by the native replacements for imported functions. */
#ifndef PSY_RECOMP_SHIMS_H
#define PSY_RECOMP_SHIMS_H

#include <stdbool.h>
#include <stdio.h>
#include "runtime.h"

extern const RcShim crt_shims[], kernel_shims[], user_shims[], misc_shims[], input_shims[], d3d_shims[], sound_shims[],
    music_shims[], video_shims[];

/* The game's own files. The sound DLLs are all loaded or none. */
bool module_load_game(void);
bool module_load_sound(void);
void module_start(Cpu *c);                  /* run the DLLs' startup code */
bool module_present(u32 va);                /* false inside a DLL that isn't loaded */
const RcModule *module_find(const char *name);
u32 module_export(const char *dll, const char *name);   /* 0 if there is none */

/* Set an import that is a variable, not a function. */
void rc_bind_data(const char *dll, const char *name, u32 va);

/* Paths. The game sees its folder as C:\Psychonauts. Files it writes go to a separate folder,
 * which is searched first, so the installed game is never changed. */
#define GUEST_ROOT "C:\\Psychonauts"
void path_init(const char *game, const char *user);
/* Host path for a guest path. For reading, false if it does not exist. */
bool path_resolve(const char *guest, char *host, size_t size, bool write);
/* A file that is gone when it's closed, for what the game writes to one that a plugin keeps. */
FILE *path_scratch(const char *guest, bool contents);
/* The two host folders that a guest folder covers. Either may come back empty. */
void path_folders(const char *guest, char *user, char *game, size_t size);

/* printf with the arguments in guest memory at args. Returns the full length. */
int guest_format(char *out, size_t size, const char *format, u32 args);

void crt_init(const char *command_line);
u32 crt_command_line(void);
void crt_run_exit_functions(Cpu *c);
u32 clock_ms(void);

/* COM objects made for the game: a table of native methods and a host pointer. */
typedef struct { const char *name; GuestFn fn; } ComMethod;
u32 com_table(const ComMethod *methods, int count);

#define E_FAIL 0x80004005u
#define E_NOINTERFACE 0x80004002u

#endif
