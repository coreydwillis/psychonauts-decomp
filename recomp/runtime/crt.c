/* MSVCR90 functions the game imports. */
#include "hooks.h"
#include "shims.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <strings.h>
#include <time.h>
#include <unistd.h>

#define SHIM(name) static void name(Cpu *c)

void rc_longjmp(Cpu *c);

/* Formatting ------------------------------------------------------------------ */
typedef struct { char *out; size_t size, at; } Sink;
static void put(Sink *s, const char *text, size_t n) {
    for (size_t i = 0; i < n; i++, s->at++)
        if (s->at < s->size) s->out[s->at] = text[i];
}

int guest_format(char *out, size_t size, const char *f, u32 args) {
    Sink s = {out, size, 0};
#define NEXT32() (args += 4, *GPTR(u32, args - 4))
    while (*f) {
        if (*f != '%') {
            size_t n = strcspn(f, "%");
            put(&s, f, n);
            f += n;
            continue;
        }
        char spec[64] = "%";
        size_t n = 1;
        f++;
        while (*f && strchr("-+ #0", *f) && n < 8) spec[n++] = *f++;
        for (int part = 0; part < 2; part++) {
            if (part) {
                if (*f != '.') break;
                spec[n++] = *f++;
            }
            if (*f == '*') {
                n += (size_t)snprintf(spec + n, 16, "%d", (int)NEXT32());
                f++;
            } else {
                while (isdigit((u8)*f) && n < 40) spec[n++] = *f++;
            }
        }
        int wide = 0, big = 0, small = 0;
        for (;;) {
            if (!strncmp(f, "I64", 3)) { big = 1; f += 3; }
            else if (!strncmp(f, "I32", 3)) f += 3;
            else if (!strncmp(f, "ll", 2)) { big = 1; f += 2; }
            else if (*f == 'l' || *f == 'w') { wide = 1; f++; }
            else if (*f == 'h') { small = 1; f++; }
            else if (*f == 'L') f++;
            else break;
        }
        char k = *f ? *f++ : '%', text[512];
        int length;
        switch (k) {
        case 'd': case 'i': case 'u': case 'x': case 'X': case 'o': {
            u64 v;
            if (big) { v = *GPTR(u64, args); args += 8; }
            else {
                u32 w = NEXT32();
                bool is_signed = k == 'd' || k == 'i';
                v = small ? (is_signed ? (u64)(s64)(s16)w : (u16)w) : is_signed ? (u64)(s64)(s32)w : w;
            }
            snprintf(spec + n, sizeof spec - n, "ll%c", k);
            length = snprintf(text, sizeof text, spec, v);
            put(&s, text, (size_t)length);
            break;
        }
        case 'p':
            length = snprintf(text, sizeof text, "%08X", NEXT32());
            put(&s, text, (size_t)length);
            break;
        case 'c':
            text[0] = (char)NEXT32();
            put(&s, text, 1);
            break;
        case 'e': case 'E': case 'f': case 'g': case 'G': {
            double v = *GPTR(double, args);
            args += 8;
            snprintf(spec + n, sizeof spec - n, "%c", k);
            length = snprintf(text, sizeof text, spec, v);
            /* VC++ 2008 always writes three exponent digits. */
            char *e = strpbrk(text, "eE");
            if (e && isfinite(v) && strlen(e) == 4) {
                memmove(e + 3, e + 2, 3);
                e[2] = '0';
                length++;
            }
            put(&s, text, (size_t)length < sizeof text ? (size_t)length : sizeof text - 1);
            break;
        }
        case 's': case 'S': {
            u32 va = NEXT32();
            int width = 0, precision = -1;
            bool left = strchr(spec, '-') != NULL;
            char *digits = spec + 1 + strspn(spec + 1, "-+ #0"), *dot = strchr(spec, '.');
            spec[n] = 0;
            width = atoi(digits);
            if (width < 0) { left = true; width = -width; }
            if (dot) precision = atoi(dot + 1);
            size_t len = 0;
            static const char null[] = "(null)";
            if (!va) wide = false;
            else if (k == 'S') wide = !wide;
            if (!va) len = precision >= 0 && precision < 6 ? (size_t)precision : 6;
            else if (wide) while ((precision < 0 || len < (size_t)precision) && *GPTR(u16, va + 2 * len)) len++;
            else while ((precision < 0 || len < (size_t)precision) && *GPTR(char, va + len)) len++;
            for (int i = (int)len; !left && i < width; i++) put(&s, " ", 1);
            if (wide) for (size_t i = 0; i < len; i++) put(&s, GPTR(char, va + 2 * i), 1);
            else put(&s, va ? GPTR(char, va) : null, len);
            for (int i = (int)len; left && i < width; i++) put(&s, " ", 1);
            break;
        }
        case 'n': *GPTR(u32, NEXT32()) = (u32)s.at; break;
        default: put(&s, &k, 1);
        }
    }
    if (s.at < size) out[s.at] = 0;
    return (int)s.at;
}

