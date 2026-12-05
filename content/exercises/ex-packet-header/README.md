---
title: Shrink a network packet header
---

Programs that talk over a network send **packets**, small pieces of data, and each one starts with a **header**: a few fields that say what the packet is. A busy server keeps millions of headers in memory, so every wasted byte in the structure is multiplied by millions.

Here is `struct Header`, with five members of four different sizes. Each member must start at an offset that is a multiple of its own size, so the compiler adds padding wherever the next member would start at the wrong place, and more padding at the end so the whole size is a multiple of the strictest member. In this order, the header takes 32 bytes, but its members hold only 16.

Change the order of the members so that `sizeof(struct Header)` is 16. Keep all five members, with their names and types.

You are done when Submit shows both cases passing.

:::example
**Input:** the members `char flags; double timestamp; short port; int length; char kind;`

**Output:** `sizeof(struct Header)` is 32: 1 byte, 7 padding, 8, 2, 2 padding, 4, 1, and 7 padding at the end
:::

:::hint
Count it member by member. `flags` takes byte 0, but `timestamp` must start at a multiple of 8, so bytes 1 to 7 are padding. Where else does padding appear?
:::

:::hint
A member that comes right after a bigger or equal member never needs padding before it. So order the members from the biggest size to the smallest.
:::

:::hint
Use `double timestamp; int length; short port; char flags; char kind;`. That is 8 + 4 + 2 + 1 + 1 = 16 bytes, already a multiple of 8, so there is no padding at all.
:::

:::case name="smaller size"
`sizeof(struct Header)` must be 16. If it is 24, a small member still sits before a bigger one somewhere. Order the members from the biggest to the smallest.
:::

:::case name="members kept"
All five members must still be there, with the same names and types. Only their order changes.
:::
