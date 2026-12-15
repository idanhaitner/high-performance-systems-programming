---
id: openmp-parallel-regions
title: "OpenMP: one line that starts a team of threads"
sources:
  - "Lecture 7 - OpenMP.pdf"
  - "ps8.pdf"
---

In Lecture 5 you started threads by hand with Pthreads. You wrote a thread function, packed its input into a structure, called `pthread_create` for every thread, and then `pthread_join` for every thread. This lecture shows a shorter way to get the same threads. You mark a block of code, and the compiler writes the thread code for you.

## Threads without the bookkeeping

**OpenMP** is a set of instructions for the compiler, plus a small library, that turns ordinary C into code that runs on several threads. It works on machines where all the threads share one memory, like the cores of one processor. That is the same setting as Pthreads.

You talk to OpenMP with lines that start with `#pragma omp`. A `#pragma` is a note to the compiler: "if you understand this, do it". A compiler that does not know OpenMP simply skips these lines, and the program runs on one thread as before.

:::definition id=def-openmp title="OpenMP" source="Lecture 7 - OpenMP.pdf"
**OpenMP** is a standard way to write parallel C, C++, and Fortran with compiler **directives**: lines like `#pragma omp parallel` that tell the compiler which code to run on several threads. A small library, `omp.h`, adds functions such as `omp_get_thread_num()`.
:::

Why should you care? The same speedup you got with Pthreads often takes one or two lines with OpenMP, and the code still reads like the one-thread version.

## Hello from every thread

Start from a plain program:

```c
#include <stdio.h>

int main(void) {
    printf("hello ");
    printf("world\n");
    return 0;
}
```

Now add one line and one pair of braces:

```c
#include <omp.h>
#include <stdio.h>

int main(void) {
    #pragma omp parallel
    {
        printf("hello ");
        printf("world\n");
    }
    return 0;
}
```

Compile it with the option `-fopenmp`. Without it, GCC ignores the `#pragma omp` line, and `-Wall` prints a warning that it was ignored.

```bash
gcc -std=c17 -Wall -fopenmp hello.c -o hello
./hello
```

On a computer with 4 cores, one run printed:

```text
hello hello world
world
hello world
hello world
```

Here is what happened, line by line:

1. `#pragma omp parallel` tells the compiler to run the next block on a **team** of threads.
2. Every thread in the team runs the whole block: one `hello` and one `world` each. With 4 threads that is 4 of each.
3. The threads run at the same time, so their output mixes. The order changes from run to run.

How many threads? Unless you say otherwise, OpenMP usually starts one thread per hardware thread the machine has. You can ask for a number with `omp_set_num_threads(4)` before the block, with the clause `#pragma omp parallel num_threads(4)`, or by setting the environment variable `OMP_NUM_THREADS=4` before you run the program.

:::check id=chk-hello-count
A program has `omp_set_num_threads(3);` and then a `#pragma omp parallel` block with two statements in it: `printf("A");` and `printf("B");`. How many characters does it print in total?

- [ ] 2, because the block runs once and the threads share it
- [x] 6, because each of the 3 threads runs both statements
- [ ] 3, because each thread runs one of the statements

`#pragma omp parallel` alone does not split anything. Every thread in the team runs the whole block, so 3 threads print `A` and `B` each.
:::

## Fork and join

The block after `#pragma omp parallel` is called a **parallel region**. A program with OpenMP moves between two kinds of parts:

- **Serial parts**: one thread, the **main thread** (also called the master or initial thread), runs the code.
- **Parallel regions**: the main thread **forks**, which means it starts a team of threads. Every thread in the team runs the region.

At the end of a region, every thread waits until the whole team has finished. Then the team **joins**: the extra threads stop, and only the main thread goes on. This pattern is called **fork-join**.

![The fork-join model. One main thread runs a serial part, forks into a team of four threads for a parallel region, joins back into one thread for the next serial part, and forks again for the next region.](../assets/figures/fork-join.svg)

The waiting at the end means the code after a parallel region can trust that the whole region is done. It is the same guarantee you got in Lecture 5 by calling `pthread_join` on every thread.