static u32 args_at(Cpu *c, int i) { return c->sp.e + 4 + 4 * (u32)i; }

SHIM(crt_sprintf) { RET_C(guest_format(ARGP(char, 0), 0x40000000, ARGS(1), args_at(c, 2))); }
SHIM(crt_vsprintf) { RET_C(guest_format(ARGP(char, 0), 0x40000000, ARGS(1), ARG(2))); }
static int bounded(char *out, u32 size, const char *f, u32 args) {
    int n = guest_format(out, size, f, args);
    return (u32)n > size ? -1 : n;
}
SHIM(crt_snprintf) { RET_C(bounded(ARGP(char, 0), ARG(1), ARGS(2), args_at(c, 3))); }
SHIM(crt_vsnprintf) { RET_C(bounded(ARGP(char, 0), ARG(1), ARGS(2), ARG(3))); }
SHIM(crt_vsprintf_s) {
    int n = guest_format(ARGP(char, 0), ARG(1), ARGS(2), ARG(3));
    if ((u32)n >= ARG(1)) rc_fatal(c, "vsprintf_s overflow");
    RET_C(n);
}
SHIM(crt_vsnwprintf) {
    char f[1024], out[4096];
    const u16 *from = ARGP(u16, 2);
    size_t i = 0;
    for (; from[i] && i < sizeof f - 1; i++) f[i] = (char)from[i];
    f[i] = 0;
    /* In wide functions a plain %s is wide. */
    for (char *p = f; (p = strchr(p, '%')); p++) {
        p += 1 + strspn(p + 1, "-+ #0123456789.*");
        if (*p == 's') *p = 'S'; else if (*p == 'S') *p = 's';
        if (!*p) break;
    }
    int n = guest_format(out, sizeof out, f, ARG(3));
    size_t avail = n > 0 ? ((size_t)n < sizeof out - 1 ? (size_t)n : sizeof out - 1) : 0;
    u16 *to = ARGP(u16, 0);
    for (size_t k = 0; k <= avail && k < (size_t)ARG(1); k++) to[k] = k < avail ? (u8)out[k] : 0;
    RET_C(n < 0 || (u32)n > ARG(1) ? -1 : n);
}

/* Files ----------------------------------------------------------------------- */
#define MAX_FILES 256
static struct { u32 va; FILE *f; } files[MAX_FILES];
static u32 iob;

