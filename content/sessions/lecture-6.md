---
id: lecture-6
lecture: lecture-6
title: "Lecture 6 practice: cache coherence"
---

:::learn title="How this practice works"
This practice goes over the main ideas of the lecture with new examples: quick questions on the four MESI states and how a line moves between cores, two coding exercises with real threads, and one lab at the end that you do on your own computer in VS Code, a free code editor.

In an exercise, the panel on the left says what the function must do, and you write it on the right. **Run** shows what your code prints, and **Submit** checks it against small tests. If you are stuck, open **Hints** one at a time, or use the **Reread** link to open the step's lesson.

The tests check that your answer is correct, not that it is fast. Timing false sharing needs your own computer, and that is what the lab is for.

Your code is built by godbolt.org, a free website that runs the C compiler, so your code is sent there when you press **Run** or **Submit**.
:::

:::check id=q-which-line lesson=coherence-problem
On x86-64 a cache line is 64 bytes, and every line starts at an address that is a multiple of 64. Three `int` variables sit at these addresses: `a` at 4096, `b` at 4156, and `c` at 4160. Core B has `b` in its cache, and core C has `c` in its cache. Then core A writes `a`. Whose cached copy is thrown away?

- [x] Only core B's, because `a` and `b` are in the same 64-byte line
- [ ] Both, because all three variables are close together in memory
- [ ] Neither, because core A did not write `b` or `c`

4096 is 64 × 64, so one line covers the addresses 4096 to 4159. `b`, at 4156 to 4159, is in that line, so core B loses its copy. `c` starts at 4160, which is 65 × 64, the first byte of the next line, so core C keeps its copy.
:::

:::check id=q-impossible-snapshot lesson=mesi-states
Four cores, A, B, C, and D, may each hold a copy of the same cache line. Which list of their states can **never** happen?

- [ ] A in S, B in S, C in S, D in I
- [ ] A in I, B in M, C in I, D in I
- [x] A in E, B in I, C in S, D in I
- [ ] A in I, B in I, C in I, D in I

E means "the only copy", so every other core must be in I. C holding a copy in S at the same time breaks that. Any number of S copies is fine, one M with the rest in I is fine, and nobody holding the line is fine too.
:::

:::check id=q-write-back lesson=mesi-states
Core A's cache is full, so it must throw out a line to make room for a new one. It holds line P in state E and line Q in state M. Which line must first have its bytes copied back to main memory?

- [x] Only Q
- [ ] Only P
- [ ] Both P and Q
- [ ] Neither, because memory always has the current bytes

In M, the line was changed, and memory still holds the old bytes. Q's copy is the only current one, so throwing it away without copying it back would lose the writes. In E, memory already holds the same bytes as P, so P can just be dropped.
:::

:::check id=q-count-messages lesson=mesi-transitions
A variable `x` starts in state I in every core's cache, and only core A ever uses it. Core A reads `x` once, then writes `x` 1,000 times in a row. How many requests does A's cache send to the other caches in total?

- [x] 1: the read request for the first read
- [ ] 2: a read request, then an upgrade before the first write
- [ ] 1,001: one for the read and one for every write

The first read finds no copy anywhere else, so A gets the line in E. The first write changes E to M silently, with no message, because nobody else has a copy. Every write after that is a hit in M.
:::

:::check id=q-trace-write-first lesson=tracing-a-line
A line holding `x` starts in state I in both core A and core B, and memory holds `x = 0`. Then three steps run in order: A writes `x = 5`, B reads `x`, A reads `x`. What is true at the end?

- [x] A is in S, B is in S, and memory holds 5
- [ ] A is in M, B is in S, and memory still holds 0
- [ ] A is in E, B is in I, and memory holds 5

A's write starts from I, so A sends a read for ownership and moves to M. Memory still says 0. When B reads, A holds the only current bytes, so it sends them, memory is updated to 5, and both copies end in S. A's last read is a hit in S, so nothing changes.
:::

:::check id=q-trace-three-cores lesson=tracing-a-line
A line starts in state I in cores A, B, and C. Four steps run in order: A reads it, B reads it, C writes it, A reads it. What states do A, B, and C hold at the end?

- [ ] A in S, B in S, C in S
- [x] A in S, B in I, C in S
- [ ] A in E, B in I, C in I

