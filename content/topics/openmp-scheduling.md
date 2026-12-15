---
id: openmp-scheduling
title: "Schedules: which thread gets which iterations"
sources:
  - "Lecture 7 - OpenMP.pdf"
  - "ps8.pdf"
---

The previous lesson's π loop gave every thread the same amount of work, because every iteration cost the same. Real loops are often uneven: some iterations take far longer than others. This lesson shows how OpenMP hands out iterations, why an uneven loop can leave threads idle, and how the `schedule` clause fixes it.

## Why the hand-out matters

A parallel loop finishes when its **slowest** thread finishes. If one thread gets twice as much work as the others, the others sit idle for half the time, and the speedup is lost. Spreading the work so every thread is busy for about the same time is called **load balancing**.

Here is an uneven loop. Iteration `i` runs an inner loop `i` times, so iteration 0 costs nothing and iteration 11 costs 11 steps:

```c
#pragma omp parallel for num_threads(4)
for (int i = 0; i < 12; i++)
    for (int j = 0; j < i; j++)
        sum[i] += j * a[i];
```

## The default: equal blocks in order

With GCC, the default cuts the iterations into equal **blocks** in order: with 12 iterations and 4 threads, thread 0 gets 0 to 2, thread 1 gets 3 to 5, and so on. Each thread gets 3 iterations, but not the same amount of work:

| Thread | Iterations | Work (steps) |
| --- | --- | --- |
| 0 | 0, 1, 2 | 0 + 1 + 2 = 3 |
| 1 | 3, 4, 5 | 3 + 4 + 5 = 12 |
| 2 | 6, 7, 8 | 6 + 7 + 8 = 21 |
| 3 | 9, 10, 11 | 9 + 10 + 11 = 30 |

The loop takes as long as thread 3's 30 steps, while thread 0 is done after 3. That is poor load balancing.

## `schedule(static, chunk)`: deal the iterations like cards

`schedule(static, 1)` hands out one iteration at a time, in turn, like dealing cards: thread 0 gets iteration 0, thread 1 gets 1, thread 2 gets 2, thread 3 gets 3, then thread 0 gets 4, and so on. The number after `static` is the **chunk size**: how many iterations in a row each thread takes per turn.

```c
#pragma omp parallel for num_threads(4) schedule(static, 1)
```

| Thread | Iterations | Work (steps) |
| --- | --- | --- |
| 0 | 0, 4, 8 | 12 |
| 1 | 1, 5, 9 | 15 |
| 2 | 2, 6, 10 | 18 |
| 3 | 3, 7, 11 | 21 |

The slowest thread now does 21 steps instead of 30. Every thread gets a mix of cheap and expensive iterations.

A bigger chunk is not always better. `schedule(static, 2)` deals 2 iterations at a time: thread 0 gets 0, 1, 8, 9, thread 1 gets 2, 3, 10, 11, thread 2 gets 4, 5, and thread 3 gets 6, 7. Thread 1 now does 26 steps and thread 2 only 9, which is worse than chunk 1 for this loop. There is no chunk size that is best for every loop. When in doubt, try a few and measure.

Every `static` schedule has one big advantage: it costs nothing to run. Each thread can work out its own iterations from its ID the moment the loop starts. The threads never talk to each other until they all wait at the end.

:::check id=chk-static-owner
A loop of 12 iterations, numbered 0 to 11, runs with `schedule(static, 2)` on 4 threads. Which iterations does thread 1 run?

- [ ] 3, 4, and 5
- [x] 2, 3, 10, and 11
- [ ] 1, 5, and 9

Chunks of 2 are dealt in turn: thread 0 gets 0 and 1, thread 1 gets 2 and 3, thread 2 gets 4 and 5, thread 3 gets 6 and 7. Then the deal starts again: thread 0 gets 8 and 9, and thread 1 gets 10 and 11.
:::

## When you cannot know the cost in advance