static FILE *file_of(Cpu *c, u32 va) {
    for (int i = 0; i < MAX_FILES; i++)
        if (files[i].va == va && va) return files[i].f;
    rc_fatal(c, "unknown FILE %08x", va);
}
static u32 add_file(FILE *f, u32 va) {
    if (!f) return 0;
    for (int i = 0; i < MAX_FILES; i++)
        if (!files[i].va) {
            files[i].f = f;
            return files[i].va = va ? va : gmalloc(32);
        }
    return 0;
}
static FILE *open_guest(const char *name, const char *mode) {
    char host[4096], m[8];
    size_t n = 0;
    for (; *mode && n < sizeof m - 1; mode++)
        if (strchr("rwab+", *mode)) m[n++] = *mode;
    m[n] = 0;
    bool write = strpbrk(m, "wa+") != NULL;
    if (*m == 'r' && plugin_hides_file(name)) return NULL;
    if (write && plugin_keeps_file(name)) {
        if (*m == 'r' && !path_resolve(name, host, sizeof host, false)) return NULL;
        FILE *f = path_scratch(name, *m != 'w');
        if (f && *m == 'a') fseek(f, 0, SEEK_END);
        return f;
    }
    if (!path_resolve(name, host, sizeof host, write)) return NULL;
    if (getenv("RECOMP_LOG_FILES")) rc_log("fopen %s (%s)", name, m);
    return fopen(host, m);
}
SHIM(crt_fopen) { RET_C(add_file(open_guest(ARGS(0), ARGS(1)), 0)); }
SHIM(crt_freopen) {
    /* Used to send stdout to a console or file. Keep the host's stream. */
    RET_C(ARG(2));
}
SHIM(crt_fclose) {
    u32 va = ARG(0);
    int r = -1;
    for (int i = 0; i < MAX_FILES; i++)
        if (files[i].va == va && i > 2) {
            r = fclose(files[i].f);
            gfree(va);
            files[i].va = 0;
            break;
        }
    RET_C(r);
}
SHIM(crt_fread) { RET_C(fread(ARGP(void, 0), ARG(1), ARG(2), file_of(c, ARG(3)))); }
SHIM(crt_fwrite) { RET_C(fwrite(ARGP(void, 0), ARG(1), ARG(2), file_of(c, ARG(3)))); }
SHIM(crt_fseek) { RET_C(fseek(file_of(c, ARG(0)), (s32)ARG(1), (int)ARG(2))); }
SHIM(crt_ftell) { RET_C(ftell(file_of(c, ARG(0)))); }
SHIM(crt_feof) { RET_C(feof(file_of(c, ARG(0)))); }
SHIM(crt_fflush) { RET_C(ARG(0) ? fflush(file_of(c, ARG(0))) : fflush(NULL)); }
SHIM(crt_fgetc) { RET_C(fgetc(file_of(c, ARG(0)))); }
SHIM(crt_ungetc) { RET_C(ungetc((int)ARG(0), file_of(c, ARG(1)))); }
SHIM(crt_fgets) { RET_C(fgets(ARGP(char, 0), (int)ARG(1), file_of(c, ARG(2))) ? ARG(0) : 0); }
SHIM(crt_fputs) { RET_C(fputs(ARGS(0), file_of(c, ARG(1)))); }
static u32 print_to(FILE *f, const char *format, u32 args) {
    int n = guest_format(NULL, 0, format, args);
    char *text = malloc((size_t)n + 1);
    guest_format(text, (size_t)n + 1, format, args);
    fwrite(text, 1, (size_t)n, f);
    free(text);
    return (u32)n;
}
SHIM(crt_fprintf) { RET_C(print_to(file_of(c, ARG(0)), ARGS(1), args_at(c, 2))); }
SHIM(crt_printf) { RET_C(print_to(stdout, ARGS(0), args_at(c, 1))); }
SHIM(crt_iob_func) { RET_C(iob); }
SHIM(crt_remove) {
    char host[4096];
    if (plugin_keeps_file(ARGS(0))) RET_C(-1);
    RET_C(path_resolve(ARGS(0), host, sizeof host, true) ? remove(host) : -1);
}
SHIM(crt_rename) {
    char from[4096], to[4096];
    if (plugin_keeps_file(ARGS(0)) || plugin_keeps_file(ARGS(1))) RET_C(-1);
    RET_C(path_resolve(ARGS(0), from, sizeof from, true) && path_resolve(ARGS(1), to, sizeof to, true)
          ? rename(from, to) : -1);
}
SHIM(crt_tmpnam) {
    static u32 buffer, count;
    if (!buffer) buffer = gmalloc(64);
    u32 to = ARG(0) ? ARG(0) : buffer;
    snprintf(GPTR(char, to), 14, "\\s%u.tmp", ++count);
    RET_C(to);
}
SHIM(crt_getcwd) {
    u32 to = ARG(0) ? ARG(0) : gmalloc(ARG(1) > 260 ? ARG(1) : 260);
    strcpy(GPTR(char, to), GUEST_ROOT);
    RET_C(to);
}
SHIM(crt_system) { rc_log("the game tried to run a command; ignored"); RET_C(-1); }

/* Scanning ---------------------------------------------------------------------- */
typedef struct { const char *text; const u16 *wide; FILE *f; int back; int read; } Source;
static int take(Source *s) {
    int k;
    if (s->back != -2) { k = s->back; s->back = -2; }
    else if (s->f) k = fgetc(s->f);
    else if (s->wide) k = *s->wide ? (u8)*s->wide++ : EOF;
    else k = *s->text ? (u8)*s->text++ : EOF;
    if (k != EOF) s->read++;
    return k;
}
static void untake(Source *s, int k) { if (k != EOF) s->read--; s->back = k; }
static void skip_space(Source *s) {
    int k;
    do k = take(s); while (k != EOF && isspace(k));
    untake(s, k);
}

