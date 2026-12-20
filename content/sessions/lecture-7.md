---
id: lecture-7
lecture: lecture-7
title: "Lecture 7 practice: OpenMP"
---

:::learn title="How this practice works"
This practice goes over the main ideas of the lecture with new examples: quick questions on parallel regions, shared and private variables, splitting loops, reductions, schedules, protecting shared data, waiting between steps, measuring what that protection costs, and tasks, and five coding exercises that run on real OpenMP threads.

In an exercise, the panel on the left says what the function must do, and you write it on the right. **Run** shows what your code prints, and **Submit** checks it against small tests. If you are stuck, open **Hints** one at a time, or use the **Reread** link to open the step's lesson.

The tests check that your answer is correct, not that it is fast. When your code uses OpenMP, the site compiles it with `-fopenmp` for you. To compile OpenMP code on your own computer, add `-fopenmp` to the `gcc` command.

Your code is built by godbolt.org, a free website that runs the C compiler, so your code is sent there when you press **Run** or **Submit**.
:::

:::check id=q-omp-region-lines lesson=openmp-parallel-regions
A program runs `#pragma omp parallel num_threads(5)` on a block that prints `start`, then has `#pragma omp single` before a statement that prints `once`, then prints `end`. How many lines does it print in total?

- [ ] 3
- [x] 11
- [ ] 15

Every one of the 5 threads prints `start` and `end`, which is 10 lines. Only one thread runs the statement under `single`, so `once` adds 1 line.
:::

:::check id=q-omp-barrier-order lesson=openmp-parallel-regions
In a team of 3 threads, each thread prints `A` and its ID, then reaches `#pragma omp barrier`, then prints `B` and its ID. Which output is impossible?

- [ ] A0 A2 A1 B1 B0 B2
- [x] A1 A0 B0 A2 B1 B2
- [ ] A2 A1 A0 B2 B0 B1

No thread passes the barrier until all three have printed their `A` line. In the impossible output, thread 0 prints `B0` before thread 2 has printed `A2`.
:::

:::check id=q-omp-firstprivate-out lesson=openmp-shared-and-private
An `int limit = 7;` is followed by `#pragma omp parallel num_threads(3) firstprivate(limit)` on a block that runs `limit = limit * 2;`. What is `limit` after the region, and what did each thread's copy hold at the end of the region?

- [ ] 56 after, and 14, 28, and 56 in the three copies
- [ ] 14 after, and 14 in each copy
- [x] 7 after, and 14 in each copy

Each copy starts at 7 and doubles to 14. `firstprivate` copies the value in but never copies it back, so the original `limit` is still 7.
:::

:::check id=q-omp-dependency lesson=openmp-parallel-loops
Which loop gives a wrong answer when `#pragma omp parallel for` is added before it? `a` and `b` are different arrays of length `n`.

- [ ] `for (int i = 0; i < n; i++) b[i] = a[i] * a[i];`
- [ ] `for (int i = 0; i < n; i++) b[n - 1 - i] = a[i];`
- [x] `for (int i = 2; i < n; i++) a[i] = a[i - 1] + a[i - 2];`

The third loop needs the new `a[i - 1]` and `a[i - 2]`, which other iterations write, so splitting it breaks the order. The first two loops only read `a` and write each element of `b` once.
:::

:::exercise ref=ex-omp-times-table lesson=openmp-parallel-loops
:::

:::check id=q-omp-reduction-max lesson=openmp-reduction
`int best = 100;` is followed by `#pragma omp parallel for reduction(max:best)` over a loop that sets `best` to the larger of `best` and `a[i]`, where every element of `a` is between 0 and 50. What is `best` after the loop?

- [ ] 50, the largest element of `a`
- [x] 100, because the original value of `best` is combined with the copies
- [ ] The smallest value an `int` can hold, because each copy starts there

Each private copy starts at the smallest `int` and ends at the largest element its thread saw, at most 50. At the end the copies are combined with the original `best`, and 100 is larger than all of them.
:::

:::exercise ref=ex-omp-reading-stats lesson=openmp-reduction
:::

:::check id=q-omp-static-chunk lesson=openmp-scheduling
A loop of 10 iterations, numbered 0 to 9, runs with `schedule(static, 3)` on 2 threads. Which iterations does thread 1 run?

- [ ] 5 to 9
- [x] 3, 4, 5, and 9
- [ ] 1, 3, 5, 7, and 9

Chunks of 3 are dealt in turn: thread 0 gets 0 to 2, thread 1 gets 3 to 5, thread 0 gets 6 to 8, and the last chunk, which holds only 9, goes to thread 1.
:::

:::check id=q-omp-dynamic-when lesson=openmp-scheduling
Each iteration of a loop opens a different file and counts the lines in it. The files range from a few bytes to many megabytes. Which schedule is the better first choice?

