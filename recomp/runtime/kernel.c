/* KERNEL32 and WINMM functions the game imports. */
#include "hooks.h"
#include "shims.h"

#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <strings.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#define SHIM(name) static void name(Cpu *c)

enum { ERROR_FILE_NOT_FOUND = 2, ERROR_INVALID_HANDLE = 6, ERROR_NO_MORE_FILES = 18, ERROR_HANDLE_EOF = 38,
       ERROR_ALREADY_EXISTS = 183 };
#define INVALID_HANDLE 0xFFFFFFFFu
#define STILL_ACTIVE 259

/* The last error lives in the thread block, as on Windows. */
static void set_error(Cpu *c, u32 e) { wr32(c, c->fs + 0x34, e); }

/* Handles -------------------------------------------------------------------- */
enum Kind { FREE, H_FILE, H_FIND, H_THREAD, H_CLOSED_THREAD, H_OTHER };
typedef struct {
    enum Kind kind;
    int fd;
    bool append;
    u32 code;           /* thread exit code */
    char **names;       /* find results: host paths */
    int count, at;
} Handle;
static Handle handles[4096];
#define HANDLE_VALUE(i) (0x100u + 4u * (u32)(i))

static u32 new_handle(Cpu *c, enum Kind kind) {
    for (int i = 1; i < 4096; i++)
        if (handles[i].kind == FREE) {
            handles[i] = (Handle){.kind = kind, .fd = -1};
            return HANDLE_VALUE(i);
        }
    rc_fatal(c, "too many handles");
}
static Handle *handle(u32 value, enum Kind kind) {
    u32 i = (value - 0x100u) / 4;
    return value >= 0x100 && i < 4096 && handles[i].kind == kind ? &handles[i] : NULL;
}

/* Time ------------------------------------------------------------------------- */
static u64 now_ns(void) {
    static u64 start;
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    u64 v = (u64)t.tv_sec * 1000000000u + (u64)t.tv_nsec;
    if (!start) start = v - 1000000000u; /* the clock never reads zero */
    return v - start;
}
u32 clock_ms(void) { return (u32)(now_ns() / 1000000u); }

#define UNIX_EPOCH 116444736000000000ull
static u64 file_time(const struct timespec *t) {
    return (u64)t->tv_sec * 10000000u + (u64)t->tv_nsec / 100 + UNIX_EPOCH;
}
static u64 system_time(void) {
    struct timespec t;
    clock_gettime(CLOCK_REALTIME, &t);
    return file_time(&t);
}
static void write_time(Cpu *c, u32 to, u64 ft, bool local) {
    time_t s = (time_t)((ft - UNIX_EPOCH) / 10000000u);
    struct tm m;
    if (local) localtime_r(&s, &m); else gmtime_r(&s, &m);
    u16 v[8] = {(u16)(m.tm_year + 1900), (u16)(m.tm_mon + 1), (u16)m.tm_wday, (u16)m.tm_mday, (u16)m.tm_hour,
                (u16)m.tm_min, (u16)m.tm_sec, (u16)(ft / 10000 % 1000)};
    (void)c;
    memcpy(GPTR(u8, to), v, sizeof v);
}
/* A thread waiting on the clock must let the others run. */
static void breathe(void) {
    static u32 calls;
    if (++calls % 64 == 0) rc_yield();
}
SHIM(k_GetTickCount) { breathe(); RET_STD(0, clock_ms()); }
SHIM(k_QueryPerformanceCounter) { breathe(); wr64(c, ARG(0), now_ns() / 100); RET_STD(1, 1); }
SHIM(k_QueryPerformanceFrequency) { wr64(c, ARG(0), 10000000); RET_STD(1, 1); }
SHIM(k_GetSystemTimeAsFileTime) { wr64(c, ARG(0), system_time()); RET_STD(1, 0); }
SHIM(k_GetSystemTime) { write_time(c, ARG(0), system_time(), false); RET_STD(1, 0); }
SHIM(k_GetLocalTime) { write_time(c, ARG(0), system_time(), true); RET_STD(1, 0); }
SHIM(k_FileTimeToSystemTime) { write_time(c, ARG(1), rd64(c, ARG(0)), false); RET_STD(2, 1); }

