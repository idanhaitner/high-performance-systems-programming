---
id: openmp-synchronization
title: "One thread at a time: critical, atomic, and locks"
sources:
  - "Lecture 7 - OpenMP.pdf"
  - "ps9.pdf"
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

The same idea hands out **tickets**, numbers that no two threads may share, like the numbered slips at a bakery counter:

```c
int next = 0;                 /* the next free number, shared */
#pragma omp parallel num_threads(4)
{
    int ticket;               /* private: this thread's number */
    #pragma omp atomic capture
    { ticket = next; next++; }
    printf("thread %d got ticket %d\n", omp_get_thread_num(), ticket);
}
```

1. Each thread reads `next` into its own `ticket` and adds 1 to `next`, in one atomic step.
2. So the four threads get the tickets 0, 1, 2, and 3, each exactly once. Which thread gets which number changes from run to run.
3. Without `capture`, two threads could both read 0 before either adds 1, and both would hold ticket 0.

`atomic read` and `atomic write` exist for a simpler reason. A plain read of a variable that another thread is changing at the same moment is a data race, even if it looks harmless. `#pragma omp atomic read` before `snapshot = counter;` reads it safely, and `#pragma omp atomic write` before `counter = 0;` writes it safely.

## Keep the protected part small

Only the shared update needs protection. Work that each thread can do on its own should stay outside, where all the threads can do it at the same time. Compare two loops that add up the results of an expensive `compute(i)`:

```c
/* A: everything inside critical */
#pragma omp parallel for
for (int i = 0; i < n; i++) {
    #pragma omp critical
    {
        int v = compute(i);
        sum += v;
    }
}

/* B: only the update is protected */
#pragma omp parallel for
for (int i = 0; i < n; i++) {
    int v = compute(i);      /* in parallel */
    #pragma omp atomic update
    sum += v;                /* one thread at a time */
}
```

Both give the right sum. But in A, the threads take turns for `compute` as well, so the loop runs no faster than on one thread. In B, every thread computes at the same time, and only the short add waits. Here `v` is declared inside the loop, so each thread has its own.

:::check id=chk-shrink-critical
In a parallel loop, each iteration runs `int v = score(i);`, which takes 1 millisecond, and then `best_total += v;`. Both lines sit inside one `#pragma omp critical` block. With 4 threads and 400 iterations, about how long does the loop take, and what is the fix?

- [ ] About 100 ms, because the 4 threads share the 400 iterations
- [x] About 400 ms, because the threads take turns for `score` too; moving `score` out of the block and protecting only the add brings it near 100 ms
- [ ] About 400 ms, and nothing helps, because the sum must be protected

Inside `critical`, only one thread at a time runs `score`, so the 400 calls run one after another. Moved outside, the 4 threads run them at the same time, and only the very short add waits its turn.
:::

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

As with a mutex, every thread that takes a lock must release it.

### One lock or many

A **histogram** counts how many values fall into each group, called a **bin**. Say the values are 0 to 3, so there are 4 bins, and many threads count at once. One lock for the whole histogram works, but then a thread adding to bin 0 waits for a thread adding to bin 3, although they touch different counters. An array of locks, one per bin, lets those two go ahead together:

```c
omp_lock_t locks[4];
for (int b = 0; b < 4; b++) omp_init_lock(&locks[b]);

#pragma omp parallel for
for (int i = 0; i < n; i++) {
    int b = data[i];             /* which bin this value goes to */
    omp_set_lock(&locks[b]);     /* wait only for threads on the same bin */
    hist[b]++;
    omp_unset_lock(&locks[b]);
}

for (int b = 0; b < 4; b++) omp_destroy_lock(&locks[b]);
```

More locks means fewer threads blocking each other. It does not promise a faster program: if almost every value falls into the same bin, the threads still queue for that one lock. A later lesson measures this.

### Two locks in the wrong order: deadlock

Sometimes one operation must change two things together, so a thread needs two locks at once. Here two threads each need locks `A` and `B`, but take them in opposite orders:

```c
/* thread 0 */                 /* thread 1 */
omp_set_lock(&A);              omp_set_lock(&B);
omp_set_lock(&B);              omp_set_lock(&A);
/* work */                     /* work */
omp_unset_lock(&B);            omp_unset_lock(&A);
omp_unset_lock(&A);            omp_unset_lock(&B);
```

1. Thread 0 takes `A`. At the same moment, thread 1 takes `B`.
2. Thread 0 now waits for `B`, which thread 1 holds.
3. Thread 1 now waits for `A`, which thread 0 holds.
4. Each waits for the other forever. This is a **deadlock**, the same trap you met with Pthreads mutexes.

The fix is a rule every thread follows: always take the locks in the same order, for example `A` before `B`. Then whoever gets `A` first also gets `B`, and the other thread waits at `A` until both are free.

:::check id=chk-omp-lock-order
Thread 0 runs `omp_set_lock(&in); omp_set_lock(&out);`, and thread 1 runs `omp_set_lock(&out); omp_set_lock(&in);`. Both then release the two locks. Sometimes the program stops forever. Which change fixes it?

- [ ] Make thread 1 call `omp_test_lock(&in)` instead of `omp_set_lock(&in)` and carry on either way
- [x] Make both threads take `in` first and `out` second
- [ ] Add one more lock that neither thread uses

The program hangs when each thread holds one lock and waits for the other's. If both take `in` first, the thread that gets `in` can always get `out` too, so no circle of waiting can form. Carrying on without the lock would let both threads change the protected data at once.
:::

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

Every tool here makes threads take turns on one piece of shared data. Another kind of waiting is for a whole step to finish, as when one loop must end before the next loop reads its results. The next lesson shows where OpenMP already waits for you at the end of a step, and how to skip that wait when it is not needed.