:::definition id=def-parallel-region title="Parallel region" source="Lecture 7 - OpenMP.pdf"
A **parallel region** is the block that follows `#pragma omp parallel`. A team of threads runs it, each thread running all of it, and the team waits for every member at its end before the main thread continues.
:::

The block must be a **structured block**: one way in at the top, and one way out at the bottom. You may not jump out of it with `return`, `break`, or `goto`. Calling `exit()` inside it is allowed, because that ends the whole program.

## Which thread am I?

Every thread in a team has a number, its **thread ID**: 0, 1, 2, and so on. The main thread is always number 0. Two library functions tell a thread where it stands:

| Call | Returns |
| --- | --- |
| `omp_get_thread_num()` | This thread's ID, from 0 to the team size minus 1 |
| `omp_get_num_threads()` | How many threads are in the current team. Outside a parallel region it returns 1. |
| `omp_get_wtime()` | The time in seconds, for measuring how long code takes |

A thread can use its ID to pick its share of the work, just as in Lecture 5 you handed each Pthread its own range:

```c
int a[4] = {0, 10, 20, 30};

omp_set_num_threads(4);
#pragma omp parallel
{
    int id = omp_get_thread_num();
    printf("thread %d sees a[%d] = %d\n", id, id, a[id]);
}
printf("done\n");
```

1. `id` is declared **inside** the region, so each thread gets its own `id`. One thread's `id` is 0, another's is 3.
2. Each thread prints one line. The four lines can come out in any order.
3. `done` always prints last, because the team waits for every thread at the end of the region.

:::check id=chk-num-threads-outside
A program calls `omp_set_num_threads(8);` and then, **before** any `#pragma omp parallel`, prints the value of `omp_get_num_threads()`. What does it print?

- [ ] 8, because that is the number that was set
- [x] 1, because outside a parallel region only the main thread is running
- [ ] 0, because no team exists yet

`omp_set_num_threads` only sets the size of the next team. `omp_get_num_threads()` reports the size of the team that is running now, and outside a region that is just the main thread.
:::

## Waiting for each other: `barrier`

Sometimes all threads must finish one step before any of them starts the next. A **barrier** is a meeting point: each thread that reaches it waits until every thread in the team has reached it. You met barriers in Lecture 5 as `pthread_barrier_wait`. In OpenMP it is one line:

```c
#pragma omp parallel
{
    printf("Hi from %d\n", omp_get_thread_num());
    #pragma omp barrier
    printf("Bye from %d\n", omp_get_thread_num());
}
```

With 4 threads, the four `Hi` lines come out in some order, and then the four `Bye` lines in some order. No `Bye` can come before the last `Hi`, because every thread waits at the barrier until all four have printed `Hi`.

## Only one thread: `single`

Some work inside a region should happen once, not once per thread. `#pragma omp single` gives the next statement or block to just one thread of the team, usually the first to arrive. The other threads skip it and wait at the end of the `single` block until it is done.

```c
int team_size;
#pragma omp parallel
{
    #pragma omp single
    team_size = omp_get_num_threads();

    /* every thread can now read team_size */
}
```

Without `single`, all the threads would write `team_size` at the same time. They would all write the same number here, but it is still a data race, which C does not allow. The wait at the end of `single` also makes sure every thread sees the value before it reads it.

:::check id=chk-single-count
Four threads run this region: `#pragma omp parallel { printf("x"); #pragma omp single printf("y"); printf("z"); }`. How many of each letter are printed?

- [ ] 4 x, 4 y, 4 z
- [x] 4 x, 1 y, 4 z
- [ ] 1 x, 1 y, 1 z

Every thread runs the region, so `x` and `z` print 4 times each. Only one thread runs the statement under `single`, so `y` prints once.
:::

## What comes next

You can now start a team, tell the threads apart, and make them wait for each other. Every example so far kept each thread's data apart by declaring it inside the region. The next lesson makes the rule exact: which variables all the threads share, which ones each thread gets its own copy of, and how to choose.
