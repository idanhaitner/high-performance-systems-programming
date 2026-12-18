---
id: openmp-tasks
title: "Tasks: parallel work without a loop counter"
sources:
  - "ps8.pdf"
  - "Lecture 7 - OpenMP.pdf"
---

`parallel for` needs a loop whose iterations are known before it starts. Some work does not come in that shape: a linked list reveals its next node only when you read the current one, and a graph search finds new work as it goes. This lesson shows OpenMP's tool for that, the **task**, and the one mistake that almost everyone makes with it.

## A linked list is not an array

A **linked list** is a chain of nodes, usually created with `malloc`. Each node holds a value and a pointer `next` to the following node, and the last node's `next` is `NULL`:

```c
typedef struct Node {
    int value;
    int result;
    struct Node *next;
} Node;
```

Here is a loop that squares every value:

```c
Node *p = head;
while (p != NULL) {
    p->result = p->value * p->value;
    p = p->next;
}
```

Two things are true at once:

- **Walking** the list is serial. You cannot find node 5 without reading `next` in nodes 0 to 4. There is no index to split, so `parallel for` cannot help.
- **Processing** the nodes is independent. Squaring one node's value does not need any other node.

So one thread should walk the list, and hand each node to whichever thread is free.

## Tasks

A **task** is a piece of work packaged to run later, by any thread of the team. Creating a task does not create a thread. The team's threads take waiting tasks and run them, so a team of 4 threads can run thousands of tasks.

:::definition id=def-task title="Task" source="ps8.pdf"
A **task** is a block of code, together with the data it needs, that OpenMP puts in a queue to be run by any free thread of the team. `#pragma omp task` creates one, and `#pragma omp taskwait` waits until all the tasks this code created are done.
:::

The usual pattern has three parts:

```c
#pragma omp parallel              /* 1. start a team */
{
    #pragma omp single            /* 2. one thread creates the tasks */
    {
        #pragma omp task
        do_A();
        #pragma omp task
        do_B();
        #pragma omp taskwait      /* 3. wait for both tasks */
        puts("done");
    }
}
```

1. `parallel` starts the team of threads that will run the tasks.
2. `single` makes sure only one thread creates them. Without it, every thread would create its own `do_A` and `do_B`, and the work would run once per thread.
3. `taskwait` waits until the tasks created here have finished. It stands alone on its line, with no block after it.

While the one thread creates tasks, the other threads of the team are not idle: they wait at the end of the `single` block, and while they wait they take tasks and run them. `do_A` and `do_B` can run at the same time, in either order, on any threads.

## The list, with tasks: a first try

```c
#pragma omp parallel
{
    #pragma omp single
    {
        Node *p = head;
        while (p != NULL) {
            #pragma omp task shared(p)
            process(p);            /* squares p->value into p->result */
            p = p->next;
        }
        #pragma omp taskwait
    }
}
```

This has a bug. A task does not run when it is created. It runs **later**, whenever a thread is free. `shared(p)` means every task uses the one variable `p` of the walking thread. By the time a task starts, the walking thread may already have moved `p` to a later node, or to `NULL`. Some nodes are then processed twice, some never, and a task may even follow a `NULL` pointer.

:::check id=chk-task-shared-p
One thread walks a linked list and, for every node, creates `#pragma omp task shared(p)` running `process(p)`, and then moves `p = p->next`. What can go wrong?

- [ ] Nothing, because each task is created while `p` points to its node
- [x] A task may start after `p` has moved on, so it processes a later node, or `NULL`
- [ ] Two tasks may run at the same time, which is never allowed for tasks

What counts is the value of `p` when the task **runs**, not when it is created. With `shared(p)`, every task reads the walking thread's `p`, which keeps changing.
:::

## The fix: copy the pointer when the task is created

Each task must remember the node it was created for. `firstprivate(p)` does exactly that: it gives the task its own copy of `p`, holding the value `p` had at the moment the task was **created**.

```c
#pragma omp parallel
{
    #pragma omp single
    {
        Node *p = head;
        while (p != NULL) {
            #pragma omp task firstprivate(p)
            process(p);
            p = p->next;
        }
        #pragma omp taskwait
    }
}
```

For a list holding 2, 3, 4, and 5, the results are 4, 9, 16, and 25, each in its own node. The tasks may finish in any order, but each one works on the right node.

Copying the pointer does not copy the node it points to. All tasks still share the nodes themselves. That is fine here, because each task writes only its own node's `result`.

In fact, a variable declared inside the region, like this `p`, is `firstprivate` in a task by default, so leaving the clause out also works. Writing `firstprivate(p)` makes the intent clear to every reader.

:::check id=chk-task-private-p
In the list walk, someone replaces `shared(p)` with `private(p)` on the task, instead of `firstprivate(p)`. Does that fix the bug?

- [ ] Yes, because each task now has its own `p`
- [x] No, because a `private` copy starts with no value, so the task's `p` holds garbage
- [ ] Yes, but only when there are fewer nodes than threads

`private` gives each task a new, uninitialized `p`. The task needs a copy that **starts** with the address of its node, and that is what `firstprivate` does.
:::

## Tasks that create tasks

A task can create more tasks. That is what the graph search in the previous lesson needed: exploring a node finds new WHITE neighbors, and each one becomes a new task.

Here a graph node is a `Vertex`, a structure that holds its number of neighbors, `degree`, and an array of pointers to them, `neighbors`. `claim(u)` is the one-step "if WHITE, make it GRAY" from the previous lesson, and it returns true only for the thread that changed the color.

```c
void visit(Vertex *v) {
    for (int k = 0; k < v->degree; k++) {
        Vertex *u = v->neighbors[k];
        if (claim(u)) {            /* turns u from WHITE to GRAY, once */
            #pragma omp task firstprivate(u)
            visit(u);
        }
    }
}

#pragma omp parallel
#pragma omp single
visit(start);
```

The first call runs on one thread. Every claimed neighbor becomes a task that any thread can take, and those tasks create more tasks, so the search spreads across the team as it grows. All tasks are finished by the end of the parallel region, because the team waits there for every task, not only for the threads.

## Choosing the right tool

| The work | Tool |
| --- | --- |
| An array where every element costs about the same | `parallel for`, default or `schedule(static)` |
| An array where the cost varies | `parallel for schedule(dynamic, chunk)`, and measure |
| A sum, count, minimum, or yes/no answer over the data | `reduction` |
| A linked list, a tree, a graph, or other work found along the way | `parallel` + `single` + `task`, with `firstprivate` |

Whatever the tool, the order of work stays the same: first make the parallel version **correct**, then choose how to split the work, then check which variables are shared and which are private, and only then measure and tune.

## What comes next

You now know the main tools of OpenMP. The last lesson of this lecture puts several of them, and Lecture 6's cache lines, to work on a harder problem: making bubble sort run in parallel, and the surprising bugs that appear on the way.
