// zone.c -- zone memory allocator

#include "common.h"

#define ZONEID 0x3A94    // marks a block; _Z_Free() calls it so in its message

void *poolbase;
memzone_t *mainzone;
void *zone_table[1025];

/*
================
ClearZone

Resets a memory zone to a single free block spanning all space after its header
================
*/
void ClearZone(memzone_t *zone)
{
    memblock_t *block;

    zone->blocklist.next = zone->blocklist.prev = block = (memblock_t *) (zone + 1);
    zone->blocklist.tag = 1;
    zone->blocklist.id = 0;
    zone->blocklist.size = 0;
    zone->rover = block;

    block->prev = block->next = &zone->blocklist;
    block->tag = 0;
    block->id = ZONEID;
    block->size = zone->size - sizeof(memzone_t);
}

/*
================
ZoneBase

Allocates as much of the remaining main memory as malloc will give, aligned to 16 bytes. Stores the usable byte count in *size and returns
the aligned base address.
================
*/
BYTE *ZoneBase(int *size)
{
    int heap_size;
    int end;
    int stack_size;
    BYTE *p;

    end = (int) _end;
    stack_size = (int) (_stack_size + 0x1000);
    heap_size = 0x1FFF000 - (end + stack_size);

    while (!(p = malloc(heap_size))) {
        heap_size -= 1024;
    }

    poolbase = p;
    if ((int) p & 0xF) {
        heap_size -= 16 - ((int) p & 0xF);
        p += 16 - ((int) p & 0xF);
    }

    *size = heap_size;
    return p;
}

/*
================
Z_Init

Clears the allocation table and allocates and initialises the main memory zone
================
*/
void Z_Init(void)
{
    int size;

    memset(zone_table, 0, sizeof(zone_table));
    zone_table[1024] = (void *) 0xAA55AA55;

    mainzone = (memzone_t *) ZoneBase(&size);
    mainzone->size = size;
    ClearZone(mainzone);
}

/*
================
Z_Close

Frees the main memory zone back to the system allocator
================
*/
void Z_Close(void)
{
    free(poolbase);
    mainzone = poolbase = NULL;
}

/*
================
_Z_Free

Returns an allocated zone block to the free list and merges it with free neighbours. Logs an error and does nothing if the block's zone
identifier is missing.
================
*/
void _Z_Free(void *ptr)
{
    memblock_t *block;
    memblock_t *other;

    block = (memblock_t *) ptr - 1;
    if (block->id != ZONEID) {
        scePrintf("Z_Free: freed a pointer (%08X) without ZONEID\n", block);
        return;
    }

    block->tag = 0;

    other = block->prev;
    if (!other->tag) {
        other->size += block->size;
        other->next = block->next;
        other->next->prev = other;
        if (block == mainzone->rover) {
            mainzone->rover = other;
        }
        block = other;
    }

    other = block->next;
    if (!other->tag) {
        block->size += other->size;
        block->next = other->next;
        block->next->prev = block;
        if (other == mainzone->rover) {
            mainzone->rover = block;
        }
    }
}

/*
================
_Z_Alloc

Allocates a 16-byte aligned block of at least size bytes from the main zone. Splits the block if more than 64 bytes remain, and returns NULL
if no free block is large enough.
================
*/
void *_Z_Alloc(int size)
{
    int extra;
    memblock_t *start;
    memblock_t *rover;
    memblock_t *new;
    memblock_t *base;

    size = (size + 15) & ~15;
    size += sizeof(memblock_t);

    rover = base = mainzone->blocklist.next;
    start = &mainzone->blocklist;

    do {
        if (rover == start) {
            return NULL;
        }
        if (rover->tag) {
            base = rover = rover->next;
        } else {
            rover = rover->next;
        }
    } while (base->tag || base->size < size);

    extra = base->size - size;
    if (extra > 64) {
        new = (memblock_t *) ((BYTE *) base + size);
        new->size = extra;
        new->tag = 0;
        new->prev = base;
        new->id = ZONEID;
        new->next = base->next;
        new->next->prev = new;
        base->next = new;
        base->size = size;
    }

    base->tag = 1;
    base->id = ZONEID;
    mainzone->rover = base->next;

    return base + 1;
}

