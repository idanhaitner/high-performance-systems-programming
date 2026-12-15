---
id: false-sharing
title: "Sharing patterns: true sharing and false sharing"
sources:
  - "Lecture 6 - MESI Cache Coherence.pptx"
---

The previous lesson traced a line moving between two cores. Every move costs time: a message, a wait, and sometimes 64 bytes travelling between caches. This lesson asks when those moves happen often, how they slow threaded programs down, and how to lay out data so they do not.

## Four ways threads use data

How much coherence costs depends on how the threads use a line:

- **Thread-private.** One thread writes data that no other thread touches. The line stays in that core's cache in M, and every write is a fast hit.
- **Shared read-only.** Several threads only read the data. Every core keeps a copy in S, and every read is a fast hit.
- **Single writer.** One thread updates the data and others sometimes read it. The cost appears only when a read and a write meet.
- **Multiple writers.** Several threads write the same line. Ownership has to move on almost every write.

The first two patterns cost almost nothing. The last one is where programs get slow.

## One writer, or many

With a **single writer**, core A keeps the line in M and writes many times with no messages. When core B reads, A must send the bytes and drop to S. A's next write sends an upgrade and B's copy becomes I. This works well when the reads come in separate phases, or when updates are rare.

With **multiple writers**, core A writes, then core B wants to write, so it sends a read for ownership and A's copy becomes I. Then A wants to write again, and the line comes back. Each write waits for the line to arrive. This back-and-forth is called **ping-pong**.

Only one core can hold the line in M at a time. So the line acts like a **hidden lock**: the writers take turns, even if the code has no lock at all.

## True sharing

When threads write the **same variable**, it is called **true sharing**. A shared counter updated with an atomic add is the classic case:

```c
#include <stdatomic.h>

atomic_long global_count;

void *worker(void *arg) {
    for (long i = 0; i < 1000000; i++)
        atomic_fetch_add(&global_count, 1);
    return NULL;
}
```

Lecture 5 showed that `atomic_fetch_add` makes the result correct. But each add needs the line in M, so with four threads the line ping-pongs between four cores. The program is correct, and slow: it can run slower than one thread doing all the adds.

The fix is to share less. Each thread counts in its own local variable, and adds its total to the shared counter once at the end.

## False sharing

Now the strange case. Two threads write **different** variables that happen to sit in the **same** 64-byte line:

```c
struct counters {
    long a;   /* only thread 0 writes this */
    long b;   /* only thread 1 writes this */
};
```

The threads never touch each other's variable, so there is no race and no lock is needed. But coherence works on whole lines. Each write to `a` needs the line in M, which invalidates the other core's copy, which also holds `b`. The line ping-pongs exactly as if the threads shared one variable. This is called **false sharing**.

![A 64-byte cache line drawn as eight 8-byte slots. x sits in bytes 0 to 7 and y in bytes 8 to 15. Thread A writes only x, thread B writes only y, but the hardware tracks one line, so it moves between the two cores on every write.](../assets/figures/false-sharing.svg)

:::definition id=def-false-sharing title="False sharing" source="Lecture 6 - MESI Cache Coherence.pptx"
**False sharing** happens when threads on different cores write different variables that lie in the same cache line. No data is shared, but the line must move between the cores on every write, so the threads slow each other down as if they shared one variable.
:::

:::check id=chk-false-sharing
An array `long sums[4];` holds one running total per thread, and thread `i` adds only to `sums[i]` in a long loop. The array starts at an address that is a multiple of 64. Why can this run slower than you expect?

- [ ] The threads race on `sums`, so results are lost
- [x] All four totals sit in one 64-byte line, so the line moves between cores on almost every add
- [ ] `long` values cannot be updated by different threads

Four `long` values take 32 bytes, so they share one line. Each add needs the line in M, which takes it away from the other cores. The results are correct, but the line ping-pongs. This is false sharing.
:::

## Fixing false sharing

There are two fixes, and both come from the same idea: give each thread a line of its own.

**Pad each slot to a full line.** Make each thread's slot 64 bytes long and start it at a multiple of 64. C11 has `alignas` for the second part:

```c
#include <stdalign.h>

struct padded {
    alignas(64) long value;   /* starts at a multiple of 64 */
};                            /* sizeof(struct padded) is 64 */

struct padded sums[4];        /* each sums[i] has a line of its own */
```

`alignas(64)` makes `value` start at a multiple of 64, so the compiler pads the structure up to 64 bytes, as you saw in Lecture 3. Now each `sums[i].value` lives in its own line.

**Keep the total in a local variable.** Each thread adds into a local variable, which lives on its own stack, and writes `sums[i]` once at the end. A single write per thread hardly matters, padded or not.

:::check id=chk-padding-size
`struct padded { alignas(64) long value; };` on x86-64, where a cache line is 64 bytes. What is `sizeof(struct padded)`?

- [ ] 8
- [x] 64
- [ ] 72

`value` must start at a multiple of 64, and in an array every element must too, so the compiler pads the structure to 64 bytes.
:::

## What comes next

MESI makes sure that writes to a line happen one at a time. Does that mean `counter++` on a shared counter is safe? The last lesson of this lecture shows why it is not.