/* Files ------------------------------------------------------------------------- */
static int scratch_file(const char *name, bool contents) {
    FILE *f = path_scratch(name, contents);
    int fd = f ? dup(fileno(f)) : -1;
    if (f) fclose(f);
    return fd;
}
SHIM(k_CreateFileA) {
    const char *name = ARGS(0);
    u32 access = ARG(1), how = ARG(4);
    bool write = access & 0x40000000u, read = access & 0x80000000u;
    char host[4096];
    bool found = !plugin_hides_file(name) && path_resolve(name, host, sizeof host, false);
    if (getenv("RECOMP_LOG_FILES")) rc_log("open %s%s%s", name, write ? " (write)" : "", found ? "" : ": not found");
    if (!found && (how == 3 || how == 5 || !write)) { set_error(c, ERROR_FILE_NOT_FOUND); RET_STD(7, INVALID_HANDLE); }
    if (found && how == 1) { set_error(c, 80); RET_STD(7, INVALID_HANDLE); }
    bool kept = write && plugin_keeps_file(name);
    if (kept && !found) { set_error(c, 5); RET_STD(7, INVALID_HANDLE); }    /* ERROR_ACCESS_DENIED */
    if (write && !kept) {
        char source[4096];
        snprintf(source, sizeof source, "%s", host);
        path_resolve(name, host, sizeof host, true);
        if (found && strcmp(source, host) && how != 2 && how != 5) {
            /* Changing part of a game file: change a copy in the user's folder. */
            FILE *from = fopen(source, "rb"), *to = fopen(host, "wb");
            char block[65536];
            for (size_t n; from && to && (n = fread(block, 1, sizeof block, from)) > 0;) fwrite(block, 1, n, to);
            if (from) fclose(from);
            if (to) fclose(to);
        }
    }
    int flags = write ? (read ? O_RDWR : O_WRONLY) : O_RDONLY;
    if (how == 1 || how == 2 || how == 4) flags |= write ? O_CREAT : 0;
    if (how == 2 || how == 5) flags |= write ? O_TRUNC : 0;
    int fd = kept ? scratch_file(name, how == 3 || how == 4) : open(host, flags | O_CLOEXEC, 0644);
    if (fd < 0) { set_error(c, errno == EACCES ? 5 : ERROR_FILE_NOT_FOUND); RET_STD(7, INVALID_HANDLE); }
    u32 h = new_handle(c, H_FILE);
    handle(h, H_FILE)->fd = fd;
    set_error(c, found && (how == 2 || how == 4) ? ERROR_ALREADY_EXISTS : 0);
    RET_STD(7, h);
}
/* Overlapped requests finish before the call returns. */
static void finish_overlapped(Cpu *c, u32 o, u32 n) {
    wr32(c, o, 0);
    wr32(c, o + 4, n);
}
SHIM(k_ReadFile) {
    Handle *h = handle(ARG(0), H_FILE);
    u32 want = ARG(2), o = ARG(4);
    if (!h) { set_error(c, ERROR_INVALID_HANDLE); RET_STD(5, 0); }
    ssize_t n = o ? pread(h->fd, ARGP(void, 1), want, (off_t)rd64(c, o + 8)) : read(h->fd, ARGP(void, 1), want);
    if (n < 0) { set_error(c, 30); RET_STD(5, 0); }
    if (ARG(3)) wr32(c, ARG(3), (u32)n);
    if (o) {
        finish_overlapped(c, o, (u32)n);
        if (!n && want) { set_error(c, ERROR_HANDLE_EOF); RET_STD(5, 0); }
    }
    RET_STD(5, 1);
}
SHIM(k_WriteFile) {
    Handle *h = handle(ARG(0), H_FILE);
    u32 o = ARG(4);
    if (!h) { set_error(c, ERROR_INVALID_HANDLE); RET_STD(5, 0); }
    ssize_t n = o ? pwrite(h->fd, ARGP(void, 1), ARG(2), (off_t)rd64(c, o + 8)) : write(h->fd, ARGP(void, 1), ARG(2));
    if (n < 0) { set_error(c, 29); RET_STD(5, 0); }
    if (ARG(3)) wr32(c, ARG(3), (u32)n);
    if (o) finish_overlapped(c, o, (u32)n);
    RET_STD(5, 1);
}
SHIM(k_GetOverlappedResult) { wr32(c, ARG(2), rd32(c, ARG(1) + 4)); RET_STD(4, 1); }
SHIM(k_SetFilePointer) {
    Handle *h = handle(ARG(0), H_FILE);
    if (!h) { set_error(c, ERROR_INVALID_HANDLE); RET_STD(4, INVALID_HANDLE); }
    s64 move = ARG(2) ? (s64)((u64)rd32(c, ARG(2)) << 32 | ARG(1)) : (s32)ARG(1);
    off_t at = lseek(h->fd, (off_t)move, (int)ARG(3));
    if (at < 0) { set_error(c, 131); RET_STD(4, INVALID_HANDLE); }
    if (ARG(2)) wr32(c, ARG(2), (u32)((u64)at >> 32));
    set_error(c, 0);
    RET_STD(4, at);
}
SHIM(k_GetFileSize) {
    Handle *h = handle(ARG(0), H_FILE);
    struct stat st;
    if (!h || fstat(h->fd, &st)) { set_error(c, ERROR_INVALID_HANDLE); RET_STD(2, INVALID_HANDLE); }
    if (ARG(1)) wr32(c, ARG(1), (u32)((u64)st.st_size >> 32));
    set_error(c, 0);
    RET_STD(2, st.st_size);
}
SHIM(k_SetEndOfFile) {
    Handle *h = handle(ARG(0), H_FILE);
    RET_STD(1, h && !ftruncate(h->fd, lseek(h->fd, 0, SEEK_CUR)));
}
static u64 modified(const struct stat *st) {
#ifdef __APPLE__
    return file_time(&st->st_mtimespec);
#else
    return file_time(&st->st_mtim);
#endif
}
SHIM(k_GetFileTime) {
    Handle *h = handle(ARG(0), H_FILE);
    struct stat st;
    if (!h || fstat(h->fd, &st)) { set_error(c, ERROR_INVALID_HANDLE); RET_STD(4, 0); }
    for (int i = 1; i < 4; i++)
        if (ARG(i)) wr64(c, ARG(i), modified(&st));
    RET_STD(4, 1);
}
SHIM(k_SetFileTime) {
    Handle *h = handle(ARG(0), H_FILE);
    if (h && ARG(3)) {
        u64 t = rd64(c, ARG(3)) - UNIX_EPOCH;
        struct timespec when[2] = {{.tv_nsec = UTIME_OMIT}, {(time_t)(t / 10000000u), (long)(t % 10000000u * 100)}};
        futimens(h->fd, when);
    }
    RET_STD(4, h != NULL);
}
SHIM(k_GetFileAttributesA) {
    char host[4096];
    struct stat st;
    if (plugin_hides_file(ARGS(0)) || !path_resolve(ARGS(0), host, sizeof host, false) || stat(host, &st)) {
        set_error(c, ERROR_FILE_NOT_FOUND);
        RET_STD(1, 0xFFFFFFFFu);
    }
    RET_STD(1, S_ISDIR(st.st_mode) ? 0x10 : 0x80);
}
SHIM(k_CreateDirectoryA) {
    char host[4096];
    bool exists = path_resolve(ARGS(0), host, sizeof host, false);
    if (exists) { set_error(c, ERROR_ALREADY_EXISTS); RET_STD(2, 0); }
    path_resolve(ARGS(0), host, sizeof host, true);
    RET_STD(2, !mkdir(host, 0755));
}
SHIM(k_DeleteFileA) {
    char host[4096];
    /* The game deletes a save before it writes it, so it's told that this worked. */
    if (plugin_keeps_file(ARGS(0)) && path_resolve(ARGS(0), host, sizeof host, false)) RET_STD(1, 1);
    path_resolve(ARGS(0), host, sizeof host, true);
    RET_STD(1, !unlink(host));
}