- [ ] The default, because it costs nothing to run
- [x] `schedule(dynamic, chunk)`, because the cost of each iteration is uneven and not known in advance
- [ ] `schedule(static, 1)`, because it always balances perfectly

With uneven, unpredictable costs, any fixed deal can give one thread several huge files. With `dynamic`, a thread that finishes a small file takes the next one, so the threads stay busy.
:::

:::exercise ref=ex-omp-count-primes lesson=openmp-scheduling
:::

:::check id=q-omp-atomic-or-critical lesson=openmp-synchronization
Inside a parallel loop, threads must update two shared counters together: `pairs++` and `total += size`, and no thread may ever see one changed without the other. Which tool fits?

- [ ] Two `#pragma omp atomic` lines, one for each update
- [x] One `#pragma omp critical` block around both updates
- [ ] Nothing, because each update alone is a single statement

Each `atomic` protects one update on its own, so another thread could run between the two. A `critical` block lets one thread at a time run both statements together.
:::

:::check id=q-omp-test-lock lesson=openmp-synchronization
A thread wants to work on item `u` only if no other thread is already working on it, and otherwise skip it at once. Which call fits?

- [ ] `omp_set_lock(&locks[u])`, because it waits until the item is free
- [x] `omp_test_lock(&locks[u])`, because it returns at once and says whether the lock was taken
- [ ] `omp_unset_lock(&locks[u])`, because it frees the item for this thread

`omp_set_lock` would wait for the other thread, which is wasted time when the item is already handled. `omp_test_lock` tries without waiting, so a failed attempt tells the thread to move on.
:::

:::check id=q-omp-capture-ticket lesson=openmp-synchronization
Three threads share `int next = 5;`. Each runs `#pragma omp atomic capture` on `{ mine = next; next += 2; }`, where `mine` is its own private `int`. Which set of values can the three copies of `mine` hold when they are done?

- [ ] 5, 5, and 5, because the three threads may read `next` at the same moment
- [x] 5, 7, and 9, in some order across the threads
- [ ] 7, 9, and 11, because each thread adds 2 before it reads

Reading `next` and adding 2 happen in one atomic step, so the threads go one after another. The first reads 5 and leaves 7, the second reads 7 and leaves 9, the third reads 9. Which thread gets which value changes from run to run.
:::

:::exercise ref=ex-omp-keep-large lesson=openmp-synchronization
:::

:::check id=q-omp-nowait-reads lesson=openmp-barriers-and-nowait
Inside one parallel region, a `#pragma omp for nowait` loop sets `price[i] = cost[i] * 2`. Right after it, a `#pragma omp for` loop sets `total[i] = price[i] + tax[i]`. All four are different arrays. What can go wrong?

- [ ] Nothing, because both loops split the iterations the same way
- [x] A thread can start the second loop while other threads are still writing `price`, so it may read values that are not set yet
- [ ] The program does not compile, because two `for` loops cannot share one region

`nowait` removes the wait at the end of the first loop. The second loop reads `price`, so it depends on the first loop being complete. Leaving out `nowait` restores the wait.
:::

:::check id=q-omp-hot-bin lesson=openmp-histogram
Four threads count one million values into 4 bins, with one lock per bin. On evenly spread values the loop takes 89 ms. Then 95% of the values fall into bin 0. What is most likely to happen?

- [ ] It gets faster, because one bin is easier to count
- [x] It gets slower, because almost every update now waits for the same lock
- [ ] It stays the same, because the number of locks did not change

One lock per bin only helps when threads work on different bins. With most values in bin 0, the threads queue for that one lock, as if there were a single lock.
:::

:::check id=q-omp-task-capture lesson=openmp-tasks
One thread walks a linked list with `for (Node *p = head; p; p = p->next)` and creates a task for each node. Which clause on the task makes each task work on the node it was created for?

- [x] `firstprivate(p)`
- [ ] `shared(p)`
- [ ] `private(p)`

A task may run long after it was created. `firstprivate(p)` copies the value of `p` at creation time into the task. `shared(p)` lets the task see the walking thread's `p`, which has moved on, and `private(p)` gives the task a `p` with no value at all.
:::

:::exercise ref=ex-omp-word-lengths lesson=openmp-tasks
:::

:::check id=q-omp-spin-forever lesson=pipelined-bubble-sort
One thread spins with `while (flag == 0) ;` on a plain shared `int flag`, waiting for another thread to set it to 1. Which change makes sure it sees the new value?

- [ ] Add `#pragma omp barrier` inside the loop
- [x] Read `flag` with `#pragma omp atomic read` into a local variable on every round, and set it with `#pragma omp atomic write`
- [ ] Put the loop in a `#pragma omp single` block

A plain read in an empty loop may be done once and kept in a register, because a value another thread changes at the same time is a data race. An atomic read must go to memory on every round. A barrier inside the loop would make the waiting thread wait for the whole team, which never comes.
:::
