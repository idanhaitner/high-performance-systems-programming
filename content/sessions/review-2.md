---
id: review-2
review: review-2
title: "Review 2: memory layout, the cache, and faster code"
---

:::learn title="How this review works"
This review mixes questions from Lectures 3 and 4, with a few from Lectures 1 and 2 so they stay fresh. It teaches nothing new.

The questions are not grouped by lecture, so each time you first have to recall which idea fits. Answer each question before you look anything up. Once you have answered, a **Reread** link appears at the top, in case you want to go back to the lesson. When you get through every step, you are ready for Lecture 5.

The two coding exercises are built by godbolt.org, a free website that runs the C compiler, so your code is sent there when you press **Run** or **Submit**.
:::

:::check id=r2-padding-size lesson=alignment-and-padding
On a typical 64-bit machine, `char` is 1 byte, `int` is 4 bytes and must start at a multiple of 4, and `double` is 8 bytes and must start at a multiple of 8. What is `sizeof(struct { char c; double d; int i; })`?

- [ ] 13
- [ ] 16
- [x] 24

`c` takes byte 0, then 7 bytes of padding so `d` starts at 8. `d` takes bytes 8 to 15 and `i` bytes 16 to 19. The whole structure must be a multiple of 8, its strictest alignment, so 4 more bytes of padding make it 24.
:::

:::check id=r2-measure-first lesson=measure-first
A program is slow, and you want to speed it up. What should you do first?

- [ ] Unroll every loop
- [ ] Rewrite it with no function calls
- [x] Measure where the time goes, and work on the part that takes the most

Speeding up a part that takes 2% of the time can save at most 2%. A profiler or a timer shows which part matters before you change anything.
:::

:::check id=r2-lines-touched lesson=cache-lines
A cache line is 64 bytes. A loop reads every `int` (4 bytes) of an array of 1,024 `int`s that starts at a multiple of 64. How many cache lines does it bring in?

- [ ] 1,024
- [x] 64
- [ ] 16

The array is 1,024 × 4 = 4,096 bytes. Each line holds 64 bytes, so the loop touches 4,096 / 64 = 64 lines. Each line brings in 16 `int`s at once.
:::

:::check id=r2-pointer-subtract lesson=pointer-arithmetic
`int a[10]; int *p = &a[2]; int *q = &a[7];` What is `q - p`?

- [x] 5
- [ ] 20
- [ ] 7

Subtracting two pointers into the same array gives the number of elements between them, not bytes. From index 2 to index 7 is 5 elements.
:::

:::check id=r2-loop-order lesson=efficient-c
`double m[1000][1000];` is stored row by row, as C does. Which loop sums it faster, and why?

- [x] `for i` outside, `for j` inside, reading `m[i][j]`: it reads memory in order, so every byte of each cache line is used
- [ ] `for j` outside, `for i` inside, reading `m[i][j]`: it reads one column at a time
- [ ] Both are the same speed, since they read the same values

With `j` inside, consecutive reads are neighbours in memory, so one cache line serves 8 `double`s. With `i` inside, each read jumps 8,000 bytes ahead to the next row, and most of every line goes unused.
:::

:::check id=r2-branch-random lesson=branch-prediction
A loop runs `if (a[i] > 128) sum += a[i];` over 1 million random bytes. Sorting the array first makes this loop much faster. Why?

- [ ] Sorted data takes less memory
- [x] On sorted data the `if` goes the same way for long stretches, so the processor guesses it right almost every time
- [ ] The compiler removes the `if` when the data is sorted

On random data the processor guesses the branch wrong about half the time, and each wrong guess throws away work. On sorted data, the branch is false for the first half and true for the second, which is easy to predict.
:::

:::exercise ref=ex-count-in-range lesson=branch-prediction
:::

:::check id=r2-aliasing lesson=compiler-limits
```c
void add_twice(int *x, int *y) {
    *x += *y;
    *x += *y;
}
```
Why can the compiler not turn the body into `*x += 2 * *y;`?

- [ ] Because multiplication is slower than addition
- [x] Because `x` and `y` may point to the same `int`, and then the two versions give different results
- [ ] Because `*y` might be zero

If `x == y` and the value is 1, the original gives 2 and then 4, while `*x += 2 * *y` gives 3. The compiler must assume the pointers might alias, so it keeps both reads.
:::

:::check id=r2-heap-leak lesson=debugging-tools
A program calls `malloc` in a loop and never calls `free`. It prints the right answer. Which tool tells you about the problem?

- [ ] gcc with `-Wall`
- [x] Valgrind, which reports memory that was never freed
- [ ] `printf`, by printing every pointer

The program is correct but leaks memory. The compiler cannot see a leak, because it happens while the program runs. Valgrind watches every `malloc` and `free` and lists the blocks left over at the end.
:::

:::check id=r2-accumulators lesson=unrolling-and-accumulators
A loop adds 1 million `double`s into one `sum`. Splitting it into two sums, one for even and one for odd indexes, added at the end, makes it almost twice as fast. Why?

- [ ] Each addition becomes cheaper
- [x] The two sums do not wait for each other, so the processor can work on two additions at once
- [ ] The loop reads half as much memory

With one sum, each addition must wait for the previous one to finish. Two independent sums form two chains, and the pipeline works on both at the same time.
:::

:::check id=r2-cache-set lesson=cache-mapping
A cache has 64 sets, and lines are 64 bytes. An address is split into an offset, a set number, and a tag. How many bits of the address are the offset, and how many choose the set?

- [ ] 64 and 64
- [x] 6 and 6
- [ ] 8 and 6

64 bytes in a line need 6 bits to pick the byte, since 2⁶ = 64. 64 sets also need 6 bits. The remaining high bits are the tag.
:::

:::exercise ref=ex-largest-any lesson=generic-functions
:::

:::check id=r2-o2 lesson=compiler-optimizations
You time a loop compiled with `-O0` and find it slow. Why is that a poor way to decide whether the loop needs rewriting?

- [x] `-O0` turns off the compiler's own improvements, so you might rewrite something the compiler would have fixed for you with `-O2`
- [ ] `-O0` makes the timer less accurate
- [ ] `-O0` code runs faster than `-O2` code

At `-O0` the compiler keeps every variable in memory and does no optimization. Measure the version you will really ship, usually `-O2`, before deciding what to rewrite.
:::

:::check id=r2-soa lesson=locality-and-prefetching
An array of 1 million `struct particle { double x, y, z, mass; }` is read by a loop that uses only `mass`. Why can a separate array of masses make the loop faster?

- [ ] Doubles in a separate array take fewer bytes
- [x] In the array of structures, each 64-byte line holds only 2 masses among 6 other values the loop never uses
- [ ] The loop over structures cannot be compiled with `-O2`

Each structure is 32 bytes, so a line holds 2 structures and 2 masses. An array of just masses fits 8 per line, so the loop brings in 4 times fewer lines.
:::

:::check id=r2-bump lesson=bump-allocator
A bump allocator hands out pieces of one big array by moving an offset forward. What is the usual price for its speed?

- [ ] Every piece must be the same size
- [x] Single pieces cannot be given back: the whole array is reset at once
- [ ] It can hand out only one piece

Moving an offset is very fast, but the allocator does not remember where each piece was. So it cannot free one piece in the middle. Everything is released together by resetting the offset to 0.
:::
