---
id: coherence-and-atomicity
title: "Coherence is not atomicity"
sources:
  - "Lecture 6 - MESI Cache Coherence.pptx"
---

The previous lessons showed that MESI lets only one core write a cache line at a time. It is tempting to conclude that `counter++` on a shared counter is now safe. This lesson shows why it is not, and what the processor does differently for a real atomic add.

## Stores are one at a time, but `counter++` is three steps

Recall from Lecture 5 that `counter++` is a **read-modify-write**: read the value, add 1 in a register, and write it back. Two threads each run it a million times on `int counter = 0`. One run printed about 1,300,000 instead of 2,000,000.

MESI is working the whole time. Here is one lost update, with the cache states:

| Step | Thread A | Thread B | What coherence needs |
| --- | --- | --- | --- |
| 1. Read | loads 100, line in S | loads 100, line in S | Shared copies are enough |
| 2. Add | register holds 101 | register holds 101 | Nothing: registers are private |
| 3. A stores | gets M, stores 101 | copy becomes I | M is needed to store |
| 4. B stores | copy becomes I | gets M, stores 101 | M is needed again |

The two stores did happen one at a time, just as MESI promises. But both stored 101, because both computed it from the same old read of 100. The final value is 101, not 102.

So MESI makes sure every core agrees on what was **written** last. It does nothing to keep the read, the add, and the write together as one step. Keeping several steps together, so no other core can act between them, is called **atomicity**, and it needs more than coherence.

:::check id=chk-mesi-not-atomic
Two threads each run `counter++` once on a shared `int counter = 100`, with no lock and no atomic. The processor keeps all caches coherent with MESI. Which final values are possible?

- [ ] Only 102, because MESI makes stores happen one at a time
- [x] 101 or 102
- [ ] 100, 101, or 102

MESI orders the two stores, but both threads may read 100 before either stores. Then both store 101. If one thread finishes before the other reads, the result is 102. It cannot stay 100, because at least one store of 101 happens.
:::

## What an atomic add does

On x86-64, `counter++` can become the single instruction `inc [counter]`, which adds 1 to a value in memory. One instruction is still not atomic across cores: inside the processor it is still a read, an add, and a write.

The instruction `lock inc [counter]` is different. The `lock` prefix tells the core to get the line in M **first**, and to keep it until the whole read, add, and write are finished. No other core can take the line away in the middle, so no update is lost.

In C you do not write `lock` yourself. You use the atomic types from Lecture 5, and the compiler emits the locked instruction:

```c
#include <stdatomic.h>

atomic_int counter = 0;
atomic_fetch_add(&counter, 1);   /* compiles to a lock-prefixed add on x86-64 */
```

A plain shared `int` updated by two threads is a **data race**, and in C a data race means the behavior is undefined: the compiler may assume it never happens. Use a mutex or an atomic.

:::check id=chk-lock-prefix
On x86-64, what does the `lock` prefix in `lock inc [counter]` add over a plain `inc [counter]`?

- [ ] It makes the caches coherent, which `inc` alone does not
- [x] It keeps the line in this core's cache, in M, from the read until the write, so no other core can act in between
- [ ] It turns off the cache for `counter`

Caches are always coherent. What `lock` adds is that the read, add, and write happen as one step: the core holds the line until all three are done.
:::

## What comes next

You can now explain why each core's cache needs a coherence protocol, name the four MESI states, trace a line, and recognise true and false sharing. The last lesson of this lecture puts all of it to work, together with Lectures 1 to 5, on one realistic program that goes through six versions.
