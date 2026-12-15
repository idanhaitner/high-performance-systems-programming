---
id: coherence-problem
title: "Many caches, one memory: the coherence problem"
sources:
  - "Lecture 6 - MESI Cache Coherence.pptx"
---

In Lecture 3 you met the **cache**: a small, very fast memory next to the processor that keeps copies of recently used memory. In Lecture 5 you ran several threads at once, one on each **core**. A core is one of the independent workers inside a processor chip. This lesson puts the two ideas together. Each core has its own cache, so one variable can have several copies at once. What happens when one core changes its copy?

## Every core keeps its own copies

On a typical x86-64 processor, each core has two small private caches, called **L1** and **L2**. Only that core reads and writes them. Main memory, and usually one larger cache called L3, are shared by all cores.

Think of a class where every student copied the homework question from the board into their own notebook. Reading from your notebook is fast. But if the teacher changes the question on the board, your notebook is now wrong, and you would not know.

![Two cores, A and B, each with its own L1/L2 cache. Both caches hold a copy of x = 0. Core A then writes x = 1 into its own cache, while core B's copy still says x = 0.](../assets/figures/two-copies.svg)

Here is that problem with a variable `x` that starts at 0:

1. Core A reads `x`. A copy of `x = 0` goes into A's cache.
2. Core B reads `x`. Another copy of `x = 0` goes into B's cache.
3. Core A writes `x = 1`. It changes the copy in its own cache.
4. Core B reads `x` again. If it reads its own copy, it sees 0, an old value.

Two questions come out of this. Where is the current value of `x`? And how does core B find out that its copy is old?

:::check id=chk-stale-copy place=text
Core A and core B each have a copy of `x = 0` in their own caches. Core A writes `x = 1` into its cache, and nothing else happens. If core B then used its own copy without asking anyone, what would it read?

- [x] 0, an old value
- [ ] 1, because both cores share one cache
- [ ] Nothing, because the program crashes

Each core's L1 and L2 caches are private. A's write changed only A's copy, so B's copy still says 0. The hardware must prevent this, and the rest of this lecture shows how.
:::

## Coherence: all cores agree

The hardware solves this with **cache coherence**. Coherence means that every core sees one agreed history of values for each memory address, as if there were no copies at all. In practice it comes down to one rule:

- **At any moment, a memory location has either one writer, or any number of readers, but not both.**

So before core A may write `x`, every other copy of `x` must be thrown away. A copy that has been thrown away is called **invalid**. The next time core B reads `x`, its copy is invalid, so it must fetch the current value, 1.

The set of rules that the caches follow to keep this promise is called a **coherence protocol**. The next lessons teach **MESI**, the classic coherence protocol. x86-64 processors use extended versions of it: Intel adds a fifth state, and AMD adds a different fifth state. The four MESI states are the core of both.

:::definition id=def-cache-coherence title="Cache coherence" source="Lecture 6 - MESI Cache Coherence.pptx"
**Cache coherence** is the guarantee that all cores agree on the value of each memory location, even though each core keeps its own cached copies. A read always returns the latest value written to that location. The hardware keeps it by allowing, for each location, either one writer or many readers at a time.
:::

## The cache line is the unit that is kept in agreement

Recall from Lecture 3 that a cache never holds a single byte or a single `int`. It holds whole **cache lines**: blocks of 64 bytes on x86-64, starting at an address that is a multiple of 64.

Coherence works on whole lines too. The hardware does not track each variable separately. It keeps one coherence state for each 64-byte line, and every byte in the line shares that state.

This has a surprising effect. To write a single 4-byte `int`, a core must become the only writer of the **whole** 64-byte line that holds it. Every other core loses its copy of the whole line, including bytes it was using and that the write never touched.

So two variables that have nothing to do with each other become tied together just because they sit in the same line. A later lesson shows how that slows threads down, and how to fix it.

:::check id=chk-same-line
A structure `struct { int x; int y; } s;` starts at an address that is a multiple of 64. `x` takes bytes 0 to 3 and `y` takes bytes 4 to 7. Core A writes `s.x`. What happens to core B's cached copy of `s.y`?

- [ ] Nothing, because A did not write `y`
- [x] It is thrown away too, because `x` and `y` are in the same 64-byte line
- [ ] It is updated to the new value of `x`

Coherence is kept per cache line, not per variable. Before A may write anywhere in the line, every other copy of that line must become invalid, and that includes B's copy of `y`.
:::

## What comes next

Every cached line needs a label that says what this core may do with it: may it read the line, may it write it, and does anyone else have a copy? The next lesson introduces the four labels of the MESI protocol.