/* Windows wildcards, where *.* matches everything. */
static bool wildcard(const char *p, const char *s) {
    if (!strcmp(p, "*.*")) return true;
    for (; *p; p++, s++) {
        if (*p == '*') {
            for (;; s++) {
                if (wildcard(p + 1, s)) return true;
                if (!*s) return false;
            }
        }
        if (!*s || (*p != '?' && strncasecmp(p, s, 1))) return false;
    }
    return !*s;
}
static void fill_find(Cpu *c, u32 to, const char *path) {
    struct stat st;
    const char *name = strrchr(path, '/') + 1;
    memset(GPTR(u8, to), 0, 320);
    if (stat(path, &st)) return;
    wr32(c, to, S_ISDIR(st.st_mode) ? 0x10 : 0x80);
    for (u32 i = 0; i < 3; i++) wr64(c, to + 4 + 8 * i, modified(&st));
    wr32(c, to + 28, (u32)((u64)st.st_size >> 32));
    wr32(c, to + 32, (u32)st.st_size);
    snprintf(GPTR(char, to + 44), 260, "%s", name);
}
static int by_name(const void *a, const void *b) { return strcasecmp(*(char *const *)a, *(char *const *)b); }
SHIM(k_FindFirstFileA) {
    char folder[2048], host[2][4096];
    const char *spec = ARGS(0), *pattern = spec;
    for (const char *p = spec; *p; p++) if (*p == '\\' || *p == '/') pattern = p + 1;
    snprintf(folder, sizeof folder, "%.*s", (int)(pattern - spec), spec);
    if (getenv("RECOMP_LOG_FILES")) rc_log("find %s", spec);
    path_folders(folder, host[0], host[1], sizeof host[0]);
    u32 value = new_handle(c, H_FIND);
    Handle *h = handle(value, H_FIND);
    for (int i = 0; i < 2; i++) {
        DIR *d = *host[i] ? opendir(host[i]) : NULL;
        if (!d) continue;
        for (struct dirent *e; (e = readdir(d));) {
            if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..") || !wildcard(pattern, e->d_name)) continue;
            char name[sizeof folder + sizeof e->d_name];
            snprintf(name, sizeof name, "%s%s", folder, e->d_name);
            if (plugin_hides_file(name)) continue;
            bool seen = false;
            for (int k = 0; k < h->count; k++) seen |= !strcasecmp(strrchr(h->names[k], '/') + 1, e->d_name);
            if (seen) continue;
            h->names = realloc(h->names, sizeof *h->names * (size_t)(h->count + 1));
            size_t n = strlen(host[i]) + strlen(e->d_name) + 2;
            h->names[h->count] = malloc(n);
            snprintf(h->names[h->count++], n, "%s/%s", host[i], e->d_name);
        }
        closedir(d);
    }
    if (!h->count) { h->kind = FREE; set_error(c, ERROR_FILE_NOT_FOUND); RET_STD(2, INVALID_HANDLE); }
    qsort(h->names, (size_t)h->count, sizeof *h->names, by_name);
    fill_find(c, ARG(1), h->names[h->at++]);
    RET_STD(2, value);
}
SHIM(k_FindNextFileA) {
    Handle *h = handle(ARG(0), H_FIND);
    if (!h || h->at == h->count) { set_error(c, ERROR_NO_MORE_FILES); RET_STD(2, 0); }
    fill_find(c, ARG(1), h->names[h->at++]);
    RET_STD(2, 1);
}
SHIM(k_FindClose) {
    Handle *h = handle(ARG(0), H_FIND);
    if (h) {
        for (int i = 0; i < h->count; i++) free(h->names[i]);
        free(h->names);
        h->kind = FREE;
    }
    RET_STD(1, h != NULL);
}
SHIM(k_CloseHandle) {
    u32 i = (ARG(0) - 0x100u) / 4;
    if (ARG(0) < 0x100 || i >= 4096 || handles[i].kind == FREE || handles[i].kind == H_CLOSED_THREAD) { set_error(c, ERROR_INVALID_HANDLE); RET_STD(1, 0); }
    if (handles[i].kind == H_FILE) close(handles[i].fd);
    /* A running thread still writes its exit code, so it frees its own entry when it ends. */
    handles[i].kind = handles[i].kind == H_THREAD && handles[i].code == STILL_ACTIVE ? H_CLOSED_THREAD : FREE;
    RET_STD(1, 1);
}

