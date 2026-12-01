---
id: lecture-6
lecture: lecture-6
title: "Lecture 6 practice: cache coherence"
---

:::learn title="How this practice works"
This practice goes over the main ideas of the lecture: a few quick questions on the four MESI states and how a line moves between cores, two coding exercises with real threads, and one lab at the end that you do on your own computer in VS Code, a free code editor.

In an exercise, the panel on the left says what the function must do, and you write it on the right. **Run** shows what your code prints, and **Submit** checks it against small tests. If you are stuck, open **Hints** one at a time, or use the **Reread** link to open the step's lesson.

The tests check that your answer is correct, not that it is fast. Timing false sharing needs your own computer, and that is what the lab is for.

Your code is built by godbolt.org, a free website that runs the C compiler, so your code is sent there when you press **Run** or **Submit**.
:::

:::check id=q-why-coherence lesson=coherence-problem
Each core of a processor has its own L1 and L2 caches. Why does the hardware need a coherence protocol at all?

- [ ] Because a cache can hold only one variable at a time
- [x] Because one variable can have copies in several cores' caches, and a write on one core would leave the other copies old
- [ ] Because main memory is slower than the cache

When one core writes its copy, the other copies no longer match. The coherence protocol makes sure they are thrown away before the write, so no core ever reads an old value.
:::

:::check id=q-e-versus-m lesson=mesi-states
A line is in state E in core A's cache. Which statement is true?

- [x] A has the only copy, and memory holds the same bytes
- [ ] A has changed the line, and memory is out of date
- [ ] Other cores may hold copies too

E, Exclusive, means the only copy, unchanged, so memory is current. If A writes it, it becomes M, Modified, and memory becomes out of date.
:::

:::check id=q-snoop-write lesson=mesi-transitions
Core A holds a line in state S. Core B, which also holds it in S, wants to write it. What happens to A's copy?

- [ ] It stays in S, and B's new bytes are copied into it
- [x] It becomes I, invalid, after B's upgrade request
- [ ] It becomes M, because A had it first

B sends an upgrade. Every other copy, including A's, becomes I, and B's copy becomes M. Only one core may write a line at a time.
:::

:::check id=q-trace-three lesson=tracing-a-line
A line starts in state I in both core A and core B. A reads it, then B reads it, then B writes it. What states do A and B hold at the end?

- [ ] A in S, B in M
- [x] A in I, B in M
- [ ] A in E, B in M

A's read gives A the only copy, E. B's read moves both to S. B's write sends an upgrade, so A's copy becomes I, and B's becomes M.
:::

:::exercise ref=ex-padded-counters lesson=false-sharing
:::

:::check id=q-false-sharing-fix lesson=false-sharing
Two threads each add to their own `long` in `struct { long a; long b; } s;`, a million times, through a `volatile` pointer. The program is correct but slow. Which change fixes the slowness?

- [ ] Put a mutex around each add
- [x] Give `a` and `b` a 64-byte cache line each, for example with `alignas(64)` on each member
- [ ] Make `a` and `b` atomic

`a` and `b` share one cache line, so the line moves between the cores on every add. That is false sharing. A lock or an atomic would add even more work. Separate lines remove the moving.
:::

:::exercise ref=ex-count-above lesson=false-sharing
:::

:::check id=q-coherent-but-racy lesson=coherence-and-atomicity
The caches of a processor are always kept coherent with MESI. Is a plain `counter++` on a shared `long`, run by two threads with no lock, safe?

- [ ] Yes, because MESI lets only one core write the line at a time
- [x] No, because both threads can read the old value before either writes, and one update is lost
- [ ] Yes, but only on x86-64

MESI orders the writes, but `counter++` is a read, an add, and a write. Two threads can both read the same old value and both write the same new one. Use a mutex or an atomic.
:::

:::lab ref=lab-false-sharing lesson=false-sharing
:::