static int guest_scan(Source *s, const char *f, u32 args) {
    int done = 0;
    s->back = -2;
    for (; *f; f++) {
        if (isspace((u8)*f)) { skip_space(s); continue; }
        if (*f != '%') {
            int k = take(s);
            if (k != (u8)*f) { untake(s, k); return done || k != EOF ? done : EOF; }
            continue;
        }
        f++;
        bool store = true;
        int width = 0, size = 4;
        if (*f == '*') { store = false; f++; }
        while (isdigit((u8)*f)) width = width * 10 + *f++ - '0';
        for (;; f++) {
            if (*f == 'h') size = 2;
            else if (*f == 'l' || *f == 'L') size = 8;
            else if (!strncmp(f, "I64", 3)) { size = 9; f += 2; }
            else break;
        }
        char text[1024];
        int n = 0, k, most = width ? width : 1023;
        if (most > 1023) most = 1023;
        if (*f == 'n') { if (store) *GPTR(u32, NEXT32()) = (u32)s->read; continue; }
        if (*f == '%') { k = take(s); if (k != '%') return done; continue; }
        if (*f != 'c' && *f != '[') skip_space(s);
        if (*f == 's' || *f == 'c' || *f == '[') {
            bool set[256] = {0}, invert = false;
            if (*f == '[') {
                f++;
                if (*f == '^') { invert = true; f++; }
                for (bool first = true; *f && (first || *f != ']'); f++, first = false)
                    if (f[1] == '-' && f[2] && f[2] != ']') {
                        for (int i = (u8)f[0]; i <= (u8)f[2]; i++) set[i] = true;
                        f += 2;
                    } else set[(u8)*f] = true;
            }
            u32 to = store ? NEXT32() : 0;
            if (*f == 'c') most = width ? width : 1;
            while ((*f == 'c' || width == 0 || n < most) && (k = take(s)) != EOF) {
                if (*f == 's' ? isspace(k) != 0 : *f == ']' ? set[k] == invert : n >= most) { untake(s, k); break; }
                if (to) *GPTR(u8, to + (u32)n) = (u8)k;
                n++;
                if (*f == 'c' && n == most) break;
            }
            if (!n) return done || s->back != EOF ? done : EOF;
            if (to && *f != 'c') *GPTR(u8, to + (u32)n) = 0;
            done += store;
            continue;
        }
        bool real = strchr("eEfgG", *f) != NULL;
        while (n < most && (k = take(s)) != EOF) {
            bool ok = isdigit(k) || ((k == '-' || k == '+') && (!n || (real && strchr("eE", text[n - 1]))));
            if (real) ok = ok || k == '.' || ((k == 'e' || k == 'E') && n);
            if (*f == 'x' || *f == 'X' || *f == 'i' || *f == 'p') ok = ok || isxdigit(k) || k == 'x' || k == 'X';
            if (!ok) { untake(s, k); break; }
            text[n++] = (char)k;
        }
        text[n] = 0;
        char *end;
        if (real) {
            double v = strtod(text, &end);
            if (end == text) return done || n ? done : (s->back == EOF ? EOF : done);
            if (store) { u32 to = NEXT32(); if (size == 8) *GPTR(double, to) = v; else *GPTR(float, to) = (float)v; }
        } else {
            int base = *f == 'x' || *f == 'X' || *f == 'p' ? 16 : *f == 'o' ? 8 : *f == 'i' ? 0 : 10;
            long long v = strtoll(text, &end, base);
            if (end == text) return done || n ? done : (s->back == EOF ? EOF : done);
            if (store) {
                u32 to = NEXT32();
                if (size == 9) *GPTR(s64, to) = v;
                else if (size == 2) *GPTR(s16, to) = (s16)v;
                else *GPTR(u32, to) = (u32)v;
            }
        }
        done += store;
    }
    return done;
}
SHIM(crt_sscanf) { Source s = {.text = ARGS(0)}; RET_C(guest_scan(&s, ARGS(1), args_at(c, 2))); }
SHIM(crt_fscanf) {
    Source s = {.f = file_of(c, ARG(0))};
    int n = guest_scan(&s, ARGS(1), args_at(c, 2));
    if (s.back >= 0) ungetc(s.back, s.f);
    RET_C(n);
}
SHIM(crt_swscanf) {
    char f[512];
    const u16 *from = ARGP(u16, 1);
    size_t i = 0;
    for (; from[i] && i < sizeof f - 1; i++) f[i] = (char)from[i];
    f[i] = 0;
    if (strchr(f, 's') || strchr(f, '[')) rc_fatal(c, "swscanf with strings");
    Source s = {.wide = ARGP(u16, 0)};
    RET_C(guest_scan(&s, f, args_at(c, 2)));
}

