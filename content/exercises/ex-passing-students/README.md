---
title: Copy the passing students to the heap
---

A function can hand back two things at once: it returns one of them, and writes the other through a pointer the caller gives it. Here the function returns a new array, made with `malloc`, and writes how many elements it holds through `int *found`.

Each `struct student` has a name and a score:

```c
struct student {
    char name[16];
    int score;
};
```

Write `passing(all, n, pass, found)`. It looks at the `n` students in `all` and copies every student whose `score` is at least `pass` into a new array from `malloc`, in the same order. It stores the number of copied students in `*found`, and returns the new array. When no student passes, store 0 in `*found` and return `NULL`.

You are done when Submit shows all three cases passing.

:::example
**Input:** `passing(all, 3, 60, &found)`, where `all` holds {"Dana", 72}, {"Omer", 55}, {"Noa", 60}

**Output:** an array of 2 students, {"Dana", 72} and {"Noa", 60}, and `found` is 2
:::

:::hint
Count the passing students in a first loop. Then `malloc(count * sizeof(struct student))`, and copy them in a second loop.
:::

:::hint
Assigning one structure to another, `out[k] = all[i];`, copies every member, including the whole `name` array.
:::

:::case name="some pass"
Two of three students pass.
:::

:::case name="the copy is separate"
Changing the original array afterwards must not change the returned copy.
:::

:::case name="nobody passes"
`*found` is 0 and the function returns `NULL`.
:::