/*
================
_Z_Realloc

Resizes an allocated zone block to a 4-byte aligned newsize. Shrinks the block in place if at least 80 bytes remain for a new free block, or
moves its contents into a newly allocated block and returns the resulting pointer.
================
*/
void *_Z_Realloc(void *mem, int newsize)
{
    memblock_t *m;
    memblock_t *e;
    memblock_t *other;

    newsize = (newsize + 3) & ~3;
    m = (memblock_t *) mem - 1;
    if (m->size < newsize + sizeof(memblock_t) * 2 + 64) {
        sbyte *mm = Z_Alloc(newsize);

        // BUG: when shrinking by less than 80 bytes this copies past the end of mm
        memcpy(mm, mem, m->size - sizeof(memblock_t));
        Z_Free(mem);
        return mm;
    }

    e = (memblock_t *) ((BYTE *) mem + newsize);
    e->size = m->size - (newsize + sizeof(memblock_t));
    m->size = newsize + sizeof(memblock_t);
    e->tag = e->id = 0;
    e->prev = m;

    // BUG: when other is still allocated, other->prev is left pointing at m
    other = e->next = m->next;
    m->next = e;
    if (!other->tag) {
        e->size += other->size;
        e->next = other->next;
        e->next->prev = e;
        if (other == mainzone->rover) {
            mainzone->rover = e;
        }
    }

    return mem;
}

/*
================
Z_ZoneMax

Returns the usable byte size of the largest free block in the main zone, or 0 if none is free
================
*/
long Z_ZoneMax(void)
{
    memblock_t *block;
    memblock_t *next;
    long size;

    size = 0;
    for (block = mainzone->blocklist.next; block != &mainzone->blocklist; block = next) {
        next = block->next;
        if (!block->tag && size < block->size - sizeof(memblock_t)) {
            size = block->size - sizeof(memblock_t);
        }
    }
    return size;
}

/*
================
Z_CheckHeap

Walks the main zone's block list to its end without performing any checks
================
*/
void Z_CheckHeap(void)
{
    memblock_t *block;

    for (block = mainzone->blocklist.next; ; block = block->next) {
        if (block->next == &mainzone->blocklist) {
            break;
        }
    }
}

/*
================
Z_FreeMemory

Returns the total byte size of all free blocks in the main zone, including their headers
================
*/
int Z_FreeMemory(void)
{
    memblock_t *block;
    int free;

    free = 0;
    for (block = mainzone->blocklist.next; block != &mainzone->blocklist; block = block->next) {
        if (!block->tag) {
            free += block->size;
        }
    }
    return free;
}

/*
================
Z_Free

Removes ptr from the allocation tracking table if present and frees its block in the main zone
================
*/
void Z_Free(void *ptr)
{
    int i;

    for (i = 0; i < 1024; i++) {
        if (ptr == zone_table[i]) {
            zone_table[i] = NULL;
            break;
        }
    }
    _Z_Free(ptr);
}

/*
================
Z_Alloc

Allocates a block of at least size bytes from the main zone and records it in the first free slot of zone_table. Returns the allocated pointer,
or NULL if the allocation fails.
================
*/
void *Z_Alloc(int size)
{
    int i;
    void *p;

    p = _Z_Alloc(size);
    if (p) {
        for (i = 0; i < 1024; i++) {
            if (!zone_table[i]) {
                zone_table[i] = p;
                break;
            }
        }
    }
    return p;
}

/*
================
Z_Realloc

Resizes an allocation tracked in zone_table to newsize bytes and updates its table entry. Returns the new pointer, or 0xAA55AA55 if ptr is not
found in zone_table.
================
*/
void *Z_Realloc(void *ptr, int newsize)
{
    int i;

    for (i = 0; i < 1024; i++) {
        if (ptr == zone_table[i]) {
            zone_table[i] = NULL;
            break;
        }
    }
    if (i < 1024) {
        zone_table[i] = _Z_Realloc(ptr, newsize);
    }
    return zone_table[i];
}

/*
================
FreePtr

Frees the allocation at *p and sets *p to NULL, doing nothing if *p is NULL
================
*/
void FreePtr(void **p)
{
    if (*p) {
        Z_Free(*p);
        *p = NULL;
    }
}