/* Memory and strings ---------------------------------------------------------------- */
SHIM(crt_malloc) { RET_C(gmalloc(ARG(0))); }
SHIM(crt_free) { gfree(ARG(0)); RET_C(0); }
SHIM(crt_realloc) { RET_C(grealloc(ARG(0), ARG(1))); }
SHIM(crt_aligned_malloc) { RET_C(gmemalign(ARG(1), ARG(0))); }
SHIM(crt_memcpy) { memmove(ARGP(void, 0), ARGP(void, 1), ARG(2)); RET_C(ARG(0)); }
SHIM(crt_memset) { if (ARG(2)) memset(ARGP(void, 0), (int)ARG(1), ARG(2)); RET_C(ARG(0)); }
static u32 where(const void *p) { return p ? (u32)((const u8 *)p - rc_mem) : 0; }
SHIM(crt_memchr) { RET_C(where(memchr(ARGP(void, 0), (int)ARG(1), ARG(2)))); }
SHIM(crt_strchr) { RET_C(where(strchr(ARGS(0), (int)ARG(1)))); }
SHIM(crt_strrchr) { RET_C(where(strrchr(ARGS(0), (int)ARG(1)))); }
SHIM(crt_strstr) { RET_C(where(strstr(ARGS(0), ARGS(1)))); }
SHIM(crt_strpbrk) { RET_C(where(strpbrk(ARGS(0), ARGS(1)))); }
SHIM(crt_strcspn) { RET_C(strcspn(ARGS(0), ARGS(1))); }
SHIM(crt_strcoll) { RET_C(strcmp(ARGS(0), ARGS(1))); }
static int sign(int v) { return (v > 0) - (v < 0); }
SHIM(crt_strncmp) { RET_C(sign(strncmp(ARGS(0), ARGS(1), ARG(2)))); }
SHIM(crt_stricmp) { RET_C(strcasecmp(ARGS(0), ARGS(1))); }
SHIM(crt_strnicmp) { RET_C(ARG(2) ? strncasecmp(ARGS(0), ARGS(1), ARG(2)) : 0); }
SHIM(crt_strncpy) { strncpy(ARGP(char, 0), ARGS(1), ARG(2)); RET_C(ARG(0)); }
SHIM(crt_strncat) { strncat(ARGP(char, 0), ARGS(1), ARG(2)); RET_C(ARG(0)); }
SHIM(crt_strcpy_s) {
    if (strlen(ARGS(2)) >= ARG(1)) rc_fatal(c, "strcpy_s overflow");
    strcpy(ARGP(char, 0), ARGS(2));
    RET_C(0);
}
SHIM(crt_strcat_s) {
    if (strlen(ARGS(0)) + strlen(ARGS(2)) >= ARG(1)) rc_fatal(c, "strcat_s overflow");
    strcat(ARGP(char, 0), ARGS(2));
    RET_C(0);
}
SHIM(crt_strdup) { RET_C(gstrdup(ARGS(0))); }
SHIM(crt_strlwr) { for (char *p = ARGP(char, 0); *p; p++) *p = (char)tolower((u8)*p); RET_C(ARG(0)); }
SHIM(crt_strupr) { for (char *p = ARGP(char, 0); *p; p++) *p = (char)toupper((u8)*p); RET_C(ARG(0)); }
SHIM(crt_strrev) {
    char *s = ARGP(char, 0);
    for (size_t i = 0, n = strlen(s); i < n / 2; i++) { char t = s[i]; s[i] = s[n - 1 - i]; s[n - 1 - i] = t; }
    RET_C(ARG(0));
}
SHIM(crt_strtok) {
    static char *next;
    char *s = ARG(0) ? ARGP(char, 0) : next;
    if (!s) RET_C(0);
    s += strspn(s, ARGS(1));
    if (!*s) { next = NULL; RET_C(0); }
    char *end = s + strcspn(s, ARGS(1));
    next = *end ? end + 1 : end;
    *end = 0;
    RET_C(where(s));
}
SHIM(crt_wcsstr) {
    const u16 *s = ARGP(u16, 0), *t = ARGP(u16, 1);
    for (;; s++) {
        size_t i = 0;
        while (t[i] && s[i] == t[i]) i++;
        if (!t[i]) RET_C(where(s));
        if (!*s) RET_C(0);
    }
}
SHIM(crt_atoi) { RET_C(strtol(ARGS(0), NULL, 10)); }
SHIM(crt_atof) { RET_FP(strtod(ARGS(0), NULL)); }
SHIM(crt_strtod) {
    char *end;
    double v = strtod(ARGS(0), &end);
    if (ARG(1)) *ARGP(u32, 1) = where(end);
    RET_FP(v);
}
SHIM(crt_strtoul) {
    char *end;
    unsigned long long v = strtoull(ARGS(0), &end, (int)ARG(2));
    if (ARG(1)) *ARGP(u32, 1) = where(end);
    RET_C(v);
}
SHIM(crt_ltoa) {
    char *to = ARGP(char, 1), text[40];
    s32 v = (s32)ARG(0);
    u32 u = (u32)v, base = ARG(2);
    int n = 0;
    if (v < 0 && base == 10) { *to++ = '-'; u = 0u - u; }
    do text[n++] = "0123456789abcdefghijklmnopqrstuvwxyz"[u % base]; while (u /= base);
    while (n) *to++ = text[--n];
    *to = 0;
    RET_C(ARG(1));
}
#define CTYPE(name) SHIM(crt_##name) { RET_C(name((u8)ARG(0)) ? 1 : 0); }
CTYPE(isalnum) CTYPE(isalpha) CTYPE(iscntrl) CTYPE(isdigit) CTYPE(islower) CTYPE(ispunct)
CTYPE(isspace) CTYPE(isupper) CTYPE(isxdigit)
SHIM(crt_tolower) { RET_C(tolower((u8)ARG(0))); }
SHIM(crt_toupper) { RET_C(toupper((u8)ARG(0))); }

