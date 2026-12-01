---
title: Join words into one new string
---

A C string is an array of `char` that ends with the byte `'\0'`. To build a string whose length you only know while the program runs, you count the bytes it needs, ask for exactly that much memory with `malloc`, and fill it in. The caller frees it when done.

Write `join_words(count, words)`. `words` is an array of `count` strings, like the `argv` array a program receives. Return a new string, in memory from `malloc`, that holds all the words in order with one space between each pair and no space at the start or end. When `count` is 0, return an empty string, `""`, also from `malloc`.

You are done when Submit shows all three cases passing.

:::example
**Input:** `join_words(3, words)`, where `words` is {"fast", "C", "code"}

**Output:** a new string `"fast C code"`, 11 characters plus the ending `'\0'`
:::

:::hint
First add up `strlen` of every word. The spaces add `count - 1` bytes when `count` is at least 1, and the ending `'\0'` adds 1 more.
:::

:::hint
Start with `out[0] = '\0';`, then for each word use `strcat(out, words[i])`, and before every word except the first, `strcat(out, " ")`.
:::

:::case name="three words"
`{"fast", "C", "code"}` becomes `"fast C code"`.
:::

:::case name="one word"
A single word comes back with no space added.
:::

:::case name="no words"
`count` is 0, so the answer is the empty string.
:::
