---
id: gpu-and-cuda
title: "Why a graphics card: the GPU and CUDA"
sources:
  - "Lecture 8 - GPU and CUDA.pdf"
---

Lectures 5 to 7 split work across the few cores of one processor. Lecture 8 moves the work to a different chip: the graphics card. This first lesson explains what that chip is good at, why it differs from the processor you already know, and how a C program hands it work with CUDA.

## Two chips with different goals

Think of two ways to move 1,000 people across a city. A sports car carries 2 people very fast. A fleet of 100 slow buses carries everyone at once. The car wins for one trip. The buses win when there are many people to move.

The processor in your computer is called the **CPU** (central processing unit). It is the sports car. It has a few powerful cores, maybe 4 to 16. Each core runs one sequence of instructions as fast as possible. It has big caches (Lecture 3) and branch prediction (Lecture 4), all built to finish **one task quickly**.

A **GPU** (graphics processing unit) is the bus fleet. It was built to color millions of screen pixels, where every pixel needs the same small calculation. So a GPU has thousands of simple cores. Each one is slower than a CPU core, but together they finish **a huge number of small, similar tasks** at once.

:::definition id=def-cpu title="CPU" source="Lecture 8 - GPU and CUDA.pdf"
**CPU**: the main processor. A few strong cores, each built to finish one sequence of instructions fast.
:::

:::definition id=def-gpu title="GPU" source="Lecture 8 - GPU and CUDA.pdf"
**GPU**: a processor with thousands of simple cores, built to run the same small calculation on a huge amount of data at once.
:::

Why should you care? Many real jobs look like coloring pixels: add two arrays of a million numbers, blur an image, multiply two big matrices. Each element needs the same work, and no element depends on another. On jobs like these, a GPU can be tens of times faster than a CPU.

## The CPU stays in charge

A GPU does not run your whole program. The CPU still starts the program, reads files, and makes decisions. When it reaches a part with lots of identical work, it hands that part to the GPU and later collects the answer. Running one program on two different kinds of chip like this is called **heterogeneous execution**.

CUDA uses three words for the pieces:

- The **host** is the CPU and its memory. It runs `main` and the rest of the program, and it tells the GPU what to do.
- The **device** is the GPU and its own memory. On most computers the graphics card is a separate board with separate memory, so data must be copied between the two.
- A **kernel** is a function that runs on the device. The host starts it, and the device runs **many copies of it at once**, one per GPU thread.

:::definition id=def-host title="Host" source="Lecture 8 - GPU and CUDA.pdf"
**Host**: the CPU side of a CUDA program, which runs the main program.
:::

:::definition id=def-device title="Device" source="Lecture 8 - GPU and CUDA.pdf"
**Device**: the GPU side, with its own memory.
:::

:::definition id=def-kernel title="Kernel" source="Lecture 8 - GPU and CUDA.pdf"
**Kernel**: a function that the host starts and the device runs in many threads at once.
:::

## What CUDA is

**CUDA** is the way to program the GPUs made by NVIDIA, the company that makes most of the graphics cards used for computing. It is C (and C++) with a few additions: a word that marks a function as a kernel, a special syntax to start a kernel on many threads, and library functions to manage the GPU's memory. A CUDA file usually ends in `.cu` and is compiled with NVIDIA's compiler, `nvcc`, instead of `gcc`.

Here is the shape of every CUDA program you will write in Lecture 8:

1. The host gets memory on the device.
2. The host copies the input from its memory to the device.
3. The host starts a kernel. Thousands of GPU threads run it, each on its own piece of the data.
4. The host copies the result back.
5. The host frees the device memory.

The next lessons fill in each step.

You need an NVIDIA graphics card to run CUDA code. The coding exercises in the Lecture 8 practice run on the processor instead: a plain C loop plays the role of the GPU and calls your code once per thread. That way you practice the part that matters most, deciding which data each thread handles.

:::check id=chk-gpu-fit
Which job is the best fit for a GPU?

- [ ] Reading a configuration file line by line and deciding what to do after each line
- [x] Adding 1 to each of 50 million numbers in an array
- [ ] Following a linked list from its first node to its last

Adding 1 to each number is the same small step on a huge amount of data, and no element depends on another, so thousands of GPU threads can each take some elements. Reading lines and walking a list are chains of steps where each step needs the one before, which is the CPU's strength.
:::

:::check id=chk-host-device
In CUDA, which side runs `main` and starts the kernels?

- [x] The host, which is the CPU
- [ ] The device, which is the GPU, because it does the heavy work
- [ ] Neither: the operating system starts each kernel when its data is ready

The CPU, called the host, runs the program and hands work to the GPU, called the device. The device only runs the kernels the host starts.
:::

## What comes next

A kernel runs in many threads at once. The next lesson shows how those threads are organized, and how each thread finds out which element of the data is its own.