Dealing in turn works when you can guess the pattern of costs. Sometimes you cannot. In this loop, `work_needed(i)` returns a number that depends on the input data, so nobody knows it before the loop runs:

```c
for (int i = 0; i < 12; i++) {
    int n = work_needed(i);          /* known only when the loop runs */
    for (int j = 0; j < n; j++)
        sum[i] += j * a[i];
}
```

Any fixed deal can be unlucky: one thread may get several big iterations while another is idle.

## `schedule(dynamic, chunk)`: take more when you are free

`schedule(dynamic, 1)` does not decide anything in advance. Each thread takes one iteration, and when it finishes, it takes the next one that nobody has taken yet. A thread that got a cheap iteration simply comes back sooner and takes more.

Here is a small example. There are 8 iterations: iterations 0 and 1 cost 3 time units each, and the other six cost 1 unit each. There are 4 threads.

With the default equal blocks, thread 0 gets iterations 0 and 1, so it works for 3 + 3 = 6 units, while every other thread finishes after 2. The loop takes 6 units.

With `schedule(dynamic, 1)`:

| Time | Thread 0 | Thread 1 | Thread 2 | Thread 3 |
| --- | --- | --- | --- | --- |
| 0 | takes 0 (3 units) | takes 1 (3 units) | takes 2 | takes 3 |
| 1 | still on 0 | still on 1 | takes 4 | takes 5 |
| 2 | still on 0 | still on 1 | takes 6 | takes 7 |
| 3 | done | done | done | done |

The loop takes 3 units, half as long. Threads 2 and 3 picked up the cheap iterations while 0 and 1 were busy.

:::definition id=def-schedule title="Static and dynamic schedules" source="Lecture 7 - OpenMP.pdf"
A **static schedule** decides before the loop starts which thread runs each iteration, by dealing chunks of iterations in turn. A **dynamic schedule** lets each thread take the next free chunk whenever it finishes one, so threads with cheap iterations take more of them.
:::

## The price of `dynamic`

`dynamic` is not free. Every time a thread takes a chunk, the threads must agree on who took it, and that costs time. With chunk size 1, this happens after every single iteration. If each iteration is tiny, that cost can be larger than the work itself.

A bigger chunk, like `schedule(dynamic, 64)`, takes fewer turns, so it costs less, but it balances less finely. Choose it by measuring. Also, `dynamic` is not magic: it cannot see the future. It hands out work greedily, and an expensive iteration taken last can still leave the others waiting.

In one measurement with 24 tasks, 18 cheap and 6 expensive, on 4 threads, the default schedule took 57.6 ms and `schedule(dynamic, 1)` took 18.2 ms. On another computer the numbers will differ, which is why you measure.

:::check id=chk-pick-schedule
A loop has 1,000,000 iterations, and each one does the same tiny amount of work: one multiply and one add. Which schedule is the best first choice?

- [x] The default or `schedule(static)`, because the work is even and static costs nothing to run
- [ ] `schedule(dynamic, 1)`, because dynamic always balances better
- [ ] `schedule(static, 1)`, so that neighboring iterations run on different threads

When every iteration costs the same, equal blocks are already balanced. `dynamic, 1` would make the threads agree a million times on tiny pieces of work. `static, 1` also puts neighboring elements on different threads, which can cause false sharing when they write nearby memory.
:::

## A short guide

| The loop | Start with |
| --- | --- |
| Every iteration costs about the same | the default, or `schedule(static)` |
| The cost grows or shrinks in a known pattern | `schedule(static, small chunk)` |
| The cost is uneven and hard to predict | `schedule(dynamic, chunk)`, then measure a few chunk sizes |

## What comes next

Reductions and schedules cover loops where threads do not need to touch shared data in the middle. When they must, for example to mark a node of a graph as visited, they need tools that let only one thread at a time change a value. The next lesson covers OpenMP's three: `critical`, `atomic`, and locks.
