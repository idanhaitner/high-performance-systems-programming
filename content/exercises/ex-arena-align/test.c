static long at(void *p) { return p == NULL ? -1 : (long)((unsigned char *)p - arena); }

int main(void) {
    next_offset = 0;
    void *a = arena_alloc(4, 4);
    CHECK("first block at the start", at(a) == 0 && next_offset == 4,
          "the first block should start at arena[0] and next_offset should be 4, but it starts at %ld and next_offset is %zu", at(a), next_offset);

    next_offset = 0;
    arena_alloc(1, 1);
    void *b = arena_alloc(8, 8);
    CHECK("padding before an 8-byte block", at(b) == 8 && next_offset == 16,
          "after 1 byte, an 8-byte block with alignment 8 should start at arena[8] and next_offset should be 16, but it starts at %ld and next_offset is %zu", at(b), next_offset);

    next_offset = 0;
    void *c = arena_alloc(3, 1);
    void *d = arena_alloc(3, 1);
    CHECK("align 1 packs tight", at(c) == 0 && at(d) == 3 && next_offset == 6,
          "two 3-byte blocks with alignment 1 should start at arena[0] and arena[3], but they start at %ld and %ld", at(c), at(d));

    next_offset = 0;
    void *e = arena_alloc(65, 1);
    CHECK("too big returns NULL and changes nothing", e == NULL && next_offset == 0,
          "65 bytes do not fit in 64, so the answer should be NULL and next_offset should stay 0, but next_offset is %zu", next_offset);

    next_offset = 0;
    arena_alloc(60, 1);
    void *f = arena_alloc(4, 8);
    CHECK("padding pushes it past the end", f == NULL && next_offset == 60,
          "after 60 bytes, 4 bytes with alignment 8 would start at 64, past the end, so the answer should be NULL and next_offset should stay 60, but next_offset is %zu", next_offset);
    return 0;
}
