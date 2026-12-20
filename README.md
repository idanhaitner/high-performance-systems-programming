# High-Performance Systems Programming

[![Deploy study site](https://github.com/idanhaitner/high-performance-systems-programming/actions/workflows/pages.yml/badge.svg)](https://github.com/idanhaitner/high-performance-systems-programming/actions/workflows/pages.yml)

An interactive study site that explains why some programs run fast and others run slow, starting from zero. You read short lessons, answer questions as you go, and write real C in the browser.

**[Open the site](https://idanhaitner.github.io/high-performance-systems-programming/)**

No prior C or systems knowledge is assumed. Every term is explained before it is used.

## What's in the course

The course has 8 lectures and 3 reviews. Together they cover every subject in the official syllabus. Read a lecture's lessons first, then do its practice.

| Lecture | Lessons | Practice questions | Coding exercises |
| --- | --- | --- | --- |
| 1. Data, memory, and running programs | 8 | 5 | 4 |
| 2. Memory management | 10 | 6 | 4 |
| 3. Memory layout, alignment, and the cache | 9 | 6 | 4 |
| 4. Code optimization | 7 | 6 | 4 |
| 5. Threads in C | 8 | 6 | 4 |
| 6. Cache coherence | 7 | 11 | 2 |
| 7. OpenMP | 10 | 10 | 4 |
| 8. GPUs and CUDA | 11 | 13 | 4 |

| Review | Comes after | Covers |
| --- | --- | --- |
| 1. Data, memory, and pointers | Lecture 2 | Lectures 1 and 2 |
| 2. Memory layout, the cache, and faster code | Lecture 4 | Lectures 3 and 4, with a few from 1 and 2 |
| 3. The whole course so far | Lecture 6 | Lectures 1 to 6, in the style of the exam |

Each review has 13 questions and 2 coding exercises.

**Lecture 1 lessons**

1. Why the machine matters
2. Values and types
3. Memory and pointers
4. Printing and reading values
5. Working with strings
6. Structures
7. Programs and processes
8. Command-line arguments

**Lecture 2 lessons**

1. Changing a value's type: casting
2. Pointers to pointers
3. Pointer arithmetic and pointer mistakes
4. Pointers to functions
5. How function calls use the stack
6. Memory on request: `malloc` and `free`
7. Resizing memory and arrays of strings
8. Stack or heap?
9. Structures on the stack and on the heap
10. Finding memory bugs: GDB and Valgrind

**Lecture 3 lessons**

1. How C lays out data in memory
2. Alignment and padding
3. Cache lines and hits
4. Where a line goes in the cache
5. Locality and prefetching
6. Loop order, layout, and blocking
7. Functions that work with any type
8. Structures that hold any type
9. A bump allocator: writing your own `malloc`

**Lecture 4 lessons**

1. Measure before you optimize
2. What the compiler does for you
3. How the processor overlaps instructions
4. Branches and branch prediction
5. What the compiler cannot do: hidden effects and aliasing
6. Loop unrolling and multiple accumulators
7. Putting it together: a playbook for faster code

**Lecture 5 lessons**

1. Threads: several workers inside one program
2. Starting a thread and waiting for it
3. Giving a thread its input and getting its result
4. Splitting work across threads
5. Race conditions: when threads share a variable
6. Locks: mutexes and deadlock
7. Atomics, and making threads wait for each other
8. Speedup, and a parallel program from start to end

**Lecture 6 lessons**

1. Many caches, one memory: the coherence problem
2. The four MESI states
3. How a line changes state
4. Following one line through two cores
5. Sharing patterns: true sharing and false sharing
6. Coherence is not atomicity
7. One program, six versions: Lectures 1 to 6 in one project

**Lecture 7 lessons**

1. OpenMP: one line that starts a team of threads
2. Shared and private variables
3. Splitting a loop: `parallel for`
4. Adding up across threads: from a π program to reduction
5. Schedules: which thread gets which iterations
6. One thread at a time: `critical`, `atomic`, and locks
7. Waiting only when you must: barriers and `nowait`
8. Tasks: parallel work without a loop counter
9. A pipelined bubble sort, and OpenMP or Pthreads
10. One histogram, seven ways: what synchronization costs

**Lecture 8 lessons**

1. Why a graphics card: the GPU and CUDA
2. Grids, blocks, and threads: which element is mine?
3. Your first kernel: writing it, starting it, checking it
4. Two memories: copying data to the GPU and back
5. Measuring GPU speed: when a fast kernel loses
6. The GPU's memories and coalesced reads
7. Shared memory: barriers and bank conflicts
8. Tiled matrix multiplication: reusing data in shared memory
9. Keeping the GPU busy: warps, occupancy, and divergence
10. Faster copies with pinned memory
11. CUDA streams: copying and computing at the same time

## How you learn on the site

- **Lessons** explain one idea at a time, with figures and worked examples. Questions sit beside or inside the text.
- **Practice** walks through a lecture one step at a time: reasoning questions, small code questions, and larger exercises.
- **Coding exercises** open in an editor in the page. **Run** shows what your code prints, and **Submit** checks it against test cases. Hints and a full solution are there if you get stuck, and an **Assembly** tab shows the machine instructions the compiler made. A **syntax finder** beside the editor looks up the C library functions, Pthreads calls, OpenMP lines, and CUDA calls the course uses, each with a short example.
- **Reviews** sit between lectures: after Lecture 2, after Lecture 4, and after Lecture 6. Each one mixes questions from every lecture it covers, so you have to recall which idea fits, and the link back to the lesson appears only after you answer. Getting through a review means you are ready to move on.
- **Search and a glossary** let you look up any term.

Your progress is saved in your browser's local storage, so there is no account to create. It stays on that one browser and device.

> [!NOTE]
> The site has no server of its own. When you press **Run** or **Submit**, your code is sent to [godbolt.org](https://godbolt.org), a free website that runs the C compiler. The site cannot run exercises while that service is unreachable.

## Run it locally

You need:

- [Node.js](https://nodejs.org) 22 (the version CI uses)
- Python 3 (the content exporter uses only the standard library)
- `gcc`, only for checking exercises

```bash
git clone https://github.com/idanhaitner/high-performance-systems-programming.git
```

```bash
cd high-performance-systems-programming/web
```

```bash
npm ci
```

```bash
npm run dev
```

Then open <http://localhost:3000>.

## How it works

All the course content lives in plain text under `content/`. At build time, a small Python script turns it into JSON, and Next.js renders that JSON into a fully static site.

```mermaid
flowchart LR
    A["content/<br>lessons, practice,<br>reviews, exercises"] --> B["export_course.py<br>parses to JSON"]
    B --> C["Next.js<br>static export"]
    C --> E["GitHub Pages"]
    E --> F["Your browser"]
    F <-->|"your C code and its output"| G["godbolt.org"]
```

The stack:

- [Next.js](https://nextjs.org) 15 and React 19, built with `output: "export"`
- [Tailwind CSS](https://tailwindcss.com) 4
- [CodeMirror](https://codemirror.net) 6 for the code editor
- [clang-format](https://clang.llvm.org/docs/ClangFormat.html), compiled to WebAssembly, to tidy your code in the browser
- [Shiki](https://shiki.style) for code highlighting and [KaTeX](https://katex.org) for math
- [Vitest](https://vitest.dev) for unit tests, Python `unittest` for the exporter, and [Playwright](https://playwright.dev) for optional browser checks

## Repository layout

```text
high-performance-systems-programming/
├── content/                 The course itself
│   ├── course.yml           Course outline, lecture and review summaries, changelog, glossary
│   ├── topics/              One Markdown file per lesson
│   ├── sessions/            One Markdown file per lecture's practice or review
│   └── exercises/           Browser coding exercises, one folder each
└── web/                     The Next.js site
    ├── app/                 Pages: home, lessons, practice, glossary
    ├── components/          Interface, with the practice workspace in session/
    ├── lib/                 Course loading, running code, progress, unit tests
    ├── public/              Figures and other static files
    └── scripts/             Content exporter and checks
```

## Adding or changing content

Lessons and practice sessions are Markdown with a small header and `:::` blocks for the interactive parts:

| Block | Purpose |
| --- | --- |
| `:::definition` | A precise definition, after the plain explanation |
| `:::trap` | A common mistake to watch for |
| `:::check` | A multiple-choice question |
| `:::problem` | A longer question |
| `:::learn` | A reading step in a practice session |
| `:::exercise ref=<id>` | Places a coding exercise in a practice session |

A question looks like this. The `[x]` marks the right answer:

````markdown
:::check id=q-lost-one lesson=why-low-level
A `double` keeps only about 16 significant digits. What does this print?

```c
double total = 1e20;
total = total + 1.0;
total = total - 1e20;
printf("%.1f\n", total);
```

- [ ] `1.0`
- [x] `0.0`
- [ ] `100000000000000000000.0`
:::
````

A **coding exercise** is a folder in `content/exercises/` with four files:

| File | Purpose |
| --- | --- |
| `README.md` | The brief and its examples |
| `starter.c` | The bare function the reader starts from |
| `solution.c` | A finished answer |
| `test.c` | The test cases behind **Submit** |

All content is written for someone starting from zero, so explain a word before you use it, and start from an everyday picture before the formal rule.

## Tests and checks

Run these from `web`. CI runs the first four on every pull request into `main`.

| Command | What it checks |
| --- | --- |
| `npm test` | Unit tests, including content rules such as questions that must stand on their own |
| `python3 -m unittest discover -s scripts/course-export -p 'test_*.py'` | The content exporter |
| `npm run check:exercises` | Compiles and runs every exercise's starter and solution |
| `npm run build` | Builds the full static site |

There are also browser checks that you run by hand. They need a dev server on port 8732 and a Playwright browser:

```bash
npx playwright install chromium
```

```bash
npx next dev -p 8732
```

Then, in a second terminal:

| Command | What it checks |
| --- | --- |
| `npm run check:landing` | The home page at several screen widths |
| `npm run check:motion` | Motion and card layout across the site |
| `npm run audit` | Page layout and figures at desktop and phone widths |

## Deployment

[`pages.yml`](.github/workflows/pages.yml) runs the tests and the build on every pull request and every push to `main`. A push to `main` also deploys `web/out` to GitHub Pages, so a merged change goes live once its run succeeds.
