---
title: Measure every word of a linked list with tasks
---

A linked list has no index to split: the address of the next node is known only after reading the current one. So one thread walks the list, and for each node it creates an OpenMP **task**, a piece of work that any free thread of the team can run later. Because the task runs later, it must keep its own copy of the node's address, taken when the task is created. `firstprivate(p)` gives it that copy.

Each `struct word` node holds a string `text`, a field `length`, and a pointer `next` to the following node. The last node's `next` is `NULL`. Write `measure_words(head)`. It sets every node's `length` to the number of characters in its `text`, which is what `strlen` returns, and returns the total of all the lengths. Use `#pragma omp parallel`, then `#pragma omp single` so that one thread walks the list, then one `#pragma omp task firstprivate(p)` per node, and `#pragma omp taskwait` before adding up the lengths. An empty list, where `head` is `NULL`, has total 0.

You are done when Submit shows all three cases passing.

:::example
**Input:** a list of the three words "cache", "line", and "M"

**Output:** the lengths become 5, 4, and 1, and the function returns `10`
:::

:::hint
Inside `single`, write the usual walk: `for (struct word *p = head; p != NULL; p = p->next)`. Put the task with its single statement, `p->length = (int)strlen(p->text);`, inside the loop body.
:::

:::hint
After the `taskwait`, still inside `single`, walk the list a second time and add up the `length` fields into a variable declared before the parallel region. Only one thread runs this walk, so no reduction is needed.
:::

:::case name="three words"
The list "cache", "line", "M".
:::

:::case name="empty list"
`head` is `NULL`.
:::

:::case name="long list"
Two thousand nodes with words of different lengths.
:::
