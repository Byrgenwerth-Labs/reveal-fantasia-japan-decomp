// unit_name.h -- the name of a source file as somebody typed it

#ifndef HH_UNIT_NAME_H
#define HH_UNIT_NAME_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static __attribute__((unused)) int is_listed(const char *root, const char *name)      // has the original a file of exactly this name?
{
    static const char *const lists[] = {"config/functions.csv", "config/variables.csv"};
    int found = 0;
    for (int i = 0; i < 2 && !found; i++) {
        char *path = malloc(strlen(root) + strlen(lists[i]) + 2), line[8192];
        FILE *in = path && sprintf(path, "%s/%s", root, lists[i]) > 0 ? fopen(path, "rb") : NULL;
        while (in && !found && fgets(line, sizeof line, in)) {
            char *file = strchr(line, ',');
            file = file ? strchr(file + 1, ',') : NULL;
            found = file && strcspn(file + 1, ",\r\n") == strlen(name) && !strncmp(file + 1, name, strlen(name));
        }
        if (in) {
            fclose(in);
        }
        free(path);
    }
    return found;
}

// A source file as it was typed: its path below src/, with or without src/ in front, or only its last part. "keepers.c" is gamecode/keepers.c. The files are
// those of the original, in config/functions.csv and variables.csv; a name that fits none of them, or several, comes back as it is
static __attribute__((unused)) const char *unit_name_in(const char *root, const char *typed)
{
    static const char *const lists[] = {"config/functions.csv", "config/variables.csv"};
    char *name = strdup(typed), *found = NULL;
    size_t n;
    for (char *p = name; p && *p; p++) {
        *p = *p == '\\' ? '/' : *p;
    }
    if (!name || !(n = strlen(name))) {
        return typed;
    }
    if (!strncmp(name, "src/", 4) && !is_listed(root, name)) {     // the original can have a folder src/ of its own
        name += 4;
        n -= 4;
    }
    for (int i = 0; i < 2; i++) {
        char *path = malloc(strlen(root) + strlen(lists[i]) + 2), *text = calloc(1 << 22, 1);
        FILE *in = path && text && sprintf(path, "%s/%s", root, lists[i]) > 0 ? fopen(path, "rb") : NULL;
        if (!in || !fread(text, 1, (1 << 22) - 1, in) || !feof(in)) {
            return name;
        }
        fclose(in);
        for (char *p = text; p && (p = strchr(p, '\n')); ) {
            char *file = strchr(++p, ',');
            file = file ? strchr(file + 1, ',') : NULL;
            size_t len = file ? strcspn(++file, ",\r\n") : 0;
            if (len < n || strncasecmp(file + len - n, name, n) || (len > n && file[len - n - 1] != '/')) {
                continue;
            }
            if (len == n) {
                return name;
            }
            if (found && (strlen(found) != len || strncmp(found, file, len))) {
                return name;
            }
            found = found ? found : strndup(file, len);
        }
        free(text);
    }
    return found ? found : name;
}

#endif