/* Drives ---------------------------------------------------------------------------- */
SHIM(k_GetDiskFreeSpaceA) {
    /* 512 bytes * 8 * 2^20 clusters: 4 GB free, without overflowing 32-bit sums in the game */
    if (ARG(1)) wr32(c, ARG(1), 8);
    if (ARG(2)) wr32(c, ARG(2), 512);
    if (ARG(3)) wr32(c, ARG(3), 0x7FFFF);
    if (ARG(4)) wr32(c, ARG(4), 0xFFFFF);
    RET_STD(5, 1);
}
SHIM(k_GetDriveTypeA) { RET_STD(1, 3); }
SHIM(k_GetLogicalDriveStringsA) { if (ARG(0) >= 5) memcpy(ARGP(char, 1), "C:\\\0", 5); RET_STD(2, 4); }
SHIM(k_GetVolumeInformationA) {
    if (ARG(1) && ARG(2)) *ARGP(char, 1) = 0;
    if (ARG(3)) wr32(c, ARG(3), 0x12345678);
    if (ARG(4)) wr32(c, ARG(4), 255);
    if (ARG(5)) wr32(c, ARG(5), 0);
    if (ARG(6) && ARG(7) > 4) strcpy(ARGP(char, 6), "NTFS");
    RET_STD(8, 1);
}

/* Threads and locks ------------------------------------------------------------------- */
typedef struct { u32 start, argument, stack, handle, id; } ThreadStart;
static u32 next_thread = 0x1000;

static void *thread_main(void *p) {
    ThreadStart t = *(ThreadStart *)p;
    free(p);
    rc_lock();
    Cpu *c = rc_new_cpu(t.stack < RC_STACK_SIZE ? RC_STACK_SIZE : t.stack);
    wr32(c, c->fs + 0x24, t.id);
    u32 code = rc_invoke(c, t.start, 1, &t.argument);
    Handle *h = &handles[(t.handle - 0x100) / 4];
    h->code = code;
    if (h->kind == H_CLOSED_THREAD) h->kind = FREE;
    rc_free_cpu(c);
    rc_unlock();
    return NULL;
}
SHIM(k_CreateThread) {
    ThreadStart *t = malloc(sizeof *t);
    *t = (ThreadStart){ARG(2), ARG(3), ARG(1), new_handle(c, H_THREAD), ++next_thread};
    handles[(t->handle - 0x100) / 4].code = STILL_ACTIVE;
    if (ARG(4) & 4) rc_fatal(c, "suspended thread");
    if (ARG(5)) wr32(c, ARG(5), t->id);
    u32 h = t->handle;
    if (getenv("RECOMP_LOG_THREADS")) rc_log("thread %x starts at %08x, made by %08x", t->id, t->start, rd32(c, c->sp.e));
    pthread_attr_t a;
    pthread_t thread;
    pthread_attr_init(&a);
    pthread_attr_setstacksize(&a, 64u << 20);
    pthread_attr_setdetachstate(&a, PTHREAD_CREATE_DETACHED);
    if (pthread_create(&thread, &a, thread_main, t)) rc_fatal(c, "could not start a thread");
    pthread_attr_destroy(&a);
    RET_STD(6, h);
}
SHIM(k_GetExitCodeThread) {
    Handle *h = handle(ARG(0), H_THREAD);
    if (h && h->code == STILL_ACTIVE) rc_yield();
    if (h) wr32(c, ARG(1), h->code);
    RET_STD(2, h != NULL);
}
SHIM(k_GetCurrentThreadId) { u32 id = rd32(c, c->fs + 0x24); RET_STD(0, id ? id : 0x1000); }
SHIM(k_Sleep) {
    u32 ms = ARG(0);
    struct timespec t = {ms / 1000, ms % 1000 * 1000000};
    if (!ms) rc_yield();
    else { rc_unlock(); nanosleep(&t, NULL); rc_lock(); }
    RET_STD(1, 0);
}
/* CRITICAL_SECTION: recursion count at 8, owner at 12. */
SHIM(k_InitializeCriticalSection) { memset(ARGP(u8, 0), 0, 24); RET_STD(1, 0); }
SHIM(k_EnterCriticalSection) {
    u32 s = ARG(0);
    while (rd32(c, s + 12) && rd32(c, s + 12) != c->fs) rc_yield();
    wr32(c, s + 12, c->fs);
    wr32(c, s + 8, rd32(c, s + 8) + 1);
    RET_STD(1, 0);
}
SHIM(k_LeaveCriticalSection) {
    u32 s = ARG(0), n = rd32(c, s + 8);
    if (n) wr32(c, s + 8, --n);
    if (!n) wr32(c, s + 12, 0);
    RET_STD(1, 0);
}
SHIM(k_TlsAlloc) { static u32 next; RET_STD(0, next < 64 ? next++ : INVALID_HANDLE); }
SHIM(k_TlsGetValue) { set_error(c, 0); RET_STD(1, rd32(c, c->fs + 0xE10 + 4 * ARG(0))); }
SHIM(k_TlsSetValue) { wr32(c, c->fs + 0xE10 + 4 * ARG(0), ARG(1)); RET_STD(2, 1); }
SHIM(k_InterlockedExchange) { u32 old = rd32(c, ARG(0)); wr32(c, ARG(0), ARG(1)); RET_STD(2, old); }
SHIM(k_InterlockedCompareExchange) {
    u32 old = rd32(c, ARG(0));
    if (old == ARG(2)) wr32(c, ARG(0), ARG(1));
    RET_STD(3, old);
}
SHIM(k_CreateEventA) { RET_STD(4, new_handle(c, H_OTHER)); }
SHIM(k_CreateMutexA) { set_error(c, 0); RET_STD(3, new_handle(c, H_OTHER)); }

