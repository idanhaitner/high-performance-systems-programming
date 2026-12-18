---
id: openmp-synchronization
title: "One thread at a time: critical, atomic, and locks"
sources:
  - "Lecture 7 - OpenMP.pdf"
---

The lessons so far avoided writing shared data in the middle of the work: each thread kept its own copy and combined it once at the end. Some problems cannot be split that cleanly. When two threads must update the same value while they work, you need a way to let only one of them in at a time. In Lecture 5 the tool for that was the mutex. OpenMP offers three tools, from easiest to most flexible: `critical`, `atomic`, and locks. This lesson shows each one, what it costs, and how to pick.

## `critical`: one thread at a time in a block

`#pragma omp critical` lets only one thread at a time run the statement or block that follows it. A thread that arrives while another is inside waits at the door. This is a **critical section**, just like the code between `pthread_mutex_lock` and `pthread_mutex_unlock`, but OpenMP creates and handles the lock for you.

```c
int res = 0;
#pragma omp parallel num_threads(4)
{
    int my_res = work(omp_get_thread_num());   /* runs in parallel */
    #pragma omp critical
    res += my_res;                             /* one thread at a time */
}
```

`work` runs on all 4 threads at once. Only the `+=` waits its turn, so no update is lost.

### Unnamed critical sections share one lock

This loop updates two different counters:

```c
#pragma omp parallel for
for (int i = 0; i < n; i++) {
    if (i % 2 == 0) {
        #pragma omp critical
        x++;
    } else {
        #pragma omp critical
        y++;
    }
}
```

It is correct, but slower than it needs to be. All `critical` sections without a name share **one** lock for the whole program. While one thread is inside `x++`, no thread can enter `y++` either, even though `x` and `y` are different variables. Making threads wait when they did not need to is called **over-synchronization**.

The fix is to give each section a name. Sections with different names have different locks:

```c
#pragma omp critical(update_x)
x++;
/* ... */
#pragma omp critical(update_y)
y++;
```

:::check id=chk-critical-names
A loop has two unnamed `#pragma omp critical` sections. One adds to `int apples`, and the other adds to `int pears`. While thread A is inside the `apples` section, can thread B enter the `pears` section?

- [ ] Yes, because the two sections protect different variables
- [x] No, because all unnamed critical sections share one lock
- [ ] Yes, but only if the two threads run on different cores

OpenMP does not look at which variables a section touches. Every unnamed section uses the same lock, so B waits. Writing `critical(apples)` and `critical(pears)` gives them separate locks.
:::

## `atomic`: one update, done by the hardware

When the protected code is a single simple update, like `x++` or `x += value`, `#pragma omp atomic` is usually faster than `critical`. It turns the update into one atomic machine instruction, like the `lock`-prefixed add you met in Lecture 6, instead of taking and releasing a lock.

```c
int x = 0;
#pragma omp parallel num_threads(4)
{
    #pragma omp atomic
    x += do_some_work(omp_get_thread_num());
}
```

Only the update of `x` is atomic. The call `do_some_work(...)` on the right side is computed first, by each thread in parallel, and then each thread adds its result atomically. With 4 threads that return 0, 1, 2, and 3, `x` ends at 6.

The statement under `atomic` must have one of a few simple forms, such as `x++`, `x--`, `x += expr`, or `x = x * expr`, using one of the operators `+ - * / & ^ | << >>`. A longer block, a function call that changes `x`, or two variables at once need `critical` instead.

`atomic` has a few more forms:

| Form | What it does atomically |
| --- | --- |
| `#pragma omp atomic` (or `atomic update`) | one update such as `x += 5` |
| `#pragma omp atomic read` | reads a shared value: `v = x;` |
| `#pragma omp atomic write` | writes a shared value: `x = expr;` |
| `#pragma omp atomic capture` | updates `x` and keeps a copy of its old or new value, in one step |
| `#pragma omp atomic compare capture` | "if `x` equals this, change it" and keeps the old value, in one step |

`capture` is what you need to **claim** something. For example, `{ old = flag; flag = 1; }` under `atomic capture` sets the flag and tells this thread what it was before. If `old` was 0, this thread is the one that claimed it. Two threads can never both see 0.

:::check id=chk-atomic-scope
Four threads each run `#pragma omp atomic` followed by `total += slow_score(id);`, where `slow_score` takes one second and `id` is the thread's number. About how long does the region take?

- [ ] About 4 seconds, because `atomic` makes the threads take turns for the whole statement
- [x] About 1 second, because only the final addition is atomic and the four calls run in parallel
- [ ] It does not compile, because `atomic` cannot contain a function call

`atomic` protects only the update of `total`. The right side, `slow_score(id)`, is computed before the atomic add, by every thread at the same time. The four atomic adds take almost no time.
:::

## Locks: you hold the key

Sometimes neither tool fits: you want a separate lock for every element of an array, or you want to try a lock and do something else if it is taken. For that OpenMP has lock variables of type `omp_lock_t`, which work like Pthreads mutexes:

