---
id: openmp-barriers-and-nowait
title: "Waiting only when you must: barriers and nowait"
sources:
  - "ps9.pdf"
  - "Lecture 7 - OpenMP.pdf"
---

The last lesson made threads take turns on one piece of shared data. This lesson is about a different kind of waiting: waiting for a whole step to finish. You will see the waits OpenMP already adds for you, how to remove one with `nowait` when nothing depends on it, and how to tell which kind of protection a problem needs at all.

## Four kinds of dependence

Before you pick a tool, ask what actually depends on what. A kitchen is a good picture. Two cooks who need the one knife must take turns. Two cooks who each add a pinch of salt to the same pot only need that one quick action not to clash. The dessert cannot start until the oven is free. And cooks who each chop their own pile of onions need nothing at all until the piles are put together.

The same four cases appear in parallel code:

| What depends on what | Example | Starting point |
| --- | --- | --- |
| Several steps on shared data must happen together | Change two counters so no thread ever sees only one changed | `critical` or a lock |
| One simple update of one variable | `count++` from many threads | `atomic` |
| A second step reads what a first step wrote | Phase 2 reads every result of phase 1 | a barrier |
| Each thread can collect its own part | A sum or a count | `reduction`, or private copies merged at the end |

Protect only what really depends on something else. Every extra wait makes threads stand still.

## The waits you get for free

You already met the barrier: a line, `#pragma omp barrier`, where every thread of the team waits until all of them have arrived. Often you do not need to write it, because OpenMP puts one in for you. Such a hidden wait is called an **implicit barrier**. There is one:

- at the end of every `#pragma omp parallel` region,
- at the end of every `#pragma omp for` loop inside a region,
- at the end of every `#pragma omp single` block.

Here is a region with two steps. The loop fills an array, and then one thread reads all of it:

```c
#pragma omp parallel
{
    #pragma omp for
    for (int i = 0; i < n; i++)
        a[i] = f(i);              /* step 1: the threads split the loop */

    #pragma omp single
    consume_all(a, n);            /* step 2: one thread reads all of a */
}
```

1. The threads share the iterations of the loop, so each one fills part of `a`.
2. A fast thread finishes its part early. It then waits at the implicit barrier at the end of the `for`.
3. Only when every thread has finished its part does any thread go on. So when one thread runs `consume_all`, all of `a` is filled.

Adding `#pragma omp barrier` after the loop would be correct, but useless: the loop already ends with one.

:::check id=chk-implicit-barrier
Inside one `#pragma omp parallel` region, a `#pragma omp for` loop sets `a[i] = i * i` for every `i` from 0 to 999. Right after the loop, a `#pragma omp single` block prints the sum of all of `a`. Is an extra `#pragma omp barrier` needed between them?

- [ ] Yes, because a fast thread could run the `single` block before the others finish
- [x] No, because the `for` loop ends with an implicit barrier that every thread waits at
- [ ] No, because `single` always waits for the whole loop to start over

No thread leaves a `#pragma omp for` loop until every thread has finished its share of the iterations, unless `nowait` is written. So the `single` block always sees all 1000 values.
:::

## `nowait`: skip a wait nobody needs

A barrier costs time. Fast threads stand still until the slowest one arrives. When the next step does not read anything the loop wrote, that wait buys nothing. Writing `nowait` on a `for` removes its implicit barrier:

```c
#pragma omp parallel
{
    #pragma omp for nowait
    for (int i = 0; i < n; i++)
        a[i] = f(i);              /* writes only a */

    #pragma omp for
    for (int i = 0; i < n; i++)
        b[i] = g(i);              /* writes only b, never reads a */
}
```

The second loop never touches `a`, so a thread that finishes its part of the first loop can start on the second loop at once. The region still ends with its own barrier, so after the region both arrays are complete.

## When `nowait` is wrong

Now change one thing: the second step reads `a`.

```c
#pragma omp parallel
{
    #pragma omp for nowait
    for (int i = 0; i < n; i++)
        a[i] = f(i);

    #pragma omp single
    consume_all(a, n);            /* reads every element of a */
}
```

Without the barrier, the first thread to finish its part of the loop may start `consume_all` while other threads are still writing `a`. It may read elements that are not written yet. That is a data race, and the result can change from run to run.

If you want `nowait` here for some reason, you must put the wait back yourself, with `#pragma omp barrier` right after the loop. In this case it is simpler to leave out `nowait`.

The rule: before removing a wait, check that no later step reads what the earlier step writes, and that no later step writes what the earlier step still reads.

:::check id=chk-nowait-safe
Inside one parallel region, loop 1 runs `#pragma omp for nowait` and sets `x[i] = 2 * i`. Loop 2 comes right after it. In which version of loop 2 is the `nowait` on loop 1 safe?

- [x] Loop 2 is `#pragma omp for` and sets `y[i] = i + 1`, where `y` is a different array
- [ ] Loop 2 is `#pragma omp for` and sets `y[i] = x[i] + 1`
- [ ] Loop 2 is `#pragma omp single` and prints `x[0] + x[n - 1]`

`nowait` lets a thread start loop 2 while others are still in loop 1. That is only safe when loop 2 does not read `x`. The other two versions read `x` and could see values that are not written yet.
:::

## A barrier is not a join

With Pthreads you waited for threads by joining them, and a joined thread is gone. A barrier is different: every thread waits there, and then all of them **carry on** in the same region. That is why a team can run many steps, one after the other, with barriers between them, without starting new threads for each step. Starting threads costs time, so one team with barriers is usually cheaper than a new team for every step.

## What comes next

Every loop so far had a counter OpenMP could split before the work started. The graph search in the last lesson did not: it found new work as it went. The next lesson shows how OpenMP handles that kind of work with tasks, starting from a simpler case: a linked list.