/* Process and system ---------------------------------------------------------------------- */
SHIM(k_ExitProcess) { plugin_stop(); fflush(NULL); _exit((int)ARG(0)); }
SHIM(k_TerminateProcess) { rc_fatal(c, "the game terminated itself with code %u", ARG(1)); }
SHIM(k_GetLastError) { RET_STD(0, rd32(c, c->fs + 0x34)); }
SHIM(k_GetCurrentProcess) { RET_STD(0, 0xFFFFFFFFu); }
SHIM(k_GetCurrentProcessId) { RET_STD(0, 0x2A4); }
SHIM(k_IsDebuggerPresent) { RET_STD(0, 0); }
SHIM(k_OutputDebugStringA) { if (getenv("RECOMP_LOG_DEBUG")) fprintf(stderr, "%s", ARGS(0)); RET_STD(1, 0); }
SHIM(k_OutputDebugStringW) { RET_STD(1, 0); }
SHIM(k_DebugBreak) { rc_fatal(c, "DebugBreak called from %08x", rd32(c, c->sp.e)); }
SHIM(k_SetUnhandledExceptionFilter) { RET_STD(1, 0); }
SHIM(k_UnhandledExceptionFilter) { rc_fatal(c, "unhandled exception"); }
SHIM(k_SetErrorMode) { RET_STD(1, 0); }
SHIM(k_GetStartupInfoA) { memset(ARGP(u8, 0), 0, 68); wr32(c, ARG(0), 68); RET_STD(1, 0); }
/* Pretend addresses of DLLs that are not the game's code. */
enum { KERNEL32 = 0x7C800000, VORBISFILE = 0x7D000000, OPENAL32 = 0x7D100000 };
SHIM(k_GetModuleHandleA) {
    const char *name = ARGS(0);
    const RcModule *m = name ? module_find(name) : NULL;
    RET_STD(1, m ? m->base : name ? 0 : 0x00400000);
}
SHIM(k_GetModuleHandleW) {
    /* The sound DLLs ask for KERNEL32 and give up without it, then do without the functions they look for. */
    u32 name = ARG(0);
    RET_STD(1, !name ? 0x00400000 : (rd16(c, name) | 32) == 'k' ? KERNEL32 : 0);
}
SHIM(k_LoadLibraryA) {
    if (!strcasecmp(ARGS(0), "vorbisfile.dll")) RET_STD(1, VORBISFILE);
    if (!strcasecmp(ARGS(0), "OpenAL32.dll")) RET_STD(1, OPENAL32);
    rc_log("LoadLibrary %s: not available", ARGS(0));
    set_error(c, 126);
    RET_STD(1, 0);
}
SHIM(k_FreeLibrary) { RET_STD(1, 1); }
SHIM(k_GetProcAddress) {
    const RcShim *s = ARG(0) == VORBISFILE ? music_shims : ARG(0) == OPENAL32 ? sound_shims : NULL;
    for (; s && s->name; s++)
        if (!strcmp(s->name, ARGS(1))) RET_STD(2, rc_host_function(s->name, s->fn));
    set_error(c, 127);
    RET_STD(2, 0);
}
SHIM(k_GetModuleFileNameA) {
    const char *file = "Psychonauts.exe";
    for (const RcModule *m = rc_modules; m->file; m++) if (m->base == ARG(0)) file = m->file;
    RET_STD(3, snprintf(ARGP(char, 1), ARG(2), GUEST_ROOT "\\%s", file));
}
SHIM(k_GetVersionExA) {
    u32 v = ARG(0);
    wr32(c, v + 4, 5);       /* Windows XP */
    wr32(c, v + 8, 1);
    wr32(c, v + 12, 2600);
    wr32(c, v + 16, 2);
    strcpy(GPTR(char, v + 20), "Service Pack 3");
    RET_STD(1, 1);
}
SHIM(k_GlobalMemoryStatus) {
    u32 v[8] = {32, 25, 0x7FFFFFFF, 0x60000000, 0x7FFFFFFF, 0x60000000, 0x7FFE0000, 0x60000000};
    memcpy(ARGP(u8, 0), v, sizeof v);
    RET_STD(1, 0);
}
SHIM(k_GetUserDefaultUILanguage) { RET_STD(0, 0x409); }
SHIM(k_FormatMessageA) {
    if (ARG(0) & 0x100) wr32(c, ARG(4), gstrdup("error"));
    else if (ARG(5)) snprintf(ARGP(char, 4), ARG(5), "error %u", ARG(2));
    RET_STD(7, 5);
}
SHIM(k_LocalFree) { gfree(ARG(0)); RET_STD(1, 0); }
SHIM(k_VirtualAlloc) {
    u32 at = ARG(0);
    if (!at) {
        at = gmemalign(0x10000, (ARG(1) + 0xFFF) & ~0xFFFu);
        if (at) memset(GPTR(u8, at), 0, ARG(1));
    }
    RET_STD(4, at);
}
SHIM(k_VirtualFree) { if (ARG(2) & 0x8000) gfree(ARG(0)); RET_STD(3, 1); }
SHIM(k_MultiByteToWideChar) {
    const u8 *from = ARGP(u8, 2);
    u32 n = ARG(3) == 0xFFFFFFFFu ? (u32)strlen((const char *)from) + 1 : ARG(3), room = ARG(5);
    for (u32 i = 0; room && i < n && i < room; i++) wr16(c, ARG(4) + 2 * i, from[i]);
    RET_STD(6, room && n > room ? 0 : n);
}
SHIM(k_WideCharToMultiByte) {
    u32 from = ARG(2), n = ARG(3), room = ARG(5);
    if (n == 0xFFFFFFFFu) for (n = 1; rd16(c, from + 2 * (n - 1)); n++) {}
    for (u32 i = 0; room && i < n && i < room; i++) {
        u16 k = rd16(c, from + 2 * i);
        wr8(c, ARG(4) + i, k < 256 ? (u8)k : '?');
    }
    RET_STD(8, room && n > room ? 0 : n);
}

