// game.h -- what is particular to this game, for the C tools. tools/stabs.py has the same for the Python scripts: change both.
// Its name and its executable stand in config/game.json.

#ifndef HH_GAME_H
#define HH_GAME_H

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#define GAME_OLDER "the older build"    // what the comments at the places of config/older-tests.csv would call it. There is none so far

// The number of $f0 in the debug records: a float that lives in $f20 is recorded in 58
#define GAME_FIRST_FLOAT 38

// The encoding of the game's texts, as iconv calls it. src/ is UTF-8; config/toolchain.json ("encoding") has Python's name for the same
#define GAME_ENCODING "CP932"

// The bytes of the character at s
static __attribute__((unused)) int game_character(const unsigned char *s)
{
    return ((s[0] >= 0x81 && s[0] <= 0x9F) || (s[0] >= 0xE0 && s[0] <= 0xFC)) && s[1] >= 0x40 && s[1] != 0x7F && s[1] <= 0xFC ? 2 : 1;
}

// The macros of include/names.h that take a part of a number: a bit of GAMECNF.f by its own number, the upper half of a counter. They are no fixed offsets
#define GAME_PART_MACROS "|GCNF_FLAG|GCNF_SETFLAG|GCNF_CLRFLAG|STICK_STEPS|"

// The function behind the game's assert macro. It has none
#define GAME_ASSERT ""

// Was the game compiled with optimisation? What `draft` concludes from the order of unoptimised instructions doesn't hold then
#define GAME_OPTIMISED 1

// The alignment of a type that has one of its own, or 0. No record says so: tools/extract.py (ALIGNED) has the evidence.
static __attribute__((unused)) int game_alignment(const char *type)
{
    (void) type;
    return 0;
}

// The header that a file includes in place of common.h because of a type in its debug info, or NULL
static __attribute__((unused)) const char *game_header(const char *file, const char *type)
{
    (void) file;
    (void) type;
    return NULL;
}

// A variable that one file defines as raw memory and others use as a structure: the type those others give it, or NULL
static __attribute__((unused)) const char *game_view(const char *file, const char *variable)
{
    (void) file;
    (void) variable;
    return NULL;
}

// The type that a `void *` of the game points to in this file, or NULL
static __attribute__((unused)) const char *game_pointee(const char *file, const char *expression)
{
    (void) file;
    (void) expression;
    return NULL;
}

// Expressions for which include/library.h has a macro of ours: {what a draft would say, the macro}, the longest first
static __attribute__((unused)) const char *const game_phrase[][2] = {
    {NULL, NULL}
};

// Where a source file of the debug records stands under src/, or NULL when it isn't part of this project. The game's folder is called fairy, and its programmers each
// had their own above it, which says nothing. Every file was compiled in the folder that it stands in: menu.c in .../fairy/src/ is src/menu.c, and physenv.c is src/cloth/physenv.c.
//
// Not part of it: zlib, which stands in the game's folder, and Sony's libraries, newlib and the compiler's own, which have other folders (NOTES.md).
#define GAME_TOP "/fairy/"
static __attribute__((unused)) const char *game_source(const char *folder, const char *src)
{
    char *p = malloc(strlen(folder) + strlen(src) + 2), *part[64], *out;
    size_t last = strlen(src);
    int n = 0;
    if (!p || last < 3 || (strcmp(src + last - 2, ".c") && strcmp(src + last - 2, ".h"))) {
        return NULL;
    }
    sprintf(p, "%s%s", src[0] == '/' ? "" : folder, src);
    out = calloc(strlen(p) + 2, 1);
    for (char *q = strtok(p, "/"); q && n < 64; q = strtok(NULL, "/")) {
        if (!strcmp(q, "..") && n) {
            n--;
        } else if (strcmp(q, ".")) {
            part[n++] = q;
        }
    }
    for (int i = 0; out && i < n; i++) {
        strcat(strcat(out, "/"), part[i]);
    }
    out = out ? strstr(out, GAME_TOP) : NULL;
    return out && strncmp(out + strlen(GAME_TOP), "zlib/", 5) ? out + strlen(GAME_TOP) : NULL;
}

// The same, but a file that isn't part of the project keeps the name it has in the records
static __attribute__((unused)) const char *file_name(const char *folder, const char *src)
{
    const char *own = game_source(folder, src);
    return own ? own : src;
}

#endif