After the two reads, A and B are both in S. C's write sends a read for ownership, so A and B both become I, and C becomes M. When A reads again, C sends its current bytes and both A and C end in S. B did nothing after its copy was thrown away, so it stays in I until it reads again.
:::

:::check id=q-spot-false-sharing lesson=false-sharing
Which of these is false sharing?

- [ ] Four threads each call `atomic_fetch_add(&hits, 1)` on one shared `atomic_long hits`
- [x] In `int pos[2];`, thread 0 keeps writing `pos[0]` and thread 1 keeps writing `pos[1]`
- [ ] Eight threads only read the same array `const int table[16];` and never write it

`pos[0]` and `pos[1]` are different variables, but together they take 8 bytes, so they sit in one cache line, which moves between the two cores on almost every write. Four threads adding to one `hits` is true sharing: they really share one variable. Threads that only read keep copies in S, which costs almost nothing.
:::

:::check id=q-fix-struct-array lesson=false-sharing
`struct stat { int hits; int misses; };` is 8 bytes. An array `struct stat stats[4];` starts at a multiple of 64, and thread `i` updates only `stats[i]` in a long loop. Which change gives each thread a cache line of its own?

- [ ] Change both fields to `long`, so that each `struct stat` is 16 bytes
- [x] Write the first field as `alignas(64) int hits;`, so that each `struct stat` is 64 bytes and starts at a multiple of 64
- [ ] Create `stats` with `malloc` instead, so that it lives on the heap

With `long` fields the four structures take 64 bytes, still exactly one line. Where the array lives does not matter either: heap memory goes through the same caches. `alignas(64)` makes each structure start a new line, and the compiler pads it to 64 bytes. Adding into local variables and writing `stats[i]` once at the end would also work.
:::

:::exercise ref=ex-padded-spans lesson=false-sharing
:::

:::check id=q-correct-but-slow lesson=false-sharing
Eight threads each run `atomic_fetch_add(&total, 1)` ten million times on one shared `atomic_long total`. The final value is always right. Why can this take longer than one thread doing all 80 million adds alone?

- [x] Every add needs the line in state M on its own core, so the line moves between the 8 cores on almost every add
- [ ] `atomic_fetch_add` turns off the cache for `total`, so every add goes to main memory
- [ ] The threads sometimes lock each other out forever and have to start again

This is true sharing. Only one core can hold the line in M, so the adds happen one at a time, and each one may first wait for the line to arrive from another core. One thread keeps the line in M and every add is a hit. Each thread should add into a local variable and add to `total` once at the end.
:::

:::exercise ref=ex-total-length lesson=false-sharing
:::

:::check id=q-racy-maximum lesson=coherence-and-atomicity
A shared `long best = 0;` has no lock and is not atomic. Thread A runs `if (7 > best) best = 7;` and thread B runs `if (9 > best) best = 9;`, once each. The caches are kept coherent with MESI. Which final values of `best` can happen?

- [ ] Only 9, because MESI lets only one core write the line at a time
- [x] 7 or 9
- [ ] 0, 7, or 9

Both threads can read 0 before either writes, so both decide to store. MESI makes the two stores happen one after the other, but if B stores 9 first and A stores 7 second, `best` ends as 7. It cannot stay 0, because whoever reads first stores. Two threads writing a plain variable is a data race, which C does not allow, so use a mutex or an atomic.
:::

:::check id=q-slower-with-threads lesson=pulsestream-case-study
A program sums 8,000,000 values. On 1 thread, with the values in one plain array and four running sums, it takes 45 ms. A 4-thread version takes a mutex around the shared total for every value it adds. About how long can the 4-thread version take?

- [ ] About 11 ms, a quarter of the time, because 4 threads share the work
- [ ] About 45 ms, because the mutex cancels out the gain
- [x] Several times longer than 45 ms, because the threads spend most of their time waiting for the mutex and passing its cache line between cores

Taking and releasing a mutex for every one of millions of values costs far more than the addition itself, and only one thread can hold it at a time. Measured versions of this kind took 5 to 8 times longer than the single thread. Adding into a local sum and combining once at the end avoids it.
:::

:::lab ref=lab-false-sharing lesson=false-sharing
:::