/* What the sound DLLs need for the C library inside them -------------------------------------- */
/* The engine goes to the game folder to load its decoder, and back. The game never leaves it. */
SHIM(k_GetCurrentDirectoryA) {
    u32 n = sizeof GUEST_ROOT;
    if (ARG(0) >= n) memcpy(ARGP(char, 1), GUEST_ROOT, n);
    RET_STD(2, ARG(0) >= n ? n - 1 : n);
}
SHIM(k_SetCurrentDirectoryA) { RET_STD(1, 1); }
SHIM(k_SetEnvironmentVariableA) { RET_STD(2, 1); }
SHIM(k_GetFullPathNameA) {
    const char *name = ARGS(0);
    bool whole = name[0] == '\\' || (name[0] && name[1] == ':');
    char full[1024];
    int n = snprintf(full, sizeof full, "%s%s%s", whole ? "" : GUEST_ROOT, whole ? "" : "\\", name);
    if (n >= (int)sizeof full) RET_STD(4, 0);
    if (ARG(1) <= (u32)n) RET_STD(4, n + 1);
    memcpy(ARGP(char, 2), full, (size_t)n + 1);
    if (ARG(3)) wr32(c, ARG(3), full[n - 1] == '\\' ? 0 : ARG(2) + (u32)(strrchr(full, '\\') + 1 - full));
    RET_STD(4, n);
}
SHIM(k_HeapAlloc) {
    u32 at = gmalloc(ARG(2));
    if (at && ARG(1) & 8) memset(GPTR(u8, at), 0, ARG(2));
    RET_STD(3, at);
}
SHIM(k_HeapReAlloc) {
    u32 old = gsize(ARG(2)), size = ARG(3), at = ARG(1) & 16 && size > old ? 0 : grealloc(ARG(2), size);
    if (at && ARG(1) & 8 && size > old) memset(GPTR(u8, at + old), 0, size - old);
    RET_STD(4, at);
}
SHIM(k_HeapFree) { gfree(ARG(2)); RET_STD(3, 1); }
SHIM(k_HeapSize) { RET_STD(3, gsize(ARG(2))); }
SHIM(k_HeapCreate) { RET_STD(3, 0x10000); }
SHIM(k_HeapDestroy) { RET_STD(1, 1); }
SHIM(k_GetProcessHeap) { RET_STD(0, 0x10000); }
SHIM(k_TlsFree) { RET_STD(1, 1); }
SHIM(k_InterlockedIncrement) { u32 v = rd32(c, ARG(0)) + 1; wr32(c, ARG(0), v); RET_STD(1, v); }
SHIM(k_InterlockedDecrement) { u32 v = rd32(c, ARG(0)) - 1; wr32(c, ARG(0), v); RET_STD(1, v); }
SHIM(k_InitializeCriticalSectionAndSpinCount) { memset(ARGP(u8, 0), 0, 24); RET_STD(2, 1); }
SHIM(k_SetLastError) { set_error(c, ARG(0)); RET_STD(1, 0); }
SHIM(k_GetCommandLineA) { RET_STD(0, crt_command_line()); }
SHIM(k_GetStdHandle) { RET_STD(1, 0); }          /* a program with windows has none */
SHIM(k_GetFileType) { RET_STD(1, handle(ARG(0), H_FILE) ? 1 : 0); }
SHIM(k_SetHandleCount) { RET_STD(1, ARG(0)); }
SHIM(k_FlushFileBuffers) { RET_STD(1, 1); }
static u32 no_variables(void) {
    static u32 at;
    if (!at) { at = gmalloc(4); *GPTR(u32, at) = 0; }
    return at;
}
SHIM(k_GetEnvironmentStrings) { RET_STD(0, no_variables()); }
SHIM(k_FreeEnvironmentStringsA) { RET_STD(1, 1); }
SHIM(k_GetACP) { RET_STD(0, 1252); }
SHIM(k_IsValidCodePage) { RET_STD(1, 1); }
SHIM(k_GetCPInfo) {
    memset(ARGP(u8, 1), 0, 20);
    wr32(c, ARG(1), 1);
    wr8(c, ARG(1) + 4, '?');
    RET_STD(2, 1);
}
SHIM(k_GetStringTypeW) {
    for (u32 i = 0, n = ARG(2) == 0xFFFFFFFFu ? 0 : ARG(2); i < n; i++) {
        int k = rd16(c, ARG(1) + 2 * i);
        u32 type = 0;
        if (k < 128)
            type = (isupper(k) ? 1 : 0) | (islower(k) ? 2 : 0) | (isdigit(k) ? 4 : 0) | (isspace(k) ? 8 : 0) | (ispunct(k) ? 16 : 0)
                | (iscntrl(k) ? 32 : 0) | (isblank(k) ? 64 : 0) | (isxdigit(k) ? 128 : 0) | (isalpha(k) ? 256 : 0);
        wr16(c, ARG(3) + 2 * i, (u16)type);
    }
    RET_STD(4, 1);
}
SHIM(k_LCMapStringW) {
    u32 n = ARG(3), room = ARG(5);
    for (u32 i = 0; i < n && i < room; i++) {
        u16 k = rd16(c, ARG(2) + 2 * i);
        if (k < 128) k = (u16)(ARG(1) & 0x100 ? tolower(k) : ARG(1) & 0x200 ? toupper(k) : k);
        wr16(c, ARG(4) + 2 * i, k);
    }
    RET_STD(6, n);
}
SHIM(k_GetLocaleInfoA) { RET_STD(4, 0); }