SHIM(crt_splitpath) {
    const char *p = ARGS(0), *name, *dot;
    char *drive = ARGP(char, 1), *dir = ARGP(char, 2), *base = ARGP(char, 3), *ext = ARGP(char, 4);
    if (drive) *drive = 0;
    if (p[0] && p[1] == ':') {
        if (drive) sprintf(drive, "%.2s", p);
        p += 2;
    }
    name = p;
    for (const char *q = p; *q; q++) if (*q == '\\' || *q == '/') name = q + 1;
    dot = strrchr(name, '.');
    if (!dot) dot = name + strlen(name);
    if (dir) sprintf(dir, "%.*s", (int)(name - p), p);
    if (base) sprintf(base, "%.*s", (int)(dot - name), name);
    if (ext) strcpy(ext, dot);
    RET_C(0);
}
SHIM(crt_makepath) {
    char *to = ARGP(char, 0);
    const char *drive = ARGS(1), *dir = ARGS(2), *base = ARGS(3), *ext = ARGS(4);
    *to = 0;
    if (drive && *drive) sprintf(to, "%c:", *drive);
    if (dir && *dir) {
        strcat(to, dir);
        char last = to[strlen(to) - 1];
        if (last != '\\' && last != '/') strcat(to, "\\");
    }
    if (base) strcat(to, base);
    if (ext && *ext) { if (*ext != '.') strcat(to, "."); strcat(to, ext); }
    RET_C(0);
}

static u32 sort_compare;
static void merge_sort(Cpu *c, u32 base, u32 lo, u32 hi, u32 size) {
    if (hi - lo < 2) return;
    u32 mid = lo + (hi - lo) / 2;
    merge_sort(c, base, lo, mid, size);
    merge_sort(c, base, mid, hi, size);
    u8 *spare = malloc((size_t)(hi - lo) * size);
    u32 a = lo, b = mid, n = 0;
    while (a < mid || b < hi) {
        u32 pick;
        if (a == mid) pick = b++;
        else if (b == hi) pick = a++;
        else {
            u32 argv[2] = {base + a * size, base + b * size};
            pick = (s32)rc_invoke(c, sort_compare, 2, argv) <= 0 ? a++ : b++;
        }
        memcpy(spare + (size_t)n++ * size, GPTR(u8, base + pick * size), size);
    }
    memcpy(GPTR(u8, base + lo * size), spare, (size_t)n * size);
    free(spare);
}
SHIM(crt_qsort) {
    u32 outer = sort_compare;
    sort_compare = ARG(3);
    merge_sort(c, ARG(0), 0, ARG(1), ARG(2));
    sort_compare = outer;
    RET_C(0);
}

/* Numbers. The _CI functions take their arguments on the x87 stack. --------------------- */
#define CI1(name, expr) SHIM(crt_##name) { double x = fpop(c); RET_FP(expr); }
#define CI2(name, expr) SHIM(crt_##name) { double y = fpop(c), x = fpop(c); RET_FP(expr); }
CI1(CIsin, sin(x)) CI1(CIcos, cos(x)) CI1(CItan, tan(x)) CI1(CIasin, asin(x)) CI1(CIacos, acos(x))
CI1(CIatan, atan(x)) CI1(CIexp, exp(x)) CI1(CIlog, log(x)) CI1(CIlog10, log10(x)) CI1(CIsqrt, sqrt(x))
CI2(CIpow, pow(x, y)) CI2(CIfmod, fmod(x, y)) CI2(CIatan2, atan2(x, y))
SHIM(crt_floor) { RET_FP(floor(ARGD(0))); }
SHIM(crt_ceil) { RET_FP(ceil(ARGD(0))); }
SHIM(crt_ldexp) { RET_FP(ldexp(ARGD(0), (int)ARG(2))); }
SHIM(crt_frexp) { int e; double v = frexp(ARGD(0), &e); *ARGP(s32, 2) = e; RET_FP(v); }
SHIM(crt_modf) { double whole, v = modf(ARGD(0), &whole); wrf64(c, ARG(2), whole); RET_FP(v); }
static u32 seed = 1;
SHIM(crt_srand) { seed = ARG(0); RET_C(0); }
SHIM(crt_rand) { seed = seed * 214013 + 2531011; RET_C((seed >> 16) & 0x7FFF); }
SHIM(crt_controlfp_s) {
    /* Only the rounding mode has an effect. 0x9001F is the usual starting value. */
    static u32 word = 0x9001F;
    word = (word & ~ARG(2)) | (ARG(1) & ARG(2));
    c->fcw = (u16)((c->fcw & ~0xC00) | ((word & 0x300) << 2));
    if (ARG(0)) *ARGP(u32, 0) = word;
    RET_C(0);
}

