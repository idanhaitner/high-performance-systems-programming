#include <stddef.h>

#define ARENA_SIZE 64

static _Alignas(16) unsigned char arena[ARENA_SIZE];
static size_t next_offset = 0;

void *arena_alloc(size_t size, size_t align) {
    return NULL;
}
