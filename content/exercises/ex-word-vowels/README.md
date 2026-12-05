---
title: One thread for each word
---

A thread gets its input through one pointer, and it can hand back its answer through that same pointer. When several threads start in a loop, each one needs its own object to point to, one that stays alive until the thread has been joined.

Write `count_vowels(words, counts, n)`. The array `words` holds `n` strings, where `n` is between 1 and 16. Start one thread for each word. The thread for word `i` counts the **vowels** in it, the letters a, e, i, o, and u, both small and capital, and the count ends up in `counts[i]`. Start all `n` threads first, then join all of them.

Define a structure that holds one word and a place for its count, make an array of 16 of them, and give thread `i` the address of element `i`.

You are done when Submit shows all four cases passing.

:::example
**Input:** `words` is `{"cat", "Apple", "queue"}`, `n` is 3

**Output:** `counts` is `{1, 2, 4}`
:::

:::hint
Something like `typedef struct { const char *word; int count; } WordTask;` and, inside `count_vowels`, `WordTask tasks[16];` and `pthread_t threads[16];`. Both arrays live until `count_vowels` returns, which is after every join.
:::

:::hint
The thread function receives a `void *`. Turn it back with `WordTask *t = arg;`, then walk `t->word` until the `'\0'` and add 1 to `t->count` for every vowel. `tolower(c)` from `<ctype.h>` turns a capital letter into its small letter, so you only need to test the five small vowels.
:::

:::hint
Do not pass `&i`, the address of the loop counter. Every thread would get the same address, and by the time a thread reads it, `i` may have moved on, even past the last word. After joining thread `i`, copy `tasks[i].count` into `counts[i]`.
:::

:::case name="three words"
"cat" has 1 vowel, "Apple" has 2 (the capital A counts), and "queue" has 4.
:::

:::case name="one word"
"EDUCATION" is all capitals and has 5 vowels. If you counted 0, you only looked for small letters.
:::

:::case name="no vowels"
"rhythm" has no vowels, and the empty string "" has no letters at all, so both counts are 0. Start every count at 0.
:::

:::case name="eight words"
With eight threads at once, a count in the wrong place, or a crash, means two threads shared an input. Give each thread the address of its own element, `&tasks[i]`.
:::
