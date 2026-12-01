#include <stddef.h>

#define ARENA_SIZE 64

static _Alignas(16) unsigned char arena[ARENA_SIZE];
static size_t next_offset = 0;

void *arena_alloc(size_t size, size_t align) {
    size_t remainder = next_offset % align;
    size_t start = remainder == 0 ? next_offset : next_offset + align - remainder;
    if (start > ARENA_SIZE || size > ARENA_SIZE - start)
        return NULL;
    next_offset = start + size;
    return arena + start;
}
