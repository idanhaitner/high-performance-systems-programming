---
title: An arena that takes any alignment
---

In the lesson, every block started at a multiple of 8. Real programs often know better: a `char` can start anywhere, a `short` needs a multiple of 2, an `int` a multiple of 4, and some fast math types need a multiple of 16. Here the caller says how strict each block must be, and the arena wastes only the padding that block really needs.

The array `arena` has 64 bytes, and `next_offset` says how many bytes were already used. Write `arena_alloc(size, align)`. The **alignment** `align` is 1, 2, 4, 8, or 16, and the block must start at an offset that is a multiple of it. Move the start up to the next multiple of `align` (or keep it where it is, if it already is one), then check that `size` bytes still fit **from that start**. If they fit, return the address of the block and move `next_offset` to the end of it. If they do not fit, return `NULL` and change nothing.

You are done when Submit shows all five cases passing.

:::example
**Input:** `arena_alloc(1, 1)`, then `arena_alloc(8, 8)` on a fresh arena

**Output:** the first block starts at `arena[0]`, the second at `arena[8]`, and `next_offset` is 16
:::

:::example
**Input:** `next_offset` is 60, then `arena_alloc(4, 8)`

**Output:** `NULL`, and `next_offset` stays 60. Without padding the 4 bytes would fit, but the block must start at 64, and there is no room there.
:::

:::hint
Find the start first, the same way as the lesson, but with `align` in place of 8. `size_t remainder = next_offset % align;` and the start is `next_offset` when `remainder` is 0, or `next_offset + align - remainder` otherwise.
:::

:::hint
Check for room from the start you just found, not from `next_offset`. Subtract first so the check cannot wrap around: the block fits when `start <= ARENA_SIZE` and `size <= ARENA_SIZE - start`.
:::

:::hint
Only after the check passes, set `next_offset = start + size;` and return `arena + start`. Returning `NULL` before touching `next_offset` is what "change nothing" means.
:::

:::case name="first block at the start"
On a fresh arena, offset 0 is a multiple of every alignment, so the first block starts at `arena[0]` with no padding.
:::

:::case name="padding before an 8-byte block"
After 1 byte, the next multiple of 8 is 8, so the block starts at `arena[8]`. If it started at `arena[1]`, you skipped the padding.
:::

:::case name="align 1 packs tight"
Every offset is a multiple of 1, so blocks with alignment 1 need no padding at all. If a gap appeared, you padded to a fixed number instead of to `align`.
:::

:::case name="too big returns NULL and changes nothing"
65 bytes never fit in a 64-byte arena. Return `NULL` and leave `next_offset` as it was.
:::

:::case name="padding pushes it past the end"
After 60 bytes, a block with alignment 8 must start at 64, which is the end of the arena, so there is no room. If `next_offset` became 68, you checked for room before adding the padding.
:::