/* Time ------------------------------------------------------------------------------------ */
SHIM(crt_clock) { RET_C(clock_ms()); }
SHIM(crt_time64) {
    u64 t = (u64)time(NULL);
    if (ARG(0)) wr64(c, ARG(0), t);
    c->d.e = (u32)(t >> 32);
    RET_C(t);
}
SHIM(crt_localtime64) {
    static u32 result;
    if (!result) result = gmalloc(36);
    time_t t = (time_t)rd64(c, ARG(0));
    struct tm m;
    localtime_r(&t, &m);
    s32 v[9] = {m.tm_sec, m.tm_min, m.tm_hour, m.tm_mday, m.tm_mon, m.tm_year, m.tm_wday, m.tm_yday, m.tm_isdst};
    memcpy(GPTR(u8, result), v, sizeof v);
    RET_C(result);
}
SHIM(crt_strftime) {
    s32 v[9];
    memcpy(v, ARGP(u8, 3), sizeof v);
    struct tm m = {.tm_sec = v[0], .tm_min = v[1], .tm_hour = v[2], .tm_mday = v[3], .tm_mon = v[4],
                   .tm_year = v[5], .tm_wday = v[6], .tm_yday = v[7], .tm_isdst = v[8]};
    RET_C(strftime(ARGP(char, 0), ARG(1), ARGS(2), &m));
}

/* Startup and shutdown ------------------------------------------------------------------------ */
static u32 command_line, exit_functions[1024];
static int exit_count;

SHIM(crt_zero) { RET_C(0); }
SHIM(crt_same) { RET_C(ARG(0)); }
SHIM(crt_onexit) {
    if (exit_count < 1024) exit_functions[exit_count++] = ARG(0);
    RET_C(ARG(0));
}
SHIM(crt_initterm) {
    for (u32 at = ARG(0), end = ARG(1); at < end; at += 4)
        if (rd32(c, at)) rc_invoke(c, rd32(c, at), 0, NULL);
    RET_C(0);
}
SHIM(crt_initterm_e) {
    for (u32 at = ARG(0), end = ARG(1); at < end; at += 4)
        if (rd32(c, at)) {
            u32 r = rc_invoke(c, rd32(c, at), 0, NULL);
            if (r) RET_C(r);
        }
    RET_C(0);
}
SHIM(crt_variable) { static u32 v; if (!v) { v = gmalloc(4); wr32(c, v, 0); } RET_C(v); }
SHIM(crt_getmainargs) {
    u32 argv = gmalloc(8), env = gmalloc(4);
    wr32(c, argv, gstrdup(GUEST_ROOT "\\Psychonauts.exe"));
    wr32(c, argv + 4, 0);
    wr32(c, env, 0);
    wr32(c, ARG(0), 1);
    wr32(c, ARG(1), argv);
    wr32(c, ARG(2), env);
    RET_C(0);
}
void crt_run_exit_functions(Cpu *c) { while (exit_count) rc_invoke(c, exit_functions[--exit_count], 0, NULL); }
SHIM(crt_exit) {
    int code = (int)ARG(0);
    crt_run_exit_functions(c);
    plugin_stop();
    fflush(NULL);
    _exit(code);
}
SHIM(crt_exit_now) { plugin_stop(); fflush(NULL); _exit((int)ARG(0)); }
SHIM(crt_die) { rc_fatal(c, "the game's C runtime reported an error (called from %08x)", rd32(c, c->sp.e)); }

void crt_init(const char *line) {
    iob = gmalloc(96);
    memset(GPTR(u8, iob), 0, 96);
    add_file(stdin, iob);
    add_file(stdout, iob + 32);
    add_file(stderr, iob + 64);
    u32 text = gstrdup(line), zero = gmalloc(4);
    command_line = gmalloc(4);
    *GPTR(u32, command_line) = text;
    *GPTR(u32, zero) = 0;
    rc_bind_data("MSVCR90", "_acmdln", command_line);
    rc_bind_data("MSVCR90", "_adjust_fdiv", zero);
}

u32 crt_command_line(void) { return *GPTR(u32, command_line); }