| Call | What it does |
| --- | --- |
| `omp_init_lock(&L)` | Prepares the lock, unlocked. Call it once before use. |
| `omp_set_lock(&L)` | Takes the lock. If another thread holds it, waits until it is free. |
| `omp_unset_lock(&L)` | Releases the lock. |
| `omp_test_lock(&L)` | Tries to take the lock **without waiting**. Returns nonzero if it got the lock, and 0 if the lock was taken. |
| `omp_destroy_lock(&L)` | Frees the lock when you no longer need it. |

As with a mutex, every thread that takes a lock must release it, and two threads that take two locks in different orders can deadlock.

## Comparing the three on one problem: visiting a graph

Here is a problem where the choice matters. **Depth-first search** (DFS) walks a graph: from a starting node it goes to a neighbor, then to that neighbor's neighbor, and so on, marking every node it reaches so it never visits one twice. Each node has a color: WHITE means not reached yet, GRAY means reached and being worked on, and BLACK means finished.

A parallel version lets different threads explore different branches at the same time. Each time a thread finds a WHITE neighbor, it colors it GRAY and starts a new piece of work, called a **task**, to explore it. The lesson on tasks explains how tasks work. Here the question is only this: two threads may reach the same WHITE node at the same moment, and exactly one of them must claim it.

**With `critical`.** Put the check and the coloring in a critical section:

```c
for each neighbor u of v:
    #pragma omp critical
    if (color[u] == WHITE) {
        color[u] = GRAY;
        start a task that explores u
    }
```

It is correct, but too strong. Every thread checking any node waits for every other thread checking any other node, because there is only one lock. Two threads looking at different nodes have no reason to wait for each other.

**With one lock per node.** Make an array `omp_lock_t locks[n]`, and take only the lock of the node you are checking:

```c
omp_set_lock(&locks[u]);
if (color[u] == WHITE) {
    color[u] = GRAY;
    start a task that explores u
}
omp_unset_lock(&locks[u]);
```

Now threads only wait when they check the **same** node. That is much better. But think about what waiting means here: if the lock of `u` is taken, some other thread is already dealing with `u`. There is nothing left for this thread to do with `u`, so waiting is wasted time.

**With `omp_test_lock`: learn from failure.** Try the lock, and if it is taken, move on:

```c
if (omp_test_lock(&locks[u])) {
    if (color[u] == WHITE) {
        color[u] = GRAY;
        start a task that explores u
    }
    omp_unset_lock(&locks[u]);
}
/* if omp_test_lock returned 0, another thread holds u's lock
   and is already checking u, so this thread skips u */
```

**With `atomic compare capture`: no lock at all.** One atomic step can do "if `u` is WHITE, make it GRAY, and tell me what it was":

```c
int old;
#pragma omp atomic compare capture
{ old = color[u]; if (color[u] == WHITE) { color[u] = GRAY; } }
if (old == WHITE)
    start a task that explores u   /* only one thread ever sees WHITE */
```

Exactly one thread sees `old == WHITE`, so exactly one task is started per node, and no thread ever waits. This form of `atomic` needs a recent compiler: GCC 12 or later.

:::check id=chk-claim-node
Two threads find the same WHITE node at the same moment. Both run `#pragma omp atomic compare capture` on `{ old = color[u]; if (color[u] == WHITE) { color[u] = GRAY; } }` with their own private `old`. What do the two threads see?

- [ ] Both see `old == WHITE`, because they read at the same moment
- [x] Exactly one sees `old == WHITE`, and the other sees `old == GRAY`
- [ ] Neither sees `old == WHITE`, because each blocks the other

The whole read, compare, and write is one atomic step, so the two steps happen one after the other. The first finds WHITE and changes it to GRAY. The second then finds GRAY and changes nothing.
:::

## Waiting by sleeping or by spinning

Locks and atomics also differ in **how** a thread waits:

- A thread waiting for a lock may be put to sleep by the operating system until the lock is free. Sleeping uses no processor time, but going to sleep and waking up again is slow.
- A loop that retries an atomic until it succeeds **busy-waits**, also called spinning: the thread keeps running and checking. It reacts very fast, but it burns a core while it waits.

Short waits favor spinning. Long or unpredictable waits favor locks.

## Rules for synchronizing well

1. Do not compute what you do not need. Skip work that another thread is already doing.
2. A failed attempt is information. If an atomic or `omp_test_lock` fails, someone else has the item: move on instead of waiting.
3. Synchronize only the threads that depend on each other. If a thread only needs one other thread's result, wait for that thread, not for the whole team.
4. Keep cache lines in mind. Spread the variables that different threads write onto different cache lines to avoid false sharing.
5. Think twice before involving the operating system. Its tools, like locks that sleep, are slower than atomics for short waits.

## What comes next

The graph example started a new piece of work for each node, with no loop counter to split. The next lesson shows how OpenMP does that with tasks, starting from a simpler case: a linked list.
