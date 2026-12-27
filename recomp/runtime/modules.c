/* Loads your own Psychonauts.exe and its sound DLLs for their data. Their code is already translated. */
#include "shims.h"

#include <stdio.h>
#include <stdlib.h>
#include <strings.h>

typedef struct { u8 *data; u32 size, pe, sections, section_count, image_size; } File;

static u32 le32(const u8 *p) { return p[0] | p[1] << 8 | p[2] << 16 | (u32)p[3] << 24; }

static u32 crc32(const u8 *p, size_t size) {
    u32 crc = ~0u;
    while (size--) {
        crc ^= *p++;
        for (int i = 0; i < 8; i++) crc = crc >> 1 ^ (crc & 1 ? 0xEDB88320u : 0);
    }
    return ~crc;
}

/* The translated code only fits the file it came from, so no other is accepted. */
static bool open_file(const char *name, u32 crc, File *f) {
    char path[4096];
    f->data = NULL;
    FILE *in = path_resolve(name, path, sizeof path, false) ? fopen(path, "rb") : NULL;
    if (!in) { rc_log("can't open %s in the game folder", name); return false; }
    fseek(in, 0, SEEK_END);
    long size = ftell(in);
    rewind(in);
    f->data = size >= 4096 && size < 0x10000000 ? malloc((size_t)size) : NULL;
    bool ok = f->data && fread(f->data, 1, (size_t)size, in) == (size_t)size;
    fclose(in);
    if (!ok) { rc_log("can't read %s", path); return false; }
    f->size = (u32)size;
    if (crc32(f->data, f->size) != crc) { rc_log("%s is not the file this program was translated from", path); return false; }
    f->pe = le32(f->data + 0x3C);
    if (f->pe > f->size - 256) { rc_log("%s is damaged", path); return false; }
    f->image_size = le32(f->data + f->pe + 24 + 56);
    f->section_count = f->data[f->pe + 6];
    f->sections = f->pe + 24 + (f->data[f->pe + 20] | (u32)f->data[f->pe + 21] << 8);
    if (f->sections > f->size || f->section_count > (f->size - f->sections) / 40) { rc_log("%s is damaged", path); return false; }
    return true;
}

static bool place(const File *f, u32 base) {
    rc_map(base, f->image_size);
    rc_load_image(f->data, 0x400, base);
    for (u32 i = 0, at = f->sections; i < f->section_count; i++, at += 40) {
        const u8 *s = f->data + at;
        u32 virtual_size = le32(s + 8), va = le32(s + 12), raw = le32(s + 16), from = le32(s + 20);
        if (raw > virtual_size) raw = virtual_size;
        if (from > f->size || raw > f->size - from || va > f->image_size || virtual_size > f->image_size - va) return false;
        rc_load_image(f->data + from, raw, base + va);
    }
    return true;
}

/* Address and size of one of the tables a PE header points to. */
static u32 directory(u32 base, int index, u32 *size) {
    u32 at = base + *GPTR(u32, base + 0x3C) + 24 + 96 + 8 * (u32)index, va = *GPTR(u32, at);
    *size = *GPTR(u32, at + 4);
    return va ? base + va : 0;
}

static void relocate(u32 base) {
    u32 size, move = base - *GPTR(u32, base + *GPTR(u32, base + 0x3C) + 24 + 28), at = directory(base, 5, &size);
    for (u32 end = at + size, length; at + 8 < end; at += length) {
        u32 page = base + *GPTR(u32, at);
        length = *GPTR(u32, at + 4);
        if (length < 8) break;
        for (u32 i = 8; i < length; i += 2) {
            u16 entry = *GPTR(u16, at + i);
            if (entry >> 12 != 3) continue;     /* the rest is padding */
            u32 v;
            memcpy(&v, GPTR(u8, page + (entry & 0xFFF)), 4);
            v += move;
            memcpy(GPTR(u8, page + (entry & 0xFFF)), &v, 4);
        }
    }
}

bool module_load_game(void) {
    File f;
    bool ok = open_file("Psychonauts.exe", rc_exe_crc, &f) && place(&f, 0x400000);
    free(f.data);
    return ok;
}

static bool loaded;
bool module_load_sound(void) {
    File files[8];
    int n = 0;
    bool ok = rc_modules[0].file != NULL;
    for (; ok && rc_modules[n].file; n++) ok = open_file(rc_modules[n].file, rc_modules[n].crc, &files[n]);
    for (int i = 0; i < n; i++) {
        ok = ok && place(&files[i], rc_modules[i].base);
        if (ok) relocate(rc_modules[i].base);
        free(files[i].data);
    }
    return loaded = ok;
}

bool module_present(u32 va) { return !rc_modules[0].file || va < rc_modules[0].base || loaded; }

const RcModule *module_find(const char *name) {
    size_t n = strcspn(name, ".");
    for (const RcModule *m = rc_modules; loaded && m->file; m++)
        if (strcspn(m->file, ".") == n && !strncasecmp(m->file, name, n)) return m;
    return NULL;
}

u32 module_export(const char *dll, const char *name) {
    const RcModule *m = module_find(dll);
    u32 size, table = m ? directory(m->base, 0, &size) : 0;
    if (!table) return 0;
    const u32 *t = GPTR(u32, table);
    u32 first = t[4], functions = t[5], names = t[6], functions_at = m->base + t[7], names_at = m->base + t[8], ordinals_at = m->base + t[9];
    u32 index = ~0u;
    if (!strncmp(name, "ord_", 4)) index = (u32)atoi(name + 4) - first;
    for (u32 i = 0; i < names && index == ~0u; i++)
        if (!strcmp(gstr(m->base + *GPTR(u32, names_at + 4 * i)), name)) index = *GPTR(u16, ordinals_at + 2 * i);
    return index < functions ? m->base + *GPTR(u32, functions_at + 4 * index) : 0;
}

void module_start(Cpu *c) {
    for (const RcModule *m = rc_modules; loaded && m->file; m++)
        if (!rc_invoke(c, m->entry, 3, (u32[]){m->base, 1, 0})) rc_fatal(c, "%s did not start", m->file);
}