#define S(name, fn) {"MSVCR90", name, fn}
const RcShim crt_shims[] = {
    S("sprintf", crt_sprintf), S("vsprintf", crt_vsprintf), S("_snprintf", crt_snprintf),
    S("_vsnprintf", crt_vsnprintf), S("vsprintf_s", crt_vsprintf_s), S("_vsnwprintf", crt_vsnwprintf),
    S("printf", crt_printf), S("fprintf", crt_fprintf), S("sscanf", crt_sscanf), S("fscanf", crt_fscanf),
    S("swscanf", crt_swscanf), S("fopen", crt_fopen), S("freopen", crt_freopen), S("fclose", crt_fclose),
    S("fread", crt_fread), S("fwrite", crt_fwrite), S("fseek", crt_fseek), S("ftell", crt_ftell),
    S("feof", crt_feof), S("fflush", crt_fflush), S("fgetc", crt_fgetc), S("ungetc", crt_ungetc),
    S("fgets", crt_fgets), S("fputs", crt_fputs), S("__iob_func", crt_iob_func), S("remove", crt_remove),
    S("rename", crt_rename), S("tmpnam", crt_tmpnam), S("_getcwd", crt_getcwd), S("system", crt_system),
    S("getenv", crt_zero), S("malloc", crt_malloc), S("free", crt_free), S("??3@YAXPAX@Z", crt_free),
    S("realloc", crt_realloc), S("_aligned_malloc", crt_aligned_malloc), S("_aligned_free", crt_free),
    S("memcpy", crt_memcpy), S("memmove", crt_memcpy), S("memset", crt_memset), S("memchr", crt_memchr),
    S("strchr", crt_strchr), S("strrchr", crt_strrchr), S("strstr", crt_strstr), S("strpbrk", crt_strpbrk),
    S("strcspn", crt_strcspn), S("strcoll", crt_strcoll), S("strncmp", crt_strncmp),
    S("_stricmp", crt_stricmp), S("_strnicmp", crt_strnicmp), S("strncpy", crt_strncpy),
    S("strncat", crt_strncat), S("strcpy_s", crt_strcpy_s), S("strcat_s", crt_strcat_s),
    S("_strdup", crt_strdup), S("_strlwr", crt_strlwr), S("_strupr", crt_strupr), S("_strrev", crt_strrev),
    S("strtok", crt_strtok), S("wcsstr", crt_wcsstr), S("atoi", crt_atoi), S("atof", crt_atof),
    S("strtod", crt_strtod), S("strtoul", crt_strtoul), S("_ltoa", crt_ltoa), S("isalnum", crt_isalnum),
    S("isalpha", crt_isalpha), S("iscntrl", crt_iscntrl), S("isdigit", crt_isdigit), S("islower", crt_islower),
    S("ispunct", crt_ispunct), S("isspace", crt_isspace), S("isupper", crt_isupper), S("isxdigit", crt_isxdigit),
    S("tolower", crt_tolower), S("toupper", crt_toupper), S("_mbctoupper", crt_toupper),
    S("_splitpath", crt_splitpath), S("_makepath", crt_makepath), S("qsort", crt_qsort),
    S("_CIsin", crt_CIsin), S("_CIcos", crt_CIcos), S("_CItan", crt_CItan), S("_CIasin", crt_CIasin),
    S("_CIacos", crt_CIacos), S("_CIatan", crt_CIatan), S("_CIexp", crt_CIexp), S("_CIlog", crt_CIlog),
    S("_CIlog10", crt_CIlog10), S("_CIsqrt", crt_CIsqrt), S("_CIpow", crt_CIpow), S("_CIfmod", crt_CIfmod),
    S("_CIatan2", crt_CIatan2), S("floor", crt_floor), S("ceil", crt_ceil), S("ldexp", crt_ldexp),
    S("frexp", crt_frexp), S("modf", crt_modf), S("srand", crt_srand), S("rand", crt_rand),
    S("_controlfp_s", crt_controlfp_s), S("clock", crt_clock), S("_time64", crt_time64),
    S("_localtime64", crt_localtime64), S("strftime", crt_strftime), S("longjmp", rc_longjmp),
    S("__set_app_type", crt_zero), S("__p__fmode", crt_variable), S("__p__commode", crt_variable),
    S("_crt_debugger_hook", crt_zero), S("__setusermatherr", crt_zero), S("_configthreadlocale", crt_zero),
    S("_initterm", crt_initterm), S("_initterm_e", crt_initterm_e), S("_ismbblead", crt_zero),
    S("_XcptFilter", crt_zero), S("_exit", crt_exit_now), S("_cexit", crt_zero), S("exit", crt_exit),
    S("__getmainargs", crt_getmainargs), S("_amsg_exit", crt_die), S("_decode_pointer", crt_same),
    S("_encode_pointer", crt_same), S("_onexit", crt_onexit), S("__dllonexit", crt_onexit),
    S("_lock", crt_zero), S("_unlock", crt_zero), S("?_set_se_translator@@YAP6AXIPAU_EXCEPTION_POINTERS@@@ZP6AXI0@Z@Z", crt_zero),
    S("_purecall", crt_die), S("_invoke_watson", crt_die), S("?terminate@@YAXXZ", crt_die),
    {0, 0, 0}};
