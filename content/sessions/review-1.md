---
id: review-1
review: review-1
title: "Review 1: data, memory, and pointers"
---

:::learn title="How this review works"
This review mixes questions from Lectures 1 and 2. It teaches nothing new. It checks that the ideas from both lectures are still there, now that you have seen them all.

The questions are not grouped by lecture, so each time you first have to recall which idea fits. That is harder than a practice, and that is the point.

Answer each question before you look anything up. Once you have answered, a **Reread** link appears at the top, in case you want to go back to the lesson. When you get through every step, you are ready for Lecture 3.

The two coding exercises are built by godbolt.org, a free website that runs the C compiler, so your code is sent there when you press **Run** or **Submit**.
:::

:::check id=r1-char-overflow lesson=c-data-types
On a typical machine, `char` is signed and holds −128 to 127. What does `char c = 127; c = c + 1; printf("%d", c);` most likely print?

- [ ] 128
- [x] -128
- [ ] 0

128 does not fit in a signed `char`. On a typical machine the stored bit pattern wraps around to −128, the smallest value the type can hold.
:::

:::check id=r1-heap-or-stack lesson=stack-or-heap
A function must build an array whose length it learns only while running, and hand the array back to its caller, who uses it for a long time. Where should the array live?

- [ ] In a local array inside the function
- [x] In memory from `malloc`, which the caller frees later
- [ ] In a `static` array inside the function, reused on every call

A local array disappears when the function returns. A `static` array is shared by every call, so a second call would overwrite the first caller's data. `malloc` gives memory that lasts until someone calls `free`.
:::

:::check id=r1-scanf-address lesson=printf-and-scanf
Why does `scanf("%d", &n)` need the `&`, while `printf("%d", n)` does not?

- [ ] `scanf` reads faster from an address
- [x] `scanf` must store a value into `n`, so it needs to know where `n` is
- [ ] `printf` adds the `&` by itself

C passes arguments by value: a function gets a copy. To change `n`, `scanf` needs its address. `printf` only reads the value, so a copy is enough.
:::

:::check id=r1-pointer-step lesson=pointer-arithmetic
`double d[4];` starts at address 1000, and `double` is 8 bytes. What address does `d + 3` hold?

- [ ] 1003
- [x] 1024
- [ ] 1012

Adding 3 to a pointer moves it by 3 elements, not 3 bytes. Each `double` is 8 bytes, so `d + 3` is 1000 + 3 × 8 = 1024.
:::

:::check id=r1-strlen-sizeof lesson=strings
`char word[20] = "cache";` What are `strlen(word)` and `sizeof(word)`?

- [x] 5 and 20
- [ ] 6 and 20
- [ ] 5 and 6

`strlen` counts the characters before the ending `'\0'`, which is 5. `sizeof` gives the size of the whole array, 20 bytes, however much of it the string uses.
:::

:::check id=r1-free-twice lesson=malloc-and-free
`int *p = malloc(sizeof(int)); int *q = p; free(p); free(q);` What is wrong?

- [ ] Nothing: `p` and `q` are two different pointers
- [x] The same block is freed twice, because `p` and `q` hold the same address
- [ ] `free(q)` frees a second, hidden block

Copying a pointer copies the address, not the memory. Both point at one block, so the second `free` frees it again. That is undefined behavior, and Valgrind reports it.
:::

:::exercise ref=ex-join-words lesson=realloc-and-strings
:::

:::check id=r1-struct-copy lesson=structures
`struct point { int x, y; }; struct point a = {1, 2}; struct point b = a; b.x = 9;` What is `a.x` now?

- [x] 1
- [ ] 9
- [ ] It depends on the compiler

Assigning a structure copies every member. `b` is a separate copy, so changing `b.x` leaves `a.x` at 1.
:::

:::check id=r1-argv-count lesson=command-line-arguments
A program is run as `./sum 4 9 16`. What are `argc` and `argv[1]`?

- [ ] 3, and the number 4
- [x] 4, and the string `"4"`
- [ ] 4, and the string `"./sum"`

`argc` counts every word, including the program name, so it is 4. `argv[0]` is `"./sum"` and `argv[1]` is the text `"4"`. It must be turned into a number with a function such as `atoi`.
:::

:::check id=r1-change-callers-pointer lesson=pointers-to-pointers
A function must make the caller's `int *p` point to a new block from `malloc`. Which declaration lets it do that?

- [ ] `void make(int *p)`
- [x] `void make(int **p)`
- [ ] `void make(int p)`

To change a variable of the caller, a function needs that variable's address. `p` is an `int *`, so its address is an `int **`. Inside, `*p = malloc(...)` changes the caller's pointer.
:::

:::check id=r1-dangling lesson=stack-frames
```c
int *make(void) {
    int x = 5;
    return &x;
}
```
What is wrong with this function?

- [ ] Nothing: `x` lives as long as the program
- [x] `x` lives in the function's stack frame, which is gone after the return, so the caller gets a dangling pointer
- [ ] `&x` cannot be returned from a function

A local variable lives only while its function runs. After the return, its memory is reused by the next call, so reading through the returned address gives garbage.
:::

:::check id=r1-compile-stage lesson=source-to-process
A program calls `print_report()`, which is declared in a header but whose code is in no file you built. At which stage does building fail?

- [ ] Preprocessing, because the header is wrong
- [ ] Compiling, because the function is unknown
- [x] Linking, because no object file holds the function's code

The declaration in the header lets each file compile. Only when the linker joins the object files does it find that no one defines `print_report`, and it reports an undefined reference.
:::

:::exercise ref=ex-passing-students lesson=structures-on-the-heap
:::

:::check id=r1-realloc-keep lesson=realloc-and-strings
Why is `p = realloc(p, bigger);` risky?

- [ ] `realloc` always moves the block, so `p` is wrong afterwards
- [x] If `realloc` fails, it returns `NULL`, `p` is overwritten, and the old block can no longer be freed
- [ ] `realloc` frees the old block even when it fails

When `realloc` fails, the old block is still there. Writing the result straight into `p` loses its only address, which leaks it. Store the result in a second pointer first, and copy it into `p` only if it is not `NULL`.
:::

:::check id=r1-function-pointer lesson=function-pointers
`int twice(int x) { return 2 * x; }` Which line stores `twice` in a variable `f` and then calls it?

- [x] `int (*f)(int) = twice; f(3);`
- [ ] `int *f(int) = twice; f(3);`
- [ ] `int f = twice(3);`

`int (*f)(int)` declares a pointer to a function that takes an `int` and returns an `int`. The name `twice`, without parentheses, is the function's address. The second line declares a function returning `int *`, not a variable.
:::