/* Timers ------------------------------------------------------------------------------------------ */
typedef struct { u32 id, delay, callback, user; bool repeat; } Timer;
static u32 timers[16], next_timer;       /* ids of the ones that run */
static bool timer_runs(u32 id) {
    for (int i = 0; i < 16; i++) if (timers[i] == id) return true;
    return false;
}
static void stop_timer(u32 id) { for (int i = 0; i < 16; i++) if (timers[i] == id) timers[i] = 0; }
static void *timer_main(void *p) {
    Timer t = *(Timer *)p;
    free(p);
    rc_lock();
    Cpu *c = rc_new_cpu(RC_STACK_SIZE);
    wr32(c, c->fs + 0x24, ++next_thread);
    for (u64 due = now_ns() + t.delay * 1000000ull;; due += t.delay * 1000000ull) {
        rc_unlock();
        u64 now = now_ns();
        if (now > due + 100000000u) due = now;  /* after a long stop, don't catch up */
        else if (now < due) nanosleep(&(struct timespec){(time_t)((due - now) / 1000000000u), (long)((due - now) % 1000000000u)}, NULL);
        rc_lock();
        if (!timer_runs(t.id)) break;
        rc_invoke(c, t.callback, 5, (u32[]){t.id, 0, t.user, 0, 0});
        if (!t.repeat) { stop_timer(t.id); break; }
    }
    rc_free_cpu(c);
    rc_unlock();
    return NULL;
}
SHIM(k_timeSetEvent) {
    int slot = 0;
    while (slot < 16 && timers[slot]) slot++;
    if (slot == 16) RET_STD(5, 0);
    if (ARG(4) & 0x30) rc_fatal(c, "a timer that sets an event");
    Timer *t = malloc(sizeof *t);
    *t = (Timer){++next_timer, ARG(0) ? ARG(0) : 1, ARG(2), ARG(3), ARG(4) & 1};
    u32 id = timers[slot] = t->id;
    pthread_attr_t a;
    pthread_t thread;
    pthread_attr_init(&a);
    pthread_attr_setstacksize(&a, 64u << 20);
    pthread_attr_setdetachstate(&a, PTHREAD_CREATE_DETACHED);
    if (pthread_create(&thread, &a, timer_main, t)) rc_fatal(c, "could not start a timer");
    pthread_attr_destroy(&a);
    RET_STD(5, id);
}
SHIM(k_timeKillEvent) { bool runs = ARG(0) && timer_runs(ARG(0)); if (runs) stop_timer(ARG(0)); RET_STD(1, runs ? 0 : 97); }
SHIM(k_timeGetDevCaps) { wr32(c, ARG(0), 1); wr32(c, ARG(0) + 4, 1000000); RET_STD(2, 0); }
SHIM(k_midiOutOpen) { RET_STD(5, 2); }          /* MMSYSERR_BADDEVICEID: no MIDI device */
SHIM(k_midiOut1) { RET_STD(1, 5); }
SHIM(k_midiOutShortMsg) { RET_STD(2, 5); }
SHIM(k_midiOutLongMsg) { RET_STD(3, 5); }

