#include "shims.h"

#include <ctype.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <strings.h>
#include <sys/stat.h>

static char game_root[2048], user_root[2048];

static void make_folders(char *path) {
    for (char *p = path + 1; *p; p++)
        if (*p == '/') {
            *p = 0;
            mkdir(path, 0755);
            *p = '/';
        }
}

void path_init(const char *game, const char *user) {
    snprintf(game_root, sizeof game_root, "%s", game);
    snprintf(user_root, sizeof user_root, "%s", user);
    char copy[2050];
    snprintf(copy, sizeof copy, "%s/", user);
    make_folders(copy);
}

/* Path inside the game folder, or below "drive" for anything else, with / separators. */
static void relative(const char *guest, char *out, size_t size) {
    char text[2048];
    size_t n = 0, root = strlen(GUEST_ROOT);
    for (; *guest && n < sizeof text - 1; guest++) text[n++] = *guest == '/' ? '\\' : *guest;
    text[n] = 0;
    const char *p = text, *prefix = "";
    if (!strncmp(p, "\\\\?\\", 4)) p += 4;
    if (!strncasecmp(p, GUEST_ROOT, root) && (p[root] == '\\' || !p[root])) p += root;
    else if (p[0] && p[1] == ':') { p += 2; prefix = "drive/"; }
    else if (p[0] == '\\') prefix = "drive/";

    /* Resolve . and .. so nothing outside the two folders can be reached. */
    char *parts[128];
    int count = 0;
    char *save = NULL, *mutable_text = text + (p - text);
    for (char *part = strtok_r(mutable_text, "\\", &save); part; part = strtok_r(NULL, "\\", &save)) {
        if (!strcmp(part, ".")) continue;
        if (!strcmp(part, "..")) { if (count) count--; continue; }
        if (count < 128) parts[count++] = part;
    }
    size_t at = (size_t)snprintf(out, size, "%s", prefix);
    for (int i = 0; i < count && at < size; i++)
        at += (size_t)snprintf(out + at, size - at, "%s%s", i ? "/" : "", parts[i]);
}

/* Follow rel below root, ignoring case. The parts that don't exist keep the given spelling. */
static bool follow(const char *root, const char *rel, char *out, size_t size) {
    struct stat st;
    snprintf(out, size, "%s%s%s", root, *rel ? "/" : "", rel);
    if (!stat(out, &st)) return true;
    size_t at = (size_t)snprintf(out, size, "%s", root);
    bool found = true;
    while (*rel) {
        size_t n = strcspn(rel, "/");
        char name[512];
        snprintf(name, sizeof name, "%.*s", (int)n, rel);
        DIR *d = found ? opendir(out) : NULL;
        found = false;
        if (d) {
            for (struct dirent *e; (e = readdir(d));)
                if (!strcasecmp(e->d_name, name)) {
                    snprintf(name, sizeof name, "%s", e->d_name);
                    found = true;
                    break;
                }
            closedir(d);
        }
        if (at < size) at += (size_t)snprintf(out + at, size - at, "/%s", name);
        rel += n;
        while (*rel == '/') rel++;
    }
    return found;
}

bool path_resolve(const char *guest, char *host, size_t size, bool write) {
    char rel[2048];
    relative(guest, rel, sizeof rel);
    if (*user_root && follow(user_root, rel, host, size)) return true;
    if (write) {
        if (!*user_root) return false;  /* a test without a save folder */
        make_folders(host);
        return true;
    }
    return follow(game_root, rel, host, size);
}

FILE *path_scratch(const char *guest, bool contents) {
    char host[4096], block[65536];
    FILE *to = tmpfile(), *from = to && contents && path_resolve(guest, host, sizeof host, false) ? fopen(host, "rb") : NULL;
    if (from) {
        for (size_t n; (n = fread(block, 1, sizeof block, from)) > 0;) fwrite(block, 1, n, to);
        fclose(from);
        rewind(to);
    }
    return to;
}

void path_folders(const char *guest, char *user, char *game, size_t size) {
    char rel[2048];
    relative(guest, rel, sizeof rel);
    if (!follow(user_root, rel, user, size)) *user = 0;
    if (!follow(game_root, rel, game, size)) *game = 0;
}