#define K(name) {"KERNEL32", #name, k_##name}
const RcShim kernel_shims[] = {
    K(GetTickCount), K(QueryPerformanceCounter), K(QueryPerformanceFrequency), K(GetSystemTimeAsFileTime),
    K(GetSystemTime), K(GetLocalTime), K(FileTimeToSystemTime), K(CreateFileA), K(ReadFile), K(WriteFile),
    K(GetOverlappedResult), K(SetFilePointer), K(GetFileSize), K(SetEndOfFile), K(GetFileTime), K(SetFileTime),
    K(GetFileAttributesA), K(CreateDirectoryA), K(DeleteFileA), K(FindFirstFileA), K(FindNextFileA),
    K(FindClose), K(CloseHandle), K(GetDiskFreeSpaceA), K(GetDriveTypeA), K(GetLogicalDriveStringsA),
    K(GetVolumeInformationA), K(CreateThread), K(GetExitCodeThread), K(GetCurrentThreadId), K(Sleep),
    K(InitializeCriticalSection), K(EnterCriticalSection), K(LeaveCriticalSection),
    {"KERNEL32", "DeleteCriticalSection", k_InitializeCriticalSection}, K(TlsAlloc), K(TlsGetValue),
    K(TlsSetValue), K(InterlockedExchange), K(InterlockedCompareExchange), K(CreateEventA), K(CreateMutexA),
    K(ExitProcess), K(TerminateProcess), K(GetLastError), K(GetCurrentProcess), K(GetCurrentProcessId),
    K(IsDebuggerPresent), K(OutputDebugStringA), K(OutputDebugStringW), K(DebugBreak),
    K(SetUnhandledExceptionFilter), K(UnhandledExceptionFilter), K(SetErrorMode), K(GetStartupInfoA),
    K(GetModuleHandleA), K(LoadLibraryA), K(FreeLibrary), K(GetProcAddress), K(GetVersionExA),
    K(GlobalMemoryStatus), K(GetUserDefaultUILanguage), K(FormatMessageA), K(LocalFree), K(VirtualAlloc),
    K(VirtualFree), K(MultiByteToWideChar), K(WideCharToMultiByte),
    K(GetModuleHandleW), K(GetModuleFileNameA), K(GetCurrentDirectoryA), K(SetCurrentDirectoryA),
    K(SetEnvironmentVariableA), K(GetFullPathNameA), K(HeapAlloc), K(HeapReAlloc), K(HeapFree), K(HeapSize), K(HeapCreate),
    K(HeapDestroy), K(GetProcessHeap), K(TlsFree), K(InterlockedIncrement), K(InterlockedDecrement),
    K(InitializeCriticalSectionAndSpinCount), K(SetLastError), K(GetCommandLineA), K(GetStdHandle), K(GetFileType),
    K(SetHandleCount), K(FlushFileBuffers), K(GetEnvironmentStrings),
    {"KERNEL32", "GetEnvironmentStringsW", k_GetEnvironmentStrings}, K(FreeEnvironmentStringsA),
    {"KERNEL32", "FreeEnvironmentStringsW", k_FreeEnvironmentStringsA}, K(GetACP), {"KERNEL32", "GetOEMCP", k_GetACP},
    K(IsValidCodePage), K(GetCPInfo), K(GetStringTypeW), K(LCMapStringW), K(GetLocaleInfoA),
    {"WINMM", "timeGetTime", k_GetTickCount}, {"WINMM", "timeSetEvent", k_timeSetEvent},
    {"WINMM", "timeKillEvent", k_timeKillEvent}, {"WINMM", "timeGetDevCaps", k_timeGetDevCaps},
    {"WINMM", "midiOutOpen", k_midiOutOpen}, {"WINMM", "midiOutClose", k_midiOut1},
    {"WINMM", "midiOutReset", k_midiOut1}, {"WINMM", "midiOutShortMsg", k_midiOutShortMsg},
    {"WINMM", "midiOutLongMsg", k_midiOutLongMsg},
    {0, 0, 0}};
